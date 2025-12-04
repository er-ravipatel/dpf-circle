#
# Makefile
#

CIRCLEHOME = ../circle

OBJS	= src/main.o \
	  src/platform/logger.o src/platform/utils.o src/platform/display_detect.o \
	  src/fb/framebuffer.o \
	  src/gfx/gfx_engine.o src/gfx/transitions.o src/gfx/kenburns.o src/gfx/osd.o \
	  src/fs/fs_manager.o src/fs/image_loader.o src/fs/atomic_file.o \
	  src/usb/usb_manager.o \
	  src/wifi/wifi_manager.o \
	  src/net/net_manager.o src/net/http_client.o src/net/http_server.o \
	  src/config/config_manager.o src/config/config_backup.o \
	  src/cache/cache_manager.o \
	  src/captive/http_server.o \
	  src/update/update_manager.o \
	  src/slideshow/slideshow.o

# Add-on libraries
LIBS	= $(CIRCLEHOME)/addon/wifi/libwifi.a \
	  $(CIRCLEHOME)/addon/net/libnet.a \
	  $(CIRCLEHOME)/addon/fatfs/libfatfs.a \
	  $(CIRCLEHOME)/addon/usb/libusb.a \
	  $(CIRCLEHOME)/addon/sched/libsched.a \
	  $(CIRCLEHOME)/lib/usb/libusb.a \
	  $(CIRCLEHOME)/lib/input/libinput.a \
	  $(CIRCLEHOME)/lib/fs/libfs.a \
	  $(CIRCLEHOME)/lib/net/libnet.a \
	  $(CIRCLEHOME)/lib/sched/libsched.a \
	  $(CIRCLEHOME)/lib/libcircle.a

INCLUDE	+= -I $(CIRCLEHOME)/addon/wifi \
	   -I $(CIRCLEHOME)/addon/net \
	   -I $(CIRCLEHOME)/addon/fatfs \
	   -I $(CIRCLEHOME)/addon/usb \
	   -I $(CIRCLEHOME)/addon/sched \
	   -I ./src

include $(CIRCLEHOME)/Rules.mk

-include $(DEPS)
