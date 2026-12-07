EE_BIN = gerenciador.elf
EE_OBJS = main.o usbd_irx.o usbhdfsd_irx.o
EE_LIBS = -ldebug -lpatches -lpad -lkernel
BIN2C = $(PS2SDK)/bin/bin2c

all: $(EE_BIN)

usbd_irx.c: $(PS2SDK)/iop/irx/usbd.irx
	$(BIN2C) $< $@ usbd_irx

usbhdfsd_irx.c: $(PS2SDK)/iop/irx/usbhdfsd.irx
	$(BIN2C) $< $@ usbhdfsd_irx

clean:
	rm -f $(EE_BIN) $(EE_OBJS) usbd_irx.c usbhdfsd_irx.c

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
