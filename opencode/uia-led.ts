// opencode V2 プラグイン → UIAPduino LED。
// 配置先: ~/.config/opencode/plugins/uia-led.ts（グローバル）または .opencode/plugins/uia-led.ts
import { Plugin } from "@opencode/plugin"
import { spawn } from "node:child_process"

// 既定は PATH 上の uia-led（pip install で入る）。UIA_LED_CMD で上書きできる
const CMD = process.env.UIA_LED_CMD
const CANDIDATES = CMD ? [CMD] : ["uia-led", `${process.env.HOME}/.local/bin/uia-led`]

const run = (state: string) => {
  const attempt = (i: number) => {
    if (i >= CANDIDATES.length) return
    const cmd = CANDIDATES[i]
    const python = cmd.endsWith(".py") // スクリプト直指定にも対応
    const child = spawn(python ? process.env.UIA_LED_PYTHON ?? "python3" : cmd, [
      ...(python ? [cmd] : []),
      state,
      "--quiet",
    ], { stdio: "ignore", detached: true })
    child.on("error", () => attempt(i + 1))
    child.unref()
  }
  attempt(0)
}

export default Plugin.define({
  id: "uia-led",
  // 実測イベント名（v2.0.32）。session.idle は飛ばないので execution.* を使う
  async setup(ctx) {
    const controller = new AbortController()
    // 承認・質問待ちの間は done で上書きしない
    let waiting = false
    void (async () => {
      for await (const event of ctx.event.subscribe({ signal: controller.signal })) {
        switch (event.type) {
          case "permission.asked":
          case "form.created":
            waiting = true
            run("attention")
            break
          case "permission.replied":
          case "form.replied":
          case "form.cancelled":
            waiting = false
            run("working")
            break
          case "session.execution.started":
            run("working")
            break
          case "session.execution.succeeded":
            if (!waiting) run("done")
            break
          case "session.execution.failed":
          case "session.error":
            waiting = false
            run("error")
            break
          case "session.execution.interrupted":
            waiting = false
            run("off")
            break
        }
      }
    })().catch((error) => console.error("uia-led", error))
    return () => controller.abort()
  },
})
