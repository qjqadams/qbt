
CURDIR := $(shell pwd)
TARGET := $(CURDIR)_built.o

#包含SUBDIR和SRC
include Makefile

SUBTARGET := $(addsuffix _built.o,$(SUBDIR))
CUROBJ := $(patsubst %.c,%.o,$(SRC))

$(TARGET): $(SUBTARGET) $(CUROBJ)
	@echo $@编译完成

$(SUBTARGET):
	@echo 编译$@
	make -C $(patsubst %_built.o,%,$@) -f $(PROJ_PATH)/rule.mk

$(CUROBJ):
	@echo 编译$@
