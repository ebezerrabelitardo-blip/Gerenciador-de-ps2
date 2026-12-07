# OPL Ultimate - PS2SDK Makefile
# Requer PS2SDK instalado e configurado no ambiente.

EE_BIN  = OPL_ULTIMATE.ELF
EE_OBJS = src/main.o
EE_LIBS = -ldebug

# PS2SDK padrao
ifeq ($(PS2SDK),)
$(error PS2SDK nao esta definido. Configure o PS2SDK antes de compilar.)
endif

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
