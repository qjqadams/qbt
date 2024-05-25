INCLUDE_PATH := -I$(PROJ_PATH)/host/include \
				-I$(PROJ_PATH)/platform/include

SUBDIR :=

ifeq ('$(PLATFORM)','windows')
SRC :=  main.c\
		windows.c
else ifeq ('$(PLATFORM)','posix')
SRC :=  main.c\
		posix.c
endif