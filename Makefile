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
TARGET := QJQ

# 路径相关宏
PROJ_PATH := $(shell pwd)
OUT_PATH := $(PROJ_PATH)/output
BIN_PATH := $(PROJ_PATH)/bin

export PROJ_PATH

# 判断OUT_PATH是否存在
ifeq ($(wildcard $(OUT_PATH)),)
 $(info 创建$(OUT_PATH))
 $(shell mkdir $(OUT_PATH))
endif

# 判断BIN_PATH是否存在
ifeq ($(wildcard $(BIN_PATH)),)
 $(info 创建$(BIN_PATH))
 $(shell mkdir $(BIN_PATH))
endif

SUBDIR = common \
	 host \
	 app \

SUBTARGET = $(addsuffix _built.o,$(SUBDIR))

$(TARGET): $(SUBTARGET)
	@echo $^

$(SUBTARGET): 
	make -C $(patsubst %_built.o,%,$@) -f $(PROJ_PATH)/rule.mk



clean:
	rm -rf $(BIN_PATH)
	rm -rf $(OUT_PATH)
