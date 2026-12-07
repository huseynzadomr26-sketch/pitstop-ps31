# PitStop Garage 3D - PlayStation 3 Homebrew (PSL1GHT + Tiny3D)
.SUFFIXES:
ifeq ($(strip $(PSL1GHT)),)
$(error "Please set PSL1GHT in your environment. export PSL1GHT=/usr/local/ps3dev/psl1ght")
endif

include $(PSL1GHT)/ppu_rules

TARGET      := pitstop_garage_3d
BUILD       := build
SOURCES     := source
INCLUDES    := source
DATA        := assets_ps3

TITLE       := PitStop Garage 3D
APPID       := PITS00001
CONTENTID   := UP0001-PITS00001_00-PITSTOPGARAGE3DX
ICON0       := ICON0.PNG

CFLAGS      := -g -O2 -Wall -I$(PORTLIBS)/include -I$(PSL1GHT)/ppu/include
LDFLAGS     := -L$(PORTLIBS)/lib -L$(PSL1GHT)/ppu/lib
LIBS        := -ltiny3d -lio -lsysutil -lsysmodule -lrsx -lgcm_sys -lm

CFILES      := $(wildcard $(SOURCES)/*.c)
OFILES      := $(patsubst $(SOURCES)/%.c,$(BUILD)/%.o,$(CFILES))

all: $(TARGET).self

$(TARGET).elf: $(OFILES)
	@mkdir -p $(BUILD)
	$(CC) $(OFILES) $(LDFLAGS) $(LIBS) -o $@

$(BUILD)/%.o: $(SOURCES)/%.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).self: $(TARGET).elf
	$(SELF) $< $@

pkg: $(TARGET).self
	@mkdir -p pkg/USRDIR/assets_ps3
    if [ -d "$(DATA)" ]; then cp -r $(DATA)/* pkg/USRDIR/assets_ps3/; fi
	cp $(TARGET).self pkg/USRDIR/EBOOT.BIN
	cp $(ICON0) pkg/ICON0.PNG
	$(SFO) --title "$(TITLE)" --appid "$(APPID)" pkg/PARAM.SFO
	$(PKG) --contentid "$(CONTENTID)" pkg/ $(TARGET).pkg

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).self $(TARGET).pkg pkg
