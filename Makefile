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
CFLAGS := -Wall -O2 -g
TARGET := QJQ

# 路径相关宏
PROJ_PATH := $(shell pwd)
OUT_PATH := $(PROJ_PATH)/output
BIN_PATH := $(PROJ_PATH)/bin
CFLAGS := $(foreach n,$(shell find $(PROJ_PATH) -name include),-I$(n))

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

export LD CC PROJ_PATH CFLAGS

LIB_PATH :=

INCLUDE_PATH := $(PROJ_PATH)/common/include \
		$(PROJ_PATH)/host/include \
		$(PROJ_PATH)/app/include \
		$(PROJ_PATH)/app/audio_app/include \
		$(PROJ_PATH)/app/bt_app/include

SUBDIR = common \
	 host \
	 app

MAKESUBDIR := $(addsuffix .make_in,$(SUBDIR))
SUBTARGET := $(foreach n,$(SUBDIR),$(n)/$(n)_built.o)

$(TARGET): $(MAKESUBDIR)
	$(CC) -o $@ $(SUBTARGET)

$(MAKESUBDIR):
	make -C $(basename $@) -f $(PROJ_PATH)/rule.mk

clean:
	rm -rf $(BIN_PATH)
	rm -rf $(OUT_PATH)
