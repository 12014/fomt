#include "rucksack.hh"
#include "prelude.h"
#include "scene_cooking.hh"
#include "new_game_ui.hh"
#include <string.h>
#include "config.h"
#include "game_state.hh"
#include "obj_palette_collection.hh"
#include "obj_tile_collection.hh"
#include "hardware_blend_owner.hh"
#include "hardware_dma_queue.hh"
#include "cooking_recipe_inventory.hh"
#include "farm_house.hh"
#include "font.hh"
#include "ui_text_window_border.hh"
#include "thumb_register_scope.h"
#include <new>

extern "C" {
extern u8 const gUiNavigationArrowArchive[];
extern u8 const gCookingSeasoningMarkArchive[];
}

inline CookingSpriteState::CookingSpriteState(IndexedResourceProvider * provider, u32 index)
    : resource(provider, index, 0x100), unk_34(0)
{
}

inline CookingTextVariables::CookingTextVariables()
    : item_code(0), stamina_description(0), fatigue_description(0)
{
}

CookingSceneCore::CookingSceneCore(GameStateSaveImage * input, u8 show)
    : GameSceneMenuCorePrefix(input), image(input),
      music_player_0(0), music_player_2(2), navigation_arrow_archive(gUiNavigationArrowArchive),
      hand_cursor_archive(gUiHandCursorArchive),
      selection_highlight_archive(gMenuSelectionHighlightArchive), seasoning_mark_archive(gCookingSeasoningMarkArchive),
      previous_page(&navigation_arrow_archive, 3), next_page(&navigation_arrow_archive, 2),
      scroll_up(&navigation_arrow_archive, 0), scroll_down(&navigation_arrow_archive, 1),
      hand_cursor(&hand_cursor_archive, 0), selection_marks(&selection_highlight_archive, 1),
      seasoning_marks(&seasoning_mark_archive, 0),
      page_arrow_tiles(2), page_arrow_palette(false), hand_cursor_tiles(2), hand_cursor_palette(),
      label_tiles(6), label_palette(false), page_glyph_tiles(4), selection_highlight_tiles(4),
      selection_highlight_palette(false), seasoning_mark_tiles(7)
{
    show_recipes = show;
    recipe_count = image->cooking_recipes.record_count;
    owned_utensils = 0;
    if (image->farm.farm_house.HasKitchenKnife())
        owned_utensils |= COOKING_UTENSIL_KNIFE;
    if (image->farm.farm_house.HasKitchenFryingPan())
        owned_utensils |= COOKING_UTENSIL_FRYING_PAN;
    if (image->farm.farm_house.HasKitchenPot())
        owned_utensils |= COOKING_UTENSIL_POT;
    if (image->farm.farm_house.HasKitchenMixer())
        owned_utensils |= COOKING_UTENSIL_MIXER;
    if (image->farm.farm_house.HasKitchenWhisk())
        owned_utensils |= COOKING_UTENSIL_WHISK;
    if (image->farm.farm_house.HasKitchenRollingPin())
        owned_utensils |= COOKING_UTENSIL_ROLLING_PIN;
    if (image->farm.farm_house.HasKitchenOven())
        owned_utensils |= COOKING_UTENSIL_OVEN;
    if (image->farm.farm_house.HasKitchenSeasoningSet())
        owned_utensils |= COOKING_UTENSIL_SEASONING_SET;
    rucksack_capacity = image->farmer.rucksack.GetSize();
    for (i32 i = 0; i < static_cast<i32>(ARRAY_COUNT(ingredients)); ++i)
        ingredients[i] = RucksackItem();
    for (i32 i = 0; i < static_cast<i32>(ARRAY_COUNT(ingredient_slot_masks)); ++i)
        ingredient_slot_masks[i] = 0;
    phase = 0;
}

asm_unified(
    ".text\n"
    ".include \"asm/macro.inc\"\n"
    ".include \"asm/gba.inc\"\n"
);

extern "C" i16 SelectStoredCookingRecipe(CookingSceneCore *);
extern "C" i16 RunSelectedCookingRecipe(CookingSceneCore *);
extern "C" void InitializeCookingUtensilSelection(CookingSceneCore *, CookingRecipeRecord const &);
extern "C" void RenderCookingCursorAndSeasoningNames(CookingSceneCore *, u8);
extern "C" void InitializeCookingIngredientSelection(CookingSceneCore *);
extern "C" void RenderCookingIngredientSelection(CookingSceneCore *);
extern "C" void RefreshCookingIngredientPage(CookingSceneCore *);
extern "C" i16 SelectCookingUtensils(CookingSceneCore *);
extern "C" i16 SelectCookingIngredients(CookingSceneCore *);
extern "C" i16 ConfirmAndCookRecipe(CookingSceneCore *);

SceneTransitionOwner CookingSceneCore::Run()
{
    enum {
        Start, StoredRecipeList, StoredRecipeDetails, Utensils,
        Ingredients, Cook, CompareOldRecipe, CompareNewRecipe
    };
    EnableHardwareForcedBlank(this);
    u8 finished = 0;
    do {
        switch (phase) {
        case Start:
            if (show_recipes) {
                // Empty constraints preserve the old Thumb register choices.
                asm volatile ("" : : : "r1");
                register u32 page_offset asm("r1") = offsetof(CookingSceneCore, recipe_page);
                asm ("" : "+l"(page_offset));
                register u8 * page asm("r0") = reinterpret_cast<u8 *>(this) + page_offset;
                asm ("" : "+l"(page));
                register u8 zero asm("r5") = 0;
                asm ("" : "+l"(zero));
                *page = zero;
                register u8 const * count asm("r1") = &recipe_count;
                asm ("" : "+l"(count));
                last_recipe_page = *count / 8;
                if (*count % 8 == 0)
                    --last_recipe_page;
                selected_recipe_row = zero;
                last_recipe_row = 7;
                phase = StoredRecipeList;
            } else {
                phase = Utensils;
            }
            break;
        case StoredRecipeList: {
            i16 result = SelectStoredCookingRecipe(this);
            if (result == -1)
                finished = 1;
            if (result == 1) {
                register u32 displacement asm("r2") = offsetof(CookingSceneCore, phase);
                asm ("" : "+l"(displacement));
                register i16 * next_phase asm("r1") =
                    reinterpret_cast<i16 *>(reinterpret_cast<u8 *>(this) + displacement);
                asm ("" : "+l"(next_phase));
                *next_phase = StoredRecipeDetails;
            }
            break;
        }
        case StoredRecipeDetails: {
            i16 result = RunSelectedCookingRecipe(this);
            if (result == -1)
                finished = 1;
            if (result == 1)
                phase = Utensils;
            if (result == 2)
                phase = StoredRecipeList;
            break;
        }
        case Utensils: {
            i16 result = SelectCookingUtensils(this);
            if (result == -1)
                finished = 1;
            if (result == 1)
                phase = Ingredients;
            if (result == 2 && !show_recipes) {
                finished = 1;
                break;
            }
            if (result == 2)
                phase = StoredRecipeList;
            break;
        }
        case Ingredients: {
            i16 result = SelectCookingIngredients(this);
            if (result == -1)
                finished = 1;
            if (result == 1)
                phase = Cook;
            if (result == 2)
                phase = Utensils;
            break;
        }
        case Cook: {
            i16 result = ConfirmAndCookRecipe(this);
            if (result == -1)
                finished = 1;
            if (result == 1)
                phase = Ingredients;
            if (result == 2)
                phase = Utensils;
            if (result == 3)
                finished = 1;
            if (result == 4)
                phase = CompareOldRecipe;
            break;
        }
        case CompareOldRecipe:
        case CompareNewRecipe: {
            i16 result = ConfirmCookingRecipe(this, phase != CompareOldRecipe);
            if (result == -1)
                finished = 1;
            if (result == 1) {
                if (phase == CompareOldRecipe)
                    phase = CompareNewRecipe;
                else
                    phase = CompareOldRecipe;
            }
            break;
        }
        }
    } while (finished != 1);

    return SceneTransitionOwner();
}

extern "C" void InitializeCookingRecipeBookDisplay(CookingSceneCore *);
extern "C" void DrawCookingRecipeListPage(CookingSceneCore *);
extern "C" void RenderCookingRecipeBook(CookingSceneCore *);

extern "C" i16 SelectStoredCookingRecipe(CookingSceneCore * core)
{
    i32 result = 0;
    i8 phase = 0;
    EnableHardwareForcedBlank(core);
    core->page_arrow_palette.Reset();
    core->label_palette.Reset();
    InitializeCookingRecipeBookDisplay(core);
    HardwareDisplayRegisterValue display_value;
    GetHardwareDisplayState(&core->state)->SetBlendControl(display_value = BLDCNT_TGT1_ALL);
    HardwareBlendOwner blend(new HardwareBlendObject(GetHardwareDisplayState(&core->state)));
    blend.Begin(0x889, 1, 1);
    GetHardwareCommandList(&core->state)->Append(blend.object);
    DrawCookingRecipeListPage(core);
    bool finished = false;
    do {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        switch (phase) {
        case 0:
            if (!blend.IsQueued())
                phase = 1;
            break;
        case 1: {
            u8 old_page = core->recipe_page;
            u8 old_row = core->selected_recipe_row;
            bool right = static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_RIGHT)
                || HardwareKeySnapshot::ShoulderBits(GetHardwareRepeatedKeys(&core->state), R_BUTTON);
            if (right) {
                core->recipe_page = core->recipe_page < core->last_recipe_page
                    ? ++core->recipe_page : 0;
                phase = 2;
            } else {
                bool left = static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_LEFT)
                    || HardwareKeySnapshot::ShoulderBits(GetHardwareRepeatedKeys(&core->state), L_BUTTON);
                if (left) {
                    core->recipe_page = core->recipe_page != 0
                        ? --core->recipe_page : core->last_recipe_page;
                    phase = 2;
                } else if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_DOWN)) {
                    core->selected_recipe_row = core->selected_recipe_row < core->last_recipe_row
                        ? ++core->selected_recipe_row : 0;
                } else if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_UP)) {
                    core->selected_recipe_row = core->selected_recipe_row != 0
                        ? --core->selected_recipe_row : core->last_recipe_row;
                }
            }
            if (old_page != core->recipe_page)
                core->music_player_2.Start(0xCA);
            else if (old_row != core->selected_recipe_row)
                core->music_player_2.Start(0xCB);
            bool accept = static_cast<u8>(GetHardwarePressedKeys(&core->state) & A_BUTTON)
                || static_cast<u8>(GetHardwarePressedKeys(&core->state) & START_BUTTON);
            if (accept) {
                CookingRecipeRecord recipe;
                CookingRecipeInventory const & recipes = core->image->cooking_recipes;
                u32 recipe_index = core->recipe_page * 8;
                recipe_index += core->selected_recipe_row;
                recipes.CopyRecipe(&recipe, recipe_index);
                if (recipe.learned) {
                    core->music_player_2.Start(0xC5);
                    core->stored_recipe = recipe;
                    result = 1;
                    phase = 3;
                } else {
                    core->music_player_2.Start(0xC7);
                }
            } else if (static_cast<u8>(GetHardwarePressedKeys(&core->state) & B_BUTTON)) {
                core->music_player_2.Start(0xC6);
                result = -1;
                phase = 3;
            }
            break;
        }
        case 2:
            DrawCookingRecipeListPage(core);
            phase = 1;
            break;
        case 3: {
            HardwareBlendObject * command = blend.object;
            i16 fade_step = 0x889;
            EndHardwareBlend(&command->blend, fade_step, 1, 1);
            GetHardwareCommandList(&core->state)->Append(blend.object);
            phase = 4;
            break;
        }
        case 4:
            if (!blend.IsQueued())
                finished = true;
            break;
        }
        core->cursor_x = 16;
        core->cursor_y = core->selected_recipe_row * 16 + 40;
        RenderCookingRecipeBook(core);
    } while (!finished);
    core->page_arrow_palette.Clear();
    core->label_palette.Clear();
    return result;
}

extern "C" void DrawCookingRecipeListPage(CookingSceneCore * core)
{
    typedef NewGameTextTileBuffer<20> RecipeLabel;
    enum {
        RowsPerPage = 8,
        FirstLabelTile = 256,
        PageSeparatorGlyph = 0x0d,
    };
    CookingRecipeRecord recipe;
    i32 first_recipe = core->recipe_page * RowsPerPage;
    core->last_recipe_row = 0;
    for (i32 row = 0; row < RowsPerPage; ++row) {
        core->recipe_labels[row].Clear();

        i32 index = first_recipe + row;
        if (index < core->recipe_count) {
            core->image->cooking_recipes.CopyRecipe(&recipe, index);
            char const * name;
            if (recipe.recipe_id <= ITEM_FOOD_NONE)
                name = Food(recipe.recipe_id - 1).GetName();
            else
                name = Article(recipe.recipe_id - (ITEM_FOOD_NONE + 1)).GetName();

            if (recipe.learned) {
                core->recipe_labels[row].DrawStringExt(0, 0, name, 0, 1);
            } else {
                // Names from the retail item tables fit in this row buffer.
                // JP replaces each two-byte glyph; overseas uses one byte.
#if defined(REGION_JP)
                char concealed[24];
#else
                char concealed[28];
#endif
                i32 written = 0;
                while (*name) {
#if defined(REGION_JP)
                    concealed[written] = static_cast<char>(0x81);
                    concealed[written + 1] = 0x48;
                    name += 2;
                    written += 2;
#else
                    concealed[written] = 0x3f;
                    ++name;
                    ++written;
#endif
                }
                concealed[written] = '\0';
                core->recipe_labels[row].DrawStringExt(0, 0, concealed, 0, 1);
            }
            ++core->last_recipe_row;
        }

        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
            core->recipe_labels[row].TileData(), BG_VRAM_TILES[FirstLabelTile + row * RecipeLabel::TileCount],
            core->recipe_labels[row].TileBytes());
    }

    u8 * last_row = &core->last_recipe_row;
    i32 count = *last_row;
    i32 last = count - 1;
    *last_row = last;
    u8 * selected_row = &core->selected_recipe_row.value;
    u8 selected = *selected_row;
    if (selected > static_cast<u8>(last))
        *selected_row = last;
    core->page_glyphs[0] = (core->recipe_page + 1) / 10;
    core->page_glyphs[1] = (core->recipe_page + 1) % 10;
    core->page_glyphs[2] = PageSeparatorGlyph;
    core->page_glyphs[3] = (core->last_recipe_page + 1) / 10;
    core->page_glyphs[4] = (core->last_recipe_page + 1) % 10;
}

extern "C" void InitializeCookingRecipePanels(CookingSceneCore *, CookingRecipeRecord const &);
extern "C" void RenderCookingSelectionMarkers(CookingSceneCore *, u16, u16, u8);

static inline void AppendCookingBlend(HardwareLinkedList * list, HardwareBlendObject * const & object)
{
    // Keep the virtual table fetch before the queued object load.
    register HardwareLinkedListVTable const * dispatch asm("r2") =
        *reinterpret_cast<HardwareLinkedListVTable const * const *>(
            reinterpret_cast<u8 const *>(&list->next) + sizeof(list->next));
    asm ("" : "+l"(dispatch));
    register HardwareLinkBase * link asm("r1") = object;
    asm ("" : "+l"(link));
    dispatch->append(list, link);
}

extern "C" i16 RunSelectedCookingRecipe(CookingSceneCore * core)
{
    enum Stage {
        FadeIn, ChooseCompleteRecipe, FadeOutForCooking, WaitForFadeOut,
        PlayCooking, WaitForReveal, ShowResult, ChooseIncompleteRecipe,
        PrepareAvailableIngredients, Leave, WaitForExit
    };
    enum { CompleteRecipePrompt = 0, MissingIngredientsPrompt = 1, DialogueClosed = 2,
        DialogueOpening = 0, FadeStep = 0x889, CookingMusic = 0xad, CookingFrames = 120 };
    i32 result = 0;
    i16 stage = FadeIn;
    bool draw_markers = true;
    i16 frames = 0;

    {
        // The empty ingredient and the display value occupy the same temporary word.
        volatile u32 preparation_storage;
        EnableHardwareForcedBlank(core);
        core->selection_highlight_palette.Reset();
        {
            RucksackItem * slot = core->ingredients;
            i32 remaining = ARRAY_COUNT(core->ingredients) - 1;
            do {
                new (const_cast<u32 *>(&preparation_storage)) RucksackItem;
                *slot = *reinterpret_cast<RucksackItem *>(const_cast<u32 *>(&preparation_storage));
                ++slot;
            } while (--remaining >= 0);
        }
        {
            u8 zero = 0;
            i32 left = ARRAY_COUNT(core->ingredient_slot_masks) - 1;
            // Traverse the enclosing object's byte representation. The final
            // decrement stays within that object, before the first page mask.
            u8 * mask = reinterpret_cast<u8 *>(core) + offsetof(CookingSceneCore, ingredient_slot_masks)
                + ARRAY_COUNT(core->ingredient_slot_masks) - 1;
            do {
                *mask-- = zero;
            } while (--left >= 0);
        }
        InitializeCookingRecipePanels(core, core->stored_recipe);
        {
            HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
            new (const_cast<u32 *>(&preparation_storage)) HardwareDisplayRegisterValue;
            register HardwareDisplayRegisterValue * registers asm("r1") =
                reinterpret_cast<HardwareDisplayRegisterValue *>(const_cast<u32 *>(&preparation_storage));
            asm ("" : "+l"(registers));
            register u16 control asm("r2") = BLDCNT_TGT1_ALL;
            asm ("" : "+l"(control));
            WriteHardwareDisplayHalfword(registers->value, control);
            WriteHardwareDisplayHalfword(display->registers.blend_control, control);
        }
    }
    HardwareBlendObject * effect = new HardwareBlendObject(GetHardwareDisplayState(&core->state));
    HardwareBlendOwner blend(effect);
    {
        i16 step = FadeStep;
        BeginHardwareBlend(&effect->blend, step, 1, 1);
    }
    AppendCookingBlend(GetHardwareCommandList(&core->state), blend.object);
    core->dialogue_phase = DialogueClosed;
    bool finished = false;

    do {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        switch (stage) {
        case FadeIn:
            if (!blend.IsQueued()) {
                if (core->has_missing_ingredients == 0) {
                    core->dialogue_id = CompleteRecipePrompt;
                    core->dialogue_phase = DialogueOpening;
                    stage = ChooseCompleteRecipe;
                } else {
                    core->dialogue_id = MissingIngredientsPrompt;
                    core->dialogue_phase = DialogueOpening;
                    stage = ChooseIncompleteRecipe;
                }
            }
            break;
        case ChooseCompleteRecipe:
            if (core->dialogue_phase == DialogueClosed) {
                i8 choice = static_cast<i8>(core->dialogue_choice);
                switch (choice) {
                case 0:
                    SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
                    stage = FadeOutForCooking;
                    break;
                case 1:
                    stage = PrepareAvailableIngredients;
                    break;
                case 2:
                    result = 2;
                    stage = Leave;
                    break;
                }
            }
            break;
        case FadeOutForCooking:
            {
                HardwareBlendObject * effect = blend.object;
                i16 step = FadeStep;
                EndHardwareBlend(&effect->blend, step, 2, 1);
            }
            AppendCookingBlend(GetHardwareCommandList(&core->state), blend.object);
            stage = WaitForFadeOut;
            break;
        case WaitForFadeOut:
            if (!blend.IsQueued()) {
                core->music_player_2.Start(CookingMusic);
                frames = CookingFrames;
                stage = PlayCooking;
            }
            break;
        case PlayCooking:
            if (--frames < 0) {
                GetHardwareDisplayState(&core->state)->SetDisplayFlags(DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
                core->right_panel = nullptr;
                core->left_panel = nullptr;
                volatile u16 * const palette = BG_PLTT_BANKS[0];
                palette[0] = 0;
                draw_markers = false;
                {
                    HardwareBlendObject * effect = blend.object;
                    i16 step = FadeStep;
                    BeginHardwareBlend(&effect->blend, step, 2, 1);
                }
                AppendCookingBlend(GetHardwareCommandList(&core->state), blend.object);
                stage = WaitForReveal;
            }
            break;
        case WaitForReveal:
            if (!blend.IsQueued()) {
                core->prepared_recipe = core->stored_recipe;
                ExecuteCookingRecipe(core);
                result = -1;
                stage = ShowResult;
            }
            break;
        case ShowResult:
            if (core->dialogue_phase == DialogueClosed) {
                SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
                stage = Leave;
            }
            break;
        case ChooseIncompleteRecipe:
            if (core->dialogue_phase == DialogueClosed) {
                switch (static_cast<i8>(core->dialogue_choice)) {
                case 0:
                    stage = PrepareAvailableIngredients;
                    break;
                case 1:
                    result = 2;
                    stage = Leave;
                    break;
                }
            }
            break;
        case PrepareAvailableIngredients:
            core->prepared_recipe = core->stored_recipe;
            for (i32 i = 0; i < static_cast<i32>(ARRAY_COUNT(core->ingredients)); ++i) {
                if (!(core->available_ingredients_mask & (1 << i))) {
                    core->prepared_recipe.ingredients[i] = 0;
                    core->ingredients[i] = RucksackItem();
                }
            }
            for (i32 i = 0; i < static_cast<i32>(ARRAY_COUNT(core->ingredients)) - 1; ++i) {
                if (core->prepared_recipe.ingredients[i] != 0)
                    continue;
                for (i32 from = i + 1; from < static_cast<i32>(ARRAY_COUNT(core->ingredients)); ++from) {
                    if (core->prepared_recipe.ingredients[from] != 0) {
                        core->prepared_recipe.ingredients[i] = core->prepared_recipe.ingredients[from];
                        core->ingredients[i] = core->ingredients[from];
                        core->prepared_recipe.ingredients[from] = 0;
                        core->ingredients[from] = RucksackItem();
                        break;
                    }
                }
            }
            result = 1;
            stage = Leave;
            break;
        case Leave:
            SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
            {
                HardwareBlendObject * effect = blend.object;
                i16 step = FadeStep;
                EndHardwareBlend(&effect->blend, step, 1, 1);
            }
            AppendCookingBlend(GetHardwareCommandList(&core->state), blend.object);
            stage = WaitForExit;
            break;
        case WaitForExit:
            if (!blend.IsQueued())
                finished = true;
            break;
        }
        if (draw_markers)
            RenderCookingSelectionMarkers(core, core->stored_recipe.utensil_mask,
                core->available_ingredients_mask, 0);
        core->Update();
        UpdateCookingDialogue(core);
    } while (!finished);

    core->selection_highlight_palette.Clear();
    return result;
}

extern "C" i16 SelectCookingUtensils(CookingSceneCore * core)
{
    i32 result = 0;
    u32 state = 0;
    EnableHardwareForcedBlank(core);
    core->selection_highlight_palette.Reset();
    core->label_palette.Reset();
    InitializeCookingUtensilSelection(core, core->prepared_recipe);
    HardwareDisplayRegisterValue display_value;
    GetHardwareDisplayState(&core->state)->SetBlendControl(display_value = BLDCNT_TGT1_ALL);
    HardwareBlendOwner blend(new HardwareBlendObject(GetHardwareDisplayState(&core->state)));
    blend.object->blend.Begin(0x889, 1, 1);
    GetHardwareCommandList(&core->state)->Append(blend.object);
    i32 column = 0;
    i32 row = 0;
    i32 seasoning = 0;
    u32 select_seasoning = 0;
    i32 last_selection = -1;
    core->cursor_y = 200;
    bool finished = false;
    do {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        // The Thumb switch dispatches on the state in r0.
        register i32 current_state asm("r0") = state;
        asm("" : "+l"(current_state));
        switch (current_state) {
        case 0:
            if (!blend.IsQueued())
                state = 1;
            break;
        case 1: {
            i32 old_column = column;
            i32 old_row = row;
            if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_RIGHT)) {
                i32 next_column;
                if (column < 3) {
                    next_column = column;
                    ++next_column;
                } else {
                    next_column = 0;
                }
                column = next_column;
            } else if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_LEFT)) {
                i32 next_column;
                if (column > 0) {
                    next_column = column;
                    --next_column;
                } else {
                    next_column = 3;
                }
                column = next_column;
            } else {
                bool vertical = static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_DOWN)
                    || static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_UP);
                if (vertical)
                    row ^= 1;
            }
            if (old_column != column || old_row != row)
                core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
            i32 selection = row * 4 + column;
            core->cursor_x = gMenuGridPositions[selection + 1].x;
            core->cursor_y = gMenuGridPositions[selection + 1].y;
            if (last_selection != selection) {
                last_selection = selection;
                if ((core->owned_utensils >> selection) & 1) {
                    if (selection != 7) {
                        char const * description = gText_Cooking_Recipe_SelectionNames[selection + 1];
                        ClearUiStateLowFlags(core->ui, 4);
                        SetUiWindowTextAtSpeedWithVariables(&core->ui,
                            description, 0, nullptr);
                    } else {
                        char const * prompt = gText_Cooking_SeasoningSet;
                        ClearUiStateLowFlags(core->ui, 4);
                        SetUiWindowTextAtSpeedWithVariables(&core->ui,
                            prompt, 0, nullptr);
                    }
                } else {
                    SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
                }
            }
            if (static_cast<u8>(GetHardwarePressedKeys(&core->state) & A_BUTTON)) {
                if ((core->owned_utensils >> selection) & 1) {
                    if (selection != 7) {
                        core->prepared_recipe.utensil_mask ^= 1 << selection;
                    } else {
                        select_seasoning = 1;
                        state = 2;
                    }
                    core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                } else {
                    core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                }
            } else if (static_cast<u8>(GetHardwarePressedKeys(&core->state) & B_BUTTON)) {
                if (core->prepared_recipe.utensil_mask != 0) {
                    if (selection != 7) {
                        if (core->prepared_recipe.utensil_mask & (1 << selection))
                            core->prepared_recipe.utensil_mask &= ~(1 << selection);
                        else
                            core->prepared_recipe.utensil_mask = 0;
                        core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                    } else {
                        core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                    }
                } else {
                    core->music_player_2.Start(AUDIO_SFX_MENU_CANCEL);
                    result = 2;
                    state = 5;
                    SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
                }
            } else if (static_cast<u8>(GetHardwarePressedKeys(&core->state) & START_BUTTON)) {
                core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                state = 3;
            }
            break;
        }
        case 2: {
            i32 old_seasoning = seasoning;
            if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_DOWN)) {
                i32 next_seasoning;
                if (seasoning < 4) {
                    next_seasoning = seasoning;
                    ++next_seasoning;
                } else {
                    next_seasoning = 0;
                }
                seasoning = next_seasoning;
            } else if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_UP)) {
                i32 next_seasoning;
                if (seasoning > 0) {
                    next_seasoning = seasoning;
                    --next_seasoning;
                } else {
                    next_seasoning = 4;
                }
                seasoning = next_seasoning;
            } else if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_RIGHT)) {
                seasoning += 2;
                if (seasoning > 4)
                    seasoning -= 5;
            } else if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_LEFT)) {
                seasoning -= 2;
                if (seasoning < 0)
                    seasoning += 5;
            }
            if (old_seasoning != seasoning)
                core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
            core->cursor_x = 144;
            core->cursor_y = seasoning * 16 + 24;
            if (static_cast<u8>(GetHardwarePressedKeys(&core->state) & A_BUTTON)) {
                core->prepared_recipe.utensil_mask ^= 1 << (seasoning + 7);
                core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
            }
            if (static_cast<u8>(GetHardwarePressedKeys(&core->state) & B_BUTTON)) {
                select_seasoning = 0;
                state = 1;
                core->music_player_2.Start(AUDIO_SFX_MENU_CANCEL);
            }
            break;
        }
        case 3: {
            char const * prompt = gText_Cooking_CompleteUtensilSelection;
            ClearUiStateLowFlags(core->ui, 4);
            SetUiWindowTextAtSpeedWithVariables(&core->ui,
                prompt, 0, nullptr);
            state = 4;
            break;
        }
        case 4: {
            bool confirmed = static_cast<u8>(GetHardwarePressedKeys(&core->state) & A_BUTTON)
                || static_cast<u8>(GetHardwarePressedKeys(&core->state) & B_BUTTON);
            if (confirmed) {
                core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
                result = 1;
                state = 5;
            }
            break;
        }
        case 5: {
            HardwareBlendObject * effect = blend.object;
            i16 step = 0x889;
            effect->blend.End(step, 1, 1);
            GetHardwareCommandList(&core->state)->Append(blend.object);
            state = 6;
            break;
        }
        case 6:
            if (!blend.IsQueued())
                finished = true;
            break;
        }
        RenderCookingCursorAndSeasoningNames(core, select_seasoning);
        RenderCookingSelectionMarkers(core, core->prepared_recipe.utensil_mask, 0, select_seasoning);
        core->Update();
    } while (!finished);
    core->selection_highlight_palette.Clear();
    core->label_palette.Clear();
    return result;
}

extern "C" i16 SelectCookingIngredients(CookingSceneCore * core)
{
    i32 result = 0;
    u32 state = 0;
    FixedStr<127> description;
#if !defined(BUGFIX) && (defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE))
    FixedStr<7> gift;
#endif
    EnableHardwareForcedBlank(core);
    core->page_arrow_palette.Reset();
    core->selection_highlight_palette.Reset();
    core->label_palette.Reset();
    InitializeCookingIngredientSelection(core);
    HardwareDisplayRegisterValue display_value;
    GetHardwareDisplayState(&core->state)->SetBlendControl(display_value = BLDCNT_TGT1_ALL);
    HardwareBlendOwner blend(new HardwareBlendObject(GetHardwareDisplayState(&core->state)));
    core->ingredient_page = 0;
    RefreshCookingIngredientPage(core);
    i32 column = 0;
    i32 row = 1;
    i32 cached_column = 0;
    i32 last_selection = -1;
    core->cursor_y = 200;
    HardwareBlendObject * fade = blend.object;
    i16 fade_step = 0x889;
    fade->blend.Begin(fade_step, 1, 1);
    GetHardwareCommandList(&core->state)->Append(blend.object);
    core->dialogue_phase = 2;
    bool finished = false;
    do {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        // The Thumb switch dispatches on the state in r0.
        register u32 current_state asm("r0") = state;
        asm("" : "+l"(current_state));
        switch (current_state) {
        case 0:
            if (!blend.IsQueued())
                state = 1;
            break;
        case 1: {
            bool selectable = false;
            do {
                bool shoulder = HardwareKeySnapshot::ShoulderBits(GetHardwareRepeatedKeys(&core->state), L_BUTTON)
                    || HardwareKeySnapshot::ShoulderBits(GetHardwareRepeatedKeys(&core->state), R_BUTTON);
                if (shoulder) {
                    column = column > 3 ? 0 : 4;
                    row = 1;
                    core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
                } else if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_RIGHT)) {
                    i32 next;
                    if (column < 7) {
                        next = column;
                        ++next;
                    } else
                        next = 0;
                    column = next;
                    cached_column = column;
                    core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
                } else if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_LEFT)) {
                    i32 next;
                    if (column > 0) {
                        next = column;
                        --next;
                    } else
                        next = 7;
                    column = next;
                    cached_column = column;
                    core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
                } else if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_DOWN)) {
                    ++row;
                    if (row > 2) {
                        row = 0;
                        if (column > 3) {
                            // A non-wrapping step stores the page before the common assignment.
                            i32 next_page;
                            if (core->ingredient_page < 8) {
                                next_page = core->ingredient_page + 1;
                                core->ingredient_page = next_page;
                            } else {
                                next_page = 0;
                            }
                            core->ingredient_page = next_page;
                            RefreshCookingIngredientPage(core);
                            if (core->ingredient_page == 0) {
                                cached_column = column;
                                column = 4;
                            }
                        }
                    } else if (core->ingredient_page == 0 && row == 1) {
                        i32 capacity = core->rucksack_capacity;
                        column = cached_column;
                        if (capacity <= 3 && capacity <= cached_column - 4)
                            column = capacity + 3;
                    }
                    core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
                } else if (static_cast<u8>(GetHardwareRepeatedKeys(&core->state) & DPAD_UP)) {
                    --row;
                    if (row < 0) {
                        row = 2;
                        if (column > 3) {
                            // A non-wrapping step stores the page before the common assignment.
                            i32 next_page;
                            if (core->ingredient_page != 0) {
                                next_page = core->ingredient_page - 1;
                                core->ingredient_page = next_page;
                            } else {
                                next_page = 8;
                            }
                            core->ingredient_page = next_page;
                            RefreshCookingIngredientPage(core);
                            if (core->ingredient_page == 0) {
                                i32 capacity = core->rucksack_capacity;
                                column = cached_column;
                                if (capacity <= 3 && capacity <= cached_column - 4)
                                    column = capacity + 3;
                            } else {
                                column = cached_column;
                            }
                        }
                    } else if (column > 3 && core->ingredient_page == 0 && row == 0) {
                        cached_column = column;
                        column = 4;
                    }
                    core->music_player_2.Start(AUDIO_SFX_MENU_CURSOR);
                }
                if ((core->selectable_rows[row] >> (7 - column)) & 1)
                    selectable = true;
            } while (!selectable);

            i32 grid = row != 0 ? (row - 1) * 4 + (column & 3) + 1 : 0;
            core->cursor_x = 120 * ((column & 4) >> 2) + gMenuGridPositions[grid].x;
            core->cursor_y = gMenuGridPositions[grid].y;
            i32 selection = core->ingredient_page * 8 + row * 3 + column;
            if (last_selection != selection) {
                last_selection = selection;
                char const * text;
                if (row != 0) {
                    RucksackItem item;
                    if (column > 3)
                        ReadCookingIngredient(core, item, core->ingredient_page, grid - 1);
                    else
                        item = core->ingredients[grid - 1];
                    u32 empty = item.IsEmpty();
                    if (!empty) {
                        if (item.IsWrapped()) {
#if !defined(BUGFIX) && (defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE))
                            u32 gift_length = strlen(gText_Cooking_WrappedGiftDescription);
                            if (gift_length > 7)
                                gift_length = 7;
                            memcpy(&gift[0], gText_Cooking_WrappedGiftDescription, gift_length);
                            gift[gift_length] = empty;
#endif
                            if (item.GetKind() == RucksackItem::KIND_FOOD) {
                                text = item.GetFood().GetName();
                                u32 name_length = strlen(text);
                                if (name_length > 127)
                                    name_length = 127;
                                memcpy(&description[0], text, name_length);
                                description[name_length] = empty;
                            } else {
                                text = item.GetArticle().GetName();
                                u32 name_length = strlen(text);
                                if (name_length > 127)
                                    name_length = 127;
                                memcpy(&description[0], text, name_length);
                                description[name_length] = empty;
                            }
#if defined(REGION_JP) || defined(BUGFIX)
                            description += gText_Cooking_WrappedGiftDescription;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                            gift += description;
#endif
                            text = description;
                        } else if (item.GetKind() == RucksackItem::KIND_FOOD) {
                            text = item.GetFood().GetDesc();
                        } else {
                            text = item.GetArticle().GetDesc();
                        }
                    } else {
                        text = nullptr;
                    }
                    // Share the header and empty-cell clear path without keeping text live across rows.
                    if (text == nullptr)
                        goto clear_description;

                    ClearUiStateLowFlags(core->ui, 4);
                    SetUiWindowTextAtSpeedWithVariables(&core->ui, text, 0, nullptr);
                } else {
clear_description:
                    SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
                }
            }

            if (static_cast<u8>(GetHardwarePressedKeys(&core->state)) & A_BUTTON) {
                if (row != 0) {
                    i32 slot = (row - 1) * 4 + (column & 3);
                    if (column > 3) {
                        RucksackItem item;
                        ReadCookingIngredient(core, item, core->ingredient_page, slot);
                        if (((core->ingredient_slot_masks[core->ingredient_page] >> slot) & 1) == 0) {
                            i32 empty_slot;
                            for (empty_slot = 0; empty_slot < 8; ++empty_slot) {
                                if (core->ingredients[empty_slot].IsEmpty())
                                    break;
                            }
                            if (empty_slot < 8) {
                                if (!item.IsEmpty()) {
                                    if (!item.IsWrapped()) {
                                        u16 icon;
                                        if (item.GetKind() == RucksackItem::KIND_FOOD) {
                                            icon = item.GetFood().GetIconId();
                                            core->ingredients[empty_slot] = item;
                                            core->left_panel->SetCellIcon(empty_slot,
                                                gCommonIndexedResourceArchive,
                                                icon, 1);
                                            SelectMatchingCookingIngredients(core, item);
                                            core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                                        } else if (item.GetArticle().CanBeDiscarded()) {
                                            icon = item.GetArticle().GetIconId();
                                            core->ingredients[empty_slot] = item;
                                            core->left_panel->SetCellIcon(empty_slot,
                                                gCommonIndexedResourceArchive,
                                                icon, 1);
                                            SelectMatchingCookingIngredients(core, item);
                                            core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                                        } else {
                                            core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                                        }
                                    } else {
                                        core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                                    }
                                } else {
                                    core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                                }
                            } else {
                                core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                            }
                        } else {
                            DeselectMatchingCookingIngredients(core, item);
                            core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                        }
                    } else if (!core->ingredients[slot].IsEmpty()) {
                        DeselectMatchingCookingIngredients(core, core->ingredients[slot]);
                        SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
                        core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                    } else {
                        core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                    }
                } else {
                    core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                }
            } else if (static_cast<u8>(GetHardwarePressedKeys(&core->state)) & B_BUTTON) {
                result = 2;
                state = 3;
                SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
                core->music_player_2.Start(AUDIO_SFX_MENU_CANCEL);
            } else if (static_cast<u8>(GetHardwarePressedKeys(&core->state)) & START_BUTTON) {
                i32 count = 0;
                core->available_ingredients_mask = 0;
                for (i32 i = 0; i < 8; ++i) {
                    if (!core->ingredients[i].IsEmpty()) {
                        if (core->ingredients[i].GetKind() == RucksackItem::KIND_FOOD)
                            core->prepared_recipe.ingredients[count] = core->ingredients[i].GetFood().GetId() + 1;
                        else
                            core->prepared_recipe.ingredients[count] =
                                core->ingredients[i].GetArticle().GetId() + ITEM_FOOD_NONE + 1;
                        core->available_ingredients_mask |= 1 << count;
                        ++count;
                    }
                }
                if (count != 0) {
                    for (; count < 8; ++count)
                        core->prepared_recipe.ingredients[count] = 0;
                    SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
                    result = 1;
                    state = 3;
                    core->music_player_2.Start(AUDIO_SFX_MENU_CONFIRM);
                } else {
                    core->dialogue_id = 10;
                    core->dialogue_phase = 0;
                    core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                    state = 2;
                }
            }
            break;
        }
        case 2:
            if (core->dialogue_phase == 2) {
                last_selection = -1;
                state = 1;
            }
            break;
        case 3: {
            HardwareBlendObject * closing = blend.object;
            i16 step = 0x889;
            closing->blend.End(step, 1, 1);
            GetHardwareCommandList(&core->state)->Append(blend.object);
            state = 4;
            break;
        }
        case 4:
            if (!blend.IsQueued())
                finished = true;
            break;
        }
        RenderCookingIngredientSelection(core);
        core->Update();
        UpdateCookingDialogue(core);
    } while (!finished);
    core->page_arrow_palette.Clear();
    core->selection_highlight_palette.Clear();
    core->label_palette.Clear();
    return result;
}

extern "C" void RefreshCookingIngredientPage(CookingSceneCore * core)
{
    i32 count = 8;
    RucksackItem item;
    if (core->ingredient_page == 0)
        count = core->rucksack_capacity;
    for (i32 index = 0; index < count; ++index) {
        u8 quantity = ReadCookingIngredient(core, item, core->ingredient_page, index);
        if (!item.IsEmpty()) {
            u16 icon;
            if (item.IsWrapped())
                icon = GAME_MENU_ICON_WRAPPED_ITEM;
            else if (item.GetKind() == RucksackItem::KIND_FOOD)
                icon = item.GetFood().GetIconId();
            else
                icon = item.GetArticle().GetIconId();
            core->right_panel->SetCellIcon(index,
                gCommonIndexedResourceArchive,
                icon, quantity);
        } else {
            core->right_panel->ClearCellIcon(index);
        }
    }
    if (count < 8) {
        i32 index = count;
        do {
            core->right_panel->ClearCellIcon(index);
        } while (++index < 8);
    }

    u32 capacity = core->ingredient_page == 0 ? static_cast<u16>(core->rucksack_capacity) : 8;
    i32 slots = capacity;
    u16 header_tile = core->ingredient_page == 0 ? 0x101C : 3;
    // Menu selection zero is the header; cell selections are numbered 1..8.
    for (i32 selection = 0; selection < slots;) {
        ++selection;
        MenuGridPosition const * grid = gMenuGridTilePositions;
        MenuGridPosition const & cell = grid[selection];
        u8 x = cell.x + 15;
        u32 y = cell.y;
        u32 tile = 0x101C;
        u32 origin = offsetof(CookingSceneCore, tilemap);
        u32 next = (x + 1) * sizeof(u16);
        u16 * right = reinterpret_cast<u16 *>(
            y * sizeof(core->tilemap[0]) + (next + origin) + reinterpret_cast<uptr>(core));
        u16 * left = reinterpret_cast<u16 *>(
            y * sizeof(core->tilemap[0]) + (x * sizeof(u16) + origin) + reinterpret_cast<uptr>(core));
        for (i32 row = 1; row >= 0; --row) {
            *left = tile;
            *right = tile;
            right += 32;
            left += 32;
        }
        // The zero high half keeps the grid base live across both tile rows in agbcp.
        selection += static_cast<u16>(reinterpret_cast<uptr>(grid) + selection) >> 16;
    }
    if (static_cast<u32>(slots) < 8) {
        for (i32 selection = slots; selection < 8;) {
            ++selection;
            MenuGridPosition const * grid = gMenuGridTilePositions;
            MenuGridPosition const & cell = grid[selection];
            u8 x = cell.x + 15;
            u32 y = cell.y;
            u32 tile = 3;
            u32 origin = offsetof(CookingSceneCore, tilemap);
            u32 next = (x + 1) * sizeof(u16);
            u16 * right = reinterpret_cast<u16 *>(
                y * sizeof(core->tilemap[0]) + (next + origin) + reinterpret_cast<uptr>(core));
            u16 * left = reinterpret_cast<u16 *>(
                y * sizeof(core->tilemap[0]) + (x * sizeof(u16) + origin) + reinterpret_cast<uptr>(core));
            for (i32 row = 1; row >= 0; --row) {
                *left = tile;
                *right = tile;
                right += 32;
                left += 32;
            }
            // The zero high half keeps the grid base live across both tile rows in agbcp.
            selection += static_cast<u16>(reinterpret_cast<uptr>(grid) + selection) >> 16;
        }
    }
    i32 row = 0;
    u16 * header = &core->tilemap[1][17];
    do {
        header[0] = header_tile;
        header[1] = header_tile;
        header += 32;
        // Preserve the ascending row counter in the Thumb loop.
        asm("" : : "l"(row));
    } while (++row < 2);
    QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
        core->tilemap, reinterpret_cast<void *>(VRAM + 0xF800), 0x300);
    core->page_glyphs[0] = core->ingredient_page;
    core->page_glyphs[1] = 0x0D; // Page separator
    core->page_glyphs[2] = 8;
    core->selectable_rows[0] = 0;
    core->selectable_rows[1] = 0xFF;
    core->selectable_rows[2] = 0xFF;
    if (core->ingredient_page == 0) {
        core->selectable_rows[0] = 8;
        switch (core->rucksack_capacity) {
        case 2:
            core->selectable_rows[1] = 0xFC;
            // Fall through to disable the second row as well.
        case 4:
            core->selectable_rows[2] = 0xF0;
        }
    }
}

extern "C" u8 ReadCookingIngredient(CookingSceneCore * core, RucksackItem & output, i32 page, i32 slot)
{
    u8 quantity = 0;
    if (page == 0) {
        if (slot < static_cast<i32>(core->rucksack_capacity)) {
            output = core->image->farmer.rucksack.GetItemAt(slot);
            quantity = 1;
        } else {
            output = RucksackItem();
        }
    } else {
        FoodStack stack = *core->image->farm.farm_house.GetFridge()->GetFoodStackAt((page - 1) * 8 + slot);
        if (!stack.IsEmpty()) {
            output = RucksackItem(stack.GetFood());
            quantity = stack.GetAmount();
        } else {
            output = RucksackItem();
        }
    }
    return quantity;
}

extern "C" i16 SelectMatchingCookingIngredients(CookingSceneCore * core, RucksackItem const & match)
{
    RucksackItem item;
    i16 first = -1;
    RucksackItem::Kind kind = match.GetKind();
    i32 item_id;
    if (kind == RucksackItem::KIND_FOOD)
        item_id = match.GetFood().GetId();
    else
        item_id = match.GetArticle().GetId();

    for (i32 slot = 0; slot < 8; ++slot) {
        ReadCookingIngredient(core, item, 0, slot);
        if (!item.IsEmpty() && item.GetKind() == kind) {
            i32 id;
            if (kind == RucksackItem::KIND_FOOD)
                id = item.GetFood().GetId();
            else
                id = item.GetArticle().GetId();
            if (id == item_id) {
                core->ingredient_slot_masks[0] |= 1 << slot;
                first = first == -1 ? slot : first;
            }
        }
    }
    if (kind == RucksackItem::KIND_FOOD) {
        for (i32 slot = 8; slot < 72; ++slot) {
            i32 page = slot / 8;
            i32 column = slot - page * 8;
            ReadCookingIngredient(core, item, page, column);
            if (!item.IsEmpty() && item_id == item.GetFood().GetId()) {
                core->ingredient_slot_masks[page] |= 1 << column;
                first = first == -1 ? slot : first;
            }
        }
    }
    return first;
}

extern "C" void DeselectMatchingCookingIngredients(CookingSceneCore * core, RucksackItem const & match)
{
    RucksackItem item;
    RucksackItem::Kind kind = match.GetKind();
    i32 item_id;
    if (kind == RucksackItem::KIND_FOOD)
        item_id = match.GetFood().GetId();
    else
        item_id = match.GetArticle().GetId();

    for (i32 slot = 0; slot < 8; ++slot) {
        ReadCookingIngredient(core, item, 0, slot);
        if (!item.IsEmpty() && item.GetKind() == kind) {
            i32 id;
            if (kind == RucksackItem::KIND_FOOD)
                id = item.GetFood().GetId();
            else
                id = item.GetArticle().GetId();
            if (id == item_id)
                core->ingredient_slot_masks[0] &= ~(1 << slot);
        }
    }
    if (kind == RucksackItem::KIND_FOOD) {
        for (i32 slot = 8; slot < 72; ++slot) {
            i32 page = slot / 8;
            i32 column = slot - page * 8;
            ReadCookingIngredient(core, item, page, column);
            if (!item.IsEmpty() && item_id == item.GetFood().GetId())
                core->ingredient_slot_masks[page] &= ~(1 << column);
        }
    }
    for (i32 slot = 0; slot < 8; ++slot) {
        item = core->ingredients[slot];
        if (!item.IsEmpty() && item.GetKind() == kind) {
            i32 id;
            if (kind == RucksackItem::KIND_FOOD)
                id = item.GetFood().GetId();
            else
                id = item.GetArticle().GetId();
            if (id == item_id) {
                core->ingredients[slot] = RucksackItem();
                ClearMenuGridCellIcon(core->left_panel.value, slot);
            }
        }
    }
}

extern "C" void InitializeCookingRecipePanels(CookingSceneCore *, CookingRecipeRecord const &);
extern "C" i16 ExecuteCookingRecipe(CookingSceneCore *);
extern "C" void RenderCookingSelectionMarkers(CookingSceneCore *, u16 utensils,
    u16 ingredients, u8 show_seasonings);
extern "C" void UpdateCookingDialogue(CookingSceneCore *);

extern "C" i16 ConfirmAndCookRecipe(CookingSceneCore * core)
{
    enum Phase {
        RevealPreview,
        ChooseRecipe,
        HidePreview,
        WaitForPreviewToClose,
        WaitForCooking,
        RevealResult,
        WaitForResultDialogue,
        HideResult,
        WaitForResultToClose,
    };
    enum {
        FadeStep = 0x889,
        CookingFrames = 120,
        CookingSound = 0xad,
    };
    i32 result = 0;
    i8 phase = RevealPreview;
    bool draw_markers = true;
    i16 frames = 0;

    EnableHardwareForcedBlank(core);
    core->selection_highlight_palette.Reset();
    InitializeCookingRecipePanels(core, core->prepared_recipe);
    {
        HardwareDisplayRegisterValue display_value;
        GetHardwareDisplayState(&core->state)->SetBlendControl(display_value = BLDCNT_TGT1_ALL);
    }
    HardwareBlendOwner blend(new HardwareBlendObject(GetHardwareDisplayState(&core->state)));
    blend.Begin(FadeStep, 1, 1);
    GetHardwareCommandList(&core->state)->Append(blend.object);
    core->dialogue_phase = 2;

    bool finished = false;
    do {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        switch (phase) {
        case RevealPreview:
            if (!blend.IsQueued()) {
                core->dialogue_id = 2;
                core->dialogue_phase = 0;
                phase = ChooseRecipe;
            }
            break;
        case ChooseRecipe:
            if (core->dialogue_phase == 2) {
                i32 choice = static_cast<i8>(core->dialogue_choice);
                if (choice == 0) {
                    phase = HidePreview;
                } else if (choice >= 0) {
                    if (choice <= 2) {
                        result = choice;
                        phase = HideResult;
                    }
                }
                SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
            }
            break;
        case HidePreview:
            {
                HardwareBlendObject * command = blend.object;
                i16 step = FadeStep;
                EndHardwareBlend(&command->blend, step, 2, 1);
            }
            GetHardwareCommandList(&core->state)->Append(blend.object);
            phase = WaitForPreviewToClose;
            break;
        case WaitForPreviewToClose:
            if (!blend.IsQueued()) {
                core->music_player_2.Start(CookingSound);
                frames = CookingFrames;
                phase = WaitForCooking;
            }
            break;
        case WaitForCooking:
            if (--frames < 0) {
                GetHardwareDisplayState(&core->state)->SetDisplayFlags(DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON);
                core->right_panel = static_cast<GameMenuSpritePanel *>(nullptr);
                core->left_panel = static_cast<GameMenuTilemapPanel *>(nullptr);
                static_cast<volatile u16 &>(BG_PLTT_BANKS[0][0]) = 0;
                draw_markers = false;
                {
                    HardwareBlendObject * command = blend.object;
                    i16 step = FadeStep;
                    BeginHardwareBlend(&command->blend, step, 2, 1);
                }
                GetHardwareCommandList(&core->state)->Append(blend.object);
                phase = RevealResult;
            }
            break;
        case RevealResult:
            if (!blend.IsQueued()) {
                i16 outcome = ExecuteCookingRecipe(core);
                result = outcome != 3 ? 3 : 4;
                phase = WaitForResultDialogue;
            }
            break;
        case WaitForResultDialogue:
            if (core->dialogue_phase == 2) {
                SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
                phase = HideResult;
            }
            break;
        case HideResult:
            {
                HardwareBlendObject * command = blend.object;
                i16 step = FadeStep;
                EndHardwareBlend(&command->blend, step, 1, 1);
            }
            GetHardwareCommandList(&core->state)->Append(blend.object);
            phase = WaitForResultToClose;
            break;
        case WaitForResultToClose:
            if (!blend.IsQueued())
                finished = true;
            break;
        }

        if (draw_markers)
            RenderCookingSelectionMarkers(core, core->prepared_recipe.utensil_mask,
                core->available_ingredients_mask, 0);
        core->Update();
        UpdateCookingDialogue(core);
    } while (!finished);

    core->selection_highlight_palette.Clear();
    return result;
}

extern "C" i16 ExecuteCookingRecipe(CookingSceneCore * core)
{
    CookingRecipeEvaluation evaluation;
    core->prepared_recipe.recipe_id = EvaluateCookingRecipeWithFallback(core, core->prepared_recipe, evaluation);
    Fridge * fridge = core->image->farm.farm_house.GetFridge();
    for (i32 index = 0; index < 8; ++index) {
        RucksackItem const & ingredient = core->ingredients[index];
        if (!ingredient.IsEmpty()) {
            i16 slot = SelectMatchingCookingIngredients(core, ingredient);
            if (slot != -1) {
                if (slot <= 7)
                    core->image->farmer.rucksack.GetItemAt(slot) = RucksackItem();
                else
                    fridge->GetFoodStackAt(slot - 8)->SubtractAmount(1);
            }
        }
    }
    if (core->prepared_recipe.recipe_id <= ITEM_FOOD_NONE) {
        Food food(core->prepared_recipe.recipe_id - 1);
        food.AddBonuses(evaluation.stamina_bonus, evaluation.fatigue_bonus);
        SetHeldFood(&core->image->farmer.held_item, food);
    } else {
        Article article(core->prepared_recipe.recipe_id - ITEM_FOOD_NONE - 1);
        SetHeldArticle(&core->image->farmer.held_item, article);
    }
    i16 result = RecordCookingResult(core, evaluation);
    if (result != 0)
        core->text_variables.item_code = core->prepared_recipe.recipe_id;
    switch (result) {
    case 0: core->dialogue_id = 3; break;
    case 1: core->dialogue_id = 4; break;
    case 2: core->dialogue_id = 5; break;
    case 3: core->dialogue_id = 6; break;
    }
    core->dialogue_phase = 0;
    return result;
}

extern "C" u16 EvaluateCookingRecipeWithFallback(CookingSceneCore const *,
    CookingRecipeRecord const & recipe, CookingRecipeEvaluation & result)
{
    result = EvaluateCookingRecipe(recipe);
    if (result.recipe_id == 0) {
        result.stamina_bonus = 0;
        result.fatigue_bonus = 0;
        typedef CookingRecipeInventoryMaskEntry Entry;
        i32 row = 0;
        Entry const (&rules)[ARRAY_COUNT(gCookingRecipeInventoryMaskEntries)] =
            gCookingRecipeInventoryMaskEntries;
        // Advance both halfword columns within the interleaved rule table.
        u8 const * table = reinterpret_cast<u8 const *>(&rules);
        u16 utensil_mask = result.utensil_mask;
        u8 const * value = table + offsetof(Entry, selected_value);
        u8 const * mask = table + offsetof(Entry, required_mask);
        do {
            if (*reinterpret_cast<u16 const *>(mask) & utensil_mask) {
                result.recipe_id = *reinterpret_cast<u16 const *>(value);
                break;
            }
            value += sizeof(Entry);
            mask += sizeof(Entry);
            ++row;
        } while (row < static_cast<i32>(ARRAY_COUNT(gCookingRecipeInventoryMaskEntries)) - 1);

        if (result.recipe_id == 0)
            result.recipe_id = rules[ARRAY_COUNT(rules) - 1].selected_value;
    }
    return result.recipe_id;
}

extern "C" i16 RecordCookingResult(CookingSceneCore * core, CookingRecipeEvaluation const & evaluation)
{
    if (static_cast<u16>(evaluation.recipe_id - (ITEM_FOOD_FAILED_DISH + 1)) <=
        ITEM_FOOD_FAILED_NOODLES - ITEM_FOOD_FAILED_DISH) {
        if (core->image->cooking_recipes.RecordFailedDish(evaluation.recipe_id))
            ++core->image->event_state.gamecube_link_lou_or_ruby_reward_dialogues_pending;
        return 0;
    }

    for (i32 index = 0; index < core->recipe_count; ++index) {
        core->image->cooking_recipes.CopyRecipe(&core->stored_recipe, index);
        if (core->prepared_recipe.recipe_id == core->stored_recipe.recipe_id) {
            if (core->stored_recipe.learned)
                break;

            core->image->cooking_recipes.LearnRecipe(&core->prepared_recipe);
            switch (evaluation.recipe_id) {
            case ITEM_FOOD_MAYONNAISE_L + 1:
            case ITEM_FOOD_MISO_SOUP + 1:
            case ITEM_FOOD_GRAPE_JAM + 1:
            case ITEM_FOOD_CHOCOLATE_COOKIES + 1:
                ++core->image->event_state.gamecube_link_lou_or_ruby_reward_dialogues_pending;
                break;
            }
            return 1;
        }
    }

    CookingRecipeEvaluation stored_result;
    bool different_recipe = false;
    CookingRecipeRecord remaining = core->stored_recipe;
    CookingRecipeRecord const & prepared = core->prepared_recipe;
    for (i32 index = 0; index < 8; ++index) {
        u32 ingredient;
        // Keep the empty-slot scan and ingredient comparison on distinct cursors.
        THUMB_REGISTER_SCOPE(1, ingredient = core->prepared_recipe.ingredients[index]);
        if (ingredient != 0) {
            i32 stored_index = 0;
            for (; stored_index < 8; ++stored_index) {
                if (prepared.ingredients[index] == remaining.ingredients[stored_index]) {
                    remaining.ingredients[stored_index] = 0;
                    break;
                }
            }
            if (stored_index == 8) {
                different_recipe = true;
                break;
            }
        }
    }
    for (i32 index = 0; index < 8; ++index) {
        if (remaining.ingredients[index] != 0) {
            different_recipe = true;
            break;
        }
    }
    if (core->prepared_recipe.utensil_mask != core->stored_recipe.utensil_mask)
        different_recipe = true;
    if (!different_recipe)
        return 2;

    EvaluateCookingRecipeWithFallback(core, core->stored_recipe, stored_result);
    i32 stamina_difference;
    // Keep the two bonus differences in separate Thumb registers.
    THUMB_REGISTER_SCOPE(1, stamina_difference = evaluation.stamina_bonus - stored_result.stamina_bonus);
    i32 fatigue_difference = evaluation.fatigue_bonus - stored_result.fatigue_bonus;
    u8 stamina_description;
    // Both high halves are zero. The folded branch weights the two live deltas
    // for agbcp without changing either bonus or emitting any additions.
    u32 fatigue_description = static_cast<u16>(fatigue_difference) >> 16;
    if (static_cast<u16>(stamina_difference) >> 16) {
        fatigue_difference += stamina_difference;
        fatigue_difference += stamina_difference;
        fatigue_difference += stamina_difference;
        fatigue_difference += stamina_difference;
        stamina_description = fatigue_description;
    } else if (stamina_difference <= -11) {
        stamina_description = fatigue_description;
    }
    else if (stamina_difference <= -6)
        stamina_description = 1;
    else if (stamina_difference <= -2)
        stamina_description = 2;
    else if (stamina_difference == -1)
        stamina_description = 3;
    else if (stamina_difference == 0)
        stamina_description = 4;
    else if (stamina_difference == 1)
        stamina_description = 5;
    else if (stamina_difference <= 5)
        stamina_description = 6;
    else if (stamina_difference <= 10)
        stamina_description = 7;
    else
        stamina_description = 8;

    if (fatigue_difference <= -11) {
        fatigue_description = 17;
        if (stamina_description == 8)
            fatigue_description = 16;
    } else if (fatigue_difference <= -6) {
        fatigue_description = 15;
        if (stamina_description == 7)
            fatigue_description = 14;
    } else if (fatigue_difference <= -2) {
        fatigue_description = 13;
        if (stamina_description == 6)
            fatigue_description = 12;
    } else if (fatigue_difference == -1) {
        fatigue_description = 11;
        if (stamina_description == 5)
            fatigue_description = 10;
    } else if (fatigue_difference == 0) {
        fatigue_description = 9;
        if (stamina_description == 4)
            fatigue_description = 8;
    } else if (fatigue_difference == 1) {
        fatigue_description = 7;
        if (stamina_description == 3)
            fatigue_description = 6;
    } else if (fatigue_difference <= 5) {
        fatigue_description = 5;
        if (stamina_description == 2)
            fatigue_description = 4;
    } else if (fatigue_difference <= 10) {
        fatigue_description = 3;
        if (stamina_description == 1)
            fatigue_description = 2;
    } else {
        fatigue_description = stamina_description != 0;
    }
    core->text_variables.stamina_description = stamina_description;
    core->text_variables.fatigue_description = fatigue_description;
    return 3;
}

extern "C" void InitializeCookingRecipePanels(CookingSceneCore *, CookingRecipeRecord const &);
extern "C" void RenderCookingSelectionMarkers(CookingSceneCore *, u16 utensils, u16 ingredients, u8 show_seasonings);

extern "C" i16 ConfirmCookingRecipe(CookingSceneCore * core, u32 use_stored_recipe)
{
    i32 result = 0;
    i8 state = 0;
    EnableHardwareForcedBlank(core);
    core->selection_highlight_palette.Reset();
    if (use_stored_recipe == 0)
        InitializeCookingRecipePanels(core, core->prepared_recipe);
    else
        InitializeCookingRecipePanels(core, core->stored_recipe);
    HardwareDisplayRegisterValue display_value;
    GetHardwareDisplayState(&core->state)->SetBlendControl(display_value = BLDCNT_TGT1_ALL);
    HardwareBlendOwner blend(new HardwareBlendObject(GetHardwareDisplayState(&core->state)));
    blend.object->blend.Begin(0x889, 1, 1);
    GetHardwareCommandList(&core->state)->Append(blend.object);
    core->dialogue_phase = 2;
    bool finished = false;
    do {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        switch (state) {
        case 0:
            if (!blend.IsQueued()) {
                if (use_stored_recipe == 0)
                    core->dialogue_id = 8;
                else
                    core->dialogue_id = 9;
                core->dialogue_phase = 0;
                state = 1;
            }
            break;
        case 1:
            if (core->dialogue_phase == 2) {
                switch (static_cast<i8>(core->dialogue_choice)) {
                case 0:
                    core->image->cooking_recipes.LearnRecipe(&core->prepared_recipe);
                    result = -1;
                    state = 2;
                    break;
                case 1:
                    result = -1;
                    state = 2;
                    break;
                case 2:
                    result = 1;
                    state = 2;
                    break;
                }
            }
            break;
        case 2:
            SetUiWindowText(&core->ui, gText_Cooking_Recipe_PageBreak);
            blend.object->blend.End(0x889, 1, 1);
            GetHardwareCommandList(&core->state)->Append(blend.object);
            state = 3;
            break;
        case 3:
            if (!blend.IsQueued())
                finished = true;
            break;
        }
        if (use_stored_recipe == 0)
            RenderCookingSelectionMarkers(core, core->prepared_recipe.utensil_mask, core->available_ingredients_mask, 0);
        else
            RenderCookingSelectionMarkers(core, core->stored_recipe.utensil_mask, core->available_ingredients_mask, 0);
        core->Update();
        UpdateCookingDialogue(core);
    } while (!finished);
    core->selection_highlight_palette.Clear();
    return result;
}

extern "C" void UpdateCookingDialogue(CookingSceneCore * core)
{
    switch (core->ui_update_state) {
    case 0:
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
    default:
        break;
    case 3:
        if (core->dialogue_phase == 0) {
            core->dialogue_phase = 3;
        } else if (core->dialogue_phase == 5) {
            core->dialogue_phase = 2;
        } else if (core->dialogue_phase == 4) {
            u32 choice = core->ui.GetChoiceResult();
            core->dialogue_phase = 3;
            switch (core->dialogue_id) {
            case 0:
            case 1:
            case 2:
            case 8:
            case 9:
                if (choice == 1)
                    core->dialogue_choice = 0;
                else if (choice == 2)
                    core->dialogue_choice = 1;
                else if (choice == 3)
                    core->dialogue_choice = 2;
                core->dialogue_phase = 5;
                break;
            }
        } else if (core->dialogue_phase == 3) {
            core->dialogue_phase = 5;
            switch (core->dialogue_id) {
            case 0:
                SetUiWindowChoices(&core->ui, gText_Cooking_FollowRecipe,
                    gText_Cooking_ImproviseRecipe, gText_Cooking_MakeAnotherRecipe,
                    nullptr, nullptr, nullptr, nullptr);
                core->dialogue_phase = 4;
                break;
            case 1:
                SetUiWindowPromptChoices(&core->ui, gText_Cooking_NotEnoughIngredients,
#if defined(REGION_JP)
                    gText_Cooking_ImproviseRecipe,
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                    gText_Cooking_ImproviseRecipe_2,
#endif
                    gText_Cooking_MakeAnotherRecipe, nullptr, nullptr, nullptr);
                core->dialogue_phase = 4;
                break;
            case 2:
                SetUiWindowChoices(&core->ui, gText_Cooking_UseTheseIngredients,
                    gText_Cooking_RestartIngredients, gText_Cooking_RestartUtensils,
                    nullptr, nullptr, nullptr, nullptr);
                core->dialogue_phase = 4;
                break;
            case 3: {
                char const * text = gText_Cooking_ResultFailure;
                UiStateOwner & ui = core->ui;
                SetUiStateLowFlags(ui, 4);
                SetUiWindowTextWithVariables(&core->ui, text, &core->text_variables);
                break;
            }
            case 4: {
                char const * text = gText_Cooking_ResultSuccessNewRecipe;
                UiStateOwner & ui = core->ui;
                SetUiStateLowFlags(ui, 4);
                SetUiWindowTextWithVariables(&core->ui, text, &core->text_variables);
                break;
            }
            case 5: {
                char const * text = gText_Cooking_ResultSuccess;
                UiStateOwner & ui = core->ui;
                SetUiStateLowFlags(ui, 4);
                SetUiWindowTextWithVariables(&core->ui, text, &core->text_variables);
                break;
            }
            case 6: {
                char const * text = gText_Cooking_ResultSuccess;
                UiStateOwner & ui = core->ui;
                SetUiStateLowFlags(ui, 4);
                SetUiWindowTextWithVariables(&core->ui, text, &core->text_variables);
                core->dialogue_phase = 3;
                core->dialogue_id = 7;
                break;
            }
            case 7: {
                char const * text = gText_Cooking_ResultComparison;
                UiStateOwner & ui = core->ui;
                SetUiStateLowFlags(ui, 4);
                SetUiWindowTextWithVariables(&core->ui, text, &core->text_variables);
                break;
            }
            case 8:
                SetUiWindowChoices(&core->ui, gText_Cooking_Recipe_MakeThis,
                    gText_Cooking_Recipe_LeaveAsIs,
                    gText_Cooking_Recipe_ViewCurrent, nullptr, nullptr, nullptr, nullptr);
                core->dialogue_phase = 4;
                break;
            case 9:
                SetUiWindowChoices(&core->ui, gText_Cooking_Recipe_Rewrite,
#if defined(REGION_JP)
                    gText_Cooking_Recipe_LeaveAsIs_2,
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                    gText_Cooking_Recipe_LeaveAsIs,
#endif
                    gText_Cooking_Recipe_ViewNew, nullptr, nullptr, nullptr, nullptr);
                core->dialogue_phase = 4;
                break;
            case 10: {
                char const * text = gText_Cooking_Recipe_IngredientsRequired;
                UiStateOwner & ui = core->ui;
                ClearUiStateLowFlags(ui, 4);
                SetUiWindowTextAtSpeedWithVariables(&core->ui,
                    text, 0, nullptr);
                break;
            }
            }
        }
        break;
    }
}

asm_unified(
    ".text\n"
#if defined(REGION_JP)

    "thumb_func_start InitializeCookingRecipeBookDisplay\n"
    "InitializeCookingRecipeBookDisplay:\n"
    "    push {r4, r5, r6, r7, lr}\n"
    "    mov r7, sl\n"
    "    mov r6, sb\n"
    "    mov r5, r8\n"
    "    push {r5, r6, r7}\n"
    "    sub sp, #0xf8\n"
    "    mov sl, r0\n"
    "    bl GetHardwareDisplayState\n"
    "    add r1, sp, #0xc\n"
    "    movs r4, #0\n"
    "    strh r4, [r1]\n"
    "    strh r4, [r0, #0x14]\n"
    "    mov r0, sl\n"
    "    bl GetHardwareDisplayState\n"
    "    add r1, sp, #0xc\n"
    "    strh r4, [r1]\n"
    "    strh r4, [r0, #0x16]\n"
    "    mov r0, sl\n"
    "    bl GetHardwareDisplayState\n"
    "    add r1, sp, #0xc\n"
    "    strh r4, [r1]\n"
    "    strh r4, [r0, #0x18]\n"
    "    mov r0, sl\n"
    "    bl GetHardwareDisplayState\n"
    "    add r1, sp, #0xc\n"
    "    strh r4, [r1]\n"
    "    strh r4, [r0, #0x1a]\n"
    "    mov r0, sl\n"
    "    bl GetHardwareDisplayState\n"
    "    add r1, sp, #0xc\n"
    "    strh r4, [r1]\n"
    "    strh r4, [r0, #0x1c]\n"
    "    mov r0, sl\n"
    "    bl GetHardwareDisplayState\n"
    "    add r1, sp, #0xc\n"
    "    strh r4, [r1]\n"
    "    strh r4, [r0, #0x1e]\n"
    "    movs r7, #0xc0\n"
    "    lsls r7, r7, #0x13\n"
    "    movs r2, #0x80\n"
    "    lsls r2, r2, #8\n"
    "    movs r0, #0\n"
    "    adds r1, r7, #0\n"
    "    bl FillHardwareDma3\n"
    "    movs r6, #1\n"
    "    rsbs r6, r6, #0\n"
    "    ldr r0, .Lraw_code_0803EE94_110163_14\n"
    "    mov r8, r0\n"
    "    movs r4, #0x80\n"
    "    lsls r4, r4, #4\n"
    "    adds r0, r6, #0\n"
    "    mov r1, r8\n"
    "    adds r2, r4, #0\n"
    "    bl FillHardwareDma3\n"
    "    ldr r1, .Lraw_code_0803EE94_110164_2\n"
    "    mov sb, r1\n"
    "    adds r0, r6, #0\n"
    "    adds r2, r4, #0\n"
    "    bl FillHardwareDma3\n"
    "    ldr r1, .Lraw_code_0803EE94_110164_6\n"
    "    adds r0, r6, #0\n"
    "    adds r2, r4, #0\n"
    "    bl FillHardwareDma3\n"
    "    mov r0, sl\n"
    "    bl GetHardwareDisplayState\n"
    "    add r1, sp, #0xc\n"
    "    movs r3, #0xf2\n"
    "    lsls r3, r3, #5\n"
    "    adds r2, r3, #0\n"
    "    strh r2, [r1]\n"
    "    movs r5, #0\n"
    "    strh r2, [r0]\n"
    "    mov r0, sl\n"
    "    bl GetHardwareDisplayState\n"
    "    add r2, sp, #0xc\n"
    "    ldr r3, .Lraw_code_0803EE94_110164_10\n"
    "    adds r1, r3, #0\n"
    "    strh r1, [r2]\n"
    "    strh r1, [r0, #0xe]\n"
    "    mov r0, sl\n"
    "    bl GetHardwareDisplayState\n"
    "    add r2, sp, #0xc\n"
    "    ldr r3, .Lraw_code_0803EE94_110164_14\n"
    "    adds r1, r3, #0\n"
    "    strh r1, [r2]\n"
    "    strh r1, [r0, #0xc]\n"
    "    mov r0, sl\n"
    "    bl GetHardwareDisplayState\n"
    "    add r2, sp, #0xc\n"
    "    ldr r3, .Lraw_code_0803EE94_110165_2\n"
    "    adds r1, r3, #0\n"
    "    strh r1, [r2]\n"
    "    strh r1, [r0, #0xa]\n"
    "    ldr r0, .Lraw_code_0803EE94_110166_0\n"
    "    ldr r0, [r0]\n"
    "    ldr r1, .Lraw_code_0803EE94_110167_0\n"
    "    ldr r2, [r1]\n"
    "    adds r1, r7, #0\n"
    "    bl CopyHardwareDma3\n"
    "    ldr r0, .Lraw_code_0803EE94_110168_0\n"
    "    mov r1, r8\n"
    "    adds r2, r4, #0\n"
    "    bl FillHardwareDma3\n"
    "    movs r0, #3\n"
    "    str r0, [sp]\n"
    "    str r5, [sp, #4]\n"
    "    str r5, [sp, #8]\n"
    "    mov r0, sb\n"
    "    movs r1, #0\n"
    "    movs r2, #0\n"
    "    movs r3, #0x20\n"
    "    bl DrawUiTextWindowBorder\n"
    "    ldr r0, .Lraw_code_0803EE94_110169_0\n"
    "    ldr r0, [r0]\n"
    "    movs r1, #0xa0\n"
    "    lsls r1, r1, #0x13\n"
    "    movs r2, #0x20\n"
    "    bl CopyHardwareDma3\n"
    "    ldr r1, .Lraw_code_0803EE94_110170_0\n"
    "    movs r7, #0xf8\n"
    "    lsls r7, r7, #2\n"
    "    adds r0, r7, #0\n"
    "    strh r0, [r1]\n"
    "    ldr r0, .Lraw_code_0803EE94_110170_4\n"
    "    strh r5, [r0]\n"
    "    adds r1, #4\n"
    "    ldr r2, .Lraw_code_0803EE94_110170_8\n"
    "    adds r0, r2, #0\n"
    "    strh r0, [r1]\n"
    "    ldr r1, .Lraw_code_0803EE94_110171_0\n"
    "    add r1, sl\n"
    "    adds r0, r6, #0\n"
    "    adds r2, r4, #0\n"
    "    bl FillHardwareDma3\n"
    "    movs r5, #0x84\n"
    "    lsls r5, r5, #6\n"
    "    movs r1, #0\n"
    "    mov r3, sp\n"
    "    adds r3, #0x10\n"
    "    str r3, [sp, #0xe4]\n"
    "    mov r4, sp\n"
    "    adds r4, #0x18\n"
    "    str r4, [sp, #0xec]\n"
    "    mov r7, sp\n"
    "    adds r7, #0x20\n"
    "    str r7, [sp, #0xf0]\n"
    "    mov r0, sp\n"
    "    adds r0, #0x28\n"
    "    str r0, [sp, #0xf4]\n"
    "    add r2, sp, #0x30\n"
    "    mov sb, r2\n"
    "    movs r3, #0xae\n"
    "    lsls r3, r3, #1\n"
    "    add r3, sl\n"
    "    str r3, [sp, #0xe0]\n"
    "    mov r4, sl\n"
    "    adds r4, #0xc8\n"
    "    str r4, [sp, #0xe8]\n"
    "    ldr r7, .Lraw_code_0803EE94_110171_4\n"
    "    add r7, sl\n"
    "    mov r8, r7\n"
    ".Lraw_code_0803EE94_110099_14:\n"
    "    movs r4, #0\n"
    "    lsls r0, r1, #1\n"
    "    adds r6, r5, #0\n"
    "    adds r6, #0x28\n"
    "    adds r1, #1\n"
    "    mov ip, r1\n"
    "    adds r1, r0, #4\n"
    "    lsls r1, r1, #6\n"
    "    adds r0, #5\n"
    "    lsls r0, r0, #6\n"
    "    adds r3, r5, #0\n"
    "    adds r3, #0x14\n"
    "    mov r7, r8\n"
    "    adds r2, r0, r7\n"
    "    add r1, r8\n"
    ".Lraw_code_0803EE94_110101_12:\n"
    "    adds r0, r5, r4\n"
    "    strh r0, [r1]\n"
    "    strh r3, [r2]\n"
    "    adds r3, #1\n"
    "    adds r2, #2\n"
    "    adds r1, #2\n"
    "    adds r4, #1\n"
    "    cmp r4, #0x13\n"
    "    ble .Lraw_code_0803EE94_110101_12\n"
    "    lsls r0, r6, #0x10\n"
    "    lsrs r5, r0, #0x10\n"
    "    mov r1, ip\n"
    "    cmp r1, #7\n"
    "    ble .Lraw_code_0803EE94_110099_14\n"
    "    ldr r0, .Lraw_code_0803EE94_110171_0\n"
    "    add r0, sl\n"
    "    ldr r1, .Lraw_code_0803EE94_110164_6\n"
    "    movs r2, #0x80\n"
    "    lsls r2, r2, #4\n"
    "    bl CopyHardwareDma3\n"
    "    ldr r4, .Lraw_code_0803EE94_110172_0\n"
    "    movs r0, #0xc4\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sl\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjTileIndex\n"
    "    adds r1, r0, #0\n"
    "    lsls r1, r1, #5\n"
    "    ldr r7, .Lraw_code_0803EE94_110173_0\n"
    "    adds r1, r1, r7\n"
    "    movs r2, #0xe0\n"
    "    lsls r2, r2, #1\n"
    "    adds r0, r4, #0\n"
    "    bl CopyHardwareDma3\n"
    "    ldr r5, [sp, #0xe4]\n"
    "    movs r0, #0\n"
    "    str r0, [sp, #0x10]\n"
    "    strh r0, [r5, #4]\n"
    "    ldr r1, [sp, #0xec]\n"
    "    str r0, [sp, #0x18]\n"
    "    strh r0, [r1, #4]\n"
    "    ldr r6, [sp, #0xf0]\n"
    "    str r0, [sp, #0x20]\n"
    "    strh r0, [r6, #4]\n"
    "    str r0, [sp, #0x28]\n"
    "    ldr r1, [sp, #0xf4]\n"
    "    strh r0, [r1, #4]\n"
    "    movs r0, #0xac\n"
    "    lsls r0, r0, #1\n"
    "    add r0, sl\n"
    "    ldr r1, [r0]\n"
    "    ldr r3, [r1]\n"
    "    ldrh r2, [r0, #0xc]\n"
    "    lsls r2, r2, #2\n"
    "    ldr r4, [sp, #0xe0]\n"
    "    ldr r0, [r4]\n"
    "    adds r0, r0, r2\n"
    "    ldrh r2, [r0]\n"
    "    add r0, sp, #0x30\n"
    "    ldr r3, [r3, #0x10]\n"
    "    bl _call_via_r3\n"
    "    mov r4, sb\n"
    "    adds r0, r4, #0\n"
    "    adds r1, r4, #0\n"
    "    movs r2, #0x20\n"
    "    bl memcpy\n"
    "    ldm r4!, {r0, r1, r2}\n"
    "    stm r5!, {r0, r1, r2}\n"
    "    ldm r4!, {r0, r1, r3}\n"
    "    stm r5!, {r0, r1, r3}\n"
    "    ldm r4!, {r2, r3}\n"
    "    stm r5!, {r2, r3}\n"
    "    ldr r4, [sp, #0x20]\n"
    "    movs r0, #0xba\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sl\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    ldr r5, .Lraw_code_0803EE94_110173_4\n"
    "    adds r1, r0, r5\n"
    "    ldr r0, [sp, #0x20]\n"
    "    movs r2, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110119_4\n"
    "    ldrh r2, [r6, #4]\n"
    ".Lraw_code_0803EE94_110119_4:\n"
    "    adds r0, r4, #0\n"
    "    bl CopyHardwareDma3\n"
    "    mov r0, sb\n"
    "    ldr r1, [sp, #0xe8]\n"
    "    movs r2, #0\n"
    "    bl GetGroupData__C22IndexedResourceArchiveUi\n"
    "    ldr r1, [sp, #0xe4]\n"
    "    mov r0, sb\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r4}\n"
    "    stm r1!, {r2, r4}\n"
    "    ldr r4, [sp, #0x20]\n"
    "    movs r0, #0xbe\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sl\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    adds r1, r0, r5\n"
    "    ldr r0, [sp, #0x20]\n"
    "    movs r2, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110127_2\n"
    "    ldr r3, [sp, #0xf0]\n"
    "    ldrh r2, [r3, #4]\n"
    ".Lraw_code_0803EE94_110127_2:\n"
    "    adds r0, r4, #0\n"
    "    bl CopyHardwareDma3\n"
    "    ldr r4, [sp, #0x18]\n"
    "    movs r0, #0xbc\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sl\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjTileIndex\n"
    "    lsls r0, r0, #5\n"
    "    adds r1, r0, r7\n"
    "    ldr r0, [sp, #0x18]\n"
    "    movs r2, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110133_6\n"
    "    ldr r0, [sp, #0xec]\n"
    "    ldrh r2, [r0, #4]\n"
    ".Lraw_code_0803EE94_110133_6:\n"
    "    adds r0, r4, #0\n"
    "    bl CopyHardwareDma3\n"
    "    movs r0, #0xc0\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sl\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjTileIndex\n"
    "    adds r1, r0, #0\n"
    "    lsls r1, r1, #5\n"
    "    adds r1, r1, r7\n"
    "    movs r2, #0xe0\n"
    "    lsls r2, r2, #3\n"
    "    movs r0, #0\n"
    "    bl FillHardwareDma3\n"
    "    movs r1, #0\n"
    "    mov sb, r1\n"
    "    add r4, sp, #0xc\n"
    "    add r6, sp, #0xd4\n"
    "    ldr r2, .Lraw_code_0803EE94_110174_0\n"
    "    mov r8, r2\n"
    "    movs r7, #2\n"
    "    add r5, sp, #0xd8\n"
    "    mov r3, sp\n"
    "    adds r3, #0x54\n"
    "    str r3, [sp, #0xdc]\n"
    ".Lraw_code_0803EE94_110142_14:\n"
    "    mov r1, r8\n"
    "    ldrb r0, [r1]\n"
    "    strb r0, [r4]\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110152_0\n"
    "    ldrb r0, [r1, #1]\n"
    "    strb r0, [r4, #1]\n"
    "    strh r7, [r6]\n"
    "    strh r7, [r6, #2]\n"
    "    ldr r0, [r6]\n"
    "    add r1, sp, #0x54\n"
    "    movs r2, #0\n"
    "    bl Clear2DGfxBuffer\n"
    "    ldrb r0, [r4]\n"
    "    lsls r0, r0, #8\n"
    "    ldrb r1, [r4, #1]\n"
    "    orrs r1, r0\n"
    "    strh r7, [r5]\n"
    "    strh r7, [r5, #2]\n"
    "    ldr r0, [r5]\n"
    "    str r1, [sp]\n"
    "    movs r2, #0\n"
    "    str r2, [sp, #4]\n"
    "    movs r3, #1\n"
    "    str r3, [sp, #8]\n"
    "    add r1, sp, #0x54\n"
    "    movs r3, #0\n"
    "    bl DrawCharacterGlyphTo2DGfxBufferExt\n"
    "    movs r0, #0xc0\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sl\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjTileIndex\n"
    "    adds r1, r0, #0\n"
    "    mov r2, sb\n"
    "    lsls r0, r2, #2\n"
    "    adds r1, r1, r0\n"
    "    lsls r1, r1, #5\n"
    "    ldr r3, .Lraw_code_0803EE94_110173_0\n"
    "    adds r1, r1, r3\n"
    "    ldr r0, [sp, #0xdc]\n"
    "    movs r2, #0x80\n"
    "    bl CopyHardwareDma3\n"
    ".Lraw_code_0803EE94_110152_0:\n"
    "    movs r0, #2\n"
    "    add r8, r0\n"
    "    movs r1, #1\n"
    "    add sb, r1\n"
    "    mov r2, sb\n"
    "    cmp r2, #0xa\n"
    "    ble .Lraw_code_0803EE94_110142_14\n"
    "    movs r4, #0xc2\n"
    "    lsls r4, r4, #2\n"
    "    add r4, sl\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    ldr r3, .Lraw_code_0803EE94_110173_4\n"
    "    adds r0, r0, r3\n"
    "    movs r7, #0xf8\n"
    "    lsls r7, r7, #2\n"
    "    adds r1, r7, #0\n"
    "    strh r1, [r0]\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    ldr r1, .Lraw_code_0803EE94_110175_0\n"
    "    adds r0, r0, r1\n"
    "    movs r1, #0\n"
    "    strh r1, [r0]\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    ldr r2, .Lraw_code_0803EE94_110175_4\n"
    "    adds r0, r0, r2\n"
    "    ldr r3, .Lraw_code_0803EE94_110170_8\n"
    "    adds r1, r3, #0\n"
    "    strh r1, [r0]\n"
    "    add sp, #0xf8\n"
    "    pop {r3, r4, r5}\n"
    "    mov r8, r3\n"
    "    mov sb, r4\n"
    "    mov sl, r5\n"
    "    pop {r4, r5, r6, r7}\n"
    "    pop {r0}\n"
    "    bx r0\n"
    "    .align 2, 0\n"
    ".Lraw_code_0803EE94_110163_14: .word 0x0600E000\n"
    ".Lraw_code_0803EE94_110164_2: .word 0x0600F800\n"
    ".Lraw_code_0803EE94_110164_6: .word 0x0600F000\n"
    ".Lraw_code_0803EE94_110164_10: .word 0x00001C43\n"
    ".Lraw_code_0803EE94_110164_14: .word 0x00001F41\n"
    ".Lraw_code_0803EE94_110165_2: .word 0x00001E42\n"
    ".Lraw_code_0803EE94_110166_0: .word gUiSharedTiles\n"
    ".Lraw_code_0803EE94_110167_0: .word gUiSharedTileByteCount\n"
    ".Lraw_code_0803EE94_110168_0: .word 0x00030003\n"
    ".Lraw_code_0803EE94_110169_0: .word gUiSharedPalette\n"
    ".Lraw_code_0803EE94_110170_0: .word 0x05000040\n"
    ".Lraw_code_0803EE94_110170_4: .word 0x05000042\n"
    ".Lraw_code_0803EE94_110170_8: .word 0x00004218\n"
    ".Lraw_code_0803EE94_110171_0: .word 0x00002BD0\n"
    ".Lraw_code_0803EE94_110171_4: .word 0x00002BD4\n"
    ".Lraw_code_0803EE94_110172_0: .word gUiNumberGlyphTiles\n"
    ".Lraw_code_0803EE94_110173_0: .word 0x06010000\n"
    ".Lraw_code_0803EE94_110173_4: .word 0x05000200\n"
    ".Lraw_code_0803EE94_110174_0: .word gText_Cooking_Recipe_ListTitle\n"
    ".Lraw_code_0803EE94_110175_0: .word 0x05000202\n"
    ".Lraw_code_0803EE94_110175_4: .word 0x05000204\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)

    "\tthumb_func_start InitializeCookingRecipeBookDisplay\n"
    "InitializeCookingRecipeBookDisplay:\n"
    "\tpush {r4, r5, r6, r7, lr}\n"
    "\tmov r7, sl\n"
    "\tmov r6, sb\n"
    "\tmov r5, r8\n"
    "\tpush {r5, r6, r7}\n"
    "\tsub sp, #0xb8\n"
    "\tmov sl, r0\n"
    "\tbl GetHardwareDisplayState\n"
    "\tadd r1, sp, #0xc\n"
    "\tmovs r4, #0\n"
    "\tstrh r4, [r1]\n"
    "\tstrh r4, [r0, #0x14]\n"
    "\tmov r0, sl\n"
    "\tbl GetHardwareDisplayState\n"
    "\tadd r1, sp, #0xc\n"
    "\tstrh r4, [r1]\n"
    "\tstrh r4, [r0, #0x16]\n"
    "\tmov r0, sl\n"
    "\tbl GetHardwareDisplayState\n"
    "\tadd r1, sp, #0xc\n"
    "\tstrh r4, [r1]\n"
    "\tstrh r4, [r0, #0x18]\n"
    "\tmov r0, sl\n"
    "\tbl GetHardwareDisplayState\n"
    "\tadd r1, sp, #0xc\n"
    "\tstrh r4, [r1]\n"
    "\tstrh r4, [r0, #0x1a]\n"
    "\tmov r0, sl\n"
    "\tbl GetHardwareDisplayState\n"
    "\tadd r1, sp, #0xc\n"
    "\tstrh r4, [r1]\n"
    "\tstrh r4, [r0, #0x1c]\n"
    "\tmov r0, sl\n"
    "\tbl GetHardwareDisplayState\n"
    "\tadd r1, sp, #0xc\n"
    "\tstrh r4, [r1]\n"
    "\tstrh r4, [r0, #0x1e]\n"
    "\tmovs r7, #0xc0\n"
    "\tlsls r7, r7, #0x13\n"
    "\tmovs r2, #0x80\n"
    "\tlsls r2, r2, #8\n"
    "\tmovs r0, #0\n"
    "\tadds r1, r7, #0\n"
    "\tbl FillHardwareDma3\n"
    "\tmovs r6, #1\n"
    "\trsbs r6, r6, #0\n"
    "\tldr r0, .L08098394 @ =0x0600E000\n"
    "\tmov r8, r0\n"
    "\tmovs r4, #0x80\n"
    "\tlsls r4, r4, #4\n"
    "\tadds r0, r6, #0\n"
    "\tmov r1, r8\n"
    "\tadds r2, r4, #0\n"
    "\tbl FillHardwareDma3\n"
    "\tldr r1, .L08098398 @ =0x0600F800\n"
    "\tmov sb, r1\n"
    "\tadds r0, r6, #0\n"
    "\tadds r2, r4, #0\n"
    "\tbl FillHardwareDma3\n"
    "\tldr r1, .L0809839C @ =0x0600F000\n"
    "\tadds r0, r6, #0\n"
    "\tadds r2, r4, #0\n"
    "\tbl FillHardwareDma3\n"
    "\tmov r0, sl\n"
    "\tbl GetHardwareDisplayState\n"
    "\tadd r1, sp, #0xc\n"
    "\tmovs r3, #0xf2\n"
    "\tlsls r3, r3, #5\n"
    "\tadds r2, r3, #0\n"
    "\tstrh r2, [r1]\n"
    "\tmovs r5, #0\n"
    "\tstrh r2, [r0]\n"
    "\tmov r0, sl\n"
    "\tbl GetHardwareDisplayState\n"
    "\tadd r2, sp, #0xc\n"
    "\tldr r3, .L080983A0 @ =0x00001C43\n"
    "\tadds r1, r3, #0\n"
    "\tstrh r1, [r2]\n"
    "\tstrh r1, [r0, #0xe]\n"
    "\tmov r0, sl\n"
    "\tbl GetHardwareDisplayState\n"
    "\tadd r2, sp, #0xc\n"
    "\tldr r3, .L080983A4 @ =0x00001F41\n"
    "\tadds r1, r3, #0\n"
    "\tstrh r1, [r2]\n"
    "\tstrh r1, [r0, #0xc]\n"
    "\tmov r0, sl\n"
    "\tbl GetHardwareDisplayState\n"
    "\tadd r2, sp, #0xc\n"
    "\tldr r3, .L080983A8 @ =0x00001E42\n"
    "\tadds r1, r3, #0\n"
    "\tstrh r1, [r2]\n"
    "\tstrh r1, [r0, #0xa]\n"
    "\tldr r0, .L080983AC @ =gUiSharedTiles\n"
    "\tldr r0, [r0]\n"
    "\tldr r1, .L080983B0 @ =gUiSharedTileByteCount\n"
    "\tldr r2, [r1]\n"
    "\tadds r1, r7, #0\n"
    "\tbl CopyHardwareDma3\n"
    "\tldr r0, .L080983B4 @ =0x00030003\n"
    "\tmov r1, r8\n"
    "\tadds r2, r4, #0\n"
    "\tbl FillHardwareDma3\n"
    "\tmovs r0, #3\n"
    "\tstr r0, [sp]\n"
    "\tstr r5, [sp, #4]\n"
    "\tstr r5, [sp, #8]\n"
    "\tmov r0, sb\n"
    "\tmovs r1, #0\n"
    "\tmovs r2, #0\n"
    "\tmovs r3, #0x20\n"
    "\tbl DrawUiTextWindowBorder\n"
    "\tldr r0, .L080983B8 @ =gUiSharedPalette\n"
    "\tldr r0, [r0]\n"
    "\tmovs r1, #0xa0\n"
    "\tlsls r1, r1, #0x13\n"
    "\tmovs r2, #0x20\n"
    "\tbl CopyHardwareDma3\n"
    "\tldr r1, .L080983BC\n"
    "\tmovs r7, #0xf8\n"
    "\tlsls r7, r7, #2\n"
    "\tadds r0, r7, #0\n"
    "\tstrh r0, [r1]\n"
    "\tldr r0, .L080983C0\n"
    "\tstrh r5, [r0]\n"
    "\tadds r1, #4\n"
    "\tldr r2, .L080983C4 @ =0x00004218\n"
    "\tadds r0, r2, #0\n"
    "\tstrh r0, [r1]\n"
    "\tldr r1, .L080983C8 @ =0x00002BD0\n"
    "\tadd r1, sl\n"
    "\tadds r0, r6, #0\n"
    "\tadds r2, r4, #0\n"
    "\tbl FillHardwareDma3\n"
    "\tmovs r5, #0x84\n"
    "\tlsls r5, r5, #6\n"
    "\tmovs r1, #0\n"
    "\tmov r3, sp\n"
    "\tadds r3, #0x10\n"
    "\tstr r3, [sp, #0xa4]\n"
    "\tmov r4, sp\n"
    "\tadds r4, #0x18\n"
    "\tstr r4, [sp, #0xa8]\n"
    "\tmov r7, sp\n"
    "\tadds r7, #0x20\n"
    "\tstr r7, [sp, #0xb0]\n"
    "\tmov r0, sp\n"
    "\tadds r0, #0x28\n"
    "\tstr r0, [sp, #0xb4]\n"
    "\tadd r2, sp, #0x30\n"
    "\tmov sb, r2\n"
    "\tmovs r3, #0xae\n"
    "\tlsls r3, r3, #1\n"
    "\tadd r3, sl\n"
    "\tstr r3, [sp, #0xa0]\n"
    "\tmov r4, sl\n"
    "\tadds r4, #0xc8\n"
    "\tstr r4, [sp, #0xac]\n"
    "\tldr r7, .L080983CC @ =0x00002BD4\n"
    "\tadd r7, sl\n"
    "\tmov r8, r7\n"
    ".L08098174:\n"
    "\tmovs r4, #0\n"
    "\tlsls r0, r1, #1\n"
    "\tadds r6, r5, #0\n"
    "\tadds r6, #0x28\n"
    "\tadds r1, #1\n"
    "\tmov ip, r1\n"
    "\tadds r1, r0, #4\n"
    "\tlsls r1, r1, #6\n"
    "\tadds r0, #5\n"
    "\tlsls r0, r0, #6\n"
    "\tadds r3, r5, #0\n"
    "\tadds r3, #0x14\n"
    "\tmov r7, r8\n"
    "\tadds r2, r0, r7\n"
    "\tadd r1, r8\n"
    ".L08098192:\n"
    "\tadds r0, r5, r4\n"
    "\tstrh r0, [r1]\n"
    "\tstrh r3, [r2]\n"
    "\tadds r3, #1\n"
    "\tadds r2, #2\n"
    "\tadds r1, #2\n"
    "\tadds r4, #1\n"
    "\tcmp r4, #0x13\n"
    "\tble .L08098192\n"
    "\tlsls r0, r6, #0x10\n"
    "\tlsrs r5, r0, #0x10\n"
    "\tmov r1, ip\n"
    "\tcmp r1, #7\n"
    "\tble .L08098174\n"
    "\tldr r0, .L080983C8 @ =0x00002BD0\n"
    "\tadd r0, sl\n"
    "\tldr r1, .L0809839C @ =0x0600F000\n"
    "\tmovs r2, #0x80\n"
    "\tlsls r2, r2, #4\n"
    "\tbl CopyHardwareDma3\n"
    "\tldr r4, .L080983D0 @ =gUiNumberGlyphTiles\n"
    "\tmovs r0, #0xc4\n"
    "\tlsls r0, r0, #2\n"
    "\tadd r0, sl\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjTileIndex\n"
    "\tadds r1, r0, #0\n"
    "\tlsls r1, r1, #5\n"
    "\tldr r7, .L080983D4 @ =OBJ_VRAM0\n"
    "\tadds r1, r1, r7\n"
    "\tmovs r2, #0xe0\n"
    "\tlsls r2, r2, #1\n"
    "\tadds r0, r4, #0\n"
    "\tbl CopyHardwareDma3\n"
    "\tldr r5, [sp, #0xa4]\n"
    "\tmovs r0, #0\n"
    "\tstr r0, [sp, #0x10]\n"
    "\tstrh r0, [r5, #4]\n"
    "\tldr r1, [sp, #0xa8]\n"
    "\tstr r0, [sp, #0x18]\n"
    "\tstrh r0, [r1, #4]\n"
    "\tldr r6, [sp, #0xb0]\n"
    "\tstr r0, [sp, #0x20]\n"
    "\tstrh r0, [r6, #4]\n"
    "\tstr r0, [sp, #0x28]\n"
    "\tldr r1, [sp, #0xb4]\n"
    "\tstrh r0, [r1, #4]\n"
    "\tmovs r0, #0xac\n"
    "\tlsls r0, r0, #1\n"
    "\tadd r0, sl\n"
    "\tldr r1, [r0]\n"
    "\tldr r3, [r1]\n"
    "\tldrh r2, [r0, #0xc]\n"
    "\tlsls r2, r2, #2\n"
    "\tldr r4, [sp, #0xa0]\n"
    "\tldr r0, [r4]\n"
    "\tadds r0, r0, r2\n"
    "\tldrh r2, [r0]\n"
    "\tadd r0, sp, #0x30\n"
    "\tldr r3, [r3, #0x10]\n"
    "\tbl _call_via_r3\n"
    "\tmov r4, sb\n"
    "\tadds r0, r4, #0\n"
    "\tadds r1, r4, #0\n"
    "\tmovs r2, #0x20\n"
    "\tbl memcpy\n"
    "\tldm r4!, {r0, r1, r2}\n"
    "\tstm r5!, {r0, r1, r2}\n"
    "\tldm r4!, {r0, r1, r3}\n"
    "\tstm r5!, {r0, r1, r3}\n"
    "\tldm r4!, {r2, r3}\n"
    "\tstm r5!, {r2, r3}\n"
    "\tldr r4, [sp, #0x20]\n"
    "\tmovs r0, #0xba\n"
    "\tlsls r0, r0, #2\n"
    "\tadd r0, sl\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tldr r5, .L080983D8 @ =OBJ_PLTT\n"
    "\tadds r1, r0, r5\n"
    "\tldr r0, [sp, #0x20]\n"
    "\tmovs r2, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L0809824A\n"
    "\tldrh r2, [r6, #4]\n"
    ".L0809824A:\n"
    "\tadds r0, r4, #0\n"
    "\tbl CopyHardwareDma3\n"
    "\tmov r0, sb\n"
    "\tldr r1, [sp, #0xac]\n"
    "\tmovs r2, #0\n"
    "\tbl GetGroupData__C22IndexedResourceArchiveUi\n"
    "\tldr r1, [sp, #0xa4]\n"
    "\tmov r0, sb\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r4}\n"
    "\tstm r1!, {r2, r4}\n"
    "\tldr r4, [sp, #0x20]\n"
    "\tmovs r0, #0xbe\n"
    "\tlsls r0, r0, #2\n"
    "\tadd r0, sl\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tadds r1, r0, r5\n"
    "\tldr r0, [sp, #0x20]\n"
    "\tmovs r2, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08098288\n"
    "\tldr r3, [sp, #0xb0]\n"
    "\tldrh r2, [r3, #4]\n"
    ".L08098288:\n"
    "\tadds r0, r4, #0\n"
    "\tbl CopyHardwareDma3\n"
    "\tldr r4, [sp, #0x18]\n"
    "\tmovs r0, #0xbc\n"
    "\tlsls r0, r0, #2\n"
    "\tadd r0, sl\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjTileIndex\n"
    "\tlsls r0, r0, #5\n"
    "\tadds r1, r0, r7\n"
    "\tldr r0, [sp, #0x18]\n"
    "\tmovs r2, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L080982AC\n"
    "\tldr r0, [sp, #0xa8]\n"
    "\tldrh r2, [r0, #4]\n"
    ".L080982AC:\n"
    "\tadds r0, r4, #0\n"
    "\tbl CopyHardwareDma3\n"
    "\tmovs r0, #0xc0\n"
    "\tlsls r0, r0, #2\n"
    "\tadd r0, sl\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjTileIndex\n"
    "\tadds r1, r0, #0\n"
    "\tlsls r1, r1, #5\n"
    "\tadds r1, r1, r7\n"
    "\tmovs r2, #0xe0\n"
    "\tlsls r2, r2, #3\n"
    "\tmovs r0, #0\n"
    "\tbl FillHardwareDma3\n"
    "\tmovs r5, #0\n"
    "\tadd r7, sp, #0x94\n"
    "\tmovs r1, #1\n"
    "\tmov r8, r1\n"
    "\tmovs r2, #2\n"
    "\tmov sb, r2\n"
    "\tadd r6, sp, #0x98\n"
    "\tmov r3, sp\n"
    "\tadds r3, #0x54\n"
    "\tstr r3, [sp, #0x9c]\n"
    ".L080982E2:\n"
    "\tldr r0, .L080983DC @ =gText_Cooking_Recipe_ListTitle\n"
    "\tadds r0, r5, r0\n"
    "\tldrb r4, [r0]\n"
    "\tcmp r4, #0\n"
    "\tbeq .L0809833C\n"
    "\tmov r0, r8\n"
    "\tstrh r0, [r7]\n"
    "\tmov r1, sb\n"
    "\tstrh r1, [r7, #2]\n"
    "\tldr r0, [r7]\n"
    "\tadd r1, sp, #0x54\n"
    "\tmovs r2, #0\n"
    "\tbl Clear2DGfxBuffer\n"
    "\tmov r2, r8\n"
    "\tstrh r2, [r6]\n"
    "\tmov r3, sb\n"
    "\tstrh r3, [r6, #2]\n"
    "\tldr r0, [r6]\n"
    "\tstr r4, [sp]\n"
    "\tmovs r4, #0\n"
    "\tstr r4, [sp, #4]\n"
    "\tmov r1, r8\n"
    "\tstr r1, [sp, #8]\n"
    "\tadd r1, sp, #0x54\n"
    "\tmovs r2, #0\n"
    "\tmovs r3, #0\n"
    "\tbl DrawCharacterGlyphTo2DGfxBufferExt\n"
    "\tmovs r0, #0xc0\n"
    "\tlsls r0, r0, #2\n"
    "\tadd r0, sl\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjTileIndex\n"
    "\tadds r1, r0, #0\n"
    "\tlsls r0, r5, #1\n"
    "\tadds r1, r1, r0\n"
    "\tlsls r1, r1, #5\n"
    "\tldr r2, .L080983D4 @ =OBJ_VRAM0\n"
    "\tadds r1, r1, r2\n"
    "\tldr r0, [sp, #0x9c]\n"
    "\tmovs r2, #0x40\n"
    "\tbl CopyHardwareDma3\n"
    ".L0809833C:\n"
    "\tadds r5, #1\n"
    "\tcmp r5, #0x15\n"
    "\tble .L080982E2\n"
    "\tmovs r4, #0xc2\n"
    "\tlsls r4, r4, #2\n"
    "\tadd r4, sl\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tldr r3, .L080983D8 @ =OBJ_PLTT\n"
    "\tadds r0, r0, r3\n"
    "\tmovs r7, #0xf8\n"
    "\tlsls r7, r7, #2\n"
    "\tadds r1, r7, #0\n"
    "\tstrh r1, [r0]\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tldr r1, .L080983E0\n"
    "\tadds r0, r0, r1\n"
    "\tmovs r1, #0\n"
    "\tstrh r1, [r0]\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tldr r2, .L080983E4\n"
    "\tadds r0, r0, r2\n"
    "\tldr r3, .L080983C4 @ =0x00004218\n"
    "\tadds r1, r3, #0\n"
    "\tstrh r1, [r0]\n"
    "\tadd sp, #0xb8\n"
    "\tpop {r3, r4, r5}\n"
    "\tmov r8, r3\n"
    "\tmov sb, r4\n"
    "\tmov sl, r5\n"
    "\tpop {r4, r5, r6, r7}\n"
    "\tpop {r0}\n"
    "\tbx r0\n"
    "\t.align 2, 0\n"
    ".L08098394: .word 0x0600E000\n"
    ".L08098398: .word 0x0600F800\n"
    ".L0809839C: .word 0x0600F000\n"
    ".L080983A0: .word 0x00001C43\n"
    ".L080983A4: .word 0x00001F41\n"
    ".L080983A8: .word 0x00001E42\n"
    ".L080983AC: .word gUiSharedTiles\n"
    ".L080983B0: .word gUiSharedTileByteCount\n"
    ".L080983B4: .word 0x00030003\n"
    ".L080983B8: .word gUiSharedPalette\n"
    ".L080983BC: .word BG_PLTT + 2 * PLTT_SIZE_4BPP\n"
    ".L080983C0: .word BG_PLTT + 2 * PLTT_SIZE_4BPP + 2\n"
    ".L080983C4: .word 0x00004218\n"
    ".L080983C8: .word 0x00002BD0\n"
    ".L080983CC: .word 0x00002BD4\n"
    ".L080983D0: .word gUiNumberGlyphTiles\n"
    ".L080983D4: .word OBJ_VRAM0\n"
    ".L080983D8: .word OBJ_PLTT\n"
    ".L080983DC: .word gText_Cooking_Recipe_ListTitle\n"
    ".L080983E0: .word OBJ_PLTT + 2\n"
    ".L080983E4: .word OBJ_PLTT + 2 * 2\n"
#endif

    ".global RenderCookingRecipeBook\n"
    ".thumb_func\n"
    "RenderCookingRecipeBook:\n"
    "    push {r4, r5, r6, r7, lr}\n"
    "    mov r7, sl\n"
    "    mov r6, sb\n"
    "    mov r5, r8\n"
    "    push {r5, r6, r7}\n"
    "    sub sp, #0x90\n"
    "    mov r8, r0\n"
    "    mov r1, sp\n"
    "    movs r2, #0\n"
    "    movs r0, #0\n"
    "    strh r0, [r1]\n"
    "    strh r0, [r1, #2]\n"
    "    strh r0, [r1, #4]\n"
    "    strh r0, [r1, #6]\n"
    "    strh r0, [r1, #8]\n"
    "    str r0, [sp, #0xc]\n"
    "    strb r2, [r1, #0x10]\n"
    "    strb r2, [r1, #0x11]\n"
    "    str r0, [sp, #0x14]\n"
    "    strb r2, [r1, #0x18]\n"
    "    add r6, sp, #0x1c\n"
    "    str r0, [sp, #0x1c]\n"
    "    strh r0, [r6, #4]\n"
    "    add r5, sp, #0x24\n"
    "    str r0, [sp, #0x24]\n"
    "    strh r0, [r5, #4]\n"
    "    add r1, sp, #0x2c\n"
    "    str r0, [sp, #0x2c]\n"
    "    strh r0, [r1, #4]\n"
    "    add r1, sp, #0x34\n"
    "    str r0, [sp, #0x34]\n"
    "    strh r0, [r1, #4]\n"
    "    ldr r1, .Lraw_code_0803EE94_110242_2\n"
    "    ldr r0, [sp, #0x5c]\n"
    "    ands r0, r1\n"
    "    ldr r4, .Lraw_code_0803EE94_110242_6\n"
    "    ands r0, r4\n"
    "    movs r1, #0x80\n"
    "    lsls r1, r1, #5\n"
    "    orrs r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110242_10\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110242_14\n"
    "    ands r0, r1\n"
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "    movs r1, #0x80\n"
    "    lsls r1, r1, #8\n"
    "    orrs r0, r1\n"
#endif
    "    ldr r1, .Lraw_code_0803EE94_110243_2\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110243_6\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110243_10\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110243_14\n"
    "    ands r0, r1\n"
#if defined(REGION_JP)
    "    adds r1, #1\n"
    "    orrs r0, r1\n"
#endif
    "    str r0, [sp, #0x5c]\n"
    "    movs r0, #0xc2\n"
    "    lsls r0, r0, #2\n"
    "    add r0, r8\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #0x10\n"
    "    lsrs r0, r0, #0x10\n"
    "    movs r1, #0xf\n"
    "    ands r0, r1\n"
    "    lsls r0, r0, #0xc\n"
    "    ldr r2, .Lraw_code_0803EE94_110244_2\n"
    "    add r3, sp, #0x5c\n"
    "    ldr r1, [r3, #4]\n"
    "    ands r1, r2\n"
    "    orrs r1, r0\n"
    "    ldr r0, .Lraw_code_0803EE94_110244_6\n"
    "    ands r1, r0\n"
    "    ands r1, r4\n"
    "    movs r0, #0x80\n"
    "    lsls r0, r0, #3\n"
    "    orrs r1, r0\n"
    "    str r1, [r3, #4]\n"
    "    ldr r1, .Lraw_code_0803EE94_110244_10\n"
    "    ldr r0, [sp, #0x5c]\n"
    "    ands r0, r1\n"
    "    movs r1, #4\n"
    "    orrs r0, r1\n"
    "    str r0, [sp, #0x5c]\n"
    "    movs r4, #0\n"
    "    mov sb, r3\n"
    "    add r0, sp, #0x64\n"
    "    mov sl, r0\n"
    "    mov r1, sp\n"
    "    adds r1, #0x3c\n"
    "    str r1, [sp, #0x80]\n"
    "    movs r5, #0xc0\n"
    "    lsls r5, r5, #2\n"
    "    add r5, r8\n"
    "    movs r6, #8\n"
    ".Lraw_code_0803EE94_110192_0:\n"
    "    ldr r1, .Lraw_code_0803EE94_110244_14\n"
    "    ands r1, r6\n"
    "    lsls r1, r1, #0x10\n"
    "    ldr r2, .Lraw_code_0803EE94_110245_2\n"
    "    ldr r0, [sp, #0x5c]\n"
    "    ands r0, r2\n"
    "    orrs r0, r1\n"
    "    str r0, [sp, #0x5c]\n"
    "    ldr r1, [r5, #4]\n"
    "    adds r0, r5, #0\n"
    "    bl GetObjTileIndex\n"
#if defined(REGION_JP)
    "    lsls r1, r4, #2\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "    lsls r1, r4, #1\n"
#endif
    "    adds r0, r0, r1\n"
    "    lsls r0, r0, #0x16\n"
    "    lsrs r0, r0, #0x16\n"
    "    ldr r2, .Lraw_code_0803EE94_110245_6\n"
    "    ldr r1, [sp, #0x60]\n"
    "    ands r1, r2\n"
    "    orrs r1, r0\n"
    "    str r1, [sp, #0x60]\n"
    "    mov r0, r8\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldrb r2, [r3]\n"
    "    cmp r2, #0x7f\n"
    "    bhi .Lraw_code_0803EE94_110199_12\n"
    "    lsls r1, r2, #3\n"
    "    adds r1, #4\n"
    "    adds r1, r3, r1\n"
    "    ldr r0, [sp, #0x5c]\n"
    "    str r0, [r1]\n"
    "    mov r7, sb\n"
    "    ldrh r0, [r7, #4]\n"
    "    strh r0, [r1, #4]\n"
    "    adds r0, r2, #1\n"
    "    strb r0, [r3]\n"
    ".Lraw_code_0803EE94_110199_12:\n"
#if defined(REGION_JP)
    "    adds r6, #0x10\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "    adds r6, #8\n"
#endif
    "    adds r4, #1\n"
#if defined(REGION_JP)
    "    cmp r4, #0xa\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "    cmp r4, #0x15\n"
#endif
    "    ble .Lraw_code_0803EE94_110192_0\n"
    "    ldr r1, .Lraw_code_0803EE94_110242_2\n"
    "    ldr r0, [sp, #0x64]\n"
    "    ands r0, r1\n"
    "    ldr r4, .Lraw_code_0803EE94_110242_6\n"
    "    ands r0, r4\n"
    "    movs r1, #0x80\n"
    "    lsls r1, r1, #5\n"
    "    orrs r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110242_10\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110242_14\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110243_2\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110243_6\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110243_10\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_110243_14\n"
    "    ands r0, r1\n"
    "    str r0, [sp, #0x64]\n"
    "    movs r0, #0xc2\n"
    "    lsls r0, r0, #2\n"
    "    add r0, r8\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #0x10\n"
    "    lsrs r0, r0, #0x10\n"
    "    movs r1, #0xf\n"
    "    ands r0, r1\n"
    "    lsls r0, r0, #0xc\n"
    "    ldr r2, .Lraw_code_0803EE94_110244_2\n"
    "    mov r3, sl\n"
    "    ldr r1, [r3, #4]\n"
    "    ands r1, r2\n"
    "    orrs r1, r0\n"
    "    ldr r0, .Lraw_code_0803EE94_110244_6\n"
    "    ands r1, r0\n"
    "    ands r1, r4\n"
    "    movs r0, #0x80\n"
    "    lsls r0, r0, #3\n"
    "    orrs r1, r0\n"
    "    str r1, [r3, #4]\n"
    "    ldr r1, .Lraw_code_0803EE94_110244_10\n"
    "    ldr r0, [sp, #0x64]\n"
    "    ands r0, r1\n"
    "    movs r1, #0xc\n"
    "    orrs r0, r1\n"
    "    str r0, [sp, #0x64]\n"
    "    movs r4, #0\n"
    "    movs r5, #0xae\n"
    "    lsls r5, r5, #1\n"
    "    add r5, r8\n"
    "    mov sb, r5\n"
    "    movs r6, #0xca\n"
    "    lsls r6, r6, #1\n"
    "    add r6, r8\n"
    "    str r6, [sp, #0x7c]\n"
    "    movs r7, #0xc4\n"
    "    lsls r7, r7, #2\n"
    "    add r7, r8\n"
    "    str r7, [sp, #0x84]\n"
    "    movs r7, #0xc0\n"
    "    mov r5, sl\n"
    ".Lraw_code_0803EE94_110210_6:\n"
    "    ldr r1, .Lraw_code_0803EE94_110244_14\n"
    "    ands r1, r7\n"
    "    lsls r1, r1, #0x10\n"
    "    ldr r2, .Lraw_code_0803EE94_110245_2\n"
    "    ldr r0, [sp, #0x64]\n"
    "    ands r0, r2\n"
    "    orrs r0, r1\n"
    "    str r0, [sp, #0x64]\n"
    "    ldr r0, [sp, #0x84]\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjTileIndex\n"
    "    ldr r1, .Lraw_code_0803EE94_110245_10\n"
    "    add r1, r8\n"
    "    adds r1, r1, r4\n"
    "    ldrb r1, [r1]\n"
    "    adds r1, r1, r0\n"
    "    lsls r1, r1, #0x16\n"
    "    lsrs r1, r1, #0x16\n"
    "    ldr r2, .Lraw_code_0803EE94_110245_6\n"
    "    ldr r0, [r5, #4]\n"
    "    ands r0, r2\n"
    "    orrs r0, r1\n"
    "    str r0, [r5, #4]\n"
    "    mov r0, r8\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldrb r2, [r3]\n"
    "    cmp r2, #0x7f\n"
    "    bhi .Lraw_code_0803EE94_110219_8\n"
    "    lsls r1, r2, #3\n"
    "    adds r1, #4\n"
    "    adds r1, r3, r1\n"
    "    ldr r0, [sp, #0x64]\n"
    "    str r0, [r1]\n"
    "    mov r6, sl\n"
    "    ldrh r0, [r6, #4]\n"
    "    strh r0, [r1, #4]\n"
    "    adds r0, r2, #1\n"
    "    strb r0, [r3]\n"
    ".Lraw_code_0803EE94_110219_8:\n"
    "    adds r7, #8\n"
    "    adds r4, #1\n"
    "    cmp r4, #4\n"
    "    ble .Lraw_code_0803EE94_110210_6\n"
    "    movs r5, #0xc4\n"
    "    lsls r5, r5, #1\n"
    "    add r5, r8\n"
    "    movs r4, #0xac\n"
    "    lsls r4, r4, #1\n"
    "    add r4, r8\n"
    "    adds r0, r4, #0\n"
    "    bl UpdateIndexedResourceHandle\n"
    "    str r0, [r5]\n"
    "    ldr r1, [r4]\n"
    "    ldr r3, [r1]\n"
    "    ldrh r2, [r4, #0xc]\n"
    "    lsls r2, r2, #2\n"
    "    mov r7, sb\n"
    "    ldr r0, [r7]\n"
    "    adds r0, r0, r2\n"
    "    ldrh r2, [r0]\n"
    "    add r0, sp, #0x3c\n"
    "    ldr r3, [r3, #0x10]\n"
    "    bl _call_via_r3\n"
    "    ldr r0, [sp, #0x80]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0x20\n"
    "    bl memcpy\n"
    "    add r1, sp, #0x1c\n"
    "    ldr r0, [sp, #0x80]\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r6, r7}\n"
    "    stm r1!, {r2, r6, r7}\n"
    "    ldm r0!, {r3, r4}\n"
    "    stm r1!, {r3, r4}\n"
    "    mov r1, sp\n"
    "    movs r0, #0xb6\n"
    "    lsls r0, r0, #1\n"
    "    add r0, r8\n"
    "    ldm r0!, {r2, r6, r7}\n"
    "    stm r1!, {r2, r6, r7}\n"
    "    ldm r0!, {r3, r4, r6}\n"
    "    stm r1!, {r3, r4, r6}\n"
    "    ldr r0, [r0]\n"
    "    str r0, [r1]\n"
    "    mov r1, sp\n"
    "    movs r0, #0\n"
    "    strh r0, [r1]\n"
    "    movs r0, #8\n"
    "    strh r0, [r1, #2]\n"
    "    movs r4, #0xb8\n"
    "    lsls r4, r4, #2\n"
    "    add r4, r8\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #6]\n"
    "    movs r0, #0xba\n"
    "    lsls r0, r0, #2\n"
    "    add r0, r8\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #4]\n"
    "    mov r0, sp\n"
    "    movs r1, #1\n"
    "    movs r7, #1\n"
    "    mov sb, r7\n"
    "    mov r2, sb\n"
    "    strh r2, [r0, #8]\n"
    "    strb r1, [r0, #0x18]\n"
    "    ldrb r0, [r5]\n"
    "    lsls r0, r0, #0x1e\n"
    "    cmp r0, #0\n"
    "    blt .Lraw_code_0803EE94_110232_14\n"
    "    b .Lraw_code_0803EE94_110258_4\n"
    ".Lraw_code_0803EE94_110232_14:\n"
    "    mov r0, r8\n"
    "    bl GetHardwareDmaQueue\n"
    "    adds r5, r0, #0\n"
    "    ldr r7, [sp, #0x24]\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    adds r2, r0, #0\n"
    "    ldr r0, [sp, #0x24]\n"
    "    movs r3, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110236_14\n"
    "    mov r4, sp\n"
    "    ldrh r3, [r4, #0x28]\n"
    ".Lraw_code_0803EE94_110236_14:\n"
    "    adds r6, r5, #0\n"
    "    lsls r2, r2, #5\n"
    "    ldr r5, .Lraw_code_0803EE94_110245_14\n"
    "    adds r2, r2, r5\n"
    "    ldr r0, [sp, #0x80]\n"
    "    adds r1, r7, #0\n"
    "    bl __21DmaTransferDescriptorPCvPvUi\n"
    "    ldr r7, [sp, #0x80]\n"
    "    mov sl, r7\n"
    "    ldr r1, [r6, #4]\n"
    "    ldr r0, [r6, #0xc]\n"
    "    cmp r1, r0\n"
    "    beq .Lraw_code_0803EE94_110246_2\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110241_10\n"
    "    adds r0, r1, #0\n"
    "    adds r1, r7, #0\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110241_10:\n"
    "    ldr r0, [r6, #4]\n"
    "    adds r0, #0x10\n"
    "    str r0, [r6, #4]\n"
    "    b .Lraw_code_0803EE94_110258_4\n"
    "    .align 2, 0\n"
    ".Lraw_code_0803EE94_110242_2: .word 0xFFFFFCFF\n"
    ".Lraw_code_0803EE94_110242_6: .word 0xFFFFF3FF\n"
    ".Lraw_code_0803EE94_110242_10: .word 0xFFFFDFFF\n"
    ".Lraw_code_0803EE94_110242_14: .word 0xFFFF3FFF\n"
    ".Lraw_code_0803EE94_110243_2: .word 0xF1FFFFFF\n"
    ".Lraw_code_0803EE94_110243_6: .word 0xEFFFFFFF\n"
    ".Lraw_code_0803EE94_110243_10: .word 0xDFFFFFFF\n"
    ".Lraw_code_0803EE94_110243_14: .word 0x3FFFFFFF\n"
    ".Lraw_code_0803EE94_110244_2: .word 0xFFFF0FFF\n"
    ".Lraw_code_0803EE94_110244_6: .word 0x0000FFFF\n"
    ".Lraw_code_0803EE94_110244_10: .word 0xFFFFFF00\n"
    ".Lraw_code_0803EE94_110244_14: .word 0x000001FF\n"
    ".Lraw_code_0803EE94_110245_2: .word 0xFE00FFFF\n"
    ".Lraw_code_0803EE94_110245_6: .word 0xFFFFFC00\n"
    ".Lraw_code_0803EE94_110245_10: .word 0x00000369\n"
    ".Lraw_code_0803EE94_110245_14: .word OBJ_VRAM0\n"
    ".Lraw_code_0803EE94_110246_2:\n"
    "    str r1, [sp, #0x88]\n"
    "    mov r5, sb\n"
    "    str r5, [sp, #0x70]\n"
    "    ldr r0, [r6]\n"
    "    adds r7, r1, #0\n"
    "    subs r0, r7, r0\n"
    "    asrs r4, r0, #4\n"
    "    str r4, [sp, #0x6c]\n"
    "    add r1, sp, #0x70\n"
    "    add r0, sp, #0x6c\n"
    "    cmp r4, #1\n"
    "    bhs .Lraw_code_0803EE94_110247_12\n"
    "    adds r0, r1, #0\n"
    ".Lraw_code_0803EE94_110247_12:\n"
    "    ldr r0, [r0]\n"
    "    adds r0, r4, r0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110249_10\n"
    "    lsls r4, r0, #4\n"
    "    adds r0, r4, #0\n"
    "    bl malloc\n"
    "    mov sb, r4\n"
    "    cmp r0, #0\n"
    "    bne .Lraw_code_0803EE94_110249_14\n"
    "    mov r0, sb\n"
    "    bl RetryMemoryAllocation\n"
    "    b .Lraw_code_0803EE94_110249_14\n"
    ".Lraw_code_0803EE94_110249_10:\n"
    "    movs r0, #0\n"
    "    mov sb, r0\n"
    ".Lraw_code_0803EE94_110249_14:\n"
    "    adds r5, r0, #0\n"
    "    str r5, [sp, #0x8c]\n"
    "    ldr r2, [r6]\n"
    "    adds r3, r5, #0\n"
    "    b .Lraw_code_0803EE94_110251_12\n"
    ".Lraw_code_0803EE94_110250_8:\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_110251_8\n"
    "    adds r0, r3, #0\n"
    "    adds r1, r2, #0\n"
    "    ldm r1!, {r4, r5, r7}\n"
    "    stm r0!, {r4, r5, r7}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110251_8:\n"
    "    adds r2, #0x10\n"
    "    adds r3, #0x10\n"
    ".Lraw_code_0803EE94_110251_12:\n"
    "    ldr r0, [sp, #0x88]\n"
    "    cmp r2, r0\n"
    "    bne .Lraw_code_0803EE94_110250_8\n"
    "    adds r5, r3, #0\n"
    "    ldr r0, [sp, #0x70]\n"
    "    cmp r0, #1\n"
    "    bne .Lraw_code_0803EE94_110253_14\n"
    "    cmp r5, #0\n"
    "    beq .Lraw_code_0803EE94_110253_10\n"
    "    adds r0, r5, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110253_10:\n"
    "    adds r5, #0x10\n"
    "    b .Lraw_code_0803EE94_110256_0\n"
    ".Lraw_code_0803EE94_110253_14:\n"
    "    adds r3, r0, #0\n"
    "    adds r2, r5, #0\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_110255_14\n"
    ".Lraw_code_0803EE94_110254_6:\n"
    "    cmp r2, #0\n"
    "    beq .Lraw_code_0803EE94_110255_6\n"
    "    adds r0, r2, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r4, r5, r7}\n"
    "    stm r0!, {r4, r5, r7}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110255_6:\n"
    "    subs r3, #1\n"
    "    adds r2, #0x10\n"
    "    cmp r3, #0\n"
    "    bne .Lraw_code_0803EE94_110254_6\n"
    ".Lraw_code_0803EE94_110255_14:\n"
    "    adds r5, r2, #0\n"
    ".Lraw_code_0803EE94_110256_0:\n"
    "    ldr r2, [r6, #4]\n"
    "    ldr r0, [r6]\n"
    "    adds r1, r0, #0\n"
    "    cmp r0, r2\n"
    "    beq .Lraw_code_0803EE94_110257_0\n"
    ".Lraw_code_0803EE94_110256_10:\n"
    "    adds r1, #0x10\n"
    "    cmp r1, r2\n"
    "    bne .Lraw_code_0803EE94_110256_10\n"
    ".Lraw_code_0803EE94_110257_0:\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110257_8\n"
    "    bl free\n"
    ".Lraw_code_0803EE94_110257_8:\n"
    "    ldr r0, [sp, #0x8c]\n"
    "    add r0, sb\n"
    "    ldr r7, [sp, #0x8c]\n"
    "    str r7, [r6]\n"
    "    str r5, [r6, #4]\n"
    "    str r0, [r6, #0xc]\n"
    ".Lraw_code_0803EE94_110258_4:\n"
    "    mov r0, r8\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldr r0, [sp, #0x1c]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110261_10\n"
    "    mov r0, sp\n"
    "    ldrh r2, [r0, #0x20]\n"
    ".Lraw_code_0803EE94_110261_10:\n"
    "    adds r0, r3, #0\n"
    "    mov r3, sp\n"
    "    bl DrawIndexedResourceSprites\n"
    "    movs r5, #0xe0\n"
    "    lsls r5, r5, #1\n"
    "    add r5, r8\n"
    "    movs r4, #0xc8\n"
    "    lsls r4, r4, #1\n"
    "    add r4, r8\n"
    "    adds r0, r4, #0\n"
    "    bl UpdateIndexedResourceHandle\n"
    "    str r0, [r5]\n"
    "    ldr r1, [r4]\n"
    "    ldr r3, [r1]\n"
    "    ldrh r2, [r4, #0xc]\n"
    "    lsls r2, r2, #2\n"
    "    ldr r4, [sp, #0x7c]\n"
    "    ldr r0, [r4]\n"
    "    adds r0, r0, r2\n"
    "    ldrh r2, [r0]\n"
    "    add r0, sp, #0x3c\n"
    "    ldr r3, [r3, #0x10]\n"
    "    bl _call_via_r3\n"
    "    ldr r4, [sp, #0x80]\n"
    "    adds r0, r4, #0\n"
    "    adds r1, r4, #0\n"
    "    movs r2, #0x20\n"
    "    bl memcpy\n"
    "    add r0, sp, #0x1c\n"
    "    ldm r4!, {r1, r6, r7}\n"
    "    stm r0!, {r1, r6, r7}\n"
    "    ldm r4!, {r2, r3, r6}\n"
    "    stm r0!, {r2, r3, r6}\n"
    "    ldm r4!, {r1, r7}\n"
    "    stm r0!, {r1, r7}\n"
    "    mov r1, sp\n"
    "    movs r0, #0xd2\n"
    "    lsls r0, r0, #1\n"
    "    add r0, r8\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r6, r7}\n"
    "    stm r1!, {r2, r6, r7}\n"
    "    ldr r0, [r0]\n"
    "    str r0, [r1]\n"
    "    mov r1, sp\n"
    "    movs r0, #0xe8\n"
    "    strh r0, [r1]\n"
    "    movs r0, #8\n"
    "    strh r0, [r1, #2]\n"
    "    movs r4, #0xb8\n"
    "    lsls r4, r4, #2\n"
    "    add r4, r8\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    mov r1, sp\n"
    "    adds r0, #2\n"
    "    strh r0, [r1, #6]\n"
    "    movs r0, #0xba\n"
    "    lsls r0, r0, #2\n"
    "    add r0, r8\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #4]\n"
    "    mov r0, sp\n"
    "    movs r1, #1\n"
    "    movs r3, #1\n"
    "    mov sb, r3\n"
    "    mov r6, sb\n"
    "    strh r6, [r0, #8]\n"
    "    strb r1, [r0, #0x18]\n"
    "    ldrb r0, [r5]\n"
    "    lsls r0, r0, #0x1e\n"
    "    cmp r0, #0\n"
    "    blt .Lraw_code_0803EE94_110277_2\n"
    "    b .Lraw_code_0803EE94_110298_14\n"
    ".Lraw_code_0803EE94_110277_2:\n"
    "    mov r0, r8\n"
    "    bl GetHardwareDmaQueue\n"
    "    adds r5, r0, #0\n"
    "    ldr r7, [sp, #0x24]\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    adds r2, r0, #0\n"
    "    ldr r0, [sp, #0x24]\n"
    "    movs r3, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110282_2\n"
    "    mov r0, sp\n"
    "    ldrh r3, [r0, #0x28]\n"
    ".Lraw_code_0803EE94_110282_2:\n"
    "    adds r6, r5, #0\n"
    "    lsls r2, r2, #5\n"
    "    ldr r1, .Lraw_code_0803EE94_110286_6\n"
    "    adds r2, r2, r1\n"
    "    ldr r0, [sp, #0x80]\n"
    "    adds r1, r7, #0\n"
    "    bl __21DmaTransferDescriptorPCvPvUi\n"
    "    ldr r2, [sp, #0x80]\n"
    "    mov sl, r2\n"
    "    ldr r1, [r6, #4]\n"
    "    ldr r0, [r6, #0xc]\n"
    "    cmp r1, r0\n"
    "    beq .Lraw_code_0803EE94_110286_10\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110285_14\n"
    "    adds r0, r1, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r3, r4, r5}\n"
    "    stm r0!, {r3, r4, r5}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110285_14:\n"
    "    ldr r0, [r6, #4]\n"
    "    adds r0, #0x10\n"
    "    str r0, [r6, #4]\n"
    "    b .Lraw_code_0803EE94_110298_14\n"
    "    .align 2, 0\n"
    ".Lraw_code_0803EE94_110286_6: .word 0x06010040\n"
    ".Lraw_code_0803EE94_110286_10:\n"
    "    str r1, [sp, #0x88]\n"
    "    mov r7, sb\n"
    "    str r7, [sp, #0x78]\n"
    "    ldr r0, [r6]\n"
    "    subs r0, r1, r0\n"
    "    asrs r4, r0, #4\n"
    "    str r4, [sp, #0x74]\n"
    "    add r1, sp, #0x78\n"
    "    add r0, sp, #0x74\n"
    "    cmp r4, #1\n"
    "    bhs .Lraw_code_0803EE94_110288_2\n"
    "    adds r0, r1, #0\n"
    ".Lraw_code_0803EE94_110288_2:\n"
    "    ldr r0, [r0]\n"
    "    adds r0, r4, r0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110290_0\n"
    "    lsls r4, r0, #4\n"
    "    adds r0, r4, #0\n"
    "    bl malloc\n"
    "    mov sb, r4\n"
    "    cmp r0, #0\n"
    "    bne .Lraw_code_0803EE94_110290_4\n"
    "    mov r0, sb\n"
    "    bl RetryMemoryAllocation\n"
    "    b .Lraw_code_0803EE94_110290_4\n"
    ".Lraw_code_0803EE94_110290_0:\n"
    "    movs r0, #0\n"
    "    mov sb, r0\n"
    ".Lraw_code_0803EE94_110290_4:\n"
    "    adds r5, r0, #0\n"
    "    str r5, [sp, #0x8c]\n"
    "    ldr r2, [r6]\n"
    "    adds r3, r5, #0\n"
    "    ldr r4, [sp, #0x88]\n"
    "    cmp r2, r4\n"
    "    beq .Lraw_code_0803EE94_110292_12\n"
    ".Lraw_code_0803EE94_110291_2:\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_110292_2\n"
    "    adds r0, r3, #0\n"
    "    adds r1, r2, #0\n"
    "    ldm r1!, {r4, r5, r7}\n"
    "    stm r0!, {r4, r5, r7}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110292_2:\n"
    "    adds r2, #0x10\n"
    "    adds r3, #0x10\n"
    "    ldr r5, [sp, #0x88]\n"
    "    cmp r2, r5\n"
    "    bne .Lraw_code_0803EE94_110291_2\n"
    ".Lraw_code_0803EE94_110292_12:\n"
    "    adds r5, r3, #0\n"
    "    ldr r0, [sp, #0x78]\n"
    "    cmp r0, #1\n"
    "    bne .Lraw_code_0803EE94_110294_8\n"
    "    cmp r5, #0\n"
    "    beq .Lraw_code_0803EE94_110294_4\n"
    "    adds r0, r5, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r2, r3, r7}\n"
    "    stm r0!, {r2, r3, r7}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110294_4:\n"
    "    adds r5, #0x10\n"
    "    b .Lraw_code_0803EE94_110296_10\n"
    ".Lraw_code_0803EE94_110294_8:\n"
    "    adds r3, r0, #0\n"
    "    adds r2, r5, #0\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_110296_8\n"
    ".Lraw_code_0803EE94_110295_0:\n"
    "    cmp r2, #0\n"
    "    beq .Lraw_code_0803EE94_110296_0\n"
    "    adds r0, r2, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r4, r5, r7}\n"
    "    stm r0!, {r4, r5, r7}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110296_0:\n"
    "    subs r3, #1\n"
    "    adds r2, #0x10\n"
    "    cmp r3, #0\n"
    "    bne .Lraw_code_0803EE94_110295_0\n"
    ".Lraw_code_0803EE94_110296_8:\n"
    "    adds r5, r2, #0\n"
    ".Lraw_code_0803EE94_110296_10:\n"
    "    ldr r2, [r6, #4]\n"
    "    ldr r0, [r6]\n"
    "    adds r1, r0, #0\n"
    "    cmp r0, r2\n"
    "    beq .Lraw_code_0803EE94_110297_10\n"
    ".Lraw_code_0803EE94_110297_4:\n"
    "    adds r1, #0x10\n"
    "    cmp r1, r2\n"
    "    bne .Lraw_code_0803EE94_110297_4\n"
    ".Lraw_code_0803EE94_110297_10:\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110298_2\n"
    "    bl free\n"
    ".Lraw_code_0803EE94_110298_2:\n"
    "    ldr r0, [sp, #0x8c]\n"
    "    add r0, sb\n"
    "    ldr r1, [sp, #0x8c]\n"
    "    str r1, [r6]\n"
    "    str r5, [r6, #4]\n"
    "    str r0, [r6, #0xc]\n"
    ".Lraw_code_0803EE94_110298_14:\n"
    "    mov r0, r8\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldr r0, [sp, #0x1c]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110301_4\n"
    "    mov r4, sp\n"
    "    ldrh r2, [r4, #0x20]\n"
    ".Lraw_code_0803EE94_110301_4:\n"
    "    adds r0, r3, #0\n"
    "    mov r3, sp\n"
    "    bl DrawIndexedResourceSprites\n"
    "    mov r0, r8\n"
    "    bl RenderCookingCursor\n"
    "    add sp, #0x90\n"
    "    pop {r3, r4, r5}\n"
    "    mov r8, r3\n"
    "    mov sb, r4\n"
    "    mov sl, r5\n"
    "    pop {r4, r5, r6, r7}\n"
    "    pop {r0}\n"
    "    bx r0\n"
);

extern "C" void InitializeCookingRecipePanels(CookingSceneCore * core, CookingRecipeRecord const & recipe)
{
    InitializeGameMenuDisplay(core);
    core->left_panel = nullptr;
    core->left_panel = new GameMenuTilemapPanel(
        GetHardwareDmaQueue(&core->state),
        GetHardwareCommandList(&core->state),
        8, gText_Cooking_Recipe_Utensils, false);
    core->left_panel.value->DrawFrame();
    for (i32 i = 0; i < 8; ++i) {
        if ((core->owned_utensils >> i) & 1) {
            SetMenuGridCellIconFromArchive(core->left_panel.value, i,
                gCommonIndexedResourceArchive,
                gCookingRecipeUtensilIconIds[i], 1);
        }
    }
    core->right_panel = nullptr;
    core->right_panel = new GameMenuSpritePanel(
        GetHardwareDmaQueue(&core->state),
        GetHardwareCommandList(&core->state),
        8, gText_Cooking_Recipe_Ingredients, false);
    core->right_panel.value->DrawFrame();
    RucksackItem item;
    core->has_missing_ingredients = 0;
    core->available_ingredients_mask = 0;
    for (i32 i = 0; i < 8; ++i) {
        if (recipe.ingredients[i] != 0) {
            u16 icon;
            if (recipe.ingredients[i] <= ITEM_FOOD_NONE) {
                item = RucksackItem(Food(recipe.ingredients[i] - 1));
                icon = Food(recipe.ingredients[i] - 1).GetIconId();
            } else {
                item = RucksackItem(Article(recipe.ingredients[i] - (ITEM_FOOD_NONE + 1)));
                icon = Article(recipe.ingredients[i] - (ITEM_FOOD_NONE + 1)).GetIconId();
            }
            SetSpriteMenuCellIconFromArchive(core->right_panel.value, i,
                gCommonIndexedResourceArchive,
                icon, 1);
            core->ingredients[i] = item;
            if (SelectMatchingCookingIngredients(core, item) != -1)
                core->available_ingredients_mask |= 1 << i;
            else
                core->has_missing_ingredients = 1;
        } else {
            core->ingredients[i] = RucksackItem();
        }
    }
    IndexedResourceGroupResult group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0);
    group = ResolveIndexedResourceGroup(&core->selection_highlight_archive, 1);
    CopyHardwareDma3(group.palettes.GetData(),
        OBJ_PLTT_BANKS[core->selection_highlight_palette.GetIndex()],
        group.palettes.GetByteCount());
}

extern "C" void InitializeCookingUtensilSelection(CookingSceneCore * core, CookingRecipeRecord const &)
{
    InitializeGameMenuDisplay(core);
    core->left_panel = nullptr;
    core->left_panel = new GameMenuTilemapPanel(
        GetHardwareDmaQueue(&core->state),
        GetHardwareCommandList(&core->state),
        8, gText_Cooking_Recipe_Utensils, false);
    core->left_panel.value->DrawFrame();
    for (i32 i = 0; i < 8; ++i) {
        if ((core->owned_utensils >> i) & 1) {
            SetMenuGridCellIconFromArchive(core->left_panel.value, i,
                gCommonIndexedResourceArchive,
                gCookingRecipeUtensilIconIds[i], 1);
        }
    }
    core->right_panel = nullptr;
    {
        IndexedResourceGroupResult group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0);
        group = ResolveIndexedResourceGroup(&core->selection_highlight_archive, 1);
        CopyHardwareDma3(group.palettes.GetData(),
            OBJ_PLTT_BANKS[core->selection_highlight_palette.GetIndex()],
            group.palettes.GetByteCount());
        group = core->hand_cursor_archive.GetGroupData(0);
        CopyHardwareDma3(group.palettes.GetData(),
            OBJ_PLTT_BANKS[core->hand_cursor_palette.GetIndex()],
            group.palettes.GetByteCount());
        CopyHardwareDma3(group.tiles.GetData(),
            OBJ_VRAM_TILES[core->hand_cursor_tiles.GetTileIndex()],
            group.tiles.GetByteCount());
    }
    i32 row;
    FillHardwareDma3(0,
        OBJ_VRAM_TILES[core->label_tiles.GetTileIndex()], 1792);
    UiSpriteGlyphBuffer glyph;
    for (row = 0; row < 5; ++row) {
#if defined(REGION_JP)
        for (i32 column = 0; column < 5; ++column) {
            u8 character[2];
            character[0] = gText_Cooking_Recipe_SelectionNames[row + 8][column * 2];
            character[1] = gText_Cooking_Recipe_SelectionNames[row + 8][column * 2 + 1];
            glyph.Clear();
            u32 lead = character[0] << 8;
            glyph.DrawCharacterExt(0, 0, character[1] | lead, 0, 1);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        for (i32 column = 0; column < 10; ++column) {
            u8 character = gText_Cooking_Recipe_SelectionNames[row + 8][column];
            glyph.Clear();
            glyph.DrawCharacterExt(0, 0, character, 0, 1);
#endif
            CopyHardwareDma3(glyph.TileData(),
                OBJ_VRAM_TILES[core->label_tiles.GetTileIndex()
                    + row * 20 + column * UiSpriteGlyphBuffer::TileCount],
                glyph.TileBytes());
        }
    }
    reinterpret_cast<u16 volatile *>(OBJ_PLTT)[core->label_palette.GetIndex() * 16] = RGB(0, 31, 0);
    reinterpret_cast<u16 volatile *>(OBJ_PLTT)[core->label_palette.GetIndex() * 16 + 1] = 0;
    reinterpret_cast<u16 volatile *>(OBJ_PLTT)[core->label_palette.GetIndex() * 16 + 2] = RGB(24, 16, 16);
}

extern "C" void RenderCookingCursorAndSeasoningNames(CookingSceneCore * core, u8 show_seasonings)
{
    RenderCookingCursor(core);
    if (show_seasonings == 1) {
        HardwareSpriteOamRecord attributes;
        attributes.affine_mode = 0;
        attributes.object_mode = ST_OAM_OBJ_NORMAL;
        attributes.mosaic = 1;
        attributes.color_mode = 0;
#if defined(REGION_JP)
        attributes.shape = ST_OAM_SQUARE;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        attributes.shape = ST_OAM_V_RECTANGLE;
#endif
        attributes.affine_index_low = 0;
        attributes.horizontal_flip = 0;
        attributes.vertical_flip = 0;
#if defined(REGION_JP)
        attributes.size = ST_OAM_SIZE_1;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        attributes.size = ST_OAM_SIZE_0;
#endif
        attributes.palette_bank = core->label_palette.GetIndex();
        attributes.affine_coefficient = 0;
        attributes.priority = 1;
        typedef NewGameTextTileBuffer<10> SeasoningNameRow;
        enum { GlyphsPerRow = SeasoningNameRow::TileCount / UiSpriteGlyphBuffer::TileCount };
        for (i32 row = 0; row < 5; ++row) {
            for (i32 column = 0; column < GlyphsPerRow; ++column) {
                attributes.x = 152 + column * (UiSpriteGlyphBuffer::TileWidth * 8);
                attributes.y = 16 + row * 16;
                attributes.tile_index = core->label_tiles.GetTileIndex() +
                    (row * SeasoningNameRow::TileCount + column * UiSpriteGlyphBuffer::TileCount);
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
                u32 count = buffer->sprite_count;
                if (count < ARRAY_COUNT(buffer->sprites)) {
                    // Copy OAM attributes while retaining the shared matrix word.
                    HardwareSpriteOamSlot * output = &buffer->sprites[count];
                    memcpy(output, &attributes,
                        offsetof(HardwareSpriteOamRecord, affine_coefficient));
                    buffer->sprite_count = count + 1;
                }
            }
        }
    }
}

asm_unified(
    "thumb_func_start RenderCookingSelectionMarkers\n"
    "RenderCookingSelectionMarkers:\n"
    "    push {r4, r5, r6, r7, lr}\n"
    "    mov r7, sl\n"
    "    mov r6, sb\n"
    "    mov r5, r8\n"
    "    push {r5, r6, r7}\n"
    "    sub sp, #0x80\n"
    "    mov sb, r0\n"
    "    lsls r1, r1, #0x10\n"
    "    lsrs r1, r1, #0x10\n"
    "    str r1, [sp, #0x6c]\n"
    "    lsls r2, r2, #0x10\n"
    "    lsrs r2, r2, #0x10\n"
    "    str r2, [sp, #0x70]\n"
    "    lsls r3, r3, #0x18\n"
    "    lsrs r3, r3, #0x18\n"
    "    str r3, [sp, #0x74]\n"
    "    mov r1, sp\n"
    "    movs r2, #0\n"
    "    movs r0, #0\n"
    "    strh r0, [r1]\n"
    "    strh r0, [r1, #2]\n"
    "    strh r0, [r1, #4]\n"
    "    strh r0, [r1, #6]\n"
    "    strh r0, [r1, #8]\n"
    "    str r0, [sp, #0xc]\n"
    "    strb r2, [r1, #0x10]\n"
    "    strb r2, [r1, #0x11]\n"
    "    str r0, [sp, #0x14]\n"
    "    strb r2, [r1, #0x18]\n"
    "    add r5, sp, #0x1c\n"
    "    str r0, [sp, #0x1c]\n"
    "    strh r0, [r5, #4]\n"
    "    add r1, sp, #0x24\n"
    "    str r0, [sp, #0x24]\n"
    "    strh r0, [r1, #4]\n"
    "    add r1, sp, #0x2c\n"
    "    str r0, [sp, #0x2c]\n"
    "    strh r0, [r1, #4]\n"
    "    add r1, sp, #0x34\n"
    "    str r0, [sp, #0x34]\n"
    "    strh r0, [r1, #4]\n"
    "    movs r6, #0xa8\n"
    "    lsls r6, r6, #2\n"
    "    add r6, sb\n"
    "    movs r4, #0x9c\n"
    "    lsls r4, r4, #2\n"
    "    add r4, sb\n"
    "    adds r0, r4, #0\n"
    "    bl UpdateIndexedResourceHandle\n"
    "    str r0, [r6]\n"
    "    ldr r1, [r4]\n"
    "    ldr r3, [r1]\n"
    "    ldrh r2, [r4, #0xc]\n"
    "    movs r0, #0x9d\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sb\n"
    "    lsls r2, r2, #2\n"
    "    ldr r0, [r0]\n"
    "    adds r0, r0, r2\n"
    "    ldrh r2, [r0]\n"
    "    add r0, sp, #0x3c\n"
    "    ldr r3, [r3, #0x10]\n"
    "    bl _call_via_r3\n"
    "    add r4, sp, #0x3c\n"
    "    adds r0, r4, #0\n"
    "    adds r1, r4, #0\n"
    "    movs r2, #0x20\n"
    "    bl memcpy\n"
    "    adds r1, r5, #0\n"
    "    adds r0, r4, #0\n"
    "    ldm r0!, {r2, r3, r7}\n"
    "    stm r1!, {r2, r3, r7}\n"
    "    ldm r0!, {r2, r3, r7}\n"
    "    stm r1!, {r2, r3, r7}\n"
    "    ldm r0!, {r2, r3}\n"
    "    stm r1!, {r2, r3}\n"
    "    mov r1, sp\n"
    "    movs r0, #0xa1\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sb\n"
    "    ldm r0!, {r2, r3, r7}\n"
    "    stm r1!, {r2, r3, r7}\n"
    "    ldm r0!, {r2, r3, r7}\n"
    "    stm r1!, {r2, r3, r7}\n"
    "    ldr r0, [r0]\n"
    "    str r0, [r1]\n"
    "    movs r7, #0xc6\n"
    "    lsls r7, r7, #2\n"
    "    add r7, sb\n"
    "    ldr r1, [r7, #4]\n"
    "    adds r0, r7, #0\n"
    "    bl GetObjTileIndex\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #6]\n"
    "    movs r0, #0xc8\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sb\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #4]\n"
    "    movs r0, #2\n"
    "    strh r0, [r1, #8]\n"
    "    mov r0, sp\n"
    "    movs r1, #1\n"
    "    strb r1, [r0, #0x18]\n"
    "    ldrb r0, [r6]\n"
    "    lsls r0, r0, #0x1e\n"
    "    cmp r0, #0\n"
    "    blt .Lraw_code_0803EE94_110773_4\n"
    "    b .Lraw_code_0803EE94_110798_2\n"
    ".Lraw_code_0803EE94_110773_4:\n"
    "    ldr r0, [sp, #0x24]\n"
    "    movs r1, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110774_0\n"
    "    mov r2, sp\n"
    "    ldrh r1, [r2, #0x28]\n"
    ".Lraw_code_0803EE94_110774_0:\n"
    "    cmp r1, #0\n"
    "    bne .Lraw_code_0803EE94_110774_6\n"
    "    b .Lraw_code_0803EE94_110798_2\n"
    ".Lraw_code_0803EE94_110774_6:\n"
    "    mov r0, sb\n"
    "    bl GetHardwareDmaQueue\n"
    "    adds r4, r0, #0\n"
    "    ldr r5, [sp, #0x24]\n"
    "    ldr r1, [r7, #4]\n"
    "    adds r0, r7, #0\n"
    "    bl GetObjTileIndex\n"
    "    adds r2, r0, #0\n"
    "    ldr r0, [sp, #0x24]\n"
    "    movs r3, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110780_6\n"
    "    mov r7, sp\n"
    "    ldrh r3, [r7, #0x28]\n"
    ".Lraw_code_0803EE94_110780_6:\n"
    "    adds r6, r4, #0\n"
    "    lsls r2, r2, #5\n"
    "    ldr r0, .Lraw_code_0803EE94_110785_12\n"
    "    adds r2, r2, r0\n"
    "    add r0, sp, #0x3c\n"
    "    adds r1, r5, #0\n"
    "    bl __21DmaTransferDescriptorPCvPvUi\n"
    "    add r1, sp, #0x3c\n"
    "    mov sl, r1\n"
    "    ldr r1, [r6, #4]\n"
    "    ldr r0, [r6, #0xc]\n"
    "    cmp r1, r0\n"
    "    beq .Lraw_code_0803EE94_110786_0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110785_2\n"
    "    adds r0, r1, #0\n"
    "    add r1, sp, #0x3c\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110785_2:\n"
    "    ldr r0, [r6, #4]\n"
    "    adds r0, #0x10\n"
    "    str r0, [r6, #4]\n"
    "    b .Lraw_code_0803EE94_110798_2\n"
    "    .align 2, 0\n"
    ".Lraw_code_0803EE94_110785_12: .word 0x06010000\n"
    ".Lraw_code_0803EE94_110786_0:\n"
    "    str r1, [sp, #0x78]\n"
    "    movs r5, #1\n"
    "    str r5, [sp, #0x60]\n"
    "    ldr r0, [r6]\n"
    "    adds r7, r1, #0\n"
    "    subs r0, r7, r0\n"
    "    asrs r4, r0, #4\n"
    "    str r4, [sp, #0x5c]\n"
    "    add r1, sp, #0x60\n"
    "    add r0, sp, #0x5c\n"
    "    cmp r4, #1\n"
    "    bhs .Lraw_code_0803EE94_110787_10\n"
    "    adds r0, r1, #0\n"
    ".Lraw_code_0803EE94_110787_10:\n"
    "    ldr r0, [r0]\n"
    "    adds r0, r4, r0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110789_8\n"
    "    lsls r4, r0, #4\n"
    "    adds r0, r4, #0\n"
    "    bl malloc\n"
    "    mov r8, r4\n"
    "    cmp r0, #0\n"
    "    bne .Lraw_code_0803EE94_110789_12\n"
    "    mov r0, r8\n"
    "    bl RetryMemoryAllocation\n"
    "    b .Lraw_code_0803EE94_110789_12\n"
    ".Lraw_code_0803EE94_110789_8:\n"
    "    movs r0, #0\n"
    "    mov r8, r0\n"
    ".Lraw_code_0803EE94_110789_12:\n"
    "    adds r5, r0, #0\n"
    "    str r5, [sp, #0x7c]\n"
    "    ldr r2, [r6]\n"
    "    adds r3, r5, #0\n"
    "    b .Lraw_code_0803EE94_110791_10\n"
    ".Lraw_code_0803EE94_110790_6:\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_110791_6\n"
    "    adds r0, r3, #0\n"
    "    adds r1, r2, #0\n"
    "    ldm r1!, {r4, r5, r7}\n"
    "    stm r0!, {r4, r5, r7}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110791_6:\n"
    "    adds r2, #0x10\n"
    "    adds r3, #0x10\n"
    ".Lraw_code_0803EE94_110791_10:\n"
    "    ldr r0, [sp, #0x78]\n"
    "    cmp r2, r0\n"
    "    bne .Lraw_code_0803EE94_110790_6\n"
    "    adds r5, r3, #0\n"
    "    ldr r0, [sp, #0x60]\n"
    "    cmp r0, #1\n"
    "    bne .Lraw_code_0803EE94_110793_12\n"
    "    cmp r5, #0\n"
    "    beq .Lraw_code_0803EE94_110793_8\n"
    "    adds r0, r5, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110793_8:\n"
    "    adds r5, #0x10\n"
    "    b .Lraw_code_0803EE94_110795_14\n"
    ".Lraw_code_0803EE94_110793_12:\n"
    "    adds r3, r0, #0\n"
    "    adds r2, r5, #0\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_110795_12\n"
    ".Lraw_code_0803EE94_110794_4:\n"
    "    cmp r2, #0\n"
    "    beq .Lraw_code_0803EE94_110795_4\n"
    "    adds r0, r2, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r4, r5, r7}\n"
    "    stm r0!, {r4, r5, r7}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110795_4:\n"
    "    subs r3, #1\n"
    "    adds r2, #0x10\n"
    "    cmp r3, #0\n"
    "    bne .Lraw_code_0803EE94_110794_4\n"
    ".Lraw_code_0803EE94_110795_12:\n"
    "    adds r5, r2, #0\n"
    ".Lraw_code_0803EE94_110795_14:\n"
    "    ldr r2, [r6, #4]\n"
    "    ldr r0, [r6]\n"
    "    adds r1, r0, #0\n"
    "    cmp r0, r2\n"
    "    beq .Lraw_code_0803EE94_110796_14\n"
    ".Lraw_code_0803EE94_110796_8:\n"
    "    adds r1, #0x10\n"
    "    cmp r1, r2\n"
    "    bne .Lraw_code_0803EE94_110796_8\n"
    ".Lraw_code_0803EE94_110796_14:\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110797_6\n"
    "    bl free\n"
    ".Lraw_code_0803EE94_110797_6:\n"
    "    ldr r0, [sp, #0x7c]\n"
    "    add r0, r8\n"
    "    ldr r7, [sp, #0x7c]\n"
    "    str r7, [r6]\n"
    "    str r5, [r6, #4]\n"
    "    str r0, [r6, #0xc]\n"
    ".Lraw_code_0803EE94_110798_2:\n"
    "    movs r2, #0\n"
    "    mov r5, sp\n"
    "    ldr r6, .Lraw_code_0803EE94_110849_0\n"
    ".Lraw_code_0803EE94_110798_8:\n"
    "    ldr r1, [sp, #0x6c]\n"
    "    asrs r1, r2\n"
    "    movs r0, #1\n"
    "    ands r1, r0\n"
    "    adds r4, r2, #1\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110805_0\n"
    "    lsls r1, r4, #2\n"
    "    adds r1, r1, r6\n"
    "    ldrb r0, [r1]\n"
    "    adds r0, #8\n"
    "    strh r0, [r5]\n"
    "    ldrb r0, [r1, #1]\n"
    "    strh r0, [r5, #2]\n"
    "    mov r0, sb\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldr r0, [sp, #0x1c]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110803_10\n"
    "    mov r0, sp\n"
    "    ldrh r2, [r0, #0x20]\n"
    ".Lraw_code_0803EE94_110803_10:\n"
    "    adds r0, r3, #0\n"
    "    mov r3, sp\n"
    "    bl DrawIndexedResourceSprites\n"
    ".Lraw_code_0803EE94_110805_0:\n"
    "    adds r2, r4, #0\n"
    "    cmp r2, #6\n"
    "    ble .Lraw_code_0803EE94_110798_8\n"
    "    movs r0, #0xf8\n"
    "    lsls r0, r0, #4\n"
    "    ldr r1, [sp, #0x6c]\n"
    "    ands r0, r1\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110813_0\n"
    "    mov r2, sp\n"
    "    ldr r1, .Lraw_code_0803EE94_110849_0\n"
    "    adds r0, r1, #0\n"
    "    adds r0, #0x20\n"
    "    ldrb r0, [r0]\n"
    "    adds r0, #8\n"
    "    strh r0, [r2]\n"
    "    adds r1, #0x21\n"
    "    ldrb r0, [r1]\n"
    "    strh r0, [r2, #2]\n"
    "    mov r0, sb\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldr r0, [sp, #0x1c]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110810_14\n"
    "    mov r4, sp\n"
    "    ldrh r2, [r4, #0x20]\n"
    ".Lraw_code_0803EE94_110810_14:\n"
    "    adds r0, r3, #0\n"
    "    mov r3, sp\n"
    "    bl DrawIndexedResourceSprites\n"
    ".Lraw_code_0803EE94_110813_0:\n"
    "    ldr r5, [sp, #0x74]\n"
    "    cmp r5, #1\n"
    "    beq .Lraw_code_0803EE94_110821_10\n"
    "    movs r2, #0\n"
    "    mov r5, sp\n"
    "    ldr r6, .Lraw_code_0803EE94_110849_0\n"
    ".Lraw_code_0803EE94_110814_2:\n"
    "    ldr r1, [sp, #0x70]\n"
    "    asrs r1, r2\n"
    "    movs r0, #1\n"
    "    ands r1, r0\n"
    "    adds r4, r2, #1\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110820_0\n"
    "    lsls r1, r4, #2\n"
    "    adds r1, r1, r6\n"
    "    ldrb r0, [r1]\n"
    "    adds r0, #0x80\n"
    "    strh r0, [r5]\n"
    "    ldrb r0, [r1, #1]\n"
    "    strh r0, [r5, #2]\n"
    "    mov r0, sb\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldr r0, [sp, #0x1c]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110818_4\n"
    "    mov r7, sp\n"
    "    ldrh r2, [r7, #0x20]\n"
    ".Lraw_code_0803EE94_110818_4:\n"
    "    adds r0, r3, #0\n"
    "    mov r3, sp\n"
    "    bl DrawIndexedResourceSprites\n"
    ".Lraw_code_0803EE94_110820_0:\n"
    "    adds r2, r4, #0\n"
    "    cmp r2, #7\n"
    "    ble .Lraw_code_0803EE94_110814_2\n"
    "    ldr r0, [sp, #0x74]\n"
    "    cmp r0, #1\n"
    "    beq .Lraw_code_0803EE94_110821_10\n"
    "    b .Lraw_code_0803EE94_110870_2\n"
    ".Lraw_code_0803EE94_110821_10:\n"
    "    movs r5, #0xb6\n"
    "    lsls r5, r5, #2\n"
    "    add r5, sb\n"
    "    movs r4, #0xaa\n"
    "    lsls r4, r4, #2\n"
    "    add r4, sb\n"
    "    adds r0, r4, #0\n"
    "    bl UpdateIndexedResourceHandle\n"
    "    str r0, [r5]\n"
    "    ldr r1, [r4]\n"
    "    ldr r3, [r1]\n"
    "    ldrh r2, [r4, #0xc]\n"
    "    movs r0, #0xab\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sb\n"
    "    lsls r2, r2, #2\n"
    "    ldr r0, [r0]\n"
    "    adds r0, r0, r2\n"
    "    ldrh r2, [r0]\n"
    "    add r0, sp, #0x3c\n"
    "    ldr r3, [r3, #0x10]\n"
    "    bl _call_via_r3\n"
    "    add r4, sp, #0x3c\n"
    "    adds r0, r4, #0\n"
    "    adds r1, r4, #0\n"
    "    movs r2, #0x20\n"
    "    bl memcpy\n"
    "    add r0, sp, #0x1c\n"
    "    ldm r4!, {r1, r2, r3}\n"
    "    stm r0!, {r1, r2, r3}\n"
    "    ldm r4!, {r1, r2, r7}\n"
    "    stm r0!, {r1, r2, r7}\n"
    "    ldm r4!, {r3, r7}\n"
    "    stm r0!, {r3, r7}\n"
    "    mov r1, sp\n"
    "    movs r0, #0xaf\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sb\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r3, r7}\n"
    "    stm r1!, {r2, r3, r7}\n"
    "    ldr r0, [r0]\n"
    "    str r0, [r1]\n"
    "    movs r4, #0xca\n"
    "    lsls r4, r4, #2\n"
    "    add r4, sb\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #6]\n"
    "    movs r0, #0xc8\n"
    "    lsls r0, r0, #2\n"
    "    add r0, sb\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #4]\n"
    "    movs r0, #2\n"
    "    strh r0, [r1, #8]\n"
    "    mov r0, sp\n"
    "    movs r7, #1\n"
    "    mov r8, r7\n"
    "    mov r1, r8\n"
    "    strb r1, [r0, #0x18]\n"
    "    ldrb r0, [r5]\n"
    "    lsls r0, r0, #0x1e\n"
    "    cmp r0, #0\n"
    "    blt .Lraw_code_0803EE94_110837_2\n"
    "    b .Lraw_code_0803EE94_110863_2\n"
    ".Lraw_code_0803EE94_110837_2:\n"
    "    add r1, sp, #0x24\n"
    "    ldr r0, [sp, #0x24]\n"
    "    movs r2, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110837_14\n"
    "    ldrh r2, [r1, #4]\n"
    ".Lraw_code_0803EE94_110837_14:\n"
    "    cmp r2, #0\n"
    "    bne .Lraw_code_0803EE94_110838_4\n"
    "    b .Lraw_code_0803EE94_110863_2\n"
    ".Lraw_code_0803EE94_110838_4:\n"
    "    mov r0, sb\n"
    "    bl GetHardwareDmaQueue\n"
    "    adds r5, r0, #0\n"
    "    ldr r7, [sp, #0x24]\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    adds r2, r0, #0\n"
    "    ldr r0, [sp, #0x24]\n"
    "    movs r3, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110844_4\n"
    "    mov r4, sp\n"
    "    ldrh r3, [r4, #0x28]\n"
    ".Lraw_code_0803EE94_110844_4:\n"
    "    adds r6, r5, #0\n"
    "    lsls r2, r2, #5\n"
    "    ldr r5, .Lraw_code_0803EE94_110850_0\n"
    "    adds r2, r2, r5\n"
    "    add r0, sp, #0x3c\n"
    "    adds r1, r7, #0\n"
    "    bl __21DmaTransferDescriptorPCvPvUi\n"
    "    add r7, sp, #0x3c\n"
    "    mov sl, r7\n"
    "    ldr r1, [r6, #4]\n"
    "    ldr r0, [r6, #0xc]\n"
    "    cmp r1, r0\n"
    "    beq .Lraw_code_0803EE94_110851_0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110848_0\n"
    "    adds r0, r1, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110848_0:\n"
    "    ldr r0, [r6, #4]\n"
    "    adds r0, #0x10\n"
    "    str r0, [r6, #4]\n"
    "    b .Lraw_code_0803EE94_110863_2\n"
    ".Lraw_code_0803EE94_110849_0: .word gMenuGridPositions\n"
    ".Lraw_code_0803EE94_110850_0: .word 0x06010000\n"
    ".Lraw_code_0803EE94_110851_0:\n"
    "    str r1, [sp, #0x78]\n"
    "    mov r5, r8\n"
    "    str r5, [sp, #0x68]\n"
    "    ldr r0, [r6]\n"
    "    adds r7, r1, #0\n"
    "    subs r0, r7, r0\n"
    "    asrs r4, r0, #4\n"
    "    str r4, [sp, #0x64]\n"
    "    add r1, sp, #0x68\n"
    "    add r0, sp, #0x64\n"
    "    cmp r4, #1\n"
    "    bhs .Lraw_code_0803EE94_110852_10\n"
    "    adds r0, r1, #0\n"
    ".Lraw_code_0803EE94_110852_10:\n"
    "    ldr r0, [r0]\n"
    "    adds r0, r4, r0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110854_8\n"
    "    lsls r4, r0, #4\n"
    "    adds r0, r4, #0\n"
    "    bl malloc\n"
    "    mov r8, r4\n"
    "    cmp r0, #0\n"
    "    bne .Lraw_code_0803EE94_110854_12\n"
    "    mov r0, r8\n"
    "    bl RetryMemoryAllocation\n"
    "    b .Lraw_code_0803EE94_110854_12\n"
    ".Lraw_code_0803EE94_110854_8:\n"
    "    movs r0, #0\n"
    "    mov r8, r0\n"
    ".Lraw_code_0803EE94_110854_12:\n"
    "    adds r5, r0, #0\n"
    "    str r5, [sp, #0x7c]\n"
    "    ldr r2, [r6]\n"
    "    adds r3, r5, #0\n"
    "    b .Lraw_code_0803EE94_110856_10\n"
    ".Lraw_code_0803EE94_110855_6:\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_110856_6\n"
    "    adds r0, r3, #0\n"
    "    adds r1, r2, #0\n"
    "    ldm r1!, {r4, r5, r7}\n"
    "    stm r0!, {r4, r5, r7}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110856_6:\n"
    "    adds r2, #0x10\n"
    "    adds r3, #0x10\n"
    ".Lraw_code_0803EE94_110856_10:\n"
    "    ldr r0, [sp, #0x78]\n"
    "    cmp r2, r0\n"
    "    bne .Lraw_code_0803EE94_110855_6\n"
    "    adds r5, r3, #0\n"
    "    ldr r0, [sp, #0x68]\n"
    "    cmp r0, #1\n"
    "    bne .Lraw_code_0803EE94_110858_12\n"
    "    cmp r5, #0\n"
    "    beq .Lraw_code_0803EE94_110858_8\n"
    "    adds r0, r5, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110858_8:\n"
    "    adds r5, #0x10\n"
    "    b .Lraw_code_0803EE94_110860_14\n"
    ".Lraw_code_0803EE94_110858_12:\n"
    "    adds r3, r0, #0\n"
    "    adds r2, r5, #0\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_110860_12\n"
    ".Lraw_code_0803EE94_110859_4:\n"
    "    cmp r2, #0\n"
    "    beq .Lraw_code_0803EE94_110860_4\n"
    "    adds r0, r2, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r4, r5, r7}\n"
    "    stm r0!, {r4, r5, r7}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_110860_4:\n"
    "    subs r3, #1\n"
    "    adds r2, #0x10\n"
    "    cmp r3, #0\n"
    "    bne .Lraw_code_0803EE94_110859_4\n"
    ".Lraw_code_0803EE94_110860_12:\n"
    "    adds r5, r2, #0\n"
    ".Lraw_code_0803EE94_110860_14:\n"
    "    ldr r2, [r6, #4]\n"
    "    ldr r0, [r6]\n"
    "    adds r1, r0, #0\n"
    "    cmp r0, r2\n"
    "    beq .Lraw_code_0803EE94_110861_14\n"
    ".Lraw_code_0803EE94_110861_8:\n"
    "    adds r1, #0x10\n"
    "    cmp r1, r2\n"
    "    bne .Lraw_code_0803EE94_110861_8\n"
    ".Lraw_code_0803EE94_110861_14:\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110862_6\n"
    "    bl free\n"
    ".Lraw_code_0803EE94_110862_6:\n"
    "    ldr r0, [sp, #0x7c]\n"
    "    add r0, r8\n"
    "    ldr r7, [sp, #0x7c]\n"
    "    str r7, [r6]\n"
    "    str r5, [r6, #4]\n"
    "    str r0, [r6, #0xc]\n"
    ".Lraw_code_0803EE94_110863_2:\n"
    "    movs r4, #0\n"
    "    mov r5, sp\n"
    ".Lraw_code_0803EE94_110863_6:\n"
    "    adds r0, r4, #7\n"
    "    ldr r1, [sp, #0x6c]\n"
    "    asrs r1, r0\n"
    "    movs r0, #1\n"
    "    ands r1, r0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110869_0\n"
    "    movs r0, #0x90\n"
    "    strh r0, [r5]\n"
    "    lsls r0, r4, #4\n"
    "    adds r0, #0x10\n"
    "    strh r0, [r5, #2]\n"
    "    mov r0, sb\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldr r0, [sp, #0x1c]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110867_4\n"
    "    mov r0, sp\n"
    "    ldrh r2, [r0, #0x20]\n"
    ".Lraw_code_0803EE94_110867_4:\n"
    "    adds r0, r3, #0\n"
    "    mov r3, sp\n"
    "    bl DrawIndexedResourceSprites\n"
    ".Lraw_code_0803EE94_110869_0:\n"
    "    adds r4, #1\n"
    "    cmp r4, #4\n"
    "    ble .Lraw_code_0803EE94_110863_6\n"
    ".Lraw_code_0803EE94_110870_2:\n"
    "    add sp, #0x80\n"
    "    pop {r3, r4, r5}\n"
    "    mov r8, r3\n"
    "    mov sb, r4\n"
    "    mov sl, r5\n"
    "    pop {r4, r5, r6, r7}\n"
    "    pop {r0}\n"
    "    bx r0\n"
    "    .align 2, 0\n"
#if defined(REGION_JP)
    ".global InitializeCookingIngredientSelection\n"
    ".thumb_func\n"
    "InitializeCookingIngredientSelection:\n"
    "    push {r4, r5, r6, r7, lr}\n"
    "    mov r7, sl\n"
    "    mov r6, sb\n"
    "    mov r5, r8\n"
    "    push {r5, r6, r7}\n"
    "    sub sp, #0x108\n"
    "    adds r7, r0, #0\n"
    "    bl InitializeGameMenuDisplay\n"
    "    adds r4, r7, #0\n"
    "    adds r4, #0x78\n"
    "    movs r5, #0\n"
    "    ldr r1, [r7, #0x78]\n"
    "    cmp r5, r1\n"
    "    beq .Lraw_code_0803EE94_110874_8\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110874_8\n"
    "    movs r2, #0x84\n"
    "    lsls r2, r2, #2\n"
    "    adds r0, r1, r2\n"
    "    ldr r0, [r0]\n"
    "    ldr r2, [r0, #8]\n"
    "    adds r0, r1, #0\n"
    "    movs r1, #3\n"
    "    bl _call_via_r2\n"
    ".Lraw_code_0803EE94_110874_8:\n"
    "    str r5, [r4]\n"
    "    movs r0, #0xa7\n"
    "    lsls r0, r0, #2\n"
    "    bl __builtin_new\n"
    "    adds r6, r0, #0\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareDmaQueue\n"
    "    adds r5, r0, #0\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareCommandList\n"
    "    adds r2, r0, #0\n"
    "    ldr r0, .Lraw_code_0803EE94_110891_0\n"
    "    str r0, [sp]\n"
    "    add r4, sp, #4\n"
    "    movs r0, #0\n"
    "    strb r0, [r4]\n"
    "    adds r0, r6, #0\n"
    "    adds r1, r5, #0\n"
    "    movs r3, #8\n"
    "    bl __20GameMenuTilemapPanelP16HardwareDmaQueueP18HardwareLinkedListUiPCcb\n"
    "    adds r6, r7, #0\n"
    "    adds r6, #0x78\n"
    "    adds r5, r0, #0\n"
    "    ldr r1, [r7, #0x78]\n"
    "    mov r8, r4\n"
    "    cmp r5, r1\n"
    "    beq .Lraw_code_0803EE94_110883_12\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110883_12\n"
    "    movs r3, #0x84\n"
    "    lsls r3, r3, #2\n"
    "    adds r0, r1, r3\n"
    "    ldr r0, [r0]\n"
    "    ldr r2, [r0, #8]\n"
    "    adds r0, r1, #0\n"
    "    movs r1, #3\n"
    "    bl _call_via_r2\n"
    ".Lraw_code_0803EE94_110883_12:\n"
    "    str r5, [r6]\n"
    "    ldr r0, [r7, #0x78]\n"
    "    bl DrawFrame__20GameMenuTilemapPanel\n"
    "    movs r5, #0\n"
    "    adds r6, r7, #0\n"
    "    adds r6, #0x7c\n"
    "    mov r4, sp\n"
    "    adds r4, #0x10\n"
    "    str r4, [sp, #0xfc]\n"
    "    mov r0, sp\n"
    "    adds r0, #0x18\n"
    "    str r0, [sp, #0x100]\n"
    "    mov r1, sp\n"
    "    adds r1, #0x20\n"
    "    str r1, [sp, #0x104]\n"
    "    add r2, sp, #0x28\n"
    "    mov sb, r2\n"
    "    movs r3, #0xe6\n"
    "    lsls r3, r3, #1\n"
    "    adds r3, r7, r3\n"
    "    str r3, [sp, #0xf8]\n"
    "    adds r4, #0x20\n"
    "    str r4, [sp, #0xec]\n"
    "    movs r0, #0xf8\n"
    "    adds r0, r0, r7\n"
    "    mov sl, r0\n"
    "    adds r1, #0xb8\n"
    "    str r1, [sp, #0xf0]\n"
    "    adds r2, r7, #0\n"
    "    adds r2, #0xc8\n"
    "    str r2, [sp, #0xf4]\n"
    "    ldr r3, .Lraw_code_0803EE94_110892_0\n"
    "    adds r4, r7, r3\n"
    ".Lraw_code_0803EE94_110888_0:\n"
    "    adds r0, r4, #0\n"
    "    bl IsEmpty__C12RucksackItem\n"
    "    lsls r0, r0, #0x18\n"
    "    cmp r0, #0\n"
    "    bne .Lraw_code_0803EE94_110895_2\n"
    "    adds r0, r4, #0\n"
    "    bl GetKind__C12RucksackItem\n"
    "    cmp r0, #0\n"
    "    bne .Lraw_code_0803EE94_110893_0\n"
    "    add r0, sp, #0xc\n"
    "    adds r1, r4, #0\n"
    "    bl GetFood__C12RucksackItem\n"
    "    add r0, sp, #0xc\n"
    "    bl GetIconId__C4Food\n"
    "    b .Lraw_code_0803EE94_110894_0\n"
    "    .align 2, 0\n"
    ".Lraw_code_0803EE94_110891_0: .word gText_Cooking_Recipe_UseIngredients\n"
    ".Lraw_code_0803EE94_110892_0: .word 0x00002BB0\n"
    ".Lraw_code_0803EE94_110893_0:\n"
    "    adds r0, r4, #0\n"
    "    bl GetArticle__C12RucksackItem\n"
    "    adds r1, r0, #0\n"
    "    add r0, sp, #0xd4\n"
    "    strb r1, [r0]\n"
    "    bl GetIconId__C7Article\n"
    ".Lraw_code_0803EE94_110894_0:\n"
    "    lsls r0, r0, #0x10\n"
    "    lsrs r3, r0, #0x10\n"
    "    ldr r0, [r7, #0x78]\n"
    "    movs r1, #1\n"
    "    str r1, [sp]\n"
    "    adds r1, r5, #0\n"
    "    ldr r2, .Lraw_code_0803EE94_110979_10\n"
    "    bl SetMenuGridCellIconFromArchive\n"
    ".Lraw_code_0803EE94_110895_2:\n"
    "    adds r4, #4\n"
    "    adds r5, #1\n"
    "    cmp r5, #7\n"
    "    ble .Lraw_code_0803EE94_110888_0\n"
    "    adds r4, r6, #0\n"
    "    movs r5, #0\n"
    "    ldr r1, [r7, #0x7c]\n"
    "    cmp r5, r1\n"
    "    beq .Lraw_code_0803EE94_110897_10\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110897_10\n"
    "    movs r2, #0x84\n"
    "    lsls r2, r2, #2\n"
    "    adds r0, r1, r2\n"
    "    ldr r0, [r0]\n"
    "    ldr r2, [r0, #8]\n"
    "    adds r0, r1, #0\n"
    "    movs r1, #3\n"
    "    bl _call_via_r2\n"
    ".Lraw_code_0803EE94_110897_10:\n"
    "    str r5, [r4]\n"
    "    movs r0, #0xcb\n"
    "    lsls r0, r0, #2\n"
    "    bl __builtin_new\n"
    "    adds r5, r0, #0\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareDmaQueue\n"
    "    adds r4, r0, #0\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareCommandList\n"
    "    adds r2, r0, #0\n"
    "    ldr r0, .Lraw_code_0803EE94_110981_0\n"
    "    str r0, [sp]\n"
    "    movs r0, #0\n"
    "    mov r3, r8\n"
    "    strb r0, [r3]\n"
    "    adds r0, r5, #0\n"
    "    adds r1, r4, #0\n"
    "    movs r3, #8\n"
    "    bl __19GameMenuSpritePanelP16HardwareDmaQueueP18HardwareLinkedListUiPCcb\n"
    "    adds r5, r6, #0\n"
    "    adds r4, r0, #0\n"
    "    ldr r1, [r7, #0x7c]\n"
    "    cmp r4, r1\n"
    "    beq .Lraw_code_0803EE94_110906_10\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_110906_10\n"
    "    movs r2, #0x84\n"
    "    lsls r2, r2, #2\n"
    "    adds r0, r1, r2\n"
    "    ldr r0, [r0]\n"
    "    ldr r2, [r0, #8]\n"
    "    adds r0, r1, #0\n"
    "    movs r1, #3\n"
    "    bl _call_via_r2\n"
    ".Lraw_code_0803EE94_110906_10:\n"
    "    str r4, [r5]\n"
    "    ldr r0, [r7, #0x7c]\n"
    "    bl DrawFrame__19GameMenuSpritePanel\n"
    "    ldr r4, .Lraw_code_0803EE94_110982_0\n"
    "    movs r3, #0xc4\n"
    "    lsls r3, r3, #2\n"
    "    adds r0, r7, r3\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjTileIndex\n"
    "    adds r1, r0, #0\n"
    "    lsls r1, r1, #5\n"
    "    ldr r0, .Lraw_code_0803EE94_110983_0\n"
    "    adds r1, r1, r0\n"
    "    movs r2, #0xe0\n"
    "    lsls r2, r2, #1\n"
    "    adds r0, r4, #0\n"
    "    bl CopyHardwareDma3\n"
    "    ldr r6, [sp, #0xfc]\n"
    "    movs r0, #0\n"
    "    str r0, [sp, #0x10]\n"
    "    strh r0, [r6, #4]\n"
    "    ldr r1, [sp, #0x100]\n"
    "    str r0, [sp, #0x18]\n"
    "    strh r0, [r1, #4]\n"
    "    ldr r1, [sp, #0x104]\n"
    "    mov r8, r1\n"
    "    str r0, [sp, #0x20]\n"
    "    strh r0, [r1, #4]\n"
    "    str r0, [sp, #0x28]\n"
    "    mov r2, sb\n"
    "    strh r0, [r2, #4]\n"
    "    movs r3, #0xe4\n"
    "    lsls r3, r3, #1\n"
    "    adds r0, r7, r3\n"
    "    ldr r1, [r0]\n"
    "    ldr r3, [r1]\n"
    "    ldrh r2, [r0, #0xc]\n"
    "    lsls r2, r2, #2\n"
    "    ldr r4, [sp, #0xf8]\n"
    "    ldr r0, [r4]\n"
    "    adds r0, r0, r2\n"
    "    ldrh r2, [r0]\n"
    "    add r0, sp, #0x30\n"
    "    ldr r3, [r3, #0x10]\n"
    "    bl _call_via_r3\n"
    "    ldr r5, [sp, #0xec]\n"
    "    adds r0, r5, #0\n"
    "    adds r1, r5, #0\n"
    "    movs r2, #0x20\n"
    "    bl memcpy\n"
    "    adds r1, r6, #0\n"
    "    adds r0, r5, #0\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r3}\n"
    "    stm r1!, {r2, r3}\n"
    "    ldr r4, [sp, #0x20]\n"
    "    movs r1, #0xba\n"
    "    lsls r1, r1, #2\n"
    "    adds r0, r7, r1\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    ldr r2, .Lraw_code_0803EE94_110983_4\n"
    "    mov sb, r2\n"
    "    adds r1, r0, r2\n"
    "    ldr r0, [sp, #0x20]\n"
    "    movs r2, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110920_10\n"
    "    mov r3, r8\n"
    "    ldrh r2, [r3, #4]\n"
    ".Lraw_code_0803EE94_110920_10:\n"
    "    adds r0, r4, #0\n"
    "    bl CopyHardwareDma3\n"
    "    mov r0, sl\n"
    "    ldr r4, [r0]\n"
    "    ldr r0, [sp, #0xf0]\n"
    "    ldr r3, [r4, #0xc]\n"
    "    mov r1, sl\n"
    "    movs r2, #1\n"
    "    bl _call_via_r3\n"
    "    add r0, sp, #0xd8\n"
    "    ldr r0, [r0]\n"
    "    ldrh r2, [r0]\n"
    "    adds r0, r5, #0\n"
    "    ldr r3, [r4, #0x10]\n"
    "    mov r1, sl\n"
    "    bl _call_via_r3\n"
    "    adds r0, r5, #0\n"
    "    adds r1, r5, #0\n"
    "    movs r2, #0x20\n"
    "    bl memcpy\n"
    "    adds r1, r6, #0\n"
    "    adds r0, r5, #0\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r3}\n"
    "    stm r1!, {r2, r3}\n"
    "    ldr r4, [sp, #0x20]\n"
    "    movs r1, #0xc8\n"
    "    lsls r1, r1, #2\n"
    "    adds r0, r7, r1\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    mov r2, sb\n"
    "    adds r1, r0, r2\n"
    "    ldr r0, [sp, #0x20]\n"
    "    movs r2, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110929_10\n"
    "    mov r3, r8\n"
    "    ldrh r2, [r3, #4]\n"
    ".Lraw_code_0803EE94_110929_10:\n"
    "    adds r0, r4, #0\n"
    "    bl CopyHardwareDma3\n"
    "    ldr r0, [sp, #0xec]\n"
    "    ldr r1, [sp, #0xf4]\n"
    "    movs r2, #0\n"
    "    bl GetGroupData__C22IndexedResourceArchiveUi\n"
    "    ldr r1, [sp, #0xfc]\n"
    "    ldr r0, [sp, #0xec]\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r4}\n"
    "    stm r1!, {r2, r4}\n"
    "    ldr r4, [sp, #0x20]\n"
    "    movs r3, #0xbe\n"
    "    lsls r3, r3, #2\n"
    "    adds r0, r7, r3\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    mov r2, sb\n"
    "    adds r1, r0, r2\n"
    "    ldr r0, [sp, #0x20]\n"
    "    movs r2, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110938_10\n"
    "    ldr r3, [sp, #0x104]\n"
    "    ldrh r2, [r3, #4]\n"
    ".Lraw_code_0803EE94_110938_10:\n"
    "    adds r0, r4, #0\n"
    "    bl CopyHardwareDma3\n"
    "    ldr r4, [sp, #0x18]\n"
    "    movs r1, #0xbc\n"
    "    lsls r1, r1, #2\n"
    "    adds r0, r7, r1\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjTileIndex\n"
    "    lsls r0, r0, #5\n"
    "    ldr r2, .Lraw_code_0803EE94_110983_0\n"
    "    adds r1, r0, r2\n"
    "    ldr r0, [sp, #0x18]\n"
    "    movs r2, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110944_0\n"
    "    ldr r3, [sp, #0x100]\n"
    "    ldrh r2, [r3, #4]\n"
    ".Lraw_code_0803EE94_110944_0:\n"
    "    adds r0, r4, #0\n"
    "    bl CopyHardwareDma3\n"
    "    movs r4, #0xc0\n"
    "    lsls r4, r4, #2\n"
    "    adds r0, r7, r4\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjTileIndex\n"
    "    adds r1, r0, #0\n"
    "    lsls r1, r1, #5\n"
    "    ldr r0, .Lraw_code_0803EE94_110983_0\n"
    "    adds r1, r1, r0\n"
    "    movs r2, #0xe0\n"
    "    lsls r2, r2, #3\n"
    "    movs r0, #0\n"
    "    bl FillHardwareDma3\n"
    "    movs r1, #0\n"
    "    mov sl, r1\n"
    "    add r4, sp, #0xc\n"
    "    add r6, sp, #0xe0\n"
    "    ldr r2, .Lraw_code_0803EE94_110984_0\n"
    "    mov sb, r2\n"
    "    movs r3, #2\n"
    "    mov r8, r3\n"
    "    add r5, sp, #0xe4\n"
    "    mov r0, sp\n"
    "    adds r0, #0x54\n"
    "    str r0, [sp, #0xe8]\n"
    ".Lraw_code_0803EE94_110951_12:\n"
    "    mov r1, sb\n"
    "    ldrb r0, [r1]\n"
    "    strb r0, [r4]\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110961_0\n"
    "    ldrb r0, [r1, #1]\n"
    "    strb r0, [r4, #1]\n"
    "    mov r2, r8\n"
    "    strh r2, [r6]\n"
    "    strh r2, [r6, #2]\n"
    "    ldr r0, [r6]\n"
    "    add r1, sp, #0x54\n"
    "    movs r2, #0\n"
    "    bl Clear2DGfxBuffer\n"
    "    ldrb r0, [r4]\n"
    "    lsls r0, r0, #8\n"
    "    ldrb r1, [r4, #1]\n"
    "    orrs r1, r0\n"
    "    mov r3, r8\n"
    "    strh r3, [r5]\n"
    "    strh r3, [r5, #2]\n"
    "    ldr r0, [r5]\n"
    "    str r1, [sp]\n"
    "    movs r1, #0\n"
    "    str r1, [sp, #4]\n"
    "    movs r2, #1\n"
    "    str r2, [sp, #8]\n"
    "    add r1, sp, #0x54\n"
    "    movs r2, #0\n"
    "    movs r3, #0\n"
    "    bl DrawCharacterGlyphTo2DGfxBufferExt\n"
    "    movs r3, #0xc0\n"
    "    lsls r3, r3, #2\n"
    "    adds r0, r7, r3\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjTileIndex\n"
    "    adds r1, r0, #0\n"
    "    mov r2, sl\n"
    "    lsls r0, r2, #2\n"
    "    adds r1, r1, r0\n"
    "    lsls r1, r1, #5\n"
    "    ldr r3, .Lraw_code_0803EE94_110983_0\n"
    "    adds r1, r1, r3\n"
    "    ldr r0, [sp, #0xe8]\n"
    "    movs r2, #0x80\n"
    "    bl CopyHardwareDma3\n"
    ".Lraw_code_0803EE94_110961_0:\n"
    "    movs r0, #2\n"
    "    add sb, r0\n"
    "    movs r1, #1\n"
    "    add sl, r1\n"
    "    mov r2, sl\n"
    "    cmp r2, #0xa\n"
    "    ble .Lraw_code_0803EE94_110951_12\n"
    "    movs r3, #0xc2\n"
    "    lsls r3, r3, #2\n"
    "    adds r4, r7, r3\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    ldr r1, .Lraw_code_0803EE94_110983_4\n"
    "    adds r0, r0, r1\n"
    "    movs r2, #0xf8\n"
    "    lsls r2, r2, #2\n"
    "    adds r1, r2, #0\n"
    "    strh r1, [r0]\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    ldr r3, .Lraw_code_0803EE94_110985_0\n"
    "    adds r0, r0, r3\n"
    "    movs r1, #0\n"
    "    strh r1, [r0]\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #5\n"
    "    ldr r4, .Lraw_code_0803EE94_110985_4\n"
    "    adds r0, r0, r4\n"
    "    ldr r2, .Lraw_code_0803EE94_110985_8\n"
    "    adds r1, r2, #0\n"
    "    strh r1, [r0]\n"
    "    ldr r0, .Lraw_code_0803EE94_110986_0\n"
    "    ldr r4, .Lraw_code_0803EE94_110986_4\n"
    "    adds r1, r7, r4\n"
    "    movs r2, #0xc0\n"
    "    lsls r2, r2, #2\n"
    "    bl FillHardwareDma3\n"
    "    movs r3, #0\n"
    "    ldr r6, .Lraw_code_0803EE94_110987_0\n"
    "    ldr r5, .Lraw_code_0803EE94_110988_0\n"
    ".Lraw_code_0803EE94_110972_6:\n"
    "    adds r3, #1\n"
    "    lsls r0, r3, #2\n"
    "    adds r0, r0, r6\n"
    "    ldrb r1, [r0]\n"
    "    ldrb r2, [r0, #1]\n"
    "    adds r0, r1, #1\n"
    "    lsls r0, r0, #1\n"
    "    lsls r2, r2, #6\n"
    "    adds r0, r0, r4\n"
    "    adds r0, r2, r0\n"
    "    adds r0, r0, r7\n"
    "    lsls r1, r1, #1\n"
    "    adds r1, r1, r4\n"
    "    adds r2, r2, r1\n"
    "    adds r2, r2, r7\n"
    "    movs r1, #1\n"
    ".Lraw_code_0803EE94_110975_2:\n"
    "    strh r5, [r2]\n"
    "    strh r5, [r0]\n"
    "    adds r0, #0x40\n"
    "    adds r2, #0x40\n"
    "    subs r1, #1\n"
    "    cmp r1, #0\n"
    "    bge .Lraw_code_0803EE94_110975_2\n"
    "    cmp r3, #7\n"
    "    ble .Lraw_code_0803EE94_110972_6\n"
    "    movs r3, #8\n"
    "    ldr r4, .Lraw_code_0803EE94_110988_4\n"
    "    adds r0, r7, r4\n"
    "    movs r2, #2\n"
    "    movs r1, #0xb\n"
    ".Lraw_code_0803EE94_110977_6:\n"
    "    strh r3, [r0]\n"
    "    strh r2, [r0, #2]\n"
    "    adds r0, #0x40\n"
    "    subs r1, #1\n"
    "    cmp r1, #0\n"
    "    bge .Lraw_code_0803EE94_110977_6\n"
    "    add sp, #0x108\n"
    "    pop {r3, r4, r5}\n"
    "    mov r8, r3\n"
    "    mov sb, r4\n"
    "    mov sl, r5\n"
    "    pop {r4, r5, r6, r7}\n"
    "    pop {r0}\n"
    "    bx r0\n"
    ".Lraw_code_0803EE94_110979_10: .word gCommonIndexedResourceArchive\n"
    ".Lraw_code_0803EE94_110981_0: .word gText_Cooking_Recipe_Empty\n"
    ".Lraw_code_0803EE94_110982_0: .word gUiNumberGlyphTiles\n"
    ".Lraw_code_0803EE94_110983_0: .word 0x06010000\n"
    ".Lraw_code_0803EE94_110983_4: .word 0x05000200\n"
    ".Lraw_code_0803EE94_110984_0: .word gText_Cooking_Recipe_StorageHeader\n"
    ".Lraw_code_0803EE94_110985_0: .word 0x05000202\n"
    ".Lraw_code_0803EE94_110985_4: .word 0x05000204\n"
    ".Lraw_code_0803EE94_110985_8: .word 0x00004218\n"
    ".Lraw_code_0803EE94_110986_0: .word 0x00030003\n"
    ".Lraw_code_0803EE94_110986_4: .word 0x00002BD0\n"
    ".Lraw_code_0803EE94_110987_0: .word gMenuGridTilePositions\n"
    ".Lraw_code_0803EE94_110988_0: .word 0x0000101C\n"
    ".Lraw_code_0803EE94_110988_4: .word 0x00002BEC\n"
    ".global RenderCookingIngredientSelection\n"
    ".thumb_func\n"
    "RenderCookingIngredientSelection:\n"
    "    push {r4, r5, r6, r7, lr}\n"
    "    mov r7, sl\n"
    "    mov r6, sb\n"
    "    mov r5, r8\n"
    "    push {r5, r6, r7}\n"
    "    sub sp, #0x98\n"
    "    adds r7, r0, #0\n"
    "    mov r1, sp\n"
    "    movs r2, #0\n"
    "    movs r0, #0\n"
    "    strh r0, [r1]\n"
    "    strh r0, [r1, #2]\n"
    "    strh r0, [r1, #4]\n"
    "    strh r0, [r1, #6]\n"
    "    strh r0, [r1, #8]\n"
    "    str r0, [sp, #0xc]\n"
    "    strb r2, [r1, #0x10]\n"
    "    strb r2, [r1, #0x11]\n"
    "    str r0, [sp, #0x14]\n"
    "    strb r2, [r1, #0x18]\n"
    "    add r5, sp, #0x1c\n"
    "    str r0, [sp, #0x1c]\n"
    "    strh r0, [r5, #4]\n"
    "    add r4, sp, #0x24\n"
    "    str r0, [sp, #0x24]\n"
    "    strh r0, [r4, #4]\n"
    "    add r1, sp, #0x2c\n"
    "    str r0, [sp, #0x2c]\n"
    "    strh r0, [r1, #4]\n"
    "    add r1, sp, #0x34\n"
    "    str r0, [sp, #0x34]\n"
    "    strh r0, [r1, #4]\n"
    "    adds r0, r7, #0\n"
    "    bl RenderCookingCursor\n"
    "    ldr r1, .Lraw_code_0803EE94_111051_4\n"
    "    adds r0, r7, r1\n"
    "    ldrb r0, [r0]\n"
    "    movs r2, #0\n"
    "    str r2, [sp, #0x7c]\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_110996_0\n"
    "    movs r3, #0xc\n"
    "    str r3, [sp, #0x7c]\n"
    ".Lraw_code_0803EE94_110996_0:\n"
    "    ldr r1, .Lraw_code_0803EE94_111051_8\n"
    "    ldr r0, [sp, #0x5c]\n"
    "    ands r0, r1\n"
    "    ldr r4, .Lraw_code_0803EE94_111051_12\n"
    "    ands r0, r4\n"
    "    movs r1, #0x80\n"
    "    lsls r1, r1, #5\n"
    "    orrs r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_111052_0\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_111052_4\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_111052_8\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_111052_12\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_111053_0\n"
    "    ands r0, r1\n"
    "    ldr r1, .Lraw_code_0803EE94_111053_4\n"
    "    ands r0, r1\n"
    "    adds r1, #1\n"
    "    orrs r0, r1\n"
    "    str r0, [sp, #0x5c]\n"
    "    movs r5, #0xc2\n"
    "    lsls r5, r5, #2\n"
    "    adds r0, r7, r5\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    lsls r0, r0, #0x10\n"
    "    lsrs r0, r0, #0x10\n"
    "    movs r1, #0xf\n"
    "    ands r0, r1\n"
    "    lsls r0, r0, #0xc\n"
    "    ldr r2, .Lraw_code_0803EE94_111053_8\n"
    "    add r3, sp, #0x5c\n"
    "    ldr r1, [r3, #4]\n"
    "    ands r1, r2\n"
    "    orrs r1, r0\n"
    "    ldr r0, .Lraw_code_0803EE94_111053_12\n"
    "    ands r1, r0\n"
    "    ands r1, r4\n"
    "    movs r0, #0x80\n"
    "    lsls r0, r0, #3\n"
    "    orrs r1, r0\n"
    "    str r1, [r3, #4]\n"
    "    ldr r1, .Lraw_code_0803EE94_111054_0\n"
    "    ldr r0, [sp, #0x5c]\n"
    "    ands r0, r1\n"
    "    str r0, [sp, #0x5c]\n"
    "    movs r4, #0\n"
    "    mov sb, r3\n"
    "    movs r6, #0x9d\n"
    "    lsls r6, r6, #2\n"
    "    adds r6, r7, r6\n"
    "    str r6, [sp, #0x88]\n"
    "    add r0, sp, #0x3c\n"
    "    mov sl, r0\n"
    "    movs r1, #0xe6\n"
    "    lsls r1, r1, #1\n"
    "    adds r1, r7, r1\n"
    "    str r1, [sp, #0x80]\n"
    "    movs r2, #0x81\n"
    "    lsls r2, r2, #2\n"
    "    adds r2, r7, r2\n"
    "    str r2, [sp, #0x84]\n"
    "    movs r3, #0xc0\n"
    "    lsls r3, r3, #2\n"
    "    adds r3, r7, r3\n"
    "    str r3, [sp, #0x8c]\n"
    "    movs r6, #0xb8\n"
    "    mov r8, sb\n"
    ".Lraw_code_0803EE94_111007_12:\n"
    "    ldr r1, .Lraw_code_0803EE94_111054_4\n"
    "    ands r1, r6\n"
    "    lsls r1, r1, #0x10\n"
    "    ldr r2, .Lraw_code_0803EE94_111054_8\n"
    "    ldr r0, [sp, #0x5c]\n"
    "    ands r0, r2\n"
    "    orrs r0, r1\n"
    "    str r0, [sp, #0x5c]\n"
    "    ldr r5, [sp, #0x8c]\n"
    "    ldr r1, [r5, #4]\n"
    "    adds r0, r5, #0\n"
    "    bl GetObjTileIndex\n"
    "    lsls r1, r4, #2\n"
    "    adds r0, r0, r1\n"
    "    ldr r1, [sp, #0x7c]\n"
    "    adds r0, r0, r1\n"
    "    lsls r0, r0, #0x16\n"
    "    lsrs r0, r0, #0x16\n"
    "    ldr r2, .Lraw_code_0803EE94_111054_12\n"
    "    mov r3, r8\n"
    "    ldr r1, [r3, #4]\n"
    "    ands r1, r2\n"
    "    orrs r1, r0\n"
    "    str r1, [r3, #4]\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldrb r2, [r3]\n"
    "    cmp r2, #0x7f\n"
    "    bhi .Lraw_code_0803EE94_111016_0\n"
    "    lsls r1, r2, #3\n"
    "    adds r1, #4\n"
    "    adds r1, r3, r1\n"
    "    ldr r0, [sp, #0x5c]\n"
    "    str r0, [r1]\n"
    "    mov r5, sb\n"
    "    ldrh r0, [r5, #4]\n"
    "    strh r0, [r1, #4]\n"
    "    adds r0, r2, #1\n"
    "    strb r0, [r3]\n"
    ".Lraw_code_0803EE94_111016_0:\n"
    "    adds r6, #0x10\n"
    "    adds r4, #1\n"
    "    cmp r4, #2\n"
    "    ble .Lraw_code_0803EE94_111007_12\n"
    "    ldr r6, .Lraw_code_0803EE94_111051_4\n"
    "    adds r0, r7, r6\n"
    "    ldrb r0, [r0]\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111027_10\n"
    "    mov r0, sb\n"
    "    ldrb r1, [r0, #3]\n"
    "    movs r0, #0x3f\n"
    "    ands r0, r1\n"
    "    mov r1, sb\n"
    "    strb r0, [r1, #3]\n"
    "    movs r1, #0x18\n"
    "    add r0, sp, #0x5c\n"
    "    strb r1, [r0]\n"
    "    movs r5, #0\n"
    "    mov r4, sb\n"
    "    movs r2, #0xd0\n"
    "    mov r8, r2\n"
    "    movs r3, #0xc4\n"
    "    lsls r3, r3, #2\n"
    "    adds r3, r7, r3\n"
    "    str r3, [sp, #0x90]\n"
    ".Lraw_code_0803EE94_111019_4:\n"
    "    ldr r6, .Lraw_code_0803EE94_111054_4\n"
    "    adds r0, r6, #0\n"
    "    mov r2, r8\n"
    "    ands r2, r0\n"
    "    ldrh r0, [r4, #2]\n"
    "    ldr r3, .Lraw_code_0803EE94_111055_0\n"
    "    adds r1, r3, #0\n"
    "    ands r0, r1\n"
    "    orrs r0, r2\n"
    "    strh r0, [r4, #2]\n"
    "    ldr r6, [sp, #0x90]\n"
    "    ldr r1, [r6, #4]\n"
    "    adds r0, r6, #0\n"
    "    bl GetObjTileIndex\n"
    "    ldr r2, .Lraw_code_0803EE94_111051_4\n"
    "    adds r1, r7, r2\n"
    "    adds r1, r1, r5\n"
    "    ldrb r2, [r1]\n"
    "    adds r2, r2, r0\n"
    "    ldr r3, .Lraw_code_0803EE94_111055_4\n"
    "    adds r0, r3, #0\n"
    "    ands r2, r0\n"
    "    ldrh r0, [r4, #4]\n"
    "    ldr r6, .Lraw_code_0803EE94_111054_12\n"
    "    adds r1, r6, #0\n"
    "    ands r0, r1\n"
    "    orrs r0, r2\n"
    "    strh r0, [r4, #4]\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldrb r2, [r3]\n"
    "    cmp r2, #0x7f\n"
    "    bhi .Lraw_code_0803EE94_111027_0\n"
    "    lsls r1, r2, #3\n"
    "    adds r1, #4\n"
    "    adds r1, r3, r1\n"
    "    ldr r0, [sp, #0x5c]\n"
    "    str r0, [r1]\n"
    "    mov r6, sb\n"
    "    ldrh r0, [r6, #4]\n"
    "    strh r0, [r1, #4]\n"
    "    adds r0, r2, #1\n"
    "    strb r0, [r3]\n"
    ".Lraw_code_0803EE94_111027_0:\n"
    "    movs r0, #8\n"
    "    add r8, r0\n"
    "    adds r5, #1\n"
    "    cmp r5, #2\n"
    "    ble .Lraw_code_0803EE94_111019_4\n"
    ".Lraw_code_0803EE94_111027_10:\n"
    "    movs r1, #0xa8\n"
    "    lsls r1, r1, #2\n"
    "    adds r5, r7, r1\n"
    "    movs r2, #0x9c\n"
    "    lsls r2, r2, #2\n"
    "    adds r4, r7, r2\n"
    "    adds r0, r4, #0\n"
    "    bl UpdateIndexedResourceHandle\n"
    "    str r0, [r5]\n"
    "    ldr r1, [r4]\n"
    "    ldr r3, [r1]\n"
    "    ldrh r2, [r4, #0xc]\n"
    "    lsls r2, r2, #2\n"
    "    ldr r4, [sp, #0x88]\n"
    "    ldr r0, [r4]\n"
    "    adds r0, r0, r2\n"
    "    ldrh r2, [r0]\n"
    "    add r0, sp, #0x3c\n"
    "    ldr r3, [r3, #0x10]\n"
    "    bl _call_via_r3\n"
    "    mov r0, sl\n"
    "    mov r1, sl\n"
    "    movs r2, #0x20\n"
    "    bl memcpy\n"
    "    add r1, sp, #0x1c\n"
    "    mov r0, sl\n"
    "    ldm r0!, {r2, r3, r6}\n"
    "    stm r1!, {r2, r3, r6}\n"
    "    ldm r0!, {r2, r4, r6}\n"
    "    stm r1!, {r2, r4, r6}\n"
    "    ldm r0!, {r3, r4}\n"
    "    stm r1!, {r3, r4}\n"
    "    mov r1, sp\n"
    "    movs r6, #0xa1\n"
    "    lsls r6, r6, #2\n"
    "    adds r0, r7, r6\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r3, r6}\n"
    "    stm r1!, {r2, r3, r6}\n"
    "    ldr r0, [r0]\n"
    "    str r0, [r1]\n"
    "    movs r6, #0xc6\n"
    "    lsls r6, r6, #2\n"
    "    adds r4, r7, r6\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #6]\n"
    "    movs r1, #0xc8\n"
    "    lsls r1, r1, #2\n"
    "    adds r0, r7, r1\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #4]\n"
    "    movs r0, #2\n"
    "    strh r0, [r1, #8]\n"
    "    mov r0, sp\n"
    "    movs r2, #1\n"
    "    mov sb, r2\n"
    "    mov r3, sb\n"
    "    strb r3, [r0, #0x18]\n"
    "    ldrb r0, [r5]\n"
    "    lsls r0, r0, #0x1e\n"
    "    cmp r0, #0\n"
    "    blt .Lraw_code_0803EE94_111040_14\n"
    "    b .Lraw_code_0803EE94_111068_12\n"
    ".Lraw_code_0803EE94_111040_14:\n"
    "    ldr r0, [sp, #0x24]\n"
    "    movs r1, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111041_10\n"
    "    mov r5, sp\n"
    "    ldrh r1, [r5, #0x28]\n"
    ".Lraw_code_0803EE94_111041_10:\n"
    "    cmp r1, #0\n"
    "    bne .Lraw_code_0803EE94_111042_0\n"
    "    b .Lraw_code_0803EE94_111068_12\n"
    ".Lraw_code_0803EE94_111042_0:\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareDmaQueue\n"
    "    adds r5, r0, #0\n"
    "    ldr r6, [sp, #0x24]\n"
    "    mov r8, r6\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    adds r2, r0, #0\n"
    "    ldr r0, [sp, #0x24]\n"
    "    movs r3, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111047_2\n"
    "    mov r0, sp\n"
    "    ldrh r3, [r0, #0x28]\n"
    ".Lraw_code_0803EE94_111047_2:\n"
    "    str r5, [sp, #0x90]\n"
    "    lsls r2, r2, #5\n"
    "    ldr r1, .Lraw_code_0803EE94_111055_8\n"
    "    adds r2, r2, r1\n"
    "    mov r0, sl\n"
    "    mov r1, r8\n"
    "    bl __21DmaTransferDescriptorPCvPvUi\n"
    "    ldr r1, [r5, #4]\n"
    "    ldr r0, [r5, #0xc]\n"
    "    cmp r1, r0\n"
    "    beq .Lraw_code_0803EE94_111055_12\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_111050_10\n"
    "    adds r0, r1, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111050_10:\n"
    "    ldr r5, [sp, #0x90]\n"
    "    ldr r0, [r5, #4]\n"
    "    adds r0, #0x10\n"
    "    str r0, [r5, #4]\n"
    "    b .Lraw_code_0803EE94_111068_12\n"
    ".Lraw_code_0803EE94_111051_4: .word 0x00000369\n"
    ".Lraw_code_0803EE94_111051_8: .word 0xFFFFFCFF\n"
    ".Lraw_code_0803EE94_111051_12: .word 0xFFFFF3FF\n"
    ".Lraw_code_0803EE94_111052_0: .word 0xFFFFDFFF\n"
    ".Lraw_code_0803EE94_111052_4: .word 0xFFFF3FFF\n"
    ".Lraw_code_0803EE94_111052_8: .word 0xF1FFFFFF\n"
    ".Lraw_code_0803EE94_111052_12: .word 0xEFFFFFFF\n"
    ".Lraw_code_0803EE94_111053_0: .word 0xDFFFFFFF\n"
    ".Lraw_code_0803EE94_111053_4: .word 0x3FFFFFFF\n"
    ".Lraw_code_0803EE94_111053_8: .word 0xFFFF0FFF\n"
    ".Lraw_code_0803EE94_111053_12: .word 0x0000FFFF\n"
    ".Lraw_code_0803EE94_111054_0: .word 0xFFFFFF00\n"
    ".Lraw_code_0803EE94_111054_4: .word 0x000001FF\n"
    ".Lraw_code_0803EE94_111054_8: .word 0xFE00FFFF\n"
    ".Lraw_code_0803EE94_111054_12: .word 0xFFFFFC00\n"
    ".Lraw_code_0803EE94_111055_0: .word 0xFFFFFE00\n"
    ".Lraw_code_0803EE94_111055_4: .word 0x000003FF\n"
    ".Lraw_code_0803EE94_111055_8: .word 0x06010000\n"
    ".Lraw_code_0803EE94_111055_12:\n"
    "    mov r8, r1\n"
    "    mov r6, sb\n"
    "    str r6, [sp, #0x68]\n"
    "    ldr r1, [sp, #0x90]\n"
    "    ldr r0, [r1]\n"
    "    mov r2, r8\n"
    "    subs r0, r2, r0\n"
    "    asrs r4, r0, #4\n"
    "    str r4, [sp, #0x64]\n"
    "    add r1, sp, #0x68\n"
    "    add r0, sp, #0x64\n"
    "    cmp r4, #1\n"
    "    bhs .Lraw_code_0803EE94_111057_8\n"
    "    adds r0, r1, #0\n"
    ".Lraw_code_0803EE94_111057_8:\n"
    "    ldr r0, [r0]\n"
    "    adds r0, r4, r0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111059_6\n"
    "    lsls r4, r0, #4\n"
    "    adds r0, r4, #0\n"
    "    bl malloc\n"
    "    mov sb, r4\n"
    "    cmp r0, #0\n"
    "    bne .Lraw_code_0803EE94_111059_10\n"
    "    mov r0, sb\n"
    "    bl RetryMemoryAllocation\n"
    "    b .Lraw_code_0803EE94_111059_10\n"
    ".Lraw_code_0803EE94_111059_6:\n"
    "    movs r0, #0\n"
    "    mov sb, r0\n"
    ".Lraw_code_0803EE94_111059_10:\n"
    "    adds r5, r0, #0\n"
    "    str r5, [sp, #0x94]\n"
    "    ldr r3, [sp, #0x90]\n"
    "    ldr r2, [r3]\n"
    "    adds r3, r5, #0\n"
    "    cmp r2, r8\n"
    "    beq .Lraw_code_0803EE94_111062_0\n"
    ".Lraw_code_0803EE94_111060_8:\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_111061_8\n"
    "    adds r0, r3, #0\n"
    "    adds r1, r2, #0\n"
    "    ldm r1!, {r4, r5, r6}\n"
    "    stm r0!, {r4, r5, r6}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111061_8:\n"
    "    adds r2, #0x10\n"
    "    adds r3, #0x10\n"
    "    cmp r2, r8\n"
    "    bne .Lraw_code_0803EE94_111060_8\n"
    ".Lraw_code_0803EE94_111062_0:\n"
    "    adds r5, r3, #0\n"
    "    ldr r0, [sp, #0x68]\n"
    "    cmp r0, #1\n"
    "    bne .Lraw_code_0803EE94_111063_12\n"
    "    cmp r5, #0\n"
    "    beq .Lraw_code_0803EE94_111063_8\n"
    "    adds r0, r5, #0\n"
    "    add r1, sp, #0x3c\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111063_8:\n"
    "    adds r5, #0x10\n"
    "    b .Lraw_code_0803EE94_111066_4\n"
    ".Lraw_code_0803EE94_111063_12:\n"
    "    mov r8, r0\n"
    "    adds r2, r5, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111066_2\n"
    ".Lraw_code_0803EE94_111064_4:\n"
    "    cmp r2, #0\n"
    "    beq .Lraw_code_0803EE94_111065_4\n"
    "    adds r0, r2, #0\n"
    "    add r1, sp, #0x3c\n"
    "    ldm r1!, {r3, r5, r6}\n"
    "    stm r0!, {r3, r5, r6}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111065_4:\n"
    "    movs r4, #1\n"
    "    rsbs r4, r4, #0\n"
    "    add r8, r4\n"
    "    adds r2, #0x10\n"
    "    mov r5, r8\n"
    "    cmp r5, #0\n"
    "    bne .Lraw_code_0803EE94_111064_4\n"
    ".Lraw_code_0803EE94_111066_2:\n"
    "    adds r5, r2, #0\n"
    ".Lraw_code_0803EE94_111066_4:\n"
    "    ldr r6, [sp, #0x90]\n"
    "    ldr r2, [r6, #4]\n"
    "    ldr r0, [r6]\n"
    "    adds r1, r0, #0\n"
    "    cmp r0, r2\n"
    "    beq .Lraw_code_0803EE94_111067_6\n"
    ".Lraw_code_0803EE94_111067_0:\n"
    "    adds r1, #0x10\n"
    "    cmp r1, r2\n"
    "    bne .Lraw_code_0803EE94_111067_0\n"
    ".Lraw_code_0803EE94_111067_6:\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111067_14\n"
    "    bl free\n"
    ".Lraw_code_0803EE94_111067_14:\n"
    "    ldr r0, [sp, #0x94]\n"
    "    add r0, sb\n"
    "    ldr r1, [sp, #0x94]\n"
    "    ldr r2, [sp, #0x90]\n"
    "    str r1, [r2]\n"
    "    str r5, [r2, #4]\n"
    "    str r0, [r2, #0xc]\n"
    ".Lraw_code_0803EE94_111068_12:\n"
    "    movs r6, #0\n"
    "    mov r5, sp\n"
    "    ldr r3, .Lraw_code_0803EE94_111106_0\n"
    "    mov r8, r3\n"
    ".Lraw_code_0803EE94_111069_4:\n"
    "    lsls r0, r6, #2\n"
    "    ldr r4, .Lraw_code_0803EE94_111107_0\n"
    "    adds r0, r0, r4\n"
    "    adds r0, r7, r0\n"
    "    bl IsEmpty__C12RucksackItem\n"
    "    lsls r0, r0, #0x18\n"
    "    adds r4, r6, #1\n"
    "    cmp r0, #0\n"
    "    bne .Lraw_code_0803EE94_111076_0\n"
    "    lsls r1, r4, #2\n"
    "    add r1, r8\n"
    "    ldrb r0, [r1]\n"
    "    adds r0, #8\n"
    "    strh r0, [r5]\n"
    "    ldrb r0, [r1, #1]\n"
    "    strh r0, [r5, #2]\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldr r0, [sp, #0x1c]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_111074_12\n"
    "    mov r0, sp\n"
    "    ldrh r2, [r0, #0x20]\n"
    ".Lraw_code_0803EE94_111074_12:\n"
    "    adds r0, r3, #0\n"
    "    mov r3, sp\n"
    "    bl DrawIndexedResourceSprites\n"
    ".Lraw_code_0803EE94_111076_0:\n"
    "    ldr r2, .Lraw_code_0803EE94_111107_4\n"
    "    adds r1, r7, r2\n"
    "    ldr r3, .Lraw_code_0803EE94_111107_8\n"
    "    adds r0, r7, r3\n"
    "    ldrb r1, [r1]\n"
    "    adds r0, r0, r1\n"
    "    ldrb r0, [r0]\n"
    "    asrs r0, r6\n"
    "    movs r1, #1\n"
    "    ands r0, r1\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111083_0\n"
    "    lsls r1, r4, #2\n"
    "    add r1, r8\n"
    "    ldrb r0, [r1]\n"
    "    adds r0, #0x80\n"
    "    strh r0, [r5]\n"
    "    ldrb r0, [r1, #1]\n"
    "    strh r0, [r5, #2]\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldr r0, [sp, #0x1c]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_111081_0\n"
    "    mov r6, sp\n"
    "    ldrh r2, [r6, #0x20]\n"
    ".Lraw_code_0803EE94_111081_0:\n"
    "    adds r0, r3, #0\n"
    "    mov r3, sp\n"
    "    bl DrawIndexedResourceSprites\n"
    ".Lraw_code_0803EE94_111083_0:\n"
    "    adds r6, r4, #0\n"
    "    cmp r6, #7\n"
    "    ble .Lraw_code_0803EE94_111069_4\n"
    "    movs r0, #0xfc\n"
    "    lsls r0, r0, #1\n"
    "    adds r5, r7, r0\n"
    "    movs r1, #0xe4\n"
    "    lsls r1, r1, #1\n"
    "    adds r4, r7, r1\n"
    "    adds r0, r4, #0\n"
    "    bl UpdateIndexedResourceHandle\n"
    "    str r0, [r5]\n"
    "    ldr r1, [r4]\n"
    "    ldr r3, [r1]\n"
    "    ldrh r2, [r4, #0xc]\n"
    "    lsls r2, r2, #2\n"
    "    ldr r4, [sp, #0x80]\n"
    "    ldr r0, [r4]\n"
    "    adds r0, r0, r2\n"
    "    ldrh r2, [r0]\n"
    "    add r0, sp, #0x3c\n"
    "    ldr r3, [r3, #0x10]\n"
    "    bl _call_via_r3\n"
    "    mov r0, sl\n"
    "    mov r1, sl\n"
    "    movs r2, #0x20\n"
    "    bl memcpy\n"
    "    add r1, sp, #0x1c\n"
    "    mov r0, sl\n"
    "    ldm r0!, {r2, r3, r6}\n"
    "    stm r1!, {r2, r3, r6}\n"
    "    ldm r0!, {r2, r4, r6}\n"
    "    stm r1!, {r2, r4, r6}\n"
    "    ldm r0!, {r3, r4}\n"
    "    stm r1!, {r3, r4}\n"
    "    mov r1, sp\n"
    "    movs r6, #0xee\n"
    "    lsls r6, r6, #1\n"
    "    adds r0, r7, r6\n"
    "    ldm r0!, {r2, r3, r4}\n"
    "    stm r1!, {r2, r3, r4}\n"
    "    ldm r0!, {r2, r3, r6}\n"
    "    stm r1!, {r2, r3, r6}\n"
    "    ldr r0, [r0]\n"
    "    str r0, [r1]\n"
    "    mov r1, sp\n"
    "    movs r0, #0xe8\n"
    "    strh r0, [r1]\n"
    "    movs r0, #0x28\n"
    "    strh r0, [r1, #2]\n"
    "    movs r6, #0xb8\n"
    "    lsls r6, r6, #2\n"
    "    adds r4, r7, r6\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #6]\n"
    "    movs r1, #0xba\n"
    "    lsls r1, r1, #2\n"
    "    adds r0, r7, r1\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #4]\n"
    "    mov r0, sp\n"
    "    movs r1, #1\n"
    "    movs r2, #1\n"
    "    mov sb, r2\n"
    "    mov r3, sb\n"
    "    strh r3, [r0, #8]\n"
    "    strb r1, [r0, #0x18]\n"
    "    ldrb r0, [r5]\n"
    "    lsls r0, r0, #0x1e\n"
    "    cmp r0, #0\n"
    "    blt .Lraw_code_0803EE94_111096_12\n"
    "    b .Lraw_code_0803EE94_111121_4\n"
    ".Lraw_code_0803EE94_111096_12:\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareDmaQueue\n"
    "    adds r5, r0, #0\n"
    "    ldr r6, [sp, #0x24]\n"
    "    mov r8, r6\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    adds r2, r0, #0\n"
    "    ldr r0, [sp, #0x24]\n"
    "    movs r3, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111100_14\n"
    "    mov r0, sp\n"
    "    ldrh r3, [r0, #0x28]\n"
    ".Lraw_code_0803EE94_111100_14:\n"
    "    str r5, [sp, #0x90]\n"
    "    lsls r2, r2, #5\n"
    "    ldr r1, .Lraw_code_0803EE94_111108_0\n"
    "    adds r2, r2, r1\n"
    "    mov r0, sl\n"
    "    mov r1, r8\n"
    "    bl __21DmaTransferDescriptorPCvPvUi\n"
    "    ldr r1, [r5, #4]\n"
    "    ldr r0, [r5, #0xc]\n"
    "    cmp r1, r0\n"
    "    beq .Lraw_code_0803EE94_111108_4\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_111105_6\n"
    "    adds r0, r1, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111105_6:\n"
    "    ldr r5, [sp, #0x90]\n"
    "    ldr r0, [r5, #4]\n"
    "    adds r0, #0x10\n"
    "    str r0, [r5, #4]\n"
    "    b .Lraw_code_0803EE94_111121_4\n"
    ".Lraw_code_0803EE94_111106_0: .word gMenuGridPositions\n"
    ".Lraw_code_0803EE94_111107_0: .word 0x00002BB0\n"
    ".Lraw_code_0803EE94_111107_4: .word 0x00002B90\n"
    ".Lraw_code_0803EE94_111107_8: .word 0x00002BA7\n"
    ".Lraw_code_0803EE94_111108_0: .word 0x06010000\n"
    ".Lraw_code_0803EE94_111108_4:\n"
    "    mov r8, r1\n"
    "    mov r6, sb\n"
    "    str r6, [sp, #0x70]\n"
    "    ldr r1, [sp, #0x90]\n"
    "    ldr r0, [r1]\n"
    "    mov r2, r8\n"
    "    subs r0, r2, r0\n"
    "    asrs r4, r0, #4\n"
    "    str r4, [sp, #0x6c]\n"
    "    add r1, sp, #0x70\n"
    "    add r0, sp, #0x6c\n"
    "    cmp r4, #1\n"
    "    bhs .Lraw_code_0803EE94_111110_0\n"
    "    adds r0, r1, #0\n"
    ".Lraw_code_0803EE94_111110_0:\n"
    "    ldr r0, [r0]\n"
    "    adds r0, r4, r0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111111_14\n"
    "    lsls r4, r0, #4\n"
    "    adds r0, r4, #0\n"
    "    bl malloc\n"
    "    mov sb, r4\n"
    "    cmp r0, #0\n"
    "    bne .Lraw_code_0803EE94_111112_2\n"
    "    mov r0, sb\n"
    "    bl RetryMemoryAllocation\n"
    "    b .Lraw_code_0803EE94_111112_2\n"
    ".Lraw_code_0803EE94_111111_14:\n"
    "    movs r0, #0\n"
    "    mov sb, r0\n"
    ".Lraw_code_0803EE94_111112_2:\n"
    "    adds r5, r0, #0\n"
    "    str r5, [sp, #0x94]\n"
    "    ldr r3, [sp, #0x90]\n"
    "    ldr r2, [r3]\n"
    "    adds r3, r5, #0\n"
    "    cmp r2, r8\n"
    "    beq .Lraw_code_0803EE94_111114_8\n"
    ".Lraw_code_0803EE94_111113_0:\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_111114_0\n"
    "    adds r0, r3, #0\n"
    "    adds r1, r2, #0\n"
    "    ldm r1!, {r4, r5, r6}\n"
    "    stm r0!, {r4, r5, r6}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111114_0:\n"
    "    adds r2, #0x10\n"
    "    adds r3, #0x10\n"
    "    cmp r2, r8\n"
    "    bne .Lraw_code_0803EE94_111113_0\n"
    ".Lraw_code_0803EE94_111114_8:\n"
    "    adds r5, r3, #0\n"
    "    ldr r0, [sp, #0x70]\n"
    "    cmp r0, #1\n"
    "    bne .Lraw_code_0803EE94_111116_4\n"
    "    cmp r5, #0\n"
    "    beq .Lraw_code_0803EE94_111116_0\n"
    "    adds r0, r5, #0\n"
    "    add r1, sp, #0x3c\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111116_0:\n"
    "    adds r5, #0x10\n"
    "    b .Lraw_code_0803EE94_111118_12\n"
    ".Lraw_code_0803EE94_111116_4:\n"
    "    mov r8, r0\n"
    "    adds r2, r5, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111118_10\n"
    ".Lraw_code_0803EE94_111116_12:\n"
    "    cmp r2, #0\n"
    "    beq .Lraw_code_0803EE94_111117_12\n"
    "    adds r0, r2, #0\n"
    "    add r1, sp, #0x3c\n"
    "    ldm r1!, {r3, r5, r6}\n"
    "    stm r0!, {r3, r5, r6}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111117_12:\n"
    "    movs r4, #1\n"
    "    rsbs r4, r4, #0\n"
    "    add r8, r4\n"
    "    adds r2, #0x10\n"
    "    mov r5, r8\n"
    "    cmp r5, #0\n"
    "    bne .Lraw_code_0803EE94_111116_12\n"
    ".Lraw_code_0803EE94_111118_10:\n"
    "    adds r5, r2, #0\n"
    ".Lraw_code_0803EE94_111118_12:\n"
    "    ldr r6, [sp, #0x90]\n"
    "    ldr r2, [r6, #4]\n"
    "    ldr r0, [r6]\n"
    "    adds r1, r0, #0\n"
    "    cmp r0, r2\n"
    "    beq .Lraw_code_0803EE94_111119_14\n"
    ".Lraw_code_0803EE94_111119_8:\n"
    "    adds r1, #0x10\n"
    "    cmp r1, r2\n"
    "    bne .Lraw_code_0803EE94_111119_8\n"
    ".Lraw_code_0803EE94_111119_14:\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111120_6\n"
    "    bl free\n"
    ".Lraw_code_0803EE94_111120_6:\n"
    "    ldr r0, [sp, #0x94]\n"
    "    add r0, sb\n"
    "    ldr r1, [sp, #0x94]\n"
    "    ldr r2, [sp, #0x90]\n"
    "    str r1, [r2]\n"
    "    str r5, [r2, #4]\n"
    "    str r0, [r2, #0xc]\n"
    ".Lraw_code_0803EE94_111121_4:\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldr r0, [sp, #0x1c]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_111124_10\n"
    "    mov r4, sp\n"
    "    ldrh r2, [r4, #0x20]\n"
    ".Lraw_code_0803EE94_111124_10:\n"
    "    adds r0, r3, #0\n"
    "    mov r3, sp\n"
    "    bl DrawIndexedResourceSprites\n"
    "    movs r6, #0x8c\n"
    "    lsls r6, r6, #2\n"
    "    adds r5, r7, r6\n"
    "    movs r0, #0x80\n"
    "    lsls r0, r0, #2\n"
    "    adds r4, r7, r0\n"
    "    adds r0, r4, #0\n"
    "    bl UpdateIndexedResourceHandle\n"
    "    str r0, [r5]\n"
    "    ldr r1, [r4]\n"
    "    ldr r3, [r1]\n"
    "    ldrh r2, [r4, #0xc]\n"
    "    lsls r2, r2, #2\n"
    "    ldr r4, [sp, #0x84]\n"
    "    ldr r0, [r4]\n"
    "    adds r0, r0, r2\n"
    "    ldrh r2, [r0]\n"
    "    add r0, sp, #0x3c\n"
    "    ldr r3, [r3, #0x10]\n"
    "    bl _call_via_r3\n"
    "    mov r4, sl\n"
    "    adds r0, r4, #0\n"
    "    adds r1, r4, #0\n"
    "    movs r2, #0x20\n"
    "    bl memcpy\n"
    "    add r0, sp, #0x1c\n"
    "    ldm r4!, {r1, r2, r6}\n"
    "    stm r0!, {r1, r2, r6}\n"
    "    ldm r4!, {r1, r3, r6}\n"
    "    stm r0!, {r1, r3, r6}\n"
    "    ldm r4!, {r2, r3}\n"
    "    stm r0!, {r2, r3}\n"
    "    mov r1, sp\n"
    "    movs r4, #0x85\n"
    "    lsls r4, r4, #2\n"
    "    adds r0, r7, r4\n"
    "    ldm r0!, {r2, r3, r6}\n"
    "    stm r1!, {r2, r3, r6}\n"
    "    ldm r0!, {r2, r4, r6}\n"
    "    stm r1!, {r2, r4, r6}\n"
    "    ldr r0, [r0]\n"
    "    str r0, [r1]\n"
    "    mov r1, sp\n"
    "    movs r0, #0xe8\n"
    "    strh r0, [r1]\n"
    "    movs r0, #0x50\n"
    "    strh r0, [r1, #2]\n"
    "    movs r3, #0xb8\n"
    "    lsls r3, r3, #2\n"
    "    adds r4, r7, r3\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    mov r1, sp\n"
    "    adds r0, #2\n"
    "    strh r0, [r1, #6]\n"
    "    movs r6, #0xba\n"
    "    lsls r6, r6, #2\n"
    "    adds r0, r7, r6\n"
    "    ldr r1, [r0, #4]\n"
    "    bl GetObjPaletteBank\n"
    "    mov r1, sp\n"
    "    strh r0, [r1, #4]\n"
    "    mov r0, sp\n"
    "    movs r1, #1\n"
    "    movs r2, #1\n"
    "    mov sb, r2\n"
    "    mov r3, sb\n"
    "    strh r3, [r0, #8]\n"
    "    strb r1, [r0, #0x18]\n"
    "    ldrb r0, [r5]\n"
    "    lsls r0, r0, #0x1e\n"
    "    cmp r0, #0\n"
    "    blt .Lraw_code_0803EE94_111140_2\n"
    "    b .Lraw_code_0803EE94_111163_12\n"
    ".Lraw_code_0803EE94_111140_2:\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareDmaQueue\n"
    "    adds r5, r0, #0\n"
    "    ldr r6, [sp, #0x24]\n"
    "    mov r8, r6\n"
    "    ldr r1, [r4, #4]\n"
    "    adds r0, r4, #0\n"
    "    bl GetObjTileIndex\n"
    "    adds r2, r0, #0\n"
    "    ldr r0, [sp, #0x24]\n"
    "    movs r3, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111146_4\n"
    "    mov r0, sp\n"
    "    ldrh r3, [r0, #0x28]\n"
    ".Lraw_code_0803EE94_111146_4:\n"
    "    str r5, [sp, #0x90]\n"
    "    lsls r2, r2, #5\n"
    "    ldr r1, .Lraw_code_0803EE94_111150_8\n"
    "    adds r2, r2, r1\n"
    "    mov r0, sl\n"
    "    mov r1, r8\n"
    "    bl __21DmaTransferDescriptorPCvPvUi\n"
    "    ldr r1, [r5, #4]\n"
    "    ldr r0, [r5, #0xc]\n"
    "    cmp r1, r0\n"
    "    beq .Lraw_code_0803EE94_111150_12\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_111149_12\n"
    "    adds r0, r1, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111149_12:\n"
    "    ldr r5, [sp, #0x90]\n"
    "    ldr r0, [r5, #4]\n"
    "    adds r0, #0x10\n"
    "    str r0, [r5, #4]\n"
    "    b .Lraw_code_0803EE94_111163_12\n"
    "    .align 2, 0\n"
    ".Lraw_code_0803EE94_111150_8: .word 0x06010040\n"
    ".Lraw_code_0803EE94_111150_12:\n"
    "    mov r8, r1\n"
    "    mov r6, sb\n"
    "    str r6, [sp, #0x78]\n"
    "    ldr r1, [sp, #0x90]\n"
    "    ldr r0, [r1]\n"
    "    mov r2, r8\n"
    "    subs r0, r2, r0\n"
    "    asrs r4, r0, #4\n"
    "    str r4, [sp, #0x74]\n"
    "    add r1, sp, #0x78\n"
    "    add r0, sp, #0x74\n"
    "    cmp r4, #1\n"
    "    bhs .Lraw_code_0803EE94_111152_8\n"
    "    adds r0, r1, #0\n"
    ".Lraw_code_0803EE94_111152_8:\n"
    "    ldr r0, [r0]\n"
    "    adds r0, r4, r0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111154_6\n"
    "    lsls r4, r0, #4\n"
    "    adds r0, r4, #0\n"
    "    bl malloc\n"
    "    mov sb, r4\n"
    "    cmp r0, #0\n"
    "    bne .Lraw_code_0803EE94_111154_10\n"
    "    mov r0, sb\n"
    "    bl RetryMemoryAllocation\n"
    "    b .Lraw_code_0803EE94_111154_10\n"
    ".Lraw_code_0803EE94_111154_6:\n"
    "    movs r0, #0\n"
    "    mov sb, r0\n"
    ".Lraw_code_0803EE94_111154_10:\n"
    "    adds r5, r0, #0\n"
    "    str r5, [sp, #0x94]\n"
    "    ldr r3, [sp, #0x90]\n"
    "    ldr r2, [r3]\n"
    "    adds r3, r5, #0\n"
    "    cmp r2, r8\n"
    "    beq .Lraw_code_0803EE94_111157_0\n"
    ".Lraw_code_0803EE94_111155_8:\n"
    "    cmp r3, #0\n"
    "    beq .Lraw_code_0803EE94_111156_8\n"
    "    adds r0, r3, #0\n"
    "    adds r1, r2, #0\n"
    "    ldm r1!, {r4, r5, r6}\n"
    "    stm r0!, {r4, r5, r6}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111156_8:\n"
    "    adds r2, #0x10\n"
    "    adds r3, #0x10\n"
    "    cmp r2, r8\n"
    "    bne .Lraw_code_0803EE94_111155_8\n"
    ".Lraw_code_0803EE94_111157_0:\n"
    "    adds r5, r3, #0\n"
    "    ldr r0, [sp, #0x78]\n"
    "    cmp r0, #1\n"
    "    bne .Lraw_code_0803EE94_111158_12\n"
    "    cmp r5, #0\n"
    "    beq .Lraw_code_0803EE94_111158_8\n"
    "    adds r0, r5, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r2, r3, r4}\n"
    "    stm r0!, {r2, r3, r4}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111158_8:\n"
    "    adds r5, #0x10\n"
    "    b .Lraw_code_0803EE94_111161_4\n"
    ".Lraw_code_0803EE94_111158_12:\n"
    "    mov r8, r0\n"
    "    adds r2, r5, #0\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111161_2\n"
    ".Lraw_code_0803EE94_111159_4:\n"
    "    cmp r2, #0\n"
    "    beq .Lraw_code_0803EE94_111160_4\n"
    "    adds r0, r2, #0\n"
    "    mov r1, sl\n"
    "    ldm r1!, {r3, r5, r6}\n"
    "    stm r0!, {r3, r5, r6}\n"
    "    ldr r1, [r1]\n"
    "    str r1, [r0]\n"
    ".Lraw_code_0803EE94_111160_4:\n"
    "    movs r4, #1\n"
    "    rsbs r4, r4, #0\n"
    "    add r8, r4\n"
    "    adds r2, #0x10\n"
    "    mov r5, r8\n"
    "    cmp r5, #0\n"
    "    bne .Lraw_code_0803EE94_111159_4\n"
    ".Lraw_code_0803EE94_111161_2:\n"
    "    adds r5, r2, #0\n"
    ".Lraw_code_0803EE94_111161_4:\n"
    "    ldr r6, [sp, #0x90]\n"
    "    ldr r2, [r6, #4]\n"
    "    ldr r0, [r6]\n"
    "    adds r1, r0, #0\n"
    "    cmp r0, r2\n"
    "    beq .Lraw_code_0803EE94_111162_6\n"
    ".Lraw_code_0803EE94_111162_0:\n"
    "    adds r1, #0x10\n"
    "    cmp r1, r2\n"
    "    bne .Lraw_code_0803EE94_111162_0\n"
    ".Lraw_code_0803EE94_111162_6:\n"
    "    cmp r0, #0\n"
    "    beq .Lraw_code_0803EE94_111162_14\n"
    "    bl free\n"
    ".Lraw_code_0803EE94_111162_14:\n"
    "    ldr r0, [sp, #0x94]\n"
    "    add r0, sb\n"
    "    ldr r1, [sp, #0x94]\n"
    "    ldr r2, [sp, #0x90]\n"
    "    str r1, [r2]\n"
    "    str r5, [r2, #4]\n"
    "    str r0, [r2, #0xc]\n"
    ".Lraw_code_0803EE94_111163_12:\n"
    "    adds r0, r7, #0\n"
    "    bl GetHardwareSpriteBuffer\n"
    "    adds r3, r0, #0\n"
    "    ldr r0, [sp, #0x1c]\n"
    "    adds r1, r0, #0\n"
    "    movs r2, #0\n"
    "    cmp r1, #0\n"
    "    beq .Lraw_code_0803EE94_111166_2\n"
    "    mov r4, sp\n"
    "    ldrh r2, [r4, #0x20]\n"
    ".Lraw_code_0803EE94_111166_2:\n"
    "    adds r0, r3, #0\n"
    "    mov r3, sp\n"
    "    bl DrawIndexedResourceSprites\n"
    "    add sp, #0x98\n"
    "    pop {r3, r4, r5}\n"
    "    mov r8, r3\n"
    "    mov sb, r4\n"
    "    mov sl, r5\n"
    "    pop {r4, r5, r6, r7}\n"
    "    pop {r0}\n"
    "    bx r0\n"
    "    .align 2, 0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "\tthumb_func_start InitializeCookingIngredientSelection\n"
    "InitializeCookingIngredientSelection:\n"
    "\tpush {r4, r5, r6, r7, lr}\n"
    "\tmov r7, sl\n"
    "\tmov r6, sb\n"
    "\tmov r5, r8\n"
    "\tpush {r5, r6, r7}\n"
    "\tsub sp, #0xc8\n"
    "\tadds r7, r0, #0\n"
    "\tbl InitializeGameMenuDisplay\n"
    "\tadds r4, r7, #0\n"
    "\tadds r4, #0x78\n"
    "\tmovs r5, #0\n"
    "\tldr r1, [r7, #0x78]\n"
    "\tcmp r5, r1\n"
    "\tbeq .L08099680\n"
    "\tcmp r1, #0\n"
    "\tbeq .L08099680\n"
    "\tmovs r2, #0x84\n"
    "\tlsls r2, r2, #2\n"
    "\tadds r0, r1, r2\n"
    "\tldr r0, [r0]\n"
    "\tldr r2, [r0, #8]\n"
    "\tadds r0, r1, #0\n"
    "\tmovs r1, #3\n"
    "\tbl _call_via_r2\n"
    ".L08099680:\n"
    "\tstr r5, [r4]\n"
    "\tmovs r0, #0xa7\n"
    "\tlsls r0, r0, #2\n"
    "\tbl __builtin_new\n"
    "\tadds r6, r0, #0\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareDmaQueue\n"
    "\tadds r5, r0, #0\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareCommandList\n"
    "\tadds r2, r0, #0\n"
    "\tldr r0, .L08099740 @ =gText_Cooking_Recipe_UseIngredients\n"
    "\tstr r0, [sp]\n"
    "\tadd r4, sp, #4\n"
    "\tmovs r0, #0\n"
    "\tstrb r0, [r4]\n"
    "\tadds r0, r6, #0\n"
    "\tadds r1, r5, #0\n"
    "\tmovs r3, #8\n"
    "\tbl __20GameMenuTilemapPanelP16HardwareDmaQueueP18HardwareLinkedListUiPCcb\n"
    "\tadds r6, r7, #0\n"
    "\tadds r6, #0x78\n"
    "\tadds r5, r0, #0\n"
    "\tldr r1, [r7, #0x78]\n"
    "\tmov r8, r4\n"
    "\tcmp r5, r1\n"
    "\tbeq .L080996D4\n"
    "\tcmp r1, #0\n"
    "\tbeq .L080996D4\n"
    "\tmovs r3, #0x84\n"
    "\tlsls r3, r3, #2\n"
    "\tadds r0, r1, r3\n"
    "\tldr r0, [r0]\n"
    "\tldr r2, [r0, #8]\n"
    "\tadds r0, r1, #0\n"
    "\tmovs r1, #3\n"
    "\tbl _call_via_r2\n"
    ".L080996D4:\n"
    "\tstr r5, [r6]\n"
    "\tldr r0, [r7, #0x78]\n"
    "\tbl DrawFrame__20GameMenuTilemapPanel\n"
    "\tmovs r5, #0\n"
    "\tadds r6, r7, #0\n"
    "\tadds r6, #0x7c\n"
    "\tmov r4, sp\n"
    "\tadds r4, #0x10\n"
    "\tstr r4, [sp, #0xb8]\n"
    "\tmov r0, sp\n"
    "\tadds r0, #0x18\n"
    "\tstr r0, [sp, #0xbc]\n"
    "\tmov r1, sp\n"
    "\tadds r1, #0x20\n"
    "\tstr r1, [sp, #0xc0]\n"
    "\tadd r2, sp, #0x28\n"
    "\tmov sb, r2\n"
    "\tmovs r3, #0xe6\n"
    "\tlsls r3, r3, #1\n"
    "\tadds r3, r7, r3\n"
    "\tstr r3, [sp, #0xb4]\n"
    "\tadds r4, #0x20\n"
    "\tstr r4, [sp, #0xc4]\n"
    "\tmovs r0, #0xf8\n"
    "\tadds r0, r0, r7\n"
    "\tmov sl, r0\n"
    "\tadds r1, #0x78\n"
    "\tstr r1, [sp, #0xac]\n"
    "\tadds r2, r7, #0\n"
    "\tadds r2, #0xc8\n"
    "\tstr r2, [sp, #0xb0]\n"
    "\tldr r3, .L08099744 @ =0x00002BB0\n"
    "\tadds r4, r7, r3\n"
    ".L08099718:\n"
    "\tadds r0, r4, #0\n"
    "\tbl IsEmpty__C12RucksackItem\n"
    "\tlsls r0, r0, #0x18\n"
    "\tcmp r0, #0\n"
    "\tbne .L0809976A\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetKind__C12RucksackItem\n"
    "\tcmp r0, #0\n"
    "\tbne .L08099748\n"
    "\tadd r0, sp, #0xc\n"
    "\tadds r1, r4, #0\n"
    "\tbl GetFood__C12RucksackItem\n"
    "\tadd r0, sp, #0xc\n"
    "\tbl GetIconId__C4Food\n"
    "\tb .L08099758\n"
    "\t.align 2, 0\n"
    ".L08099740: .word gText_Cooking_Recipe_UseIngredients\n"
    ".L08099744: .word 0x00002BB0\n"
    ".L08099748:\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetArticle__C12RucksackItem\n"
    "\tadds r1, r0, #0\n"
    "\tadd r0, sp, #0x94\n"
    "\tstrb r1, [r0]\n"
    "\tbl GetIconId__C7Article\n"
    ".L08099758:\n"
    "\tlsls r0, r0, #0x10\n"
    "\tlsrs r3, r0, #0x10\n"
    "\tldr r0, [r7, #0x78]\n"
    "\tmovs r1, #1\n"
    "\tstr r1, [sp]\n"
    "\tadds r1, r5, #0\n"
    "\tldr r2, .L08099A94 @ =gCommonIndexedResourceArchive\n"
    "\tbl SetMenuGridCellIconFromArchive\n"
    ".L0809976A:\n"
    "\tadds r4, #4\n"
    "\tadds r5, #1\n"
    "\tcmp r5, #7\n"
    "\tble .L08099718\n"
    "\tadds r4, r6, #0\n"
    "\tmovs r5, #0\n"
    "\tldr r1, [r7, #0x7c]\n"
    "\tcmp r5, r1\n"
    "\tbeq .L08099792\n"
    "\tcmp r1, #0\n"
    "\tbeq .L08099792\n"
    "\tmovs r2, #0x84\n"
    "\tlsls r2, r2, #2\n"
    "\tadds r0, r1, r2\n"
    "\tldr r0, [r0]\n"
    "\tldr r2, [r0, #8]\n"
    "\tadds r0, r1, #0\n"
    "\tmovs r1, #3\n"
    "\tbl _call_via_r2\n"
    ".L08099792:\n"
    "\tstr r5, [r4]\n"
    "\tmovs r0, #0xcb\n"
    "\tlsls r0, r0, #2\n"
    "\tbl __builtin_new\n"
    "\tadds r5, r0, #0\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareDmaQueue\n"
    "\tadds r4, r0, #0\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareCommandList\n"
    "\tadds r2, r0, #0\n"
    "\tldr r0, .L08099A98 @ =gText_Cooking_Recipe_Empty\n"
    "\tstr r0, [sp]\n"
    "\tmovs r0, #0\n"
    "\tmov r3, r8\n"
    "\tstrb r0, [r3]\n"
    "\tadds r0, r5, #0\n"
    "\tadds r1, r4, #0\n"
    "\tmovs r3, #8\n"
    "\tbl __19GameMenuSpritePanelP16HardwareDmaQueueP18HardwareLinkedListUiPCcb\n"
    "\tadds r5, r6, #0\n"
    "\tadds r4, r0, #0\n"
    "\tldr r1, [r7, #0x7c]\n"
    "\tcmp r4, r1\n"
    "\tbeq .L080997E2\n"
    "\tcmp r1, #0\n"
    "\tbeq .L080997E2\n"
    "\tmovs r2, #0x84\n"
    "\tlsls r2, r2, #2\n"
    "\tadds r0, r1, r2\n"
    "\tldr r0, [r0]\n"
    "\tldr r2, [r0, #8]\n"
    "\tadds r0, r1, #0\n"
    "\tmovs r1, #3\n"
    "\tbl _call_via_r2\n"
    ".L080997E2:\n"
    "\tstr r4, [r5]\n"
    "\tldr r0, [r7, #0x7c]\n"
    "\tbl DrawFrame__19GameMenuSpritePanel\n"
    "\tldr r4, .L08099A9C @ =gUiNumberGlyphTiles\n"
    "\tmovs r3, #0xc4\n"
    "\tlsls r3, r3, #2\n"
    "\tadds r0, r7, r3\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjTileIndex\n"
    "\tadds r1, r0, #0\n"
    "\tlsls r1, r1, #5\n"
    "\tldr r0, .L08099AA0 @ =OBJ_VRAM0\n"
    "\tadds r1, r1, r0\n"
    "\tmovs r2, #0xe0\n"
    "\tlsls r2, r2, #1\n"
    "\tadds r0, r4, #0\n"
    "\tbl CopyHardwareDma3\n"
    "\tldr r6, [sp, #0xb8]\n"
    "\tmovs r0, #0\n"
    "\tstr r0, [sp, #0x10]\n"
    "\tstrh r0, [r6, #4]\n"
    "\tldr r1, [sp, #0xbc]\n"
    "\tstr r0, [sp, #0x18]\n"
    "\tstrh r0, [r1, #4]\n"
    "\tldr r1, [sp, #0xc0]\n"
    "\tmov r8, r1\n"
    "\tstr r0, [sp, #0x20]\n"
    "\tstrh r0, [r1, #4]\n"
    "\tstr r0, [sp, #0x28]\n"
    "\tmov r2, sb\n"
    "\tstrh r0, [r2, #4]\n"
    "\tmovs r3, #0xe4\n"
    "\tlsls r3, r3, #1\n"
    "\tadds r0, r7, r3\n"
    "\tldr r1, [r0]\n"
    "\tldr r3, [r1]\n"
    "\tldrh r2, [r0, #0xc]\n"
    "\tlsls r2, r2, #2\n"
    "\tldr r4, [sp, #0xb4]\n"
    "\tldr r0, [r4]\n"
    "\tadds r0, r0, r2\n"
    "\tldrh r2, [r0]\n"
    "\tadd r0, sp, #0x30\n"
    "\tldr r3, [r3, #0x10]\n"
    "\tbl _call_via_r3\n"
    "\tldr r5, [sp, #0xc4]\n"
    "\tadds r0, r5, #0\n"
    "\tadds r1, r5, #0\n"
    "\tmovs r2, #0x20\n"
    "\tbl memcpy\n"
    "\tadds r1, r6, #0\n"
    "\tadds r0, r5, #0\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3}\n"
    "\tstm r1!, {r2, r3}\n"
    "\tldr r4, [sp, #0x20]\n"
    "\tmovs r1, #0xba\n"
    "\tlsls r1, r1, #2\n"
    "\tadds r0, r7, r1\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tldr r2, .L08099AA4 @ =OBJ_PLTT\n"
    "\tmov sb, r2\n"
    "\tadds r1, r0, r2\n"
    "\tldr r0, [sp, #0x20]\n"
    "\tmovs r2, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08099882\n"
    "\tmov r3, r8\n"
    "\tldrh r2, [r3, #4]\n"
    ".L08099882:\n"
    "\tadds r0, r4, #0\n"
    "\tbl CopyHardwareDma3\n"
    "\tmov r0, sl\n"
    "\tldr r4, [r0]\n"
    "\tldr r0, [sp, #0xac]\n"
    "\tldr r3, [r4, #0xc]\n"
    "\tmov r1, sl\n"
    "\tmovs r2, #1\n"
    "\tbl _call_via_r3\n"
    "\tadd r0, sp, #0x98\n"
    "\tldr r0, [r0]\n"
    "\tldrh r2, [r0]\n"
    "\tadds r0, r5, #0\n"
    "\tldr r3, [r4, #0x10]\n"
    "\tmov r1, sl\n"
    "\tbl _call_via_r3\n"
    "\tadds r0, r5, #0\n"
    "\tadds r1, r5, #0\n"
    "\tmovs r2, #0x20\n"
    "\tbl memcpy\n"
    "\tadds r1, r6, #0\n"
    "\tadds r0, r5, #0\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3}\n"
    "\tstm r1!, {r2, r3}\n"
    "\tldr r4, [sp, #0x20]\n"
    "\tmovs r1, #0xc8\n"
    "\tlsls r1, r1, #2\n"
    "\tadds r0, r7, r1\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tmov r2, sb\n"
    "\tadds r1, r0, r2\n"
    "\tldr r0, [sp, #0x20]\n"
    "\tmovs r2, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L080998E2\n"
    "\tmov r3, r8\n"
    "\tldrh r2, [r3, #4]\n"
    ".L080998E2:\n"
    "\tadds r0, r4, #0\n"
    "\tbl CopyHardwareDma3\n"
    "\tldr r0, [sp, #0xc4]\n"
    "\tldr r1, [sp, #0xb0]\n"
    "\tmovs r2, #0\n"
    "\tbl GetGroupData__C22IndexedResourceArchiveUi\n"
    "\tldr r1, [sp, #0xb8]\n"
    "\tldr r0, [sp, #0xc4]\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r4}\n"
    "\tstm r1!, {r2, r4}\n"
    "\tldr r4, [sp, #0x20]\n"
    "\tmovs r3, #0xbe\n"
    "\tlsls r3, r3, #2\n"
    "\tadds r0, r7, r3\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tmov r2, sb\n"
    "\tadds r1, r0, r2\n"
    "\tldr r0, [sp, #0x20]\n"
    "\tmovs r2, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08099922\n"
    "\tldr r3, [sp, #0xc0]\n"
    "\tldrh r2, [r3, #4]\n"
    ".L08099922:\n"
    "\tadds r0, r4, #0\n"
    "\tbl CopyHardwareDma3\n"
    "\tldr r4, [sp, #0x18]\n"
    "\tmovs r1, #0xbc\n"
    "\tlsls r1, r1, #2\n"
    "\tadds r0, r7, r1\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjTileIndex\n"
    "\tlsls r0, r0, #5\n"
    "\tldr r2, .L08099AA0 @ =OBJ_VRAM0\n"
    "\tadds r1, r0, r2\n"
    "\tldr r0, [sp, #0x18]\n"
    "\tmovs r2, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08099948\n"
    "\tldr r3, [sp, #0xbc]\n"
    "\tldrh r2, [r3, #4]\n"
    ".L08099948:\n"
    "\tadds r0, r4, #0\n"
    "\tbl CopyHardwareDma3\n"
    "\tmovs r4, #0xc0\n"
    "\tlsls r4, r4, #2\n"
    "\tadds r0, r7, r4\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjTileIndex\n"
    "\tadds r1, r0, #0\n"
    "\tlsls r1, r1, #5\n"
    "\tldr r0, .L08099AA0 @ =OBJ_VRAM0\n"
    "\tadds r1, r1, r0\n"
    "\tmovs r2, #0xe0\n"
    "\tlsls r2, r2, #3\n"
    "\tmovs r0, #0\n"
    "\tbl FillHardwareDma3\n"
    "\tmovs r5, #0\n"
    "\tadd r1, sp, #0xa0\n"
    "\tmov r8, r1\n"
    "\tmovs r2, #1\n"
    "\tmov sb, r2\n"
    "\tmovs r3, #2\n"
    "\tmov sl, r3\n"
    "\tadd r6, sp, #0xa4\n"
    "\tmov r4, sp\n"
    "\tadds r4, #0x54\n"
    "\tstr r4, [sp, #0xa8]\n"
    ".L08099982:\n"
    "\tldr r0, .L08099AA8 @ =gText_Cooking_Recipe_StorageHeader\n"
    "\tadds r0, r5, r0\n"
    "\tldrb r4, [r0]\n"
    "\tcmp r4, #0\n"
    "\tbeq .L080999DE\n"
    "\tmov r1, sb\n"
    "\tmov r0, r8\n"
    "\tstrh r1, [r0]\n"
    "\tmov r2, sl\n"
    "\tstrh r2, [r0, #2]\n"
    "\tldr r0, [r0]\n"
    "\tadd r1, sp, #0x54\n"
    "\tmovs r2, #0\n"
    "\tbl Clear2DGfxBuffer\n"
    "\tmov r3, sb\n"
    "\tstrh r3, [r6]\n"
    "\tmov r0, sl\n"
    "\tstrh r0, [r6, #2]\n"
    "\tldr r0, [r6]\n"
    "\tstr r4, [sp]\n"
    "\tmovs r1, #0\n"
    "\tstr r1, [sp, #4]\n"
    "\tmov r2, sb\n"
    "\tstr r2, [sp, #8]\n"
    "\tadd r1, sp, #0x54\n"
    "\tmovs r2, #0\n"
    "\tmovs r3, #0\n"
    "\tbl DrawCharacterGlyphTo2DGfxBufferExt\n"
    "\tmovs r3, #0xc0\n"
    "\tlsls r3, r3, #2\n"
    "\tadds r0, r7, r3\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjTileIndex\n"
    "\tadds r1, r0, #0\n"
    "\tlsls r0, r5, #1\n"
    "\tadds r1, r1, r0\n"
    "\tlsls r1, r1, #5\n"
    "\tldr r4, .L08099AA0 @ =OBJ_VRAM0\n"
    "\tadds r1, r1, r4\n"
    "\tldr r0, [sp, #0xa8]\n"
    "\tmovs r2, #0x40\n"
    "\tbl CopyHardwareDma3\n"
    ".L080999DE:\n"
    "\tadds r5, #1\n"
    "\tcmp r5, #0x10\n"
    "\tble .L08099982\n"
    "\tmovs r0, #0xc2\n"
    "\tlsls r0, r0, #2\n"
    "\tadds r4, r7, r0\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tldr r1, .L08099AA4 @ =OBJ_PLTT\n"
    "\tadds r0, r0, r1\n"
    "\tmovs r2, #0xf8\n"
    "\tlsls r2, r2, #2\n"
    "\tadds r1, r2, #0\n"
    "\tstrh r1, [r0]\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tldr r3, .L08099AAC\n"
    "\tadds r0, r0, r3\n"
    "\tmovs r1, #0\n"
    "\tstrh r1, [r0]\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #5\n"
    "\tldr r4, .L08099AB0\n"
    "\tadds r0, r0, r4\n"
    "\tldr r2, .L08099AB4 @ =0x00004218\n"
    "\tadds r1, r2, #0\n"
    "\tstrh r1, [r0]\n"
    "\tldr r0, .L08099AB8 @ =0x00030003\n"
    "\tldr r4, .L08099ABC @ =0x00002BD0\n"
    "\tadds r1, r7, r4\n"
    "\tmovs r2, #0xc0\n"
    "\tlsls r2, r2, #2\n"
    "\tbl FillHardwareDma3\n"
    "\tmovs r3, #0\n"
    "\tldr r6, .L08099AC0 @ =gMenuGridTilePositions\n"
    "\tldr r5, .L08099AC4 @ =0x0000101C\n"
    ".L08099A3A:\n"
    "\tadds r3, #1\n"
    "\tlsls r0, r3, #2\n"
    "\tadds r0, r0, r6\n"
    "\tldrb r1, [r0]\n"
    "\tldrb r2, [r0, #1]\n"
    "\tadds r0, r1, #1\n"
    "\tlsls r0, r0, #1\n"
    "\tlsls r2, r2, #6\n"
    "\tadds r0, r0, r4\n"
    "\tadds r0, r2, r0\n"
    "\tadds r0, r0, r7\n"
    "\tlsls r1, r1, #1\n"
    "\tadds r1, r1, r4\n"
    "\tadds r2, r2, r1\n"
    "\tadds r2, r2, r7\n"
    "\tmovs r1, #1\n"
    ".L08099A5A:\n"
    "\tstrh r5, [r2]\n"
    "\tstrh r5, [r0]\n"
    "\tadds r0, #0x40\n"
    "\tadds r2, #0x40\n"
    "\tsubs r1, #1\n"
    "\tcmp r1, #0\n"
    "\tbge .L08099A5A\n"
    "\tcmp r3, #7\n"
    "\tble .L08099A3A\n"
    "\tmovs r3, #8\n"
    "\tldr r4, .L08099AC8 @ =0x00002BEC\n"
    "\tadds r0, r7, r4\n"
    "\tmovs r2, #2\n"
    "\tmovs r1, #0xb\n"
    ".L08099A76:\n"
    "\tstrh r3, [r0]\n"
    "\tstrh r2, [r0, #2]\n"
    "\tadds r0, #0x40\n"
    "\tsubs r1, #1\n"
    "\tcmp r1, #0\n"
    "\tbge .L08099A76\n"
    "\tadd sp, #0xc8\n"
    "\tpop {r3, r4, r5}\n"
    "\tmov r8, r3\n"
    "\tmov sb, r4\n"
    "\tmov sl, r5\n"
    "\tpop {r4, r5, r6, r7}\n"
    "\tpop {r0}\n"
    "\tbx r0\n"
    "\t.align 2, 0\n"
    ".L08099A94: .word gCommonIndexedResourceArchive\n"
    ".L08099A98: .word gText_Cooking_Recipe_Empty\n"
    ".L08099A9C: .word gUiNumberGlyphTiles\n"
    ".L08099AA0: .word OBJ_VRAM0\n"
    ".L08099AA4: .word OBJ_PLTT\n"
    ".L08099AA8: .word gText_Cooking_Recipe_StorageHeader\n"
    ".L08099AAC: .word OBJ_PLTT + 2\n"
    ".L08099AB0: .word OBJ_PLTT + 2 * 2\n"
    ".L08099AB4: .word 0x00004218\n"
    ".L08099AB8: .word 0x00030003\n"
    ".L08099ABC: .word 0x00002BD0\n"
    ".L08099AC0: .word gMenuGridTilePositions\n"
    ".L08099AC4: .word 0x0000101C\n"
    ".L08099AC8: .word 0x00002BEC\n"
    "\n"
    "\tthumb_func_start RenderCookingIngredientSelection\n"
    "RenderCookingIngredientSelection:\n"
    "\tpush {r4, r5, r6, r7, lr}\n"
    "\tmov r7, sl\n"
    "\tmov r6, sb\n"
    "\tmov r5, r8\n"
    "\tpush {r5, r6, r7}\n"
    "\tsub sp, #0x98\n"
    "\tadds r7, r0, #0\n"
    "\tmov r1, sp\n"
    "\tmovs r2, #0\n"
    "\tmovs r0, #0\n"
    "\tstrh r0, [r1]\n"
    "\tstrh r0, [r1, #2]\n"
    "\tstrh r0, [r1, #4]\n"
    "\tstrh r0, [r1, #6]\n"
    "\tstrh r0, [r1, #8]\n"
    "\tstr r0, [sp, #0xc]\n"
    "\tstrb r2, [r1, #0x10]\n"
    "\tstrb r2, [r1, #0x11]\n"
    "\tstr r0, [sp, #0x14]\n"
    "\tstrb r2, [r1, #0x18]\n"
    "\tadd r5, sp, #0x1c\n"
    "\tstr r0, [sp, #0x1c]\n"
    "\tstrh r0, [r5, #4]\n"
    "\tadd r4, sp, #0x24\n"
    "\tstr r0, [sp, #0x24]\n"
    "\tstrh r0, [r4, #4]\n"
    "\tadd r1, sp, #0x2c\n"
    "\tstr r0, [sp, #0x2c]\n"
    "\tstrh r0, [r1, #4]\n"
    "\tadd r1, sp, #0x34\n"
    "\tstr r0, [sp, #0x34]\n"
    "\tstrh r0, [r1, #4]\n"
    "\tadds r0, r7, #0\n"
    "\tbl RenderCookingCursor\n"
    "\tldr r1, .L08099C18 @ =0x00000369\n"
    "\tadds r0, r7, r1\n"
    "\tldrb r0, [r0]\n"
    "\tmovs r2, #0\n"
    "\tstr r2, [sp, #0x7c]\n"
    "\tcmp r0, #0\n"
    "\tbne .L08099B24\n"
    "\t.ifdef REGION_DE\n"
    "\tmovs r3, #0x16\n"
    "\t.else\n"
    "\tmovs r3, #0x18\n"
    "\t.endif\n"
    "\tstr r3, [sp, #0x7c]\n"
    ".L08099B24:\n"
    "\tldr r1, .L08099C1C @ =0xFFFFFCFF\n"
    "\tldr r0, [sp, #0x5c]\n"
    "\tands r0, r1\n"
    "\tldr r4, .L08099C20 @ =0xFFFFF3FF\n"
    "\tands r0, r4\n"
    "\tmovs r1, #0x80\n"
    "\tlsls r1, r1, #5\n"
    "\torrs r0, r1\n"
    "\tldr r1, .L08099C24 @ =0xFFFFDFFF\n"
    "\tands r0, r1\n"
    "\tldr r1, .L08099C28 @ =0xFFFF3FFF\n"
    "\tands r0, r1\n"
    "\tmovs r1, #0x80\n"
    "\tlsls r1, r1, #8\n"
    "\torrs r0, r1\n"
    "\tldr r1, .L08099C2C @ =0xF1FFFFFF\n"
    "\tands r0, r1\n"
    "\tldr r1, .L08099C30 @ =0xEFFFFFFF\n"
    "\tands r0, r1\n"
    "\tldr r1, .L08099C34 @ =0xDFFFFFFF\n"
    "\tands r0, r1\n"
    "\tldr r1, .L08099C38 @ =0x3FFFFFFF\n"
    "\tands r0, r1\n"
    "\tstr r0, [sp, #0x5c]\n"
    "\tmovs r5, #0xc2\n"
    "\tlsls r5, r5, #2\n"
    "\tadds r0, r7, r5\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjPaletteBank\n"
    "\tlsls r0, r0, #0x10\n"
    "\tlsrs r0, r0, #0x10\n"
    "\tmovs r1, #0xf\n"
    "\tands r0, r1\n"
    "\tlsls r0, r0, #0xc\n"
    "\tldr r2, .L08099C3C @ =0xFFFF0FFF\n"
    "\tadd r3, sp, #0x5c\n"
    "\tldr r1, [r3, #4]\n"
    "\tands r1, r2\n"
    "\torrs r1, r0\n"
    "\tldr r0, .L08099C40 @ =0x0000FFFF\n"
    "\tands r1, r0\n"
    "\tands r1, r4\n"
    "\tmovs r0, #0x80\n"
    "\tlsls r0, r0, #3\n"
    "\torrs r1, r0\n"
    "\tstr r1, [r3, #4]\n"
    "\tldr r1, .L08099C44 @ =0xFFFFFF00\n"
    "\tldr r0, [sp, #0x5c]\n"
    "\tands r0, r1\n"
    "\tstr r0, [sp, #0x5c]\n"
    "\tmov sb, r3\n"
    "\tldr r6, [sp, #0x7c]\n"
    "\tcmp r6, #0\n"
    "\tbeq .L08099C54\n"
    "\tmovs r4, #0\n"
    "\tmovs r0, #0x9d\n"
    "\tlsls r0, r0, #2\n"
    "\tadds r0, r7, r0\n"
    "\tstr r0, [sp, #0x80]\n"
    "\tadd r1, sp, #0x3c\n"
    "\tmov sl, r1\n"
    "\tmovs r2, #0xe6\n"
    "\tlsls r2, r2, #1\n"
    "\tadds r2, r7, r2\n"
    "\tstr r2, [sp, #0x84]\n"
    "\tmovs r3, #0x81\n"
    "\tlsls r3, r3, #2\n"
    "\tadds r3, r7, r3\n"
    "\tstr r3, [sp, #0x88]\n"
    "\tsubs r5, #8\n"
    "\tadds r5, r7, r5\n"
    "\tstr r5, [sp, #0x8c]\n"
    "\tmovs r6, #0xb8\n"
    "\tmov r8, sb\n"
    ".L08099BBA:\n"
    "\tldr r1, .L08099C48 @ =0x000001FF\n"
    "\tands r1, r6\n"
    "\tlsls r1, r1, #0x10\n"
    "\tldr r2, .L08099C4C @ =0xFE00FFFF\n"
    "\tldr r0, [sp, #0x5c]\n"
    "\tands r0, r2\n"
    "\torrs r0, r1\n"
    "\tstr r0, [sp, #0x5c]\n"
    "\tldr r0, [sp, #0x8c]\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjTileIndex\n"
    "\tlsls r1, r4, #1\n"
    "\tadds r0, r0, r1\n"
    "\tldr r1, [sp, #0x7c]\n"
    "\tadds r0, r0, r1\n"
    "\tlsls r0, r0, #0x16\n"
    "\tlsrs r0, r0, #0x16\n"
    "\tldr r2, .L08099C50 @ =0xFFFFFC00\n"
    "\tmov r3, r8\n"
    "\tldr r1, [r3, #4]\n"
    "\tands r1, r2\n"
    "\torrs r1, r0\n"
    "\tstr r1, [r3, #4]\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareSpriteBuffer\n"
    "\tadds r3, r0, #0\n"
    "\tldrb r2, [r3]\n"
    "\tcmp r2, #0x7f\n"
    "\tbhi .L08099C0C\n"
    "\tlsls r1, r2, #3\n"
    "\tadds r1, #4\n"
    "\tadds r1, r3, r1\n"
    "\tldr r0, [sp, #0x5c]\n"
    "\tstr r0, [r1]\n"
    "\tmov r5, sb\n"
    "\tldrh r0, [r5, #4]\n"
    "\tstrh r0, [r1, #4]\n"
    "\tadds r0, r2, #1\n"
    "\tstrb r0, [r3]\n"
    ".L08099C0C:\n"
    "\tadds r6, #8\n"
    "\tadds r4, #1\n"
    "\t.ifdef REGION_DE\n"
    "\tcmp r4, #4\n"
    "\t.else\n"
    "\tcmp r4, #3\n"
    "\t.endif\n"
    "\tble .L08099BBA\n"
    "\tb .L08099CE4\n"
    "\t.align 2, 0\n"
    ".L08099C18: .word 0x00000369\n"
    ".L08099C1C: .word 0xFFFFFCFF\n"
    ".L08099C20: .word 0xFFFFF3FF\n"
    ".L08099C24: .word 0xFFFFDFFF\n"
    ".L08099C28: .word 0xFFFF3FFF\n"
    ".L08099C2C: .word 0xF1FFFFFF\n"
    ".L08099C30: .word 0xEFFFFFFF\n"
    ".L08099C34: .word 0xDFFFFFFF\n"
    ".L08099C38: .word 0x3FFFFFFF\n"
    ".L08099C3C: .word 0xFFFF0FFF\n"
    ".L08099C40: .word 0x0000FFFF\n"
    ".L08099C44: .word 0xFFFFFF00\n"
    ".L08099C48: .word 0x000001FF\n"
    ".L08099C4C: .word 0xFE00FFFF\n"
    ".L08099C50: .word 0xFFFFFC00\n"
    ".L08099C54:\n"
    "\tmovs r5, #0\n"
    "\tmovs r6, #0x9d\n"
    "\tlsls r6, r6, #2\n"
    "\tadds r6, r7, r6\n"
    "\tstr r6, [sp, #0x80]\n"
    "\tadd r0, sp, #0x3c\n"
    "\tmov sl, r0\n"
    "\tmovs r1, #0xe6\n"
    "\tlsls r1, r1, #1\n"
    "\tadds r1, r7, r1\n"
    "\tstr r1, [sp, #0x84]\n"
    "\tmovs r2, #0x81\n"
    "\tlsls r2, r2, #2\n"
    "\tadds r2, r7, r2\n"
    "\tstr r2, [sp, #0x88]\n"
    "\tmov r4, sb\n"
    "\tmovs r3, #0x88\n"
    "\tmov r8, r3\n"
    "\tmovs r6, #0xc0\n"
    "\tlsls r6, r6, #2\n"
    "\tadds r6, r7, r6\n"
    "\tstr r6, [sp, #0x90]\n"
    ".L08099C80:\n"
    "\tldr r1, .L08099E78 @ =0x000001FF\n"
    "\tadds r0, r1, #0\n"
    "\tmov r2, r8\n"
    "\tands r2, r0\n"
    "\tldrh r0, [r4, #2]\n"
    "\tldr r3, .L08099E7C @ =0xFFFFFE00\n"
    "\tadds r1, r3, #0\n"
    "\tands r0, r1\n"
    "\torrs r0, r2\n"
    "\tstrh r0, [r4, #2]\n"
    "\tldr r6, [sp, #0x90]\n"
    "\tldr r1, [r6, #4]\n"
    "\tadds r0, r6, #0\n"
    "\tbl GetObjTileIndex\n"
    "\tlsls r1, r5, #1\n"
    "\tadds r0, r0, r1\n"
    "\tldr r1, [sp, #0x7c]\n"
    "\tadds r0, r0, r1\n"
    "\tldr r2, .L08099E80 @ =0x000003FF\n"
    "\tadds r1, r2, #0\n"
    "\tands r0, r1\n"
    "\tldrh r1, [r4, #4]\n"
    "\tldr r3, .L08099E84 @ =0xFFFFFC00\n"
    "\tadds r2, r3, #0\n"
    "\tands r1, r2\n"
    "\torrs r1, r0\n"
    "\tstrh r1, [r4, #4]\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareSpriteBuffer\n"
    "\tadds r3, r0, #0\n"
    "\tldrb r2, [r3]\n"
    "\tcmp r2, #0x7f\n"
    "\tbhi .L08099CDA\n"
    "\tlsls r1, r2, #3\n"
    "\tadds r1, #4\n"
    "\tadds r1, r3, r1\n"
    "\tldr r0, [sp, #0x5c]\n"
    "\tstr r0, [r1]\n"
    "\tmov r6, sb\n"
    "\tldrh r0, [r6, #4]\n"
    "\tstrh r0, [r1, #4]\n"
    "\tadds r0, r2, #1\n"
    "\tstrb r0, [r3]\n"
    ".L08099CDA:\n"
    "\tmovs r0, #8\n"
    "\tadd r8, r0\n"
    "\tadds r5, #1\n"
    "\t.ifdef REGION_DE\n"
    "\tcmp r5, #0xa\n"
    "\t.else\n"
    "\tcmp r5, #0xb\n"
    "\t.endif\n"
    "\tble .L08099C80\n"
    ".L08099CE4:\n"
    "\tldr r1, .L08099E88 @ =0x00000369\n"
    "\tadds r0, r7, r1\n"
    "\tldrb r0, [r0]\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08099D7C\n"
    "\tmov r3, sb\n"
    "\tldrb r2, [r3, #3]\n"
    "\tmovs r1, #0x3f\n"
    "\tadds r0, r1, #0\n"
    "\tands r0, r2\n"
    "\tstrb r0, [r3, #3]\n"
    "\tmovs r2, #0x18\n"
    "\tadd r0, sp, #0x5c\n"
    "\tstrb r2, [r0]\n"
    "\tldrb r0, [r3, #1]\n"
    "\tands r1, r0\n"
    "\tstrb r1, [r3, #1]\n"
    "\tmovs r5, #0\n"
    "\tmov r4, sb\n"
    "\tmovs r6, #0xd0\n"
    "\tmov r8, r6\n"
    "\tmovs r0, #0xc4\n"
    "\tlsls r0, r0, #2\n"
    "\tadds r0, r7, r0\n"
    "\tstr r0, [sp, #0x90]\n"
    ".L08099D16:\n"
    "\tldr r1, .L08099E78 @ =0x000001FF\n"
    "\tadds r0, r1, #0\n"
    "\tmov r2, r8\n"
    "\tands r2, r0\n"
    "\tldrh r0, [r4, #2]\n"
    "\tldr r3, .L08099E7C @ =0xFFFFFE00\n"
    "\tadds r1, r3, #0\n"
    "\tands r0, r1\n"
    "\torrs r0, r2\n"
    "\tstrh r0, [r4, #2]\n"
    "\tldr r6, [sp, #0x90]\n"
    "\tldr r1, [r6, #4]\n"
    "\tadds r0, r6, #0\n"
    "\tbl GetObjTileIndex\n"
    "\tldr r2, .L08099E88 @ =0x00000369\n"
    "\tadds r1, r7, r2\n"
    "\tadds r1, r1, r5\n"
    "\tldrb r2, [r1]\n"
    "\tadds r2, r2, r0\n"
    "\tldr r3, .L08099E80 @ =0x000003FF\n"
    "\tadds r0, r3, #0\n"
    "\tands r2, r0\n"
    "\tldrh r0, [r4, #4]\n"
    "\tldr r6, .L08099E84 @ =0xFFFFFC00\n"
    "\tadds r1, r6, #0\n"
    "\tands r0, r1\n"
    "\torrs r0, r2\n"
    "\tstrh r0, [r4, #4]\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareSpriteBuffer\n"
    "\tadds r3, r0, #0\n"
    "\tldrb r2, [r3]\n"
    "\tcmp r2, #0x7f\n"
    "\tbhi .L08099D72\n"
    "\tlsls r1, r2, #3\n"
    "\tadds r1, #4\n"
    "\tadds r1, r3, r1\n"
    "\tldr r0, [sp, #0x5c]\n"
    "\tstr r0, [r1]\n"
    "\tmov r6, sb\n"
    "\tldrh r0, [r6, #4]\n"
    "\tstrh r0, [r1, #4]\n"
    "\tadds r0, r2, #1\n"
    "\tstrb r0, [r3]\n"
    ".L08099D72:\n"
    "\tmovs r0, #8\n"
    "\tadd r8, r0\n"
    "\tadds r5, #1\n"
    "\tcmp r5, #2\n"
    "\tble .L08099D16\n"
    ".L08099D7C:\n"
    "\tmovs r1, #0xa8\n"
    "\tlsls r1, r1, #2\n"
    "\tadds r5, r7, r1\n"
    "\tmovs r2, #0x9c\n"
    "\tlsls r2, r2, #2\n"
    "\tadds r4, r7, r2\n"
    "\tadds r0, r4, #0\n"
    "\tbl UpdateIndexedResourceHandle\n"
    "\tstr r0, [r5]\n"
    "\tldr r1, [r4]\n"
    "\tldr r3, [r1]\n"
    "\tldrh r2, [r4, #0xc]\n"
    "\tlsls r2, r2, #2\n"
    "\tldr r4, [sp, #0x80]\n"
    "\tldr r0, [r4]\n"
    "\tadds r0, r0, r2\n"
    "\tldrh r2, [r0]\n"
    "\tadd r0, sp, #0x3c\n"
    "\tldr r3, [r3, #0x10]\n"
    "\tbl _call_via_r3\n"
    "\tmov r0, sl\n"
    "\tmov r1, sl\n"
    "\tmovs r2, #0x20\n"
    "\tbl memcpy\n"
    "\tadd r1, sp, #0x1c\n"
    "\tmov r0, sl\n"
    "\tldm r0!, {r2, r3, r6}\n"
    "\tstm r1!, {r2, r3, r6}\n"
    "\tldm r0!, {r2, r4, r6}\n"
    "\tstm r1!, {r2, r4, r6}\n"
    "\tldm r0!, {r3, r4}\n"
    "\tstm r1!, {r3, r4}\n"
    "\tmov r1, sp\n"
    "\tmovs r6, #0xa1\n"
    "\tlsls r6, r6, #2\n"
    "\tadds r0, r7, r6\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3, r6}\n"
    "\tstm r1!, {r2, r3, r6}\n"
    "\tldr r0, [r0]\n"
    "\tstr r0, [r1]\n"
    "\tmovs r6, #0xc6\n"
    "\tlsls r6, r6, #2\n"
    "\tadds r4, r7, r6\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjTileIndex\n"
    "\tmov r1, sp\n"
    "\tstrh r0, [r1, #6]\n"
    "\tmovs r1, #0xc8\n"
    "\tlsls r1, r1, #2\n"
    "\tadds r0, r7, r1\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjPaletteBank\n"
    "\tmov r1, sp\n"
    "\tstrh r0, [r1, #4]\n"
    "\tmovs r0, #2\n"
    "\tstrh r0, [r1, #8]\n"
    "\tmov r0, sp\n"
    "\tmovs r2, #1\n"
    "\tmov sb, r2\n"
    "\tmov r3, sb\n"
    "\tstrb r3, [r0, #0x18]\n"
    "\tldrb r0, [r5]\n"
    "\tlsls r0, r0, #0x1e\n"
    "\tcmp r0, #0\n"
    "\tblt .L08099E10\n"
    "\tb .L08099F60\n"
    ".L08099E10:\n"
    "\tldr r0, [sp, #0x24]\n"
    "\tmovs r1, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08099E1C\n"
    "\tmov r5, sp\n"
    "\tldrh r1, [r5, #0x28]\n"
    ".L08099E1C:\n"
    "\tcmp r1, #0\n"
    "\tbne .L08099E22\n"
    "\tb .L08099F60\n"
    ".L08099E22:\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareDmaQueue\n"
    "\tadds r5, r0, #0\n"
    "\tldr r6, [sp, #0x24]\n"
    "\tmov r8, r6\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjTileIndex\n"
    "\tadds r2, r0, #0\n"
    "\tldr r0, [sp, #0x24]\n"
    "\tmovs r3, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08099E44\n"
    "\tmov r0, sp\n"
    "\tldrh r3, [r0, #0x28]\n"
    ".L08099E44:\n"
    "\tstr r5, [sp, #0x90]\n"
    "\tlsls r2, r2, #5\n"
    "\tldr r1, .L08099E8C @ =OBJ_VRAM0\n"
    "\tadds r2, r2, r1\n"
    "\tmov r0, sl\n"
    "\tmov r1, r8\n"
    "\tbl __21DmaTransferDescriptorPCvPvUi\n"
    "\tldr r1, [r5, #4]\n"
    "\tldr r0, [r5, #0xc]\n"
    "\tcmp r1, r0\n"
    "\tbeq .L08099E90\n"
    "\tcmp r1, #0\n"
    "\tbeq .L08099E6C\n"
    "\tadds r0, r1, #0\n"
    "\tmov r1, sl\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L08099E6C:\n"
    "\tldr r5, [sp, #0x90]\n"
    "\tldr r0, [r5, #4]\n"
    "\tadds r0, #0x10\n"
    "\tstr r0, [r5, #4]\n"
    "\tb .L08099F60\n"
    "\t.align 2, 0\n"
    ".L08099E78: .word 0x000001FF\n"
    ".L08099E7C: .word 0xFFFFFE00\n"
    ".L08099E80: .word 0x000003FF\n"
    ".L08099E84: .word 0xFFFFFC00\n"
    ".L08099E88: .word 0x00000369\n"
    ".L08099E8C: .word OBJ_VRAM0\n"
    ".L08099E90:\n"
    "\tmov r8, r1\n"
    "\tmov r6, sb\n"
    "\tstr r6, [sp, #0x68]\n"
    "\tldr r1, [sp, #0x90]\n"
    "\tldr r0, [r1]\n"
    "\tmov r2, r8\n"
    "\tsubs r0, r2, r0\n"
    "\tasrs r4, r0, #4\n"
    "\tstr r4, [sp, #0x64]\n"
    "\tadd r1, sp, #0x68\n"
    "\tadd r0, sp, #0x64\n"
    "\tcmp r4, #1\n"
    "\tbhs .L08099EAC\n"
    "\tadds r0, r1, #0\n"
    ".L08099EAC:\n"
    "\tldr r0, [r0]\n"
    "\tadds r0, r4, r0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08099ECA\n"
    "\tlsls r4, r0, #4\n"
    "\tadds r0, r4, #0\n"
    "\tbl malloc\n"
    "\tmov sb, r4\n"
    "\tcmp r0, #0\n"
    "\tbne .L08099ECE\n"
    "\tmov r0, sb\n"
    "\tbl RetryMemoryAllocation\n"
    "\tb .L08099ECE\n"
    ".L08099ECA:\n"
    "\tmovs r0, #0\n"
    "\tmov sb, r0\n"
    ".L08099ECE:\n"
    "\tadds r5, r0, #0\n"
    "\tstr r5, [sp, #0x94]\n"
    "\tldr r3, [sp, #0x90]\n"
    "\tldr r2, [r3]\n"
    "\tadds r3, r5, #0\n"
    "\tcmp r2, r8\n"
    "\tbeq .L08099EF4\n"
    ".L08099EDC:\n"
    "\tcmp r3, #0\n"
    "\tbeq .L08099EEC\n"
    "\tadds r0, r3, #0\n"
    "\tadds r1, r2, #0\n"
    "\tldm r1!, {r4, r5, r6}\n"
    "\tstm r0!, {r4, r5, r6}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L08099EEC:\n"
    "\tadds r2, #0x10\n"
    "\tadds r3, #0x10\n"
    "\tcmp r2, r8\n"
    "\tbne .L08099EDC\n"
    ".L08099EF4:\n"
    "\tadds r5, r3, #0\n"
    "\tldr r0, [sp, #0x68]\n"
    "\tcmp r0, #1\n"
    "\tbne .L08099F10\n"
    "\tcmp r5, #0\n"
    "\tbeq .L08099F0C\n"
    "\tadds r0, r5, #0\n"
    "\tadd r1, sp, #0x3c\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L08099F0C:\n"
    "\tadds r5, #0x10\n"
    "\tb .L08099F38\n"
    ".L08099F10:\n"
    "\tmov r8, r0\n"
    "\tadds r2, r5, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08099F36\n"
    ".L08099F18:\n"
    "\tcmp r2, #0\n"
    "\tbeq .L08099F28\n"
    "\tadds r0, r2, #0\n"
    "\tadd r1, sp, #0x3c\n"
    "\tldm r1!, {r3, r5, r6}\n"
    "\tstm r0!, {r3, r5, r6}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L08099F28:\n"
    "\tmovs r4, #1\n"
    "\trsbs r4, r4, #0\n"
    "\tadd r8, r4\n"
    "\tadds r2, #0x10\n"
    "\tmov r5, r8\n"
    "\tcmp r5, #0\n"
    "\tbne .L08099F18\n"
    ".L08099F36:\n"
    "\tadds r5, r2, #0\n"
    ".L08099F38:\n"
    "\tldr r6, [sp, #0x90]\n"
    "\tldr r2, [r6, #4]\n"
    "\tldr r0, [r6]\n"
    "\tadds r1, r0, #0\n"
    "\tcmp r0, r2\n"
    "\tbeq .L08099F4A\n"
    ".L08099F44:\n"
    "\tadds r1, #0x10\n"
    "\tcmp r1, r2\n"
    "\tbne .L08099F44\n"
    ".L08099F4A:\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08099F52\n"
    "\tbl free\n"
    ".L08099F52:\n"
    "\tldr r0, [sp, #0x94]\n"
    "\tadd r0, sb\n"
    "\tldr r1, [sp, #0x94]\n"
    "\tldr r2, [sp, #0x90]\n"
    "\tstr r1, [r2]\n"
    "\tstr r5, [r2, #4]\n"
    "\tstr r0, [r2, #0xc]\n"
    ".L08099F60:\n"
    "\tmovs r6, #0\n"
    "\tmov r5, sp\n"
    "\tldr r3, .L0809A0E4 @ =gMenuGridPositions\n"
    "\tmov r8, r3\n"
    ".L08099F68:\n"
    "\tlsls r0, r6, #2\n"
    "\tldr r4, .L0809A0E8 @ =0x00002BB0\n"
    "\tadds r0, r0, r4\n"
    "\tadds r0, r7, r0\n"
    "\tbl IsEmpty__C12RucksackItem\n"
    "\tlsls r0, r0, #0x18\n"
    "\tadds r4, r6, #1\n"
    "\tcmp r0, #0\n"
    "\tbne .L08099FA8\n"
    "\tlsls r1, r4, #2\n"
    "\tadd r1, r8\n"
    "\tldrb r0, [r1]\n"
    "\tadds r0, #8\n"
    "\tstrh r0, [r5]\n"
    "\tldrb r0, [r1, #1]\n"
    "\tstrh r0, [r5, #2]\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareSpriteBuffer\n"
    "\tadds r3, r0, #0\n"
    "\tldr r0, [sp, #0x1c]\n"
    "\tadds r1, r0, #0\n"
    "\tmovs r2, #0\n"
    "\tcmp r1, #0\n"
    "\tbeq .L08099FA0\n"
    "\tmov r0, sp\n"
    "\tldrh r2, [r0, #0x20]\n"
    ".L08099FA0:\n"
    "\tadds r0, r3, #0\n"
    "\tmov r3, sp\n"
    "\tbl DrawIndexedResourceSprites\n"
    ".L08099FA8:\n"
    "\tldr r2, .L0809A0EC @ =0x00002B90\n"
    "\tadds r1, r7, r2\n"
    "\tldr r3, .L0809A0F0 @ =0x00002BA7\n"
    "\tadds r0, r7, r3\n"
    "\tldrb r1, [r1]\n"
    "\tadds r0, r0, r1\n"
    "\tldrb r0, [r0]\n"
    "\tasrs r0, r6\n"
    "\tmovs r1, #1\n"
    "\tands r0, r1\n"
    "\tcmp r0, #0\n"
    "\tbeq .L08099FEC\n"
    "\tlsls r1, r4, #2\n"
    "\tadd r1, r8\n"
    "\tldrb r0, [r1]\n"
    "\tadds r0, #0x80\n"
    "\tstrh r0, [r5]\n"
    "\tldrb r0, [r1, #1]\n"
    "\tstrh r0, [r5, #2]\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareSpriteBuffer\n"
    "\tadds r3, r0, #0\n"
    "\tldr r0, [sp, #0x1c]\n"
    "\tadds r1, r0, #0\n"
    "\tmovs r2, #0\n"
    "\tcmp r1, #0\n"
    "\tbeq .L08099FE4\n"
    "\tmov r6, sp\n"
    "\tldrh r2, [r6, #0x20]\n"
    ".L08099FE4:\n"
    "\tadds r0, r3, #0\n"
    "\tmov r3, sp\n"
    "\tbl DrawIndexedResourceSprites\n"
    ".L08099FEC:\n"
    "\tadds r6, r4, #0\n"
    "\tcmp r6, #7\n"
    "\tble .L08099F68\n"
    "\tmovs r0, #0xfc\n"
    "\tlsls r0, r0, #1\n"
    "\tadds r5, r7, r0\n"
    "\tmovs r1, #0xe4\n"
    "\tlsls r1, r1, #1\n"
    "\tadds r4, r7, r1\n"
    "\tadds r0, r4, #0\n"
    "\tbl UpdateIndexedResourceHandle\n"
    "\tstr r0, [r5]\n"
    "\tldr r1, [r4]\n"
    "\tldr r3, [r1]\n"
    "\tldrh r2, [r4, #0xc]\n"
    "\tlsls r2, r2, #2\n"
    "\tldr r4, [sp, #0x84]\n"
    "\tldr r0, [r4]\n"
    "\tadds r0, r0, r2\n"
    "\tldrh r2, [r0]\n"
    "\tadd r0, sp, #0x3c\n"
    "\tldr r3, [r3, #0x10]\n"
    "\tbl _call_via_r3\n"
    "\tmov r0, sl\n"
    "\tmov r1, sl\n"
    "\tmovs r2, #0x20\n"
    "\tbl memcpy\n"
    "\tadd r1, sp, #0x1c\n"
    "\tmov r0, sl\n"
    "\tldm r0!, {r2, r3, r6}\n"
    "\tstm r1!, {r2, r3, r6}\n"
    "\tldm r0!, {r2, r4, r6}\n"
    "\tstm r1!, {r2, r4, r6}\n"
    "\tldm r0!, {r3, r4}\n"
    "\tstm r1!, {r3, r4}\n"
    "\tmov r1, sp\n"
    "\tmovs r6, #0xee\n"
    "\tlsls r6, r6, #1\n"
    "\tadds r0, r7, r6\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3, r6}\n"
    "\tstm r1!, {r2, r3, r6}\n"
    "\tldr r0, [r0]\n"
    "\tstr r0, [r1]\n"
    "\tmov r1, sp\n"
    "\tmovs r0, #0xe8\n"
    "\tstrh r0, [r1]\n"
    "\tmovs r0, #0x28\n"
    "\tstrh r0, [r1, #2]\n"
    "\tmovs r6, #0xb8\n"
    "\tlsls r6, r6, #2\n"
    "\tadds r4, r7, r6\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjTileIndex\n"
    "\tmov r1, sp\n"
    "\tstrh r0, [r1, #6]\n"
    "\tmovs r1, #0xba\n"
    "\tlsls r1, r1, #2\n"
    "\tadds r0, r7, r1\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjPaletteBank\n"
    "\tmov r1, sp\n"
    "\tstrh r0, [r1, #4]\n"
    "\tmov r0, sp\n"
    "\tmovs r1, #1\n"
    "\tmovs r2, #1\n"
    "\tmov sb, r2\n"
    "\tmov r3, sb\n"
    "\tstrh r3, [r0, #8]\n"
    "\tstrb r1, [r0, #0x18]\n"
    "\tldrb r0, [r5]\n"
    "\tlsls r0, r0, #0x1e\n"
    "\tcmp r0, #0\n"
    "\tblt .L0809A090\n"
    "\tb .L0809A1C8\n"
    ".L0809A090:\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareDmaQueue\n"
    "\tadds r5, r0, #0\n"
    "\tldr r6, [sp, #0x24]\n"
    "\tmov r8, r6\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjTileIndex\n"
    "\tadds r2, r0, #0\n"
    "\tldr r0, [sp, #0x24]\n"
    "\tmovs r3, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L0809A0B2\n"
    "\tmov r0, sp\n"
    "\tldrh r3, [r0, #0x28]\n"
    ".L0809A0B2:\n"
    "\tstr r5, [sp, #0x90]\n"
    "\tlsls r2, r2, #5\n"
    "\tldr r1, .L0809A0F4 @ =OBJ_VRAM0\n"
    "\tadds r2, r2, r1\n"
    "\tmov r0, sl\n"
    "\tmov r1, r8\n"
    "\tbl __21DmaTransferDescriptorPCvPvUi\n"
    "\tldr r1, [r5, #4]\n"
    "\tldr r0, [r5, #0xc]\n"
    "\tcmp r1, r0\n"
    "\tbeq .L0809A0F8\n"
    "\tcmp r1, #0\n"
    "\tbeq .L0809A0DA\n"
    "\tadds r0, r1, #0\n"
    "\tmov r1, sl\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L0809A0DA:\n"
    "\tldr r5, [sp, #0x90]\n"
    "\tldr r0, [r5, #4]\n"
    "\tadds r0, #0x10\n"
    "\tstr r0, [r5, #4]\n"
    "\tb .L0809A1C8\n"
    "\t.align 2, 0\n"
    ".L0809A0E4: .word gMenuGridPositions\n"
    ".L0809A0E8: .word 0x00002BB0\n"
    ".L0809A0EC: .word 0x00002B90\n"
    ".L0809A0F0: .word 0x00002BA7\n"
    ".L0809A0F4: .word OBJ_VRAM0\n"
    ".L0809A0F8:\n"
    "\tmov r8, r1\n"
    "\tmov r6, sb\n"
    "\tstr r6, [sp, #0x70]\n"
    "\tldr r1, [sp, #0x90]\n"
    "\tldr r0, [r1]\n"
    "\tmov r2, r8\n"
    "\tsubs r0, r2, r0\n"
    "\tasrs r4, r0, #4\n"
    "\tstr r4, [sp, #0x6c]\n"
    "\tadd r1, sp, #0x70\n"
    "\tadd r0, sp, #0x6c\n"
    "\tcmp r4, #1\n"
    "\tbhs .L0809A114\n"
    "\tadds r0, r1, #0\n"
    ".L0809A114:\n"
    "\tldr r0, [r0]\n"
    "\tadds r0, r4, r0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L0809A132\n"
    "\tlsls r4, r0, #4\n"
    "\tadds r0, r4, #0\n"
    "\tbl malloc\n"
    "\tmov sb, r4\n"
    "\tcmp r0, #0\n"
    "\tbne .L0809A136\n"
    "\tmov r0, sb\n"
    "\tbl RetryMemoryAllocation\n"
    "\tb .L0809A136\n"
    ".L0809A132:\n"
    "\tmovs r0, #0\n"
    "\tmov sb, r0\n"
    ".L0809A136:\n"
    "\tadds r5, r0, #0\n"
    "\tstr r5, [sp, #0x94]\n"
    "\tldr r3, [sp, #0x90]\n"
    "\tldr r2, [r3]\n"
    "\tadds r3, r5, #0\n"
    "\tcmp r2, r8\n"
    "\tbeq .L0809A15C\n"
    ".L0809A144:\n"
    "\tcmp r3, #0\n"
    "\tbeq .L0809A154\n"
    "\tadds r0, r3, #0\n"
    "\tadds r1, r2, #0\n"
    "\tldm r1!, {r4, r5, r6}\n"
    "\tstm r0!, {r4, r5, r6}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L0809A154:\n"
    "\tadds r2, #0x10\n"
    "\tadds r3, #0x10\n"
    "\tcmp r2, r8\n"
    "\tbne .L0809A144\n"
    ".L0809A15C:\n"
    "\tadds r5, r3, #0\n"
    "\tldr r0, [sp, #0x70]\n"
    "\tcmp r0, #1\n"
    "\tbne .L0809A178\n"
    "\tcmp r5, #0\n"
    "\tbeq .L0809A174\n"
    "\tadds r0, r5, #0\n"
    "\tadd r1, sp, #0x3c\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L0809A174:\n"
    "\tadds r5, #0x10\n"
    "\tb .L0809A1A0\n"
    ".L0809A178:\n"
    "\tmov r8, r0\n"
    "\tadds r2, r5, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L0809A19E\n"
    ".L0809A180:\n"
    "\tcmp r2, #0\n"
    "\tbeq .L0809A190\n"
    "\tadds r0, r2, #0\n"
    "\tadd r1, sp, #0x3c\n"
    "\tldm r1!, {r3, r5, r6}\n"
    "\tstm r0!, {r3, r5, r6}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L0809A190:\n"
    "\tmovs r4, #1\n"
    "\trsbs r4, r4, #0\n"
    "\tadd r8, r4\n"
    "\tadds r2, #0x10\n"
    "\tmov r5, r8\n"
    "\tcmp r5, #0\n"
    "\tbne .L0809A180\n"
    ".L0809A19E:\n"
    "\tadds r5, r2, #0\n"
    ".L0809A1A0:\n"
    "\tldr r6, [sp, #0x90]\n"
    "\tldr r2, [r6, #4]\n"
    "\tldr r0, [r6]\n"
    "\tadds r1, r0, #0\n"
    "\tcmp r0, r2\n"
    "\tbeq .L0809A1B2\n"
    ".L0809A1AC:\n"
    "\tadds r1, #0x10\n"
    "\tcmp r1, r2\n"
    "\tbne .L0809A1AC\n"
    ".L0809A1B2:\n"
    "\tcmp r0, #0\n"
    "\tbeq .L0809A1BA\n"
    "\tbl free\n"
    ".L0809A1BA:\n"
    "\tldr r0, [sp, #0x94]\n"
    "\tadd r0, sb\n"
    "\tldr r1, [sp, #0x94]\n"
    "\tldr r2, [sp, #0x90]\n"
    "\tstr r1, [r2]\n"
    "\tstr r5, [r2, #4]\n"
    "\tstr r0, [r2, #0xc]\n"
    ".L0809A1C8:\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareSpriteBuffer\n"
    "\tadds r3, r0, #0\n"
    "\tldr r0, [sp, #0x1c]\n"
    "\tadds r1, r0, #0\n"
    "\tmovs r2, #0\n"
    "\tcmp r1, #0\n"
    "\tbeq .L0809A1DE\n"
    "\tmov r4, sp\n"
    "\tldrh r2, [r4, #0x20]\n"
    ".L0809A1DE:\n"
    "\tadds r0, r3, #0\n"
    "\tmov r3, sp\n"
    "\tbl DrawIndexedResourceSprites\n"
    "\tmovs r6, #0x8c\n"
    "\tlsls r6, r6, #2\n"
    "\tadds r5, r7, r6\n"
    "\tmovs r0, #0x80\n"
    "\tlsls r0, r0, #2\n"
    "\tadds r4, r7, r0\n"
    "\tadds r0, r4, #0\n"
    "\tbl UpdateIndexedResourceHandle\n"
    "\tstr r0, [r5]\n"
    "\tldr r1, [r4]\n"
    "\tldr r3, [r1]\n"
    "\tldrh r2, [r4, #0xc]\n"
    "\tlsls r2, r2, #2\n"
    "\tldr r4, [sp, #0x88]\n"
    "\tldr r0, [r4]\n"
    "\tadds r0, r0, r2\n"
    "\tldrh r2, [r0]\n"
    "\tadd r0, sp, #0x3c\n"
    "\tldr r3, [r3, #0x10]\n"
    "\tbl _call_via_r3\n"
    "\tmov r4, sl\n"
    "\tadds r0, r4, #0\n"
    "\tadds r1, r4, #0\n"
    "\tmovs r2, #0x20\n"
    "\tbl memcpy\n"
    "\tadd r0, sp, #0x1c\n"
    "\tldm r4!, {r1, r2, r6}\n"
    "\tstm r0!, {r1, r2, r6}\n"
    "\tldm r4!, {r1, r3, r6}\n"
    "\tstm r0!, {r1, r3, r6}\n"
    "\tldm r4!, {r2, r3}\n"
    "\tstm r0!, {r2, r3}\n"
    "\tmov r1, sp\n"
    "\tmovs r4, #0x85\n"
    "\tlsls r4, r4, #2\n"
    "\tadds r0, r7, r4\n"
    "\tldm r0!, {r2, r3, r6}\n"
    "\tstm r1!, {r2, r3, r6}\n"
    "\tldm r0!, {r2, r4, r6}\n"
    "\tstm r1!, {r2, r4, r6}\n"
    "\tldr r0, [r0]\n"
    "\tstr r0, [r1]\n"
    "\tmov r1, sp\n"
    "\tmovs r0, #0xe8\n"
    "\tstrh r0, [r1]\n"
    "\tmovs r0, #0x50\n"
    "\tstrh r0, [r1, #2]\n"
    "\tmovs r3, #0xb8\n"
    "\tlsls r3, r3, #2\n"
    "\tadds r4, r7, r3\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjTileIndex\n"
    "\tmov r1, sp\n"
    "\tadds r0, #2\n"
    "\tstrh r0, [r1, #6]\n"
    "\tmovs r6, #0xba\n"
    "\tlsls r6, r6, #2\n"
    "\tadds r0, r7, r6\n"
    "\tldr r1, [r0, #4]\n"
    "\tbl GetObjPaletteBank\n"
    "\tmov r1, sp\n"
    "\tstrh r0, [r1, #4]\n"
    "\tmov r0, sp\n"
    "\tmovs r1, #1\n"
    "\tmovs r2, #1\n"
    "\tmov sb, r2\n"
    "\tmov r3, sb\n"
    "\tstrh r3, [r0, #8]\n"
    "\tstrb r1, [r0, #0x18]\n"
    "\tldrb r0, [r5]\n"
    "\tlsls r0, r0, #0x1e\n"
    "\tcmp r0, #0\n"
    "\tblt .L0809A286\n"
    "\tb .L0809A3B0\n"
    ".L0809A286:\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareDmaQueue\n"
    "\tadds r5, r0, #0\n"
    "\tldr r6, [sp, #0x24]\n"
    "\tmov r8, r6\n"
    "\tldr r1, [r4, #4]\n"
    "\tadds r0, r4, #0\n"
    "\tbl GetObjTileIndex\n"
    "\tadds r2, r0, #0\n"
    "\tldr r0, [sp, #0x24]\n"
    "\tmovs r3, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L0809A2A8\n"
    "\tmov r0, sp\n"
    "\tldrh r3, [r0, #0x28]\n"
    ".L0809A2A8:\n"
    "\tstr r5, [sp, #0x90]\n"
    "\tlsls r2, r2, #5\n"
    "\tldr r1, .L0809A2DC @ =0x06010040\n"
    "\tadds r2, r2, r1\n"
    "\tmov r0, sl\n"
    "\tmov r1, r8\n"
    "\tbl __21DmaTransferDescriptorPCvPvUi\n"
    "\tldr r1, [r5, #4]\n"
    "\tldr r0, [r5, #0xc]\n"
    "\tcmp r1, r0\n"
    "\tbeq .L0809A2E0\n"
    "\tcmp r1, #0\n"
    "\tbeq .L0809A2D0\n"
    "\tadds r0, r1, #0\n"
    "\tmov r1, sl\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L0809A2D0:\n"
    "\tldr r5, [sp, #0x90]\n"
    "\tldr r0, [r5, #4]\n"
    "\tadds r0, #0x10\n"
    "\tstr r0, [r5, #4]\n"
    "\tb .L0809A3B0\n"
    "\t.align 2, 0\n"
    ".L0809A2DC: .word 0x06010040\n"
    ".L0809A2E0:\n"
    "\tmov r8, r1\n"
    "\tmov r6, sb\n"
    "\tstr r6, [sp, #0x78]\n"
    "\tldr r1, [sp, #0x90]\n"
    "\tldr r0, [r1]\n"
    "\tmov r2, r8\n"
    "\tsubs r0, r2, r0\n"
    "\tasrs r4, r0, #4\n"
    "\tstr r4, [sp, #0x74]\n"
    "\tadd r1, sp, #0x78\n"
    "\tadd r0, sp, #0x74\n"
    "\tcmp r4, #1\n"
    "\tbhs .L0809A2FC\n"
    "\tadds r0, r1, #0\n"
    ".L0809A2FC:\n"
    "\tldr r0, [r0]\n"
    "\tadds r0, r4, r0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L0809A31A\n"
    "\tlsls r4, r0, #4\n"
    "\tadds r0, r4, #0\n"
    "\tbl malloc\n"
    "\tmov sb, r4\n"
    "\tcmp r0, #0\n"
    "\tbne .L0809A31E\n"
    "\tmov r0, sb\n"
    "\tbl RetryMemoryAllocation\n"
    "\tb .L0809A31E\n"
    ".L0809A31A:\n"
    "\tmovs r0, #0\n"
    "\tmov sb, r0\n"
    ".L0809A31E:\n"
    "\tadds r5, r0, #0\n"
    "\tstr r5, [sp, #0x94]\n"
    "\tldr r3, [sp, #0x90]\n"
    "\tldr r2, [r3]\n"
    "\tadds r3, r5, #0\n"
    "\tcmp r2, r8\n"
    "\tbeq .L0809A344\n"
    ".L0809A32C:\n"
    "\tcmp r3, #0\n"
    "\tbeq .L0809A33C\n"
    "\tadds r0, r3, #0\n"
    "\tadds r1, r2, #0\n"
    "\tldm r1!, {r4, r5, r6}\n"
    "\tstm r0!, {r4, r5, r6}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L0809A33C:\n"
    "\tadds r2, #0x10\n"
    "\tadds r3, #0x10\n"
    "\tcmp r2, r8\n"
    "\tbne .L0809A32C\n"
    ".L0809A344:\n"
    "\tadds r5, r3, #0\n"
    "\tldr r0, [sp, #0x78]\n"
    "\tcmp r0, #1\n"
    "\tbne .L0809A360\n"
    "\tcmp r5, #0\n"
    "\tbeq .L0809A35C\n"
    "\tadds r0, r5, #0\n"
    "\tmov r1, sl\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L0809A35C:\n"
    "\tadds r5, #0x10\n"
    "\tb .L0809A388\n"
    ".L0809A360:\n"
    "\tmov r8, r0\n"
    "\tadds r2, r5, #0\n"
    "\tcmp r0, #0\n"
    "\tbeq .L0809A386\n"
    ".L0809A368:\n"
    "\tcmp r2, #0\n"
    "\tbeq .L0809A378\n"
    "\tadds r0, r2, #0\n"
    "\tmov r1, sl\n"
    "\tldm r1!, {r3, r5, r6}\n"
    "\tstm r0!, {r3, r5, r6}\n"
    "\tldr r1, [r1]\n"
    "\tstr r1, [r0]\n"
    ".L0809A378:\n"
    "\tmovs r4, #1\n"
    "\trsbs r4, r4, #0\n"
    "\tadd r8, r4\n"
    "\tadds r2, #0x10\n"
    "\tmov r5, r8\n"
    "\tcmp r5, #0\n"
    "\tbne .L0809A368\n"
    ".L0809A386:\n"
    "\tadds r5, r2, #0\n"
    ".L0809A388:\n"
    "\tldr r6, [sp, #0x90]\n"
    "\tldr r2, [r6, #4]\n"
    "\tldr r0, [r6]\n"
    "\tadds r1, r0, #0\n"
    "\tcmp r0, r2\n"
    "\tbeq .L0809A39A\n"
    ".L0809A394:\n"
    "\tadds r1, #0x10\n"
    "\tcmp r1, r2\n"
    "\tbne .L0809A394\n"
    ".L0809A39A:\n"
    "\tcmp r0, #0\n"
    "\tbeq .L0809A3A2\n"
    "\tbl free\n"
    ".L0809A3A2:\n"
    "\tldr r0, [sp, #0x94]\n"
    "\tadd r0, sb\n"
    "\tldr r1, [sp, #0x94]\n"
    "\tldr r2, [sp, #0x90]\n"
    "\tstr r1, [r2]\n"
    "\tstr r5, [r2, #4]\n"
    "\tstr r0, [r2, #0xc]\n"
    ".L0809A3B0:\n"
    "\tadds r0, r7, #0\n"
    "\tbl GetHardwareSpriteBuffer\n"
    "\tadds r3, r0, #0\n"
    "\tldr r0, [sp, #0x1c]\n"
    "\tadds r1, r0, #0\n"
    "\tmovs r2, #0\n"
    "\tcmp r1, #0\n"
    "\tbeq .L0809A3C6\n"
    "\tmov r4, sp\n"
    "\tldrh r2, [r4, #0x20]\n"
    ".L0809A3C6:\n"
    "\tadds r0, r3, #0\n"
    "\tmov r3, sp\n"
    "\tbl DrawIndexedResourceSprites\n"
    "\tadd sp, #0x98\n"
    "\tpop {r3, r4, r5}\n"
    "\tmov r8, r3\n"
    "\tmov sb, r4\n"
    "\tmov sl, r5\n"
    "\tpop {r4, r5, r6, r7}\n"
    "\tpop {r0}\n"
    "\tbx r0\n"
    "\t.align 2, 0\n"
    "\n"
#endif
);

extern "C" void RenderCookingCursor(CookingSceneCore * core)
{
    IndexedResourceSpriteParameters parameters;
    IndexedResourceGroupResult group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0);
    CookingSpriteState & cursor = core->hand_cursor;
    UpdateIndexedResourceHandle(&cursor.resource);
    group = cursor.resource.GetGroupData();
    parameters = cursor.parameters;
    parameters.x = core->cursor_x;
    parameters.y = core->cursor_y;
    parameters.tile_offset = core->hand_cursor_tiles.GetTileIndex();
    parameters.palette_offset = core->hand_cursor_palette.GetIndex();
    parameters.priority = 1;
    parameters.mosaic = 1;
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
}

CookingScene::CookingScene(SceneTransitionOwner next, GameStateSaveImage * image, u8 show_recipes)
    : core(new CookingSceneCore(image, show_recipes)), continuation(next)
{
}

inline CookingSceneCoreOwner::~CookingSceneCoreOwner() { delete value; }

CookingScene::~CookingScene()
{
}

SceneTransitionOwner CookingScene::Run()
{
    core.value->Run();
    return continuation;
}

#include FOMT_TEXT_INCLUDE(scene_cooking_1.cc)

// Icon IDs in the common archive, in utensil flag order.
u16 const gCookingRecipeUtensilIconIds[] = {
    0x0109,
    0x00CC,
    0x015A,
    0x0040,
    0x01D8,
    0x0139,
    0x0147,
    0x0190,
};

#include FOMT_TEXT_INCLUDE(scene_cooking_2.cc)
