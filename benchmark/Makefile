PREFIX = arm-vita-eabi
LIBS = -lvita2d -lSceDisplay_stub -lSceGxm_stub -lSceSysmodule_stub \
       -lSceCtrl_stub -lScePgf_stub -lScePvf_stub -lSceCommonDialog_stub \
       -lSceAppMgr_stub -lScePower_stub -lm

GPU-Lab.vpk: main.c Makefile
	$(PREFIX)-gcc -O2 -Wall -Wextra -Werror -Wl,-q main.c $(LIBS) -o load.elf
	vita-elf-create load.elf load.velf
	vita-make-fself -s load.velf eboot.bin
	vita-mksfoex -s TITLE_ID=PSVSLOAD1 "PSVshell GPU Lab" param.sfo
	vita-pack-vpk -s param.sfo -b eboot.bin $@
