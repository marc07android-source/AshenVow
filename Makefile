TARGET = ashenvow
OBJS = src/main_psp.o src/game.o src/player.o src/boss.o src/world.o src/world_data.o src/foes.o src/boss2.o src/boss3.o src/relics.o src/draw.o src/scenery.o src/actors.o

CFLAGS = -O2 -G0 -Wall -Wdouble-promotion -fsingle-precision-constant -ffunction-sections -fdata-sections
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)
LDFLAGS = -Wl,--gc-sections
LIBS = -lpspgu -lm

BUILD_PRX = 1
PSP_LARGE_MEMORY = 0
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Ashen Vow
PSP_EBOOT_ICON = ICON0.PNG
PSP_EBOOT_PIC1 = PIC1.PNG

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
