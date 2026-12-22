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
	cp -r data/levels $(NITRODIR)/
	cp data/*.strf data/*.txt data/*.bin $(NITRODIR)/ 2>/dev/null || true
	cp data/images/tilesets/*.stgt $(NITRODIR)/images/tilesets/ 2>/dev/null || true

clean:
	$(MAKE) -f Makefile.arm9 clean
	rm -rf build/arm9 build/arm7 $(ROM)

rom: $(ROM)

$(ROM): rom-build

.PHONY: rom-build
rom-build: nitro
	$(MAKE) -f Makefile.arm9 \
		SPECS=$(BLOCKSDS)/sys/crts/dsi_arm9.specs \
		ARM_NONE_EABI_PATH=.sdk/wrap/ \
		DEFINES="-DNOOPENGL -DDS_MAXMOD -include port_compat.h" \
		SOURCEDIRS="arm9/src nds/src" \
		INCLUDEDIRS="arm9/src nds/include $(BLOCKSDS)/libs/maxmod/include /tmp/w/zlib-arm/include" \
		LIBS="-lnds9 -lmm9 -lz -lstdc++ -lc" \
		LIBDIRS="$(BLOCKSDS)/libs/libnds $(BLOCKSDS)/libs/maxmod /tmp/w/zlib-arm" \
		LIBDIRS="$(BLOCKSDS)/libs/libnds $(BLOCKSDS)/libs/maxmod /tmp/w/zlib-arm" \
		--no-print-directory
	$(BLOCKSDS)/tools/ndstool/ndstool -c $(ROM) \
		-7 $(ARM7ELF) -9 build/arm9.elf \
		-b $(ICON) "$(GAME_TITLE);$(GAME_SUBTITLE);$(GAME_AUTHOR)" \
		-uc 3 -d $(ROMROOT)
	@echo "fertig: $(ROM)"
