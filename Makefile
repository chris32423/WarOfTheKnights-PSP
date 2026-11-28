TARGET = EBOOT
OBJS = main.o
INCDIR =
CFLAGS = -O2 -G0 -Wall
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)

LIBS = -lpspgu -lpspgum -lm
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = War of the Knights
PSP_EBOOT_ICON =

BUILD_PRX = 1
PSP_FW_VERSION = 660

include $(PSPSDK)/lib/build.mak
