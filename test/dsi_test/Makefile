# SuperTux DSi - E2E Test-ROM (nur DSi)
BLOCKSDS ?= $(BLOCKSDS)
NAME    := dsitest
GAME_TITLE := SuperTux DSi Test
GAME_SUBTITLE := E2E
GAME_AUTHOR := supertux-dsi

ROM := $(NAME).nds
ARM7ELF := $(BLOCKSDS)/sys/arm7/main_core/arm7_minimal.elf

all: $(ROM)

clean:
	$(MAKE) -f Makefile.arm9 clean
	rm -f $(ROM)

.PHONY: rom
$(ROM): rom
rom:
	$(MAKE) -f Makefile.arm9 SPECS=$(BLOCKSDS)/sys/crts/dsi_arm9.specs \
		ARM_NONE_EABI_PATH=../../.sdk/wrap/ --no-print-directory
	$(BLOCKSDS)/tools/ndstool/ndstool -c $(ROM) \
		-7 $(ARM7ELF) -9 build/arm9.elf \
		-b $(BLOCKSDS)/sys/icon.gif "$(GAME_TITLE);$(GAME_SUBTITLE);$(GAME_AUTHOR)" \
		-uc 3
