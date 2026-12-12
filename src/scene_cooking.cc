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

// Stage the halfword separately before copying it to the display shadow.
static inline volatile u16 & StageDisplayValue(u8 (&storage)[2])
{
    return *reinterpret_cast<volatile u16 *>(storage);
}

extern "C" void InitializeCookingRecipeBookDisplay(CookingSceneCore * core)
{
    // The register writes and the Shift-JIS pair use the same aligned two-byte slot.
    u8 scratch[2] ALIGN(2);
    HardwareDisplayState * initial = GetHardwareDisplayState(&core->state);
    u16 offset;
    StageDisplayValue(scratch) = (offset = 0);
    initial->registers.background_scroll[1][0] = offset;
    GetHardwareDisplayState(&core->state)->registers.background_scroll[1][1] = StageDisplayValue(scratch) = 0;
    GetHardwareDisplayState(&core->state)->registers.background_scroll[2][0] = StageDisplayValue(scratch) = 0;
    GetHardwareDisplayState(&core->state)->registers.background_scroll[2][1] = StageDisplayValue(scratch) = 0;
    GetHardwareDisplayState(&core->state)->registers.background_scroll[3][0] = StageDisplayValue(scratch) = 0;
    GetHardwareDisplayState(&core->state)->registers.background_scroll[3][1] = StageDisplayValue(scratch) = 0;
    FillHardwareDma3(0, reinterpret_cast<void *>(BG_VRAM), 0x8000);
    FillHardwareDma3(~0u, reinterpret_cast<void *>(BG_SCREEN_ADDR(28)), BG_SCREEN_SIZE);
    FillHardwareDma3(~0u, reinterpret_cast<void *>(BG_SCREEN_ADDR(31)), BG_SCREEN_SIZE);
    FillHardwareDma3(~0u, reinterpret_cast<void *>(BG_SCREEN_ADDR(30)), BG_SCREEN_SIZE);
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    // Keep the control mask in r3, stage its copy in r2 and retain zero in r5 for the border.
    volatile u16 & output = StageDisplayValue(scratch);
    register u32 control asm("r3") = DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON
        | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP;
    register u32 flags asm("r2");
    asm("" : "=l"(flags) : "0"(control));
    output = flags;
    register i32 zero asm("r5") = 0;
    static_cast<volatile u16 &>(display->registers.control.dispcnt) = flags;
    GetHardwareDisplayState(&core->state)->registers.background_control[3] =
        (StageDisplayValue(scratch) = BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(28));
    GetHardwareDisplayState(&core->state)->registers.background_control[2] =
        (StageDisplayValue(scratch) = BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31));
    GetHardwareDisplayState(&core->state)->registers.background_control[1] =
        (StageDisplayValue(scratch) = BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    CopyHardwareDma3(gUiSharedTiles, reinterpret_cast<void *>(BG_VRAM), gUiSharedTileByteCount);
    FillHardwareDma3(0x00030003, reinterpret_cast<void *>(BG_SCREEN_ADDR(28)), BG_SCREEN_SIZE);
    DrawUiTextWindowBorder(reinterpret_cast<u16 *>(BG_SCREEN_ADDR(31)), 0, 0, 32, 3, zero, zero);
    CopyHardwareDma3(gUiSharedPalette, reinterpret_cast<void *>(BG_PLTT), PLTT_SIZE_4BPP);
    reinterpret_cast<u16 *>(BG_PLTT)[32] = RGB(0, 31, 0);
    reinterpret_cast<u16 *>(BG_PLTT)[33] = zero;
    reinterpret_cast<u16 *>(BG_PLTT)[34] = RGB(24, 16, 16);
    FillHardwareDma3(~0u, core->tilemap, sizeof(core->tilemap));
    u16 tile = 0x2100;
    for (i32 row = 0; row < 8; ++row) {
        for (i32 column = 0; column < 20; ++column) {
            core->tilemap[row * 2 + 4][column + 2] = tile + column;
            core->tilemap[row * 2 + 5][column + 2] = tile + 20 + column;
        }
        tile += 40;
    }
    CopyHardwareDma3(core->tilemap, reinterpret_cast<void *>(BG_SCREEN_ADDR(30)), sizeof(core->tilemap));
    CopyHardwareDma3(gUiNumberGlyphTiles, reinterpret_cast<void *>(OBJ_VRAM0
        + core->page_glyph_tiles.GetTileIndex() * TILE_SIZE_4BPP), 448);
    IndexedResourceGroupResult group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0);
    group = core->previous_page.resource.GetGroupData();
    {
        IndexedResourcePaletteBank const * source = group.palettes.GetData();
        void * destination = reinterpret_cast<void *>(OBJ_PLTT
            + core->page_arrow_palette.GetIndex() * PLTT_SIZE_4BPP);
        CopyHardwareDma3(source, destination, group.palettes.GetByteCount());
    }
    group = core->hand_cursor_archive.GetGroupData(0);
    {
        IndexedResourcePaletteBank const * source = group.palettes.GetData();
        void * destination = reinterpret_cast<void *>(OBJ_PLTT
            + core->hand_cursor_palette.GetIndex() * PLTT_SIZE_4BPP);
        CopyHardwareDma3(source, destination, group.palettes.GetByteCount());
    }
    {
        IndexedResourceTileUnit const * source = group.tiles.GetData();
        void * destination = reinterpret_cast<void *>(OBJ_VRAM0
            + core->hand_cursor_tiles.GetTileIndex() * TILE_SIZE_4BPP);
        CopyHardwareDma3(source, destination, group.tiles.GetByteCount());
    }
    FillHardwareDma3(0, reinterpret_cast<void *>(OBJ_VRAM0
        + core->label_tiles.GetTileIndex() * TILE_SIZE_4BPP), 1792);
    UiSpriteGlyphBuffer glyph;
#if defined(REGION_JP)
    for (i32 i = 0; i < 11; ++i) {
        scratch[0] = gText_Cooking_Recipe_ListTitle[i * 2];
        // Keep the character address in a low register across the glyph clear.
        asm("" : : "l"(&scratch[0]));
        if (scratch[0] != 0) {
            scratch[1] = gText_Cooking_Recipe_ListTitle[i * 2 + 1];
            glyph.Clear();
            u32 lead = scratch[0] << 8;
            glyph.DrawCharacterExt(0, 0, scratch[1] | lead, 0, 1);
            CopyHardwareDma3(glyph.TileData(),
                reinterpret_cast<void *>(OBJ_VRAM0 + (core->label_tiles.GetTileIndex() + i * 4) * TILE_SIZE_4BPP),
                glyph.TileBytes());
        }
    }
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    for (i32 index = 0; index < 22; ++index) {
        u8 character = gText_Cooking_Recipe_ListTitle[index];
        if (character != 0) {
            glyph.Clear();
            glyph.DrawCharacterExt(0, 0, character, 0, 1);
            CopyHardwareDma3(glyph.TileData(), reinterpret_cast<void *>(OBJ_VRAM0
                + (core->label_tiles.GetTileIndex() + index * 2) * TILE_SIZE_4BPP), glyph.TileBytes());
        }
    }
#endif
    reinterpret_cast<u16 *>(OBJ_PLTT
        + core->label_palette.GetIndex() * PLTT_SIZE_4BPP)[0] = RGB(0, 31, 0);
    reinterpret_cast<u16 *>(OBJ_PLTT
        + core->label_palette.GetIndex() * PLTT_SIZE_4BPP)[1] = 0;
    reinterpret_cast<u16 *>(OBJ_PLTT
        + core->label_palette.GetIndex() * PLTT_SIZE_4BPP)[2] = RGB(24, 16, 16);
}

static inline void SubmitCookingLabelSprite(HardwareSpriteBufferState * buffer, HardwareSpriteOamRecord const & sprite)
{
    u32 count = buffer->sprite_count;
    if (count < ARRAY_COUNT(buffer->sprites)) {
        HardwareSpriteOamSlot * destination = &buffer->sprites[count];
        memcpy(destination, &sprite, offsetof(HardwareSpriteOamRecord, affine_coefficient));
        buffer->sprite_count = count + 1;
    }
}

extern "C" void RenderCookingRecipeBook(CookingSceneCore * core)
{
    IndexedResourceSpriteParameters parameters;
    IndexedResourceGroupResult group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0);
    HardwareSpriteOamRecord title;
    HardwareSpriteOamRecord page;
    title.affine_mode = 0;
    title.object_mode = ST_OAM_OBJ_NORMAL;
    title.mosaic = 1;
    title.color_mode = 0;
#if defined(REGION_JP)
    title.shape = ST_OAM_SQUARE;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    title.shape = ST_OAM_V_RECTANGLE;
#endif
    title.affine_index_low = 0;
    title.horizontal_flip = 0;
    title.vertical_flip = 0;
#if defined(REGION_JP)
    title.size = ST_OAM_SIZE_1;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    title.size = ST_OAM_SIZE_0;
#endif
    title.palette_bank = static_cast<u16>(core->label_palette.GetIndex());
    title.affine_coefficient = 0;
    title.priority = 1;
    title.y = 4;
#if defined(REGION_JP)
    for (i32 i = 0; i < 11; ++i) {
        title.x = i * 16 + 8;
        title.tile_index = core->label_tiles.GetTileIndex() + i * 4;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    for (i32 i = 0; i < 22; ++i) {
        title.x = i * 8 + 8;
        title.tile_index = core->label_tiles.GetTileIndex() + i * 2;
#endif
        SubmitCookingLabelSprite(GetHardwareSpriteBuffer(&core->state), title);
    }
    page.affine_mode = 0;
    page.object_mode = ST_OAM_OBJ_NORMAL;
    page.mosaic = 1;
    page.color_mode = 0;
    page.shape = ST_OAM_SQUARE;
    page.affine_index_low = 0;
    page.horizontal_flip = 0;
    page.vertical_flip = 0;
    page.size = ST_OAM_SIZE_0;
    // The folded high half keeps page and title records in separate Thumb registers.
    page.palette_bank = static_cast<u16>(core->label_palette.GetIndex()
        + (static_cast<u16>(core->page_glyphs[1]) >> 16));
    page.affine_coefficient = 0;
    page.priority = 1;
    page.y = 12;
    for (i32 i = 0; i < 5; ++i) {
        page.x = i * 8 + 192;
        page.tile_index = core->page_glyphs[i] + core->page_glyph_tiles.GetTileIndex();
        SubmitCookingLabelSprite(GetHardwareSpriteBuffer(&core->state), page);
    }

    core->previous_page.update_result = UpdateIndexedResourceHandle(&core->previous_page.resource);
    group = core->previous_page.resource.GetGroupData();
    parameters = core->previous_page.parameters;
    parameters.x = 0;
    parameters.y = 8;
    parameters.tile_offset = core->page_arrow_tiles.GetTileIndex();
    parameters.palette_offset = core->page_arrow_palette.GetIndex();
    parameters.priority = 1;
    parameters.mosaic = 1;
    if (core->previous_page.update_result.flags.group_changed) {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileUnit const * source = group.tiles.GetData();
        u32 tile = core->page_arrow_tiles.GetTileIndex();
        DmaTransferDescriptor transfer;
        u32 size = group.tiles.GetByteCount();
        // Keep both addresses live across descriptor setup.
        HardwareDmaQueue * destination = queue;
        transfer.SetCopy(source, OBJ_VRAM_TILES[tile], size);
        DmaTransferDescriptor const & value = transfer;
        destination->Append<true>(value);
    }
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);

    core->next_page.update_result = UpdateIndexedResourceHandle(&core->next_page.resource);
    group = core->next_page.resource.GetGroupData();
    parameters = core->next_page.parameters;
    parameters.x = 232;
    parameters.y = 8;
    parameters.tile_offset = core->page_arrow_tiles.GetTileIndex() + 2;
    parameters.palette_offset = core->page_arrow_palette.GetIndex();
    parameters.priority = 1;
    parameters.mosaic = 1;
    if (core->next_page.update_result.flags.group_changed) {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileUnit const * source = group.tiles.GetData();
        u32 tile = core->page_arrow_tiles.GetTileIndex();
        DmaTransferDescriptor transfer;
        u32 size = group.tiles.GetByteCount();
        // Keep both addresses live across descriptor setup.
        HardwareDmaQueue * destination = queue;
        transfer.SetCopy(source, OBJ_VRAM_TILES[tile + 2], size);
        DmaTransferDescriptor const & value = transfer;
        destination->Append<true>(value);
    }
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
    RenderCookingCursor(core);
}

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

extern "C" void RenderCookingSelectionMarkers(CookingSceneCore * core,
    u16 utensils, u16 ingredients, u8 seasoning_page)
{
    IndexedResourceSpriteParameters parameters;
    IndexedResourceGroupResult group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0);
    core->selection_marks.update_result = UpdateIndexedResourceHandle(&core->selection_marks.resource);
    group = core->selection_marks.resource.GetGroupData();
    parameters = core->selection_marks.parameters;
    parameters.tile_offset = core->selection_highlight_tiles.GetTileIndex();
    parameters.palette_offset = core->selection_highlight_palette.GetIndex();
    parameters.priority = 2;
    parameters.mosaic = 1;
    if (core->selection_marks.update_result.flags.group_changed && group.tiles.GetByteCount() != 0) {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileUnit const * source = group.tiles.GetData();
        u32 tile = core->selection_highlight_tiles.GetTileIndex();
        DmaTransferDescriptor transfer;
        u32 size = group.tiles.GetByteCount();
        // Keep the queue and descriptor addresses live across SetCopy.
        HardwareDmaQueue * destination = queue;
        transfer.SetCopy(source, OBJ_VRAM_TILES[tile], size);
        DmaTransferDescriptor const & value = transfer;
        destination->PushBack(value);
    }
    for (i32 i = 0; i < 7;) {
        u32 selected = (utensils >> i) & 1;
        i32 next = i + 1;
        if (selected != 0) {
            // The folded high half keeps the grid base after the sprite parameters in Thumb code.
            u32 bias = static_cast<u16>(parameters.x) >> 16;
            MenuGridPosition const * grid = gMenuGridPositions;
            MenuGridPosition const & cell = grid[next + bias];
            parameters.x = cell.x + 8;
            parameters.y = cell.y;
            DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
                group.sprites.Data(), group.sprites.Count(), &parameters);
        }
        i = next;
    }
    if (utensils & 0xF80) {
        parameters.x = gMenuGridPositions[8].x + 8;
        parameters.y = gMenuGridPositions[8].y;
        DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
            group.sprites.Data(), group.sprites.Count(), &parameters);
    }
    if (seasoning_page != 1) {
        for (i32 i = 0; i < 8;) {
            u32 selected = (ingredients >> i) & 1;
            i32 next = i + 1;
            if (selected != 0) {
                // The folded high half keeps the grid base after the sprite parameters in Thumb code.
                u32 bias = static_cast<u16>(parameters.x) >> 16;
                MenuGridPosition const * grid = gMenuGridPositions;
                MenuGridPosition const & cell = grid[next + bias];
                parameters.x = cell.x + 128;
                parameters.y = cell.y;
                DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
                    group.sprites.Data(), group.sprites.Count(), &parameters);
            }
            i = next;
        }
    }
    if (seasoning_page == 1) {
        core->seasoning_marks.update_result = UpdateIndexedResourceHandle(&core->seasoning_marks.resource);
        group = core->seasoning_marks.resource.GetGroupData();
        parameters = core->seasoning_marks.parameters;
        parameters.tile_offset = core->seasoning_mark_tiles.GetTileIndex();
        parameters.palette_offset = core->selection_highlight_palette.GetIndex();
        parameters.priority = 2;
        parameters.mosaic = 1;
        if (core->seasoning_marks.update_result.flags.group_changed && group.tiles.GetByteCount() != 0) {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * source = group.tiles.GetData();
            u32 tile = core->seasoning_mark_tiles.GetTileIndex();
            DmaTransferDescriptor transfer;
            u32 size = group.tiles.GetByteCount();
            // Keep the queue and descriptor addresses live across SetCopy.
            HardwareDmaQueue * destination = queue;
            transfer.SetCopy(source, OBJ_VRAM_TILES[tile], size);
            DmaTransferDescriptor const & value = transfer;
            destination->PushBack(value);
        }
        for (i32 i = 0; i < 5; ++i) {
            if ((utensils >> (i + 7)) & 1) {
                parameters.x = 144;
                parameters.y = i * 16 + 16;
                DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
                    group.sprites.Data(), group.sprites.Count(), &parameters);
            }
        }
    }
}

extern "C" void InitializeCookingIngredientSelection(CookingSceneCore * core)
{
    InitializeGameMenuDisplay(core);
    core->left_panel = nullptr;
    core->left_panel = new GameMenuTilemapPanel(
        GetHardwareDmaQueue(&core->state),
        GetHardwareCommandList(&core->state),
        8, gText_Cooking_Recipe_UseIngredients, false);
    core->left_panel->DrawFrame();
    for (i32 i = 0; i < 8; ++i) {
        RucksackItem const & item = core->ingredients[i];
        if (!item.IsEmpty()) {
            u16 icon;
            if (item.GetKind() == RucksackItem::KIND_FOOD)
                icon = item.GetFood().GetIconId();
            else
                icon = item.GetArticle().GetIconId();
            core->left_panel->SetCellIcon(i,
                gCommonIndexedResourceArchive,
                icon, 1);
        }
    }
    core->right_panel = nullptr;
    core->right_panel = new GameMenuSpritePanel(
        GetHardwareDmaQueue(&core->state),
        GetHardwareCommandList(&core->state),
        8, gText_Cooking_Recipe_Empty, false);
    core->right_panel->DrawFrame();
    CopyHardwareDma3(gUiNumberGlyphTiles,
        reinterpret_cast<void *>(OBJ_VRAM0 + core->page_glyph_tiles.GetTileIndex() * TILE_SIZE_4BPP), 448);
    {
        IndexedResourceGroupResult group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0);
        group = core->scroll_up.resource.GetGroupData();
        CopyHardwareDma3(group.palettes.GetData(),
            reinterpret_cast<void *>(OBJ_PLTT + core->page_arrow_palette.GetIndex() * PLTT_SIZE_4BPP),
            group.palettes.GetByteCount());
        group = ResolveIndexedResourceGroup(&core->selection_highlight_archive, 1);
        CopyHardwareDma3(group.palettes.GetData(),
            reinterpret_cast<void *>(OBJ_PLTT + core->selection_highlight_palette.GetIndex() * PLTT_SIZE_4BPP),
            group.palettes.GetByteCount());
        group = core->hand_cursor_archive.GetGroupData(0);
        CopyHardwareDma3(group.palettes.GetData(),
            reinterpret_cast<void *>(OBJ_PLTT + core->hand_cursor_palette.GetIndex() * PLTT_SIZE_4BPP),
            group.palettes.GetByteCount());
        CopyHardwareDma3(group.tiles.GetData(),
            reinterpret_cast<void *>(OBJ_VRAM0 + core->hand_cursor_tiles.GetTileIndex() * TILE_SIZE_4BPP),
            group.tiles.GetByteCount());
    }
    FillHardwareDma3(0,
        reinterpret_cast<void *>(OBJ_VRAM0 + core->label_tiles.GetTileIndex() * TILE_SIZE_4BPP), 1792);
    UiSpriteGlyphBuffer glyph;
#if defined(REGION_JP)
    u8 character[2];
    for (i32 i = 0; i < 11; ++i) {
        character[0] = gText_Cooking_Recipe_StorageHeader[i * 2];
        // Keep the Shift-JIS pair together in a low register for glyph drawing.
        asm("" : : "l"(&character[0]));
        if (character[0] != 0) {
            character[1] = gText_Cooking_Recipe_StorageHeader[i * 2 + 1];
            glyph.Clear();
            u32 lead = character[0] << 8;
            glyph.DrawCharacterExt(0, 0, character[1] | lead, 0, 1);
            CopyHardwareDma3(glyph.TileData(),
                reinterpret_cast<void *>(OBJ_VRAM0 + (core->label_tiles.GetTileIndex() + i * 4) * TILE_SIZE_4BPP),
                glyph.TileBytes());
        }
    }
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    for (i32 i = 0; i < 17; ++i) {
        u32 character = static_cast<u8>(gText_Cooking_Recipe_StorageHeader[i]);
        if (character != 0) {
            glyph.Clear();
            glyph.DrawCharacterExt(0, 0, character, 0, 1);
            CopyHardwareDma3(glyph.TileData(),
                reinterpret_cast<void *>(OBJ_VRAM0 + (core->label_tiles.GetTileIndex() + i * 2) * TILE_SIZE_4BPP),
                glyph.TileBytes());
        }
    }
#endif
    *reinterpret_cast<u16 volatile *>(OBJ_PLTT + core->label_palette.GetIndex() * PLTT_SIZE_4BPP) = RGB(0, 31, 0);
    *reinterpret_cast<u16 volatile *>(OBJ_PLTT + core->label_palette.GetIndex() * PLTT_SIZE_4BPP + 2) = 0;
    *reinterpret_cast<u16 volatile *>(OBJ_PLTT + core->label_palette.GetIndex() * PLTT_SIZE_4BPP + 4) = RGB(24, 16, 16);
    FillHardwareDma3(0x00030003, core->tilemap, 768);
    for (i32 selection = 0; selection < 8;) {
        ++selection;
        MenuGridPosition const * grid = gMenuGridTilePositions;
        MenuGridPosition const & cell = grid[selection];
        u32 x = cell.x;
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
    u16 left_tile = 8;
    u16 * border = &core->tilemap[0][14];
    u16 right_tile = 2;
    for (i32 row = 11; row >= 0; --row) {
        border[0] = left_tile;
        border[1] = right_tile;
        border += 32;
    }
}

extern "C" void RenderCookingIngredientSelection(CookingSceneCore * core)
{
    IndexedResourceSpriteParameters parameters;
    IndexedResourceGroupResult group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0);
    RenderCookingCursor(core);
    u8 first = core->page_glyphs[0];
    i32 heading_offset = 0;
#if defined(REGION_JP)
    if (first != 0)
        heading_offset = 12;
#elif defined(REGION_US) || defined(REGION_EU)
    if (first == 0)
        heading_offset = 24;
#elif defined(REGION_DE)
    if (first == 0)
        heading_offset = 22;
#endif
    HardwareSpriteOamRecord title;
    title.affine_mode = 0;
    title.object_mode = ST_OAM_OBJ_NORMAL;
    title.mosaic = 1;
    title.color_mode = 0;
#if defined(REGION_JP)
    title.shape = ST_OAM_SQUARE;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    title.shape = ST_OAM_V_RECTANGLE;
#endif
    title.affine_index_low = 0;
    title.horizontal_flip = 0;
    title.vertical_flip = 0;
#if defined(REGION_JP)
    title.size = ST_OAM_SIZE_1;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    title.size = ST_OAM_SIZE_0;
#endif
    title.palette_bank = static_cast<u16>(core->label_palette.GetIndex());
    title.affine_coefficient = 0;
    title.priority = 1;
    title.y = 0;
#if defined(REGION_JP)
    for (i32 i = 0; i < 3; ++i) {
        title.x = i * 16 + 184;
        title.tile_index = core->label_tiles.GetTileIndex() + i * 4 + heading_offset;
        SubmitCookingLabelSprite(GetHardwareSpriteBuffer(&core->state), title);
    }
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    if (heading_offset != 0) {
#if defined(REGION_US) || defined(REGION_EU)
        for (i32 i = 0; i < 4; ++i) {
#elif defined(REGION_DE)
        for (i32 i = 0; i < 5; ++i) {
#endif
            title.x = i * 8 + 184;
            title.tile_index = core->label_tiles.GetTileIndex() + i * 2 + heading_offset;
            SubmitCookingLabelSprite(GetHardwareSpriteBuffer(&core->state), title);
        }
    } else {
#if defined(REGION_US) || defined(REGION_EU)
        for (i32 i = 0; i < 12; ++i) {
#elif defined(REGION_DE)
        for (i32 i = 0; i < 11; ++i) {
#endif
            title.x = i * 8 + 136;
            // The folded offset preserves tile-handle lookup order in the sprite loop.
            u32 zero = static_cast<u16>(i) >> 16;
            ObjTileCollectionEntry & tiles = core->label_tiles;
            title.tile_index = GetObjTileIndex(&tiles, tiles.handle + zero) + i * 2 + heading_offset;
            SubmitCookingLabelSprite(GetHardwareSpriteBuffer(&core->state), title);
        }
    }
#endif
    if (core->page_glyphs[0] != 0) {
        title.size = ST_OAM_SIZE_0;
        title.y = 24;
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        title.shape = ST_OAM_SQUARE;
#endif
        for (i32 i = 0; i < 3; ++i) {
            title.x = i * 8 + 208;
            // The folded offset preserves tile-handle lookup order in the sprite loop.
            u32 zero = static_cast<u16>(i) >> 16;
            ObjTileCollectionEntry & tiles = core->page_glyph_tiles;
            title.tile_index = core->page_glyphs[i] + GetObjTileIndex(&tiles, tiles.handle + zero);
            SubmitCookingLabelSprite(GetHardwareSpriteBuffer(&core->state), title);
        }
    }

    core->selection_marks.update_result = UpdateIndexedResourceHandle(&core->selection_marks.resource);
    group = core->selection_marks.resource.GetGroupData();
    parameters = core->selection_marks.parameters;
    parameters.tile_offset = core->selection_highlight_tiles.GetTileIndex();
    parameters.palette_offset = core->selection_highlight_palette.GetIndex();
    parameters.priority = 2;
    parameters.mosaic = 1;
    if (core->selection_marks.update_result.flags.group_changed && group.tiles.GetByteCount() != 0) {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileUnit const * source = group.tiles.GetData();
        u32 tile = core->selection_highlight_tiles.GetTileIndex();
        DmaTransferDescriptor transfer;
        u32 size = group.tiles.GetByteCount();
        // Keep the queue and descriptor addresses live across SetCopy.
        HardwareDmaQueue * destination = queue;
        transfer.SetCopy(source, OBJ_VRAM_TILES[tile], size);
        DmaTransferDescriptor const & value = transfer;
        destination->PushBack(value);
    }
    for (i32 i = 0; i < 8; ++i) {
        if (!core->ingredients[i].IsEmpty()) {
            parameters.x = gMenuGridPositions[i + 1].x + 8;
            parameters.y = gMenuGridPositions[i + 1].y;
            DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
                group.sprites.Data(), group.sprites.Count(), &parameters);
        }
        if ((core->ingredient_slot_masks[core->ingredient_page] >> i) & 1) {
            parameters.x = gMenuGridPositions[i + 1].x + 128;
            parameters.y = gMenuGridPositions[i + 1].y;
            DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
                group.sprites.Data(), group.sprites.Count(), &parameters);
        }
    }

    core->scroll_up.update_result = UpdateIndexedResourceHandle(&core->scroll_up.resource);
    group = core->scroll_up.resource.GetGroupData();
    parameters = core->scroll_up.parameters;
    parameters.x = 232;
    parameters.y = 40;
    parameters.tile_offset = core->page_arrow_tiles.GetTileIndex();
    parameters.palette_offset = core->page_arrow_palette.GetIndex();
    parameters.priority = 1;
    parameters.mosaic = 1;
    if (core->scroll_up.update_result.flags.group_changed) {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileUnit const * source = group.tiles.GetData();
        u32 tile = core->page_arrow_tiles.GetTileIndex();
        DmaTransferDescriptor transfer;
        u32 size = group.tiles.GetByteCount();
        // Keep the queue and descriptor addresses live across SetCopy.
        HardwareDmaQueue * destination = queue;
        transfer.SetCopy(source, OBJ_VRAM_TILES[tile], size);
        DmaTransferDescriptor const & value = transfer;
        destination->PushBack(value);
    }
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);

    core->scroll_down.update_result = UpdateIndexedResourceHandle(&core->scroll_down.resource);
    group = core->scroll_down.resource.GetGroupData();
    parameters = core->scroll_down.parameters;
    parameters.x = 232;
    parameters.y = 80;
    parameters.tile_offset = core->page_arrow_tiles.GetTileIndex() + 2;
    parameters.palette_offset = core->page_arrow_palette.GetIndex();
    parameters.priority = 1;
    parameters.mosaic = 1;
    if (core->scroll_down.update_result.flags.group_changed) {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileUnit const * source = group.tiles.GetData();
        u32 tile = core->page_arrow_tiles.GetTileIndex();
        DmaTransferDescriptor transfer;
        u32 size = group.tiles.GetByteCount();
        // Keep the queue and descriptor addresses live across SetCopy.
        HardwareDmaQueue * destination = queue;
        transfer.SetCopy(source, OBJ_VRAM_TILES[tile + 2], size);
        DmaTransferDescriptor const & value = transfer;
        destination->PushBack(value);
    }
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
}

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
