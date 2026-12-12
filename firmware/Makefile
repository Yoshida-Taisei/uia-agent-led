all : flash

# rv003usb のチェックアウト内に firmware/ を demo_agent_led/ としてコピーして使う（RV003USB=.. が既定）
RV003USB?=..

TARGET:=agent_led
CH32FUN:=$(RV003USB)/ch32fun/ch32fun
TARGET_MCU:=CH32V003

ADDITIONAL_C_FILES+=$(RV003USB)/rv003usb/rv003usb.S $(RV003USB)/rv003usb/rv003usb.c
EXTRA_CFLAGS:=-I$(RV003USB)/lib -I$(RV003USB)/rv003usb

include $(CH32FUN)/ch32fun.mk

flash : cv_flash
clean : cv_clean
