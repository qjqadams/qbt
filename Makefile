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

# 判断OUT_PATH是否存在
VAL = $(shell if [ -d $(OUT_PATH) ]; then echo "exist"; else echo "noexist"; fi)
ifeq ("$(VAL)", "noexist")
 $(info 创建$(OUT_PATH))
 $(shell mkdir $(OUT_PATH))
endif

# 判断BIN_PATH是否存在
VAL = $(shell if [ -d $(BIN_PATH) ]; then echo "exist"; else echo "noexist"; fi)
ifeq ("$(VAL)", "noexist")
 $(info 创建$(BIN_PATH))
 $(shell mkdir $(BIN_PATH))
endif

all:
	@echo $(BIN_PATH)
	@echo $(OUT_PATH)
	@echo $(PROJ_PATH)

clean:
	rm -rf $(BIN_PATH)
	rm -rf $(OUT_PATH)
