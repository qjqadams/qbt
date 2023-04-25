CUR_PATH := $(shell pwd)
CURDIR := $(notdir $(CUR_PATH))
CUROUT_PATH := $(subst $(PROJ_PATH),$(OUT_PATH)),$(CUR_PATH))
$(info $(CUROUT_PATH))
TARGET := $(CURDIR)_built.o

# 判断OUT_PATH是否存在
ifeq ($(wildcard $(subst $(PROJ_PATH),$(OUT_PATH)),$(CUR_PATH))
 $(info 创建$(OUT_PATH))
 $(shell mkdir $(OUT_PATH))
endif

# 判断BIN_PATH是否存在
ifeq ($(wildcard $(BIN_PATH)),)
 $(info 创建$(BIN_PATH))
 $(shell mkdir $(BIN_PATH))
endif

#导入INCLUDE_PATH,SUBDIR,SRC
include Makefile

MAKESUBDIR := $(addsuffix .make_in,$(SUBDIR))
SUBTARGET := $(foreach n,$(SUBDIR),$(n)/$(n)_built.o)
CUROBJ := $(patsubst %.c,src/%.o,$(SRC))

$(TARGET): $(MAKESUBDIR) $(CUROBJ)
	$(LD) -r -o $@ $(SUBTARGET) $(CUROBJ)

$(MAKESUBDIR):
	make -C $(basename $@) -f $(PROJ_PATH)/rule.mk

%.o: %.c
	$(CC) -c -o $@ $< -Wp,-MMD,$@.d $(CFLAGS) $(foreach n,$(INCLUDE_PATH),-I$(n))
