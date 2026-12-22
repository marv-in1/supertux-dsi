# ============================================================================
# SuperTux DSi - Haupt-Build (nur DSi!)
#   make            -> supertuxdsi.nds (NitroFS mit allen Spieldaten)
#   make clean      -> aufraeumen
#   make nitro      -> nur NitroFS-Daten neu erzeugen (Bilder konvertieren)
# Voraussetzung: source sdk-env.sh
# ============================================================================
BLOCKSDS ?= /tmp/w/blocksds

NAME       := supertuxdsi
GAME_TITLE := SuperTux DSi
GAME_SUBTITLE := Milestone 1
GAME_AUTHOR := supertux-dsi

ROM := $(NAME).nds
NITRODIR := build/nitro/data
ROMROOT := build/nitro
ICON := $(BLOCKSDS)/sys/icon.gif
ARM7ELF := $(BLOCKSDS)/sys/arm7/main_core/arm7_maxmod.elf

.PHONY: all clean nitro rom

all: $(ROM)

nitro:
	@mkdir -p build/nitro
	python3 tools/convert_images.py data $(NITRODIR)
	rm -rf $(NITRODIR)/levels
	cp -r data/levels $(NITRODIR)/
	find $(NITRODIR)/levels -name '*.json' -delete
	cp data/*.strf data/*.txt data/*.bin $(NITRODIR)/ 2>/dev/null || true
	cp data/images/tilesets/*.stgt $(NITRODIR)/images/tilesets/ 2>/dev/null || true
	cp data/images/worldmap/*.stwt $(NITRODIR)/images/worldmap/ 2>/dev/null || true

clean:
	$(MAKE) -f Makefile.arm9 clean
	rm -rf build/arm9 build/arm7 $(ROM)

rom: $(ROM)

$(ROM): rom-build

.PHONY: rom-build
rom-build: nitro build/libshim/lib/libnds9_stx.a
	$(MAKE) -f Makefile.arm9 \
		SPECS=$(BLOCKSDS)/sys/crts/dsi_arm9.specs \
		ARM_NONE_EABI_PATH=.sdk/wrap/ \
		DEFINES="-DNOOPENGL -DDS_MAXMOD -include port_compat.h" \
		SOURCEDIRS="arm9/src nds/src" \
		INCLUDEDIRS="arm9/src nds/include $(BLOCKSDS)/libs/maxmod/include /tmp/w/zlib-arm/include" \
		LIBS="-lnds9_stx -lnds9 -lmm9 -lz -lstdc++ -lc" \
		LIBDIRS="build/libshim $(BLOCKSDS)/libs/libnds $(BLOCKSDS)/libs/maxmod /tmp/w/zlib-arm" \
		--no-print-directory
	$(BLOCKSDS)/tools/ndstool/ndstool -c $(ROM) \
		-7 $(ARM7ELF) -9 build/arm9.elf \
		-b $(ICON) "$(GAME_TITLE);$(GAME_SUBTITLE);$(GAME_AUTHOR)" \
		-uc 3 -d $(ROMROOT)
	@echo "fertig: $(ROM)"

build/libshim/lib/libnds9_stx.a: $(BLOCKSDS)/libs/libnds/lib/libnds9.a
	@mkdir -p build/libshim/lib
	$(ARM_NONE_EABI_PATH)arm-none-eabi-objcopy --redefine-sym scanKeys=stx_scanKeys_orig \
		--redefine-sym keysDown=stx_keysDown_orig \
		--redefine-sym keysUp=stx_keysUp_orig \
		--redefine-sym keysHeld=stx_keysHeld_orig \
		--redefine-sym keysSetRepeat=stx_keysSetRepeat_orig \
		--redefine-sym keysCurrent=stx_keysCurrent_orig \
		--redefine-sym keysDownRepeat=stx_keysDownRepeat_orig \
		--redefine-sym touchRead=stx_touchRead_orig \
		--redefine-sym setTransferInputData=stx_setTransferInputData_orig \
		$< $@
