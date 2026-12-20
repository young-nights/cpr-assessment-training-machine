# ============================================================
# CPR Remote Board - STM32F103RFT6 bare-metal + LVGL
# ============================================================

CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size

TARGET  = cpr_remote_board
BOARD_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD   = $(BOARD_DIR)build
L       = $(BOARD_DIR)LVGL/src
H       = $(BOARD_DIR)Drivers/HAL

INCS = \
  -I$(BOARD_DIR)Inc -I$(BOARD_DIR)Src -I$(BOARD_DIR)BSP -I$(BOARD_DIR)App \
  -I$(BOARD_DIR)App/gui_custom -I$(BOARD_DIR)App/gui_fonts -I$(BOARD_DIR)App/gui_images \
  -I$(BOARD_DIR)LVGL -I$(L) -I$(L)/core -I$(L)/hal -I$(L)/misc \
  -I$(L)/draw -I$(L)/draw/sw -I$(L)/extra -I$(L)/font -I$(L)/widgets \
  -I$(H)/STM32F1xx_HAL_Driver/Inc \
  -I$(H)/CMSIS/Include \
  -I$(H)/CMSIS/Device/ST/STM32F1xx/Include

VPATH = $(BOARD_DIR)Src $(BOARD_DIR)BSP $(BOARD_DIR)App \
  $(BOARD_DIR)App/gui_custom $(BOARD_DIR)App/gui_fonts $(BOARD_DIR)App/gui_images \
  $(L) $(L)/core $(L)/draw $(L)/draw/sw $(L)/extra \
  $(L)/extra/layouts/flex $(L)/extra/layouts/grid \
  $(L)/extra/themes/basic $(L)/extra/themes/default $(L)/extra/themes/mono \
  $(L)/extra/widgets $(L)/extra/widgets/animimg $(L)/extra/widgets/calendar $(L)/extra/widgets/chart $(L)/extra/widgets/colorwheel $(L)/extra/widgets/imgbtn $(L)/extra/widgets/keyboard $(L)/extra/widgets/led $(L)/extra/widgets/list $(L)/extra/widgets/menu $(L)/extra/widgets/meter $(L)/extra/widgets/msgbox $(L)/extra/widgets/span $(L)/extra/widgets/spinbox $(L)/extra/widgets/spinner $(L)/extra/widgets/tabview $(L)/extra/widgets/tileview $(L)/extra/widgets/win \
  $(L)/font $(L)/hal $(L)/misc $(L)/widgets \
  $(H)/STM32F1xx_HAL_Driver/Src $(BOARD_DIR)Drivers

SRCS = \
  $(notdir $(wildcard $(BOARD_DIR)Src/*.c)) \
  st7789_hal.c touch_ft6336.c key_matrix.c battery.c \
  $(notdir $(wildcard $(BOARD_DIR)App/*.c)) \
  $(notdir $(wildcard $(BOARD_DIR)App/gui_custom/*.c)) \
  $(notdir $(wildcard $(BOARD_DIR)App/gui_fonts/*.c)) \
  $(notdir $(wildcard $(BOARD_DIR)App/gui_images/*.c)) \
  $(notdir $(wildcard $(L)/*.c)) \
  $(notdir $(wildcard $(L)/core/*.c)) \
  $(notdir $(wildcard $(L)/draw/*.c)) \
  $(notdir $(wildcard $(L)/draw/sw/*.c)) \
  $(notdir $(wildcard $(L)/extra/*.c)) \
  $(notdir $(wildcard $(L)/extra/layouts/*/*.c)) \
  $(notdir $(wildcard $(L)/extra/themes/*/*.c)) \
  $(notdir $(wildcard $(L)/extra/widgets/*/*.c)) \
  $(notdir $(wildcard $(L)/font/*.c)) \
  $(notdir $(wildcard $(L)/hal/*.c)) \
  $(notdir $(wildcard $(L)/misc/*.c)) \
  $(notdir $(wildcard $(L)/widgets/*.c)) \
  $(notdir $(wildcard $(H)/STM32F1xx_HAL_Driver/Src/*.c))

SRCS := $(sort $(SRCS))
SRCS := $(filter-out stm32f1xx_hal_eth.c stm32f1xx_hal_hcd.c stm32f1xx_hal_pcd.c \
  stm32f1xx_hal_pcd_ex.c stm32f1xx_hal_smartcard.c stm32f1xx_hal_irda.c \
  stm32f1xx_hal_can.c stm32f1xx_hal_cec.c stm32f1xx_hal_mmc.c stm32f1xx_hal_nand.c \
  stm32f1xx_hal_nor.c stm32f1xx_hal_pccard.c stm32f1xx_hal_sram.c stm32f1xx_ll_usb.c \
  lv_gpu_nxp_pxp.c lv_gpu_nxp_vglite.c lv_gpu_sdl.c lv_gpu_stm32_dma2d.c,$(SRCS))

OBJS = $(addprefix $(BUILD)/,$(SRCS:.c=.o)) $(BUILD)/startup_stm32f103xg.o

CPU = -mcpu=cortex-m3 -mthumb
CFLAGS = $(CPU) $(INCS) -Wall -O2 -g -ffunction-sections -fdata-sections \
         -DSTM32F103xG -DUSE_HAL_DRIVER
ASFLAGS = $(CPU) -x assembler-with-cpp
LDSCRIPT = $(BOARD_DIR)Linker/stm32f103xg_flash.ld
LDFLAGS = $(CPU) -T$(LDSCRIPT) -Wl,--gc-sections \
          -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--no-warn-rwx-segments \
          --specs=nano.specs --specs=nosys.specs

.PHONY: all clean flash size

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin size

$(BUILD)/$(TARGET).elf: $(OBJS)
	@mkdir -p $(BUILD)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

size: $(BUILD)/$(TARGET).elf
	$(SIZE) $<

$(BUILD)/%.o: %.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/startup_stm32f103xg.o: $(BOARD_DIR)Drivers/startup_stm32f103xg.S
	@mkdir -p $(BUILD)
	$(CC) $(ASFLAGS) -c $< -o $@

flash: $(BUILD)/$(TARGET).bin
	st-flash --reset write $(BUILD)/$(TARGET).bin 0x08000000

clean:
	rm -rf $(BUILD)
