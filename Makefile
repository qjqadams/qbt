# 编译器相关宏
CROSS_COMPILE =
AS := $(CROSS_COMPILE)as
LD := $(CROSS_COMPILE)ld
CC := $(CROSS_COMPILE)cc
AR := $(CROSS_COMPILE)ar
NM := $(CROSS_COMPILE)nm
STRIP := $(CROSS_COMPILE)strip
OBJCOPY := $(CROSS_COMPILE)objcop
OBJDUMP := $(CROSS_COMPILE)objdump

# 路径相关宏
PROJ_PATH := $(shell pwd)
OUT_PATH := $(PROJ_PATH)/output
BIN_PATH := $(PROJ_PATH)/bin

all:
	@echo $(BIN_PATH)
	@echo $(OUT_PATH)
	@echo $(PROJ_PATH)
	@echo mkdir $(OUT_PATH)
	@echo mkdir $(BIN_PATH)
clean:
	rm -rf $(BIN_PATH)
	rm -rf $(OUT_PATH)
