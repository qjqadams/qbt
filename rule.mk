CUR_PATH := $(shell pwd)
CURDIR := $(notdir $(CUR_PATH))
CUROUT_PATH := $(subst $(PROJ_PATH),$(OUT_PATH),$(CUR_PATH))
TARGET := $(CURDIR).built

# 判断CUROUT_PATH是否存在
ifeq ($(wildcard $(CUROUT_PATH)),)
 $(info Create $(CUROUT_PATH))
 $(shell mkdir $(CUROUT_PATH) $(CUROUT_PATH)/src)
endif

#导INCLUDE_PATH,SUBDIR,SRC
include Makefile

MAKESUBDIR := $(addprefix make_C_,$(SUBDIR))
# SUBTARGET := $(foreach n,$(SUBDIR),$(CUROUT_PATH)/$(n)/$(n).built)
SUBTARGET := $(foreach n,$(SUBDIR),$(n)/$(n).built)
# CUROBJ := $(patsubst %.c,$(CUROUT_PATH)/src/%.o,$(SRC))
CUROBJ := $(patsubst %.c,%.o,$(SRC))
#$(info 当前obj=$(CUROBJ))
#$(info 当前makesub=$(MAKESUBDIR))
#$(info 当前subtarget=$(SUBTARGET))
#$(info 当前outpat=$(CUROUT_PATH))
#$(info 当前target=$(TARGET))

vpath
vpath %.h ./include : $(PROJ_PATH)/include
vpath %.c ./src
vpath %.o $(CUROUT_PATH)/src
vpath %.built $(CUROUT_PATH)
.PHONY :all $(MAKESUBDIR) 

all: $(MAKESUBDIR) $(TARGET)
	@echo Create $(TARGET) finished

$(MAKESUBDIR):
	@make -C $(subst make_C_,,$@) -f $(PROJ_PATH)/rule.mk

$(TARGET): $(SUBTARGET) $(CUROBJ)
	@echo LD $(TARGET) ...
	$(LD) $(LDFLAGS) -r -o $(CUROUT_PATH)/$@ $(addprefix $(CUROUT_PATH)/,$(SUBTARGET)) $(addprefix $(CUROUT_PATH)/src/,$(CUROBJ))

#应该存在的依赖文件
DEP_FILE := $(patsubst %.c,$(CUROUT_PATH)/src/%.o.d,$(SRC))
#真实存在的依赖文件 
DEP_FILE := $(wildcard $(DEP_FILE))
#存在则include
ifneq ($(DEP_FILE),)
 include $(DEP_FILE)
endif

$(CUROBJ): %.o: %.c
	@echo CC $@ $<
	$(CC) -c -o $(CUROUT_PATH)/src/$(notdir $@) $< -Wp,-MMD,$(CUROUT_PATH)/src/$(notdir $@).d $(CFLAGS) $(INCLUDE_PATH)
