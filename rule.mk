CUR_PATH := $(shell pwd)
CURDIR := $(notdir $(CUR_PATH))
CUROUT_PATH := $(subst $(PROJ_PATH),$(OUT_PATH),$(CUR_PATH))
TARGET := $(CUROUT_PATH)/$(CURDIR)_built.o

# 判断CUROUT_PATH是否存在
ifeq ($(wildcard $(CUROUT_PATH)),)
 $(info 创建$(CUROUT_PATH))
 $(shell mkdir $(CUROUT_PATH))
 $(shell mkdir $(CUROUT_PATH)/src)
endif

#导入INCLUDE_PATH,SUBDIR,SRC
include Makefile

#应该存在的依赖文件
DEP_FILE := $(patsubst %.c,$(CUROUT_PATH)/src%.o.d,$(SRC))
#真实存在的依赖文件 
DEP_FILE := $(wildcard $(DEP_FILE))
#存在则include
ifneq ($(DEP_FILE),)
 include $(DEP_FILE)
 $(info 包含$(DEP_FILE))
endif

MAKESUBDIR := $(addsuffix .make_in,$(SUBDIR))
SUBTARGET := $(foreach n,$(SUBDIR),$(CUROUT_PATH)/$(n)/$(n)_built.o)
CUROBJ := $(patsubst %.c,$(CUROUT_PATH)/src/%.o,$(SRC))

$(TARGET): $(MAKESUBDIR) $(CUROBJ)
	# $(LD) -r -o $@ $(SUBTARGET) $(CUROBJ)

$(MAKESUBDIR):
	# make -C $(basename $@) -f $(PROJ_PATH)/rule.mk

$(info $(CUROUT_PATH)/src/%.o)
$(CUROUT_PATH)/src/%.o: %.c
	# $(CC) -c -o $@ $< -Wp,-MMD,$(CUROUT_PATH)/src/$@.d $(CFLAGS) $(foreach n,$(INCLUDE_PATH),-I$(n))
