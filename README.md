# uia-agent-led

AI エージェント（opencode など）の状態を、UIAPduino Pro Micro CH32V003 の LED で知らせる小さな仕組みです。

```
agent イベント → opencode V2 プラグイン → uia-led (Python + hidapi)
  → USB HID feature report → CH32V003 ファーム (rv003usb) → LED
```

![UIAPduino Pro Micro CH32V003 を Mac に接続した様子](images/uia-led-board.jpg)

## 状態と LED

| state | オンボードLED (PC0) | 意味 |
|---|---|---|
| working | ゆっくり点滅（1秒周期） | 作業中 |
| done | 点灯 | ターン完了 |
| attention | 高速点滅（4Hz） | 承認・質問待ち |
| error | 3回点滅 → 休みのループ | エラー |
| off | 消灯 | 停止・切断 |

外部LEDを配線すれば色でも区別できます（省略可）。

## 構成

| パス | 内容 |
|---|---|
| `firmware/` | rv003usb ベースのファーム。VID/PID は `1209:D003`（rv003usb デモと同じ。配布するなら pid.codes で取得してください） |
| `host/` | `uia-led` CLI（`hidapi`）。`working / done / attention / error / off / status` |
| `opencode/uia-led.ts` | opencode V2 プラグイン |

## 必要なもの

- UIAPduino Pro Micro CH32V003（V1.4 で動作確認）
- データ通信対応の USB ケーブル（充電専用だと動きません）
- RISC-V ツールチェーン: **xPack の `riscv-none-elf-gcc`**（newlib 同梱）
  Homebrew の `riscv64-elf-gcc` は newlib が無くビルドできません
- `hidapi`（ホスト側）

## ファームのビルドと書き込み

```sh
git clone --recurse-submodules https://github.com/cnlohr/rv003usb
cp -R firmware rv003usb/demo_agent_led
cd rv003usb/demo_agent_led
PATH=/path/to/xpack-riscv-none-elf-gcc/bin:$PATH make
```

UIAPduino は出荷時から rv003usb の USB ブートローダが入っているため、SWD プログラマは不要です。
**リセットを押したまま USB を挿して**ブートローダモード（`1209:B803`）にし、`minichlink` で書き込みます。

```sh
minichlink -C b003boot -c 0x1209b803 -w agent_led.bin flash -b
```

`minichlink` は `rv003usb/ch32fun/minichlink` で `make` します（`libusb` が必要）。
`-C b003boot -c 0x1209b803` を省くと SWD プログラマを探しに行って失敗します。

## ホスト CLI

```sh
brew install hidapi             # macOS。Linux は hidraw の udev ルールが必要
pipx install ./host             # uia-led コマンドが入る
uia-led working
uia-led status                  # → working
```

- `pipx` が無ければ `python3 -m pip install --user ./host`
- `--quiet` を付けるとデバイス未接続でもエラー終了しません（フック用途）
- PATH に無い環境では `UIA_LED_CMD`（実行ファイル or `uia_led.py`）と `UIA_LED_PYTHON` で指定できます

## opencode 連携

`opencode/uia-led.ts` を `~/.config/opencode/plugins/uia-led.ts`（または `<project>/.opencode/plugins/`）に置きます。

v2.0.32 で実測したイベント対応:

| イベント | state |
|---|---|
| `session.execution.started` | working |
| `session.execution.succeeded` | done |
| `session.execution.failed` / `session.error` | error |
| `session.execution.interrupted` | off |
| `permission.asked` / `form.created` | attention |
| `permission.replied` / `form.replied` / `form.cancelled` | working |

- `session.idle` は V2 では飛びません（V1 の資料と違う点）
- `ctx.event.subscribe({ types })` のフィルタは効かなかったため、購読側で `switch` して選別しています

## トラブルシューティング

- **デバイスが見えない**: 充電専用ケーブルを疑う。基板の LED が光っていてもデータ線が無いと列挙されません
  ```sh
  system_profiler SPUSBDataType | grep -i -A3 "iPhone"   # 同じケーブルで iPhone が認識されるか
  hidutil list | grep 0x1209
  ```
- **書き込みが `Could not initialize any supported programmers`**: ブートローダモードに入っていない、または `-C b003boot -c 0x1209b803` の指定漏れ
- **書き込み直前にデバイスが消える**: ブートローダは電源投入後しばらくでユーザーコードに移ります。押してから挿してください
- **`stdio.h` が無いとビルドが落ちる**: Homebrew の gcc ではなく xPack の `riscv-none-elf-gcc` を使ってください

## 既知の制限

- 複数セッションを同時に使うと「最後のイベントが勝つ」（セッション単位の集約は未実装）
- `permission.asked` / `form.created` は実発火を未検証
- Copilot CLI / Claude Code のフックからは `uia-led <state> --quiet` を直接呼べる想定（設定例は未作成）

## 参考

- [UIAPduino Pro Micro CH32V003](https://uiap.jp/uiapduino/pro-micro/ch32v003/v1dot4)
- [cnlohr/rv003usb](https://github.com/cnlohr/rv003usb)
- [cnlohr/ch32fun](https://github.com/cnlohr/ch32fun)
- [opencode V2 ドキュメント](https://opencode.ai/v2/docs/)
