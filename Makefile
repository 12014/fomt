.SUFFIXES:
.SECONDARY:
.DELETE_ON_ERROR:
.DEFAULT_GOAL := all

# ==================
# = PROJECT CONFIG =
# ==================

include config.mk

BUILD_RULES := Makefile config.mk

INCLUDE_DIRS := \
  tools/agbcc/include \
  tools/libagbc++

SRC_DIR = src
BUILD_DIR = build/$(REGION_DIR)
DATA_ASM_SUBDIR = data
MID_SUBDIR = sound/songs/midi

DATA_ASM_BUILDDIR = $(BUILD_DIR)/$(DATA_ASM_SUBDIR)
MID_BUILDDIR = $(BUILD_DIR)/$(MID_SUBDIR)

# ====================
# = TOOL DEFINITIONS =
# ====================

TOOLCHAIN ?= $(DEVKITARM)

ifneq (,$(TOOLCHAIN))
  export PATH := $(TOOLCHAIN)/bin:$(PATH)
endif

PREFIX := arm-none-eabi-

export OBJCOPY := $(PREFIX)objcopy
export AS := $(PREFIX)as
export CPP := $(PREFIX)cpp
export LD := $(PREFIX)ld
export NM := $(PREFIX)nm
export STRIP := $(PREFIX)strip

ifeq ($(OS),Windows_NT)
  EXE := .exe
  ifneq (,$(filter UCRT64 CLANGARM64,$(MSYSTEM)))
    ifeq ($(origin CC),default)
      export CC := gcc
    endif
    HOSTCC ?= $(CC)
  endif
  ifeq ($(MSYSTEM),CLANGARM64)
    # The CLANGARM64 ARM toolchain provides binutils. Use Clang for preprocessing.
    CPP := clang --target=arm-none-eabi -mcpu=arm7tdmi -E
  endif
else
  EXE :=
endif

CC1      := tools/agbcc/bin/agbcc$(EXE)
CC1PLUS  := tools/agbcc/bin/agbcp$(EXE)
ARM_CC1PLUS := tools/agbcc/bin/agbcp_arm$(EXE)
HOSTCC ?= cc

OLD_CC1  := tools/agbcc/bin/old_agbcc$(EXE)

include make_tools.mk

# ================
# = BUILD CONFIG =
# ================

INCFLAGS     := $(foreach dir, $(INCLUDE_DIRS), -I "$(dir)")

CPPFLAGS := $(INCFLAGS) -iquote $(BUILD_DIR) -I . -iquote . -iquote include -Wno-trigraphs -fno-exceptions -D$(REGION_DEFINE)=1
CFLAGS   := -g -mthumb-interwork -Wimplicit -Wparentheses -Werror -O2 -fhex-asm
CXXFLAGS := -quiet -fno-exceptions -fno-rtti -fvtable-thunks $(CFLAGS)
ASFLAGS  := $(INCFLAGS) -I . -I include -mcpu=arm7tdmi --defsym $(REGION_DEFINE)=1
SCANINC_DEFINES := -D$(REGION_DEFINE) $(addprefix -U,$(filter-out $(REGION_DEFINE),REGION_JP REGION_US REGION_EU REGION_DE))

ROM := $(BUILD_NAME).gba
ELF := $(ROM:.gba=.elf)
MAP := $(ROM:.gba=.map)
SYM := $(ROM:.gba=.sym)

C_SRCS := $(wildcard $(SRC_DIR)/*.c $(SRC_DIR)/rt/*.c graphics/others/font/*.c)
C_OBJS := $(C_SRCS:%.c=$(BUILD_DIR)/%.o)

CXX_SRCS := $(filter-out $(SRC_DIR)/reference_guide.cc,$(wildcard $(SRC_DIR)/*.cc $(SRC_DIR)/rt/*.cc))
CXX_OBJS := $(CXX_SRCS:%.cc=$(BUILD_DIR)/%.o)

C_ASM_SRCS := $(wildcard $(SRC_DIR)/*.s)
C_ASM_OBJS := $(C_ASM_SRCS:%.s=$(BUILD_DIR)/%.o)

DATA_ASM_SRCS := $(wildcard $(DATA_ASM_SUBDIR)/*.s)
DATA_ASM_OBJS := $(patsubst $(DATA_ASM_SUBDIR)/%.s,$(DATA_ASM_BUILDDIR)/%.o,$(DATA_ASM_SRCS))

MID_REGION := $(if $(filter JP,$(GAME_REGION)),jp,us-eu-de)
MID_SRCS := $(filter-out %.jp.mid %.us-eu-de.mid,$(wildcard $(MID_SUBDIR)/*.mid))
MID_SRCS += $(wildcard $(MID_SUBDIR)/*.$(MID_REGION).mid)
MID_OBJS := $(patsubst $(MID_SUBDIR)/%.mid,$(MID_BUILDDIR)/%.o,$(MID_SRCS))

ALL_OBJS := $(C_OBJS) $(CXX_OBJS) $(C_ASM_OBJS) $(DATA_ASM_OBJS) $(MID_OBJS)
ALL_DEPS := $(ALL_OBJS:%.o=%.d)

include graphics_file_rules.mk
include audio_rules.mk

SUBDIRS := $(sort $(dir $(ALL_OBJS)))
$(shell mkdir -p $(SUBDIRS))

# ===========
# = RECIPES =
# ===========

all: $(ROM) $(SYM)

REGION_TARGETS := jp us eu de
REGION_COMPARE_TARGETS := $(addprefix compare_,$(REGION_TARGETS))
REGION_CLEAN_TARGETS := $(addprefix clean_,$(REGION_TARGETS))
LEGACY_REGION_TARGETS := $(addprefix fomt_,$(REGION_TARGETS))

# Region submakes share generated graphics and host tools. Keep them ordered;
# each recursive build still uses the requested parallel job count.
ifneq ($(filter $(REGION_TARGETS) $(REGION_COMPARE_TARGETS) $(REGION_CLEAN_TARGETS) $(LEGACY_REGION_TARGETS) clean_all,$(MAKECMDGOALS)),)
.NOTPARALLEL:
endif

$(REGION_TARGETS):
	@$(MAKE) REGION=$@ all

$(REGION_COMPARE_TARGETS): compare_%:
	@$(MAKE) REGION=$* compare

$(REGION_CLEAN_TARGETS): clean_%:
	@$(MAKE) REGION=$* clean

$(LEGACY_REGION_TARGETS): fomt_%: compare_%

clean_all: $(REGION_CLEAN_TARGETS)
	@find graphics -type f \( -name '*.1bpp' -o -name '*.4bpp' -o -name '*.8bpp' \
	    -o -name '*.gbapal' -o -name '*.lz' \) -exec rm -f {} +
	@rm -f $(INTRO_INDEXED_ARCHIVE_BINS) $(ALL_MID_ASM) $(DIRECT_SOUND_BINS)

# Check the selected build against its original ROM checksum.

compare: all
	tr -d '\r' < $(BUILD_NAME).sha1 | sha1sum -c -

.PHONY: all tools compare clean_all $(REGION_TARGETS) $(REGION_COMPARE_TARGETS) \
        $(REGION_CLEAN_TARGETS) $(LEGACY_REGION_TARGETS)

# Select one encoding table for C/C++, guides, and Mary scripts.
TEXT_CHARMAP ?= charmap.txt

TEXT_DIR := text
REGION_TEXT_DIR := $(TEXT_DIR)/$(REGION_DIR)

# Exclude fragments compiled inside src owners from the standalone text objects.
REGION_TEXT_SOURCES := $(wildcard $(REGION_TEXT_DIR)/*.cc)
REGION_TEXT_FRAGMENTS := $(addprefix $(REGION_TEXT_DIR)/, \
    $(sort $(shell grep -RhoE '^#include FOMT_TEXT_INCLUDE\([[:alnum:]_]+\.cc\)' \
    $(SRC_DIR) include | sed -e 's/^.*INCLUDE.//' -e 's/.$$//')))
STAFF_CREDITS_SOURCE := $(REGION_TEXT_DIR)/staff_credits.cc
REGION_TEXT_OBJS := $(patsubst $(REGION_TEXT_DIR)/%.cc,$(BUILD_DIR)/$(TEXT_DIR)/%.o,\
    $(filter-out $(REGION_TEXT_FRAGMENTS) $(STAFF_CREDITS_SOURCE),$(REGION_TEXT_SOURCES)))
REGION_TEXT_DEPS := $(REGION_TEXT_OBJS:.o=.d)

# The manifest records directory order, physical ROM-group order, and whether
# an auxiliary page participates in the master directory.
GUIDE_COLLECTION_MANIFEST := src/reference_guide.cc
GUIDE_PAGE_SOURCES := $(wildcard $(REGION_TEXT_DIR)/reference_guide/*.cc)
GUIDE_GENERATED_SOURCE := $(BUILD_DIR)/src/reference_guide.cc
GUIDE_GENERATED_OBJ := $(BUILD_DIR)/src/reference_guide.o
GUIDE_GENERATED_DEP := $(BUILD_DIR)/src/reference_guide.d

MARY_SOURCE_DIR := data/scripts
MARY_SCRIPT_TEXT_DIR := text/$(REGION_DIR)/script
MARY_OUTPUT_DIR := $(BUILD_DIR)/data/scripts
MARY_LIBRARY := $(MARY_SOURCE_DIR)/fomt_callables.mary.h
MARY_SCRIPT_TABLE := $(MARY_SOURCE_DIR)/fomt_scripts.mary.h
MARY_CONSTANTS := include/fomt_constants.mary.h
MARY_SOURCES := $(wildcard $(MARY_SOURCE_DIR)/*.mary.c)
MARY_BUNDLE_STAMP := $(MARY_OUTPUT_DIR)/.mary-bundle.stamp
MARY_SCRIPTS_ASM := $(MARY_OUTPUT_DIR)/scripts.s
MARY_SCRIPT_TABLE_ASM := $(MARY_OUTPUT_DIR)/script_table.s
MARY_SCRIPTS_BIN := $(MARY_OUTPUT_DIR)/scripts.bin
MARY_BUNDLE_DEP := $(MARY_OUTPUT_DIR)/scripts.d
MARY_BUNDLE_OUTPUTS := $(MARY_SCRIPTS_ASM) $(MARY_SCRIPT_TABLE_ASM) $(MARY_SCRIPTS_BIN) $(MARY_BUNDLE_DEP)
MARY_SCRIPTS_OBJ := $(MARY_OUTPUT_DIR)/scripts.o
MARY_SCRIPT_TABLE_OBJ := $(MARY_OUTPUT_DIR)/script_table.o

ALL_OBJS += $(REGION_TEXT_OBJS) $(GUIDE_GENERATED_OBJ) $(MARY_SCRIPTS_OBJ) $(MARY_SCRIPT_TABLE_OBJ)
ALL_DEPS += $(REGION_TEXT_DEPS) $(GUIDE_GENERATED_DEP) $(MARY_BUNDLE_DEP)

.SECONDARY: $(GUIDE_GENERATED_SOURCE) $(MARY_BUNDLE_OUTPUTS)

# Bootstrap generated type metadata before scanning headers. Only actual
# include users acquire a normal dependency on it in their compiler .d file.
$(ALL_DEPS): | $(INTRO_SCENE_SIZE_HEADER) $(UI_GRAPHICS_SIZE_HEADER)

# Mary owns the complete packed RIFF script stream.  Its three headers remain
# explicit inputs: callables and slot names live with the selected scripts,
# while the C/C++-shared constant table lives in include/.
# Use the same optional configuration for native code, Mary, and guides.
CONFIG_DEFINES = $(shell $(CPP) -dM include/config.h | awk '$$2 == "BUGFIX" || $$2 == "UNIFY_REGIONS" { print "-D " $$2 }')
$(MARY_BUNDLE_STAMP): Makefile include/config.h $(MARY_TOOL) $(MARY_SOURCES) $(MARY_LIBRARY) $(MARY_SCRIPT_TABLE) $(MARY_CONSTANTS) $(TEXT_CHARMAP)
	@mkdir -p $(MARY_OUTPUT_DIR)
	@$(MARY_TOOL) bundle $(MARY_SOURCE_DIR) -o $(MARY_OUTPUT_DIR) --layout packed \
		--library $(MARY_LIBRARY) --script-table $(MARY_SCRIPT_TABLE) --constants $(MARY_CONSTANTS) \
		--charmap $(TEXT_CHARMAP) -I include -I $(MARY_SCRIPT_TEXT_DIR) \
		--dep-target $(MARY_BUNDLE_STAMP) -D MARY_FOMT_$(GAME_REGION) $(CONFIG_DEFINES)
	@touch $@

$(MARY_BUNDLE_OUTPUTS): $(MARY_BUNDLE_STAMP)

$(MARY_SCRIPTS_OBJ): $(MARY_SCRIPTS_ASM)
	@echo "AS $<"
	@$(AS) $(ASFLAGS) $< -o $@

$(MARY_SCRIPT_TABLE_OBJ): $(MARY_SCRIPT_TABLE_ASM)
	@echo "AS $<"
	@$(AS) $(ASFLAGS) $< -o $@

# Preprocess sources, encode game text, compile and normalize assembler syntax.
define FOMT_COMPILE
@echo "$(if $(filter c,$(1)),CC,CP) $<"
@mkdir -p $(dir $@)
@$(CPP) $(CPPFLAGS) $< > $(@:.o=.fomt-preprocessed.$(1))
$(if $(FOMT_C_INCBIN),@$(TEXT_PREPROC) incbin $(@:.o=.fomt-preprocessed.$(1)))
@$(TEXT_TOOL) source $(TEXT_CHARMAP) $(GAME_REGION) $(@:.o=.fomt-preprocessed.$(1)) $(@:.o=.fomt-text.$(1)) $(FOMT_TEXT_SOURCE_ARGS)
@$(2) $(3) -o $(@:.o=.s) $(@:.o=.fomt-text.$(1))
@$(TEXT_PREPROC) asm $(@:.o=.fomt-text.$(1)) $(@:.o=.s)
@$(AS) $(ASFLAGS) $(@:.o=.s) -o $@
endef

define FOMT_SCAN_C
@mkdir -p $(dir $@)
@$(CPP) $(CPPFLAGS) $< -o $@ -MM -MG -MP -MT $@ -MT $(@:.d=.o)
endef

# Every article remains a deliberately non-C++ text source.  One collection
# invocation emits one physical C++ object: master directory, group text, and
# the matching line-pointer tables in exact ROM order.
$(GUIDE_GENERATED_SOURCE): $(GUIDE_COLLECTION_MANIFEST) $(GUIDE_PAGE_SOURCES) $(TEXT_TOOL) $(TEXT_CHARMAP) include/config.h $(BUILD_RULES)
	@mkdir -p $(dir $@)
	$(TEXT_TOOL) guide-collection $(TEXT_CHARMAP) $(GAME_REGION) $(GUIDE_COLLECTION_MANIFEST) $@ $(CONFIG_DEFINES)

$(GUIDE_GENERATED_DEP): $(GUIDE_GENERATED_SOURCE) $(BUILD_RULES)
	$(FOMT_SCAN_C)

$(GUIDE_GENERATED_OBJ): $(GUIDE_GENERATED_SOURCE) $(GUIDE_GENERATED_DEP) $(TEXT_TOOLS) $(TEXT_CHARMAP) $(CC1PLUS)
	$(call FOMT_COMPILE,cc,$(CC1PLUS),$(CXXFLAGS))

# Regional sources link at region-neutral paths.
$(REGION_TEXT_DEPS): $(BUILD_DIR)/$(TEXT_DIR)/%.d: $(REGION_TEXT_DIR)/%.cc $(BUILD_RULES)
	$(FOMT_SCAN_C)

$(REGION_TEXT_OBJS): $(BUILD_DIR)/$(TEXT_DIR)/%.o: $(REGION_TEXT_DIR)/%.cc $(BUILD_DIR)/$(TEXT_DIR)/%.d $(TEXT_TOOLS) $(TEXT_CHARMAP) $(CC1PLUS)
	$(call FOMT_COMPILE,cc,$(CC1PLUS),$(CXXFLAGS))

# ROM from ELF
$(ROM): $(ELF) $(GBAFIX) config.mk
	$(OBJCOPY) -O binary $< $@
	@$(GBAFIX) $@ -p -t"$(TITLE)" -c$(GAME_CODE) -m$(MAKER_CODE) -r$(GAME_REVISION) --silent

# Address/name pairs for the debugger's armips-style .sym reader.
$(SYM): $(ELF)
	@$(NM) -n --defined-only $< | awk '\
	    $$1 ~ /^0[2389]/ && NF == 3 && $$3 !~ /^\./ { sub(/\r$$/, "", $$3); print $$1, $$3; found = 1 } \
	    END { exit !found }' > $@

# ELF
$(ELF): $(ALL_OBJS) $(LDS)
	@echo "LD $(LDS) $(ALL_OBJS:$(BUILD_DIR)/%=%)"
	@cd $(BUILD_DIR) && $(LD) -T $(LDS_LINK_PATH) -Map "$(abspath $(MAP))" -L../../tools/agbcc/lib -lgcc -lc $(ALL_OBJS:$(BUILD_DIR)/%=%) -o "$(abspath $@)"
	@$(STRIP) -N .gcc2_compiled. $(ELF)

$(BUILD_DIR)/%.d: %.c $(BUILD_RULES)
	$(FOMT_SCAN_C)

$(BUILD_DIR)/%.d: %.cc $(BUILD_RULES)
	$(FOMT_SCAN_C)

$(BUILD_DIR)/%.o: %.c $(BUILD_DIR)/%.d $(TEXT_TOOLS) $(TEXT_CHARMAP) $(CC1)
	$(call FOMT_COMPILE,c,$(CC1),$(CFLAGS))

$(BUILD_DIR)/%.o: %.cc $(BUILD_DIR)/%.d $(TEXT_TOOLS) $(TEXT_CHARMAP) $(CC1PLUS)
	$(call FOMT_COMPILE,cc,$(CC1PLUS),$(CXXFLAGS))

# This remains the ordinary C++ rule above.  Its explicit authoring marker
# needs only the selected visible-credit input; field layout is source-derived.
$(BUILD_DIR)/src/staff_credits.o: FOMT_TEXT_SOURCE_ARGS := $(STAFF_CREDITS_SOURCE)
$(BUILD_DIR)/src/staff_credits.o: $(STAFF_CREDITS_SOURCE)

# Scan before assembly so a missing generated resource can be built from its
# authored source. Nested include edits also update the dependency graph.
$(BUILD_DIR)/%.d: %.s $(SCANINC) $(BUILD_RULES)
	@mkdir -p $(dir $@)
	@$(SCANINC) -M $@ $(SCANINC_DEFINES) $(INCFLAGS) -I . -I include -I sound $<

# ASM object
$(BUILD_DIR)/%.o: %.s $(BUILD_DIR)/%.d
	@echo "AS $<"
	@$(AS) $(ASFLAGS) $< -o $@

# These translation units own their class tables and out-of-line definitions.
$(addprefix $(BUILD_DIR)/src/, \
    scene.o town_map_selection.o scene_sprite_group.o scene_sprite_indexed.o \
    frisbee_scoreboard_lifetimes.o frisbee_lifetimes.o horse_race_lifetimes.o \
    farm_status_screen_lifetimes.o animal_festival_selection_lifetimes.o \
    new_game_birthday_input_lifetimes.o farm_map_screen_lifetimes.o \
    records_screen_lifetimes.o scroll_menu_lifetimes.o staff_credits_lifetimes.o \
    town_map_lifetimes.o scene_reference_page_lifetimes.o script_engine_lifetimes.o \
    script_jump_table_search.o farming_tutorial.o \
    farming_tutorial_transition_lifetimes.o scene_gamecube_link_lifetimes.o \
    gamecube_link_scene_lifetimes.o farming_tutorial_world_lifetimes.o \
    farming_tutorial_map_lifetimes.o farming_tutorial_player_lifetimes.o \
    player_actor_lifetimes.o npc_actor_lifetimes.o scene_cooking_lifetimes.o \
    scene_calendar_lifetimes.o scene_minigames.o scene_minigames_lifetimes.o \
    scene_animal_care_minigame_lifetimes.o scene_chicken_festival_lifetimes.o \
    scene_harvesting_minigame_lifetimes.o scene_watering_minigame_lifetimes.o \
    event_state_search.o harvest_sprite_target_search.o hardware_linked_list.o \
    hardware_linked_list_lifetimes.o hardware_sound_command_lifetimes.o \
    game_menu_lifetimes.o game_menu_selection.o ui_text_commands.o \
    scene_text_variable_lifetimes.o hardware_blend.o hardware_interrupt_guard.o \
    font_draw.o scroll_state.o game_object.o entity.o entity_actor.o \
    animal_actor_tables.o animal_actor.o harvest_sprite_actor.o new_game_identity.o \
    new_game_name_input.o wild_dog_actor.o font_decimal.o game_scene_controller.o \
    world_prop_entities.o ui_text_window.o scene_menu_transitions.o \
    intro_scene_factory.o intro_scene_lifetimes.o new_game_menu_lifetimes.o \
    new_game_menu_factory.o new_game_name_entry_factory.o \
    new_game_name_entry_lifetimes.o name_entry_lifetimes.o \
    town_map_transition_lifetimes.o town_map_transition.o \
    scene_clock_transition_lifetimes.o scene_clock_transition.o game_scene_return.o \
    game_scene_return_lifetimes.o gamecube_link_scene.o \
    new_game_identity_lifetimes.o new_game_name_input_lifetimes.o \
    main_menu_widget_lifetimes.o main_menu_widget.o ui_state.o \
    animal_actor_lifetimes.o harvest_sprite_actor_lifetimes.o world_prop_lifetimes.o \
    hardware_blend_tables.o resource_archive.o shop_scene_tables.o \
    status_screen_transitions.o hardware_context_commands.o \
    hardware_dma_copy_commands.o ui_text_window_commands.o entity_actor_lifetimes.o \
    world_map_command_lifetimes.o world_ambient_behaviors.o intro_story_lifetimes.o \
    name_entry.o resource_archive_provider.o resource_archive_lifetimes.o): CXXFLAGS += -fno-weak

$(addprefix $(BUILD_DIR)/src/, \
    game_scene.o game_scene_tables.o game_scene_state.o game_scene_state_tables.o \
    game_scene_controller_tables.o game_world_tables.o game_world.o \
    game_world_interface.o scene_sprite_tables.o scene_sprite.o intro_story_scene.o \
    hardware_manager_tables.o hardware_context.o hardware_context_tables.o \
    world_map_tables.o saved_map_tree.o resource_sprite_renderer_tables.o \
    shop_common_tables.o script_engine_base_tables.o scene_gamecube_link.o \
    hardware_sound.o ui_vcount.o map_clock_status_lifetimes.o \
    entity_visual_controller.o world_sprite_effects.o): CXXFLAGS += -fno-weak -fno-implement-inlines

# Keep the out-of-line search owner's top-tested loop.
$(BUILD_DIR)/src/scene_reference_page_lifetimes.o: CXXFLAGS += -fno-rerun-loop-opt

# overrides for matching
# Native ARM code in IWRAM uses the installed ARM frontend. Its
# frameless output matches the original ABI. The frontend rejects
# -fhex-asm and warns about debug information without a frame pointer.
ARM_IWRAM_OBJS := $(addprefix $(BUILD_DIR)/src/, iwram_sprite_submit.o iwram_font.o iwram_sort.o iwram_palette_blend.o)
$(ARM_IWRAM_OBJS): CC1PLUS := $(ARM_CC1PLUS)
$(ARM_IWRAM_OBJS): CPPFLAGS += -DFOMT_ARM_CODE=1
$(ARM_IWRAM_OBJS): CXXFLAGS := $(filter-out -g -fhex-asm,$(CXXFLAGS)) -fomit-frame-pointer -mcpu=arm7tdmi
$(ARM_IWRAM_OBJS): $(ARM_CC1PLUS)

$(addprefix $(BUILD_DIR)/src/,m4a.o libc_string.o): CC1 := $(OLD_CC1)
$(addprefix $(BUILD_DIR)/src/,m4a.o libc_string.o): $(OLD_CC1)

# JoyBus keeps its C operations and native protocol bodies in ROM order.
# Its real IWRAM variables use BSS storage instead of linker-address aliases.
$(BUILD_DIR)/src/joy_bus.o: CFLAGS += -fno-common

# The original newlib string routines use the older C compiler with interwork.
# Keep the ordinary C channel, including its generic zero-filled text tail.
$(BUILD_DIR)/src/libc_string.o: CFLAGS += -fno-builtin

# The original SRAM library's RAM-copy loops and literal pools match at -O1.
# Keep its SDK identification and compiler-generated address constants together
# in default .rodata, as well as all six functions in physical .text order.
$(BUILD_DIR)/src/libsram.o: CXXFLAGS := $(filter-out -O2,$(CXXFLAGS)) -O1

clean:
	@echo "RM $(ROM) $(ELF) $(MAP) $(SYM) $(BUILD_DIR)"
	@rm -f $(ROM) $(ELF) $(MAP) $(SYM)
	@rm -rf $(BUILD_DIR)/

.PHONY: clean

# Only the actual build invocation needs compiler/assembler dependency
# discovery. NODEP=1 is available for
# direct host-tool or resource-only commands, as in pret's Makefile.
NODEP ?= 0
RULES_NO_SCAN := tools clean clean_all $(REGION_TARGETS) $(REGION_COMPARE_TARGETS) \
                 $(REGION_CLEAN_TARGETS) $(LEGACY_REGION_TARGETS)
ifneq ($(NODEP),1)
ifneq (,$(filter-out $(RULES_NO_SCAN),$(if $(MAKECMDGOALS),$(MAKECMDGOALS),all)))
-include $(ALL_DEPS) $(INTRO_INDEXED_ARCHIVE_SOURCE_OBJ:.o=.d)
endif
endif
.PRECIOUS: $(BUILD_DIR)/%.d
