# 编译器相关宏
CROSS_COMPILE =
AS := $(CROSS_COMPILE)as
LD := $(CROSS_COMPILE)ld
CC := $(CROSS_COMPILE)cc
AR := $(CROSS_COMPILE)ar
NM := $(CROSS_COMPILE)nm
STRIP := $(CROSS_COMPILE)strip
OBJCOPY := $(CROSS_COMPILE)objcopy
OBJDUMP := $(CROSS_COMPILE)objdump
CFLAGS := -Wall -O0 -g -Werror -std=c11 -fno-common -ffunction-sections -fdata-sections
LDFLAGS :=
# LDFLAGS += --verbose
# CFLAGS += -m32
# LDFLAGS += -m elf_i386
BIN_NAME := QJQ
PLATFORM := $(value PLATFORM)

# 路径相关宏
PROJ_PATH := $(shell pwd)
OUT_PATH := $(PROJ_PATH)/build
BIN_PATH := $(PROJ_PATH)/bin
TARGET := $(BIN_PATH)/$(BIN_NAME)

# 判断OUT_PATH是否存在
ifeq ($(wildcard $(OUT_PATH)),)
# $(info mkdir $(OUT_PATH))
 $(shell mkdir $(OUT_PATH))
endif

# 判断BIN_PATH是否存在
ifeq ($(wildcard $(BIN_PATH)),)
# $(info mkdir $(BIN_PATH))
 $(shell mkdir $(BIN_PATH))
endif

export LD CC LDFLAGS CFLAGS OUT_PATH PROJ_PATH PLATFORM

LIB_PATH :=

SUBDIR =    host \
			platform \
			test

MAKESUBDIR := $(addprefix make_C_,$(SUBDIR))
SUBTARGET := $(foreach n,$(SUBDIR),$(OUT_PATH)/$(n)/$(n).built)

vpath
vpath %.built $(PROJ_PATH)
.PHONY :all $(MAKESUBDIR) 

all: $(MAKESUBDIR) $(TARGET)
	@echo compile $(TARGET) finished

$(MAKESUBDIR):
	@make -C $(subst make_C_,,$@) -f $(PROJ_PATH)/rule.mk

ifeq ('$(PLATFORM)','windows')
$(TARGET): $(SUBTARGET)
	@echo compile $(TARGET) ...
	@$(CC) $(CFLAGS) -Wl,-Map,$(TARGET).map -o $@ $(SUBTARGET) -lusb-1.0  #库放在最后头否则mingw gcc不会链接库
	@$(OBJCOPY) -v -O binary $(TARGET).exe $(TARGET).bin
	@$(OBJDUMP) --disassemble --all-headers --demangle --line-numbers --wide $(TARGET).exe > $(TARGET).lst

else ifeq ('$(PLATFORM)','posix')
$(TARGET): $(SUBTARGET)
	@echo compile $(TARGET) ...
	@$(CC) $(CFLAGS) -Wl,-Map,$(TARGET).map -o $@ $(SUBTARGET) -lusb-1.0
	@$(OBJCOPY) -v -O binary $(TARGET) $(TARGET).bin
	@$(OBJDUMP) --disassemble --all-headers --demangle --line-numbers --wide $(TARGET) > $(TARGET).lst
endif

clean:
	rm -rf $(BIN_PATH)
	rm -rf $(OUT_PATH)
