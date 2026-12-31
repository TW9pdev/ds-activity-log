# Journal d'activité DS - compilation avec devkitARM / libnds
.SUFFIXES:
ifeq ($(strip $(DEVKITARM)),)
$(error "DEVKITARM n'est pas defini")
endif
include $(DEVKITARM)/ds_rules
TARGET   := Journal_activite
BUILD    ?= build
export GAME_TITLE     := Journal d'activité
export GAME_SUBTITLE1 := Temps de jeu de la console
export GAME_SUBTITLE2 := Homebrew
ARCH     := -march=armv5te -mtune=arm946e-s
CFLAGS   := -g0 -Wall -O2 -ffunction-sections -fdata-sections $(ARCH) $(INCLUDE) -DARM9
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17 -Wno-misleading-indentation
ASFLAGS  := $(ARCH)
LDFLAGS   = -specs=ds_arm9.specs $(ARCH) -Wl,--gc-sections -Wl,-Map,$(notdir $*.map)
LIBS     := -lfat -lnds9
ifneq ($(notdir $(BUILD)),$(notdir $(CURDIR)))
export GAME_ICON      := $(CURDIR)/icone.bmp
export TOPDIR   := $(CURDIR)
export OUTPUT   := $(CURDIR)/$(TARGET)
export VPATH    := $(CURDIR)/source $(CURDIR)/../commun $(CURDIR)/data
export DEPSDIR  := $(CURDIR)/$(BUILD)
BIN      := $(notdir $(wildcard data/*.*))
export LD       := $(CXX)
export OFILES_BIN := $(addsuffix .o,$(BIN))
export OFILES   := $(OFILES_BIN) $(patsubst %.cpp,%.o,$(notdir $(wildcard source/*.cpp))) journal_core.o
export HFILES   := $(addsuffix .h,$(subst .,_,$(BIN)))
export INCLUDE  := -I$(CURDIR)/source -I$(CURDIR)/../commun -I$(LIBNDS)/include -I$(CURDIR)/$(BUILD)
export LIBPATHS := -L$(LIBNDS)/lib
.PHONY: $(BUILD) clean
$(BUILD):
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile
clean:
	@rm -fr $(BUILD) $(TARGET).elf $(TARGET).nds
else
$(OUTPUT).nds: $(OUTPUT).elf $(GAME_ICON)
$(OUTPUT).elf: $(OFILES)
$(filter-out $(OFILES_BIN),$(OFILES)): $(HFILES)
%.raw.o %_raw.h: %.raw
	@$(bin2o)
%.spr.o %_spr.h: %.spr
	@$(bin2o)
%.fnt.o %_fnt.h: %.fnt
	@$(bin2o)
%.adp.o %_adp.h: %.adp
	@$(bin2o)
-include $(DEPSDIR)/*.d
endif
