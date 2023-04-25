
CURDIR := $(notdir $(shell pwd))
TARGET := $(CURDIR)_built.o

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
