#ifndef SCENE_COOKING_HH
#define SCENE_COOKING_HH

#include "scene.hh"
#include "fomt_constants.hh"

#include "game_menu.hh"
#include "cooking_recipe_types.hh"
#include "rucksack_item.hh"
#include "obj_palette_pool.hh"
#include "obj_tile_pool.hh"
#include "ui_state.hh"
#include "new_game_ui.hh"
struct CookingSceneCore;

struct CookingSceneCoreOwner {
    explicit CookingSceneCoreOwner(CookingSceneCore * input) : value(input) {}
    ~CookingSceneCoreOwner();
    CookingSceneCore * value;
};

#pragma interface "scene_cooking.hh"
struct CookingScene : AScene {
    CookingScene(SceneTransitionOwner next, GameStateSaveImage * image, u8 show_recipes);
    virtual ~CookingScene();
    virtual SceneTransitionOwner Run();

    CookingSceneCoreOwner core;
    SceneTransitionOwner continuation;
};

// Supplies the cooking result's item name and recovery descriptions to the
// dialogue renderer. The item code is food index + 1 or article index + 0xAC.
#pragma interface "scene_cooking.hh"
struct CookingTextVariables : ScriptTextVariableStore {
    inline CookingTextVariables();
    virtual ~CookingTextVariables() {}
    virtual inline UiTextSubstitution Lookup(u32 code);

    u16 item_code;
    u8 stamina_description;
    u8 fatigue_description;
};

#pragma interface "scene_cooking.hh"

// Page and list controls store the flags after advancing their resource handle.
struct CookingSpriteState {
    inline CookingSpriteState(IndexedResourceProvider * provider, u32 index);
    IndexedResourceHandle resource;
    IndexedResourceSpriteParameters parameters;
    IndexedResourceUpdateResult update_result;
    u8 unk_34;
};

// Recipe navigation mutates a stored index and borrows its updated value.
template<typename Value>
struct PACKED CookingRecipeListIndex {
    operator Value const &() const { return value; }
    Value const & operator++() { return ++value; }
    Value const & operator--() { return --value; }
    CookingRecipeListIndex & operator=(Value input)
    {
        value = input;
        return *this;
    }
    Value value;
};

struct CookingSceneCore : GameSceneMenuCorePrefix {
    CookingSceneCore(GameStateSaveImage * image, u8 show_recipes);
    // The implicit virtual destructor releases the actual owned members.
    SceneTransitionOwner Run();

    GameStateSaveImage * image;
    HardwareMusicPlayerSlot music_player_0;
    HardwareMusicPlayerSlot music_player_2;
    IndexedResourceArchive navigation_arrow_archive;
    IndexedResourceArchive hand_cursor_archive;
    IndexedResourceArchive selection_highlight_archive;
    IndexedResourceArchive seasoning_mark_archive;
    CookingSpriteState previous_page;
    CookingSpriteState next_page;
    CookingSpriteState scroll_up;
    CookingSpriteState scroll_down;
    CookingSpriteState hand_cursor;
    CookingSpriteState selection_marks;
    CookingSpriteState seasoning_marks;
    ObjTileCollectionEntry page_arrow_tiles;
    ObjPaletteCollectionEntry page_arrow_palette;
    ObjTileCollectionEntry hand_cursor_tiles;
    ObjPaletteCollectionEntry hand_cursor_palette;
    ObjTileCollectionEntry label_tiles;
    ObjPaletteCollectionEntry label_palette;
    ObjTileCollectionEntry page_glyph_tiles;
    ObjTileCollectionEntry selection_highlight_tiles;
    ObjPaletteCollectionEntry selection_highlight_palette;
    ObjTileCollectionEntry seasoning_mark_tiles;
    u16 owned_utensils;
    CookingRecipeRecord stored_recipe;
    CookingRecipeRecord prepared_recipe;
    u8 available_ingredients_mask;
    u8 has_missing_ingredients;
    u8 show_recipes;
    i16 cursor_x;
    i16 cursor_y;
    CookingRecipeListIndex<u8> selected_recipe_row;
    u8 last_recipe_row;
    CookingRecipeListIndex<u8> recipe_page;
    u8 last_recipe_page;
    u8 recipe_count;
    u8 page_glyphs[5];
    NewGameTextTileBuffer<20> recipe_labels[8];
    // Zero selects the rucksack; 1..8 select refrigerator pages.
    u8 ingredient_page;
    // Runtime RAM between two verified fields. No use has yet established
    // the internal types; this is not ROM padding or freely reusable space.
    u8 unk_2B91[15];
    u32 rucksack_capacity;
    u8 selectable_rows[3];
    // One bit per slot: rucksack page 0 and refrigerator pages 1..8.
    u8 ingredient_slot_masks[9];
    RucksackItem ingredients[8];
    u16 tilemap[32][32];
    i16 phase;
    i8 dialogue_phase;
    u8 dialogue_choice;
    u16 dialogue_id;
    CookingTextVariables text_variables;
};

#pragma interface "scene_cooking.hh"

EXTERN_C

// The recipe screen indexes all eight utensil flags.
extern char const gText_Cooking_Recipe_PageBreak[];
extern u16 const gCookingRecipeUtensilIconIds[8];

EXTERN_C_END

#pragma interface "scene_cooking.hh"

// The native formatter indexes these fixed 29-byte recovery descriptions.
extern char const gText_StaminaRecoveryStatus[9][29];
extern char const gText_FatigueRecoveryStatus[18][29];

extern char const gText_Cooking_SeasoningSet[];
extern char const gText_Cooking_CompleteUtensilSelection[];
extern char const gText_Cooking_WrappedGiftDescription[];
extern char const gText_Cooking_FollowRecipe[];
extern char const gText_Cooking_ImproviseRecipe[];
extern char const gText_Cooking_MakeAnotherRecipe[];
extern char const gText_Cooking_NotEnoughIngredients[];
extern char const gText_Cooking_UseTheseIngredients[];
extern char const gText_Cooking_RestartIngredients[];
extern char const gText_Cooking_RestartUtensils[];
extern char const gText_Cooking_Recipe_MakeThis[];
extern char const gText_Cooking_Recipe_ViewCurrent[];
extern char const gText_Cooking_Recipe_Rewrite[];
extern char const gText_Cooking_Recipe_ViewNew[];
extern char const gText_Cooking_Recipe_ListTitle[];
extern char const gText_Cooking_Recipe_Utensils[];
extern char const gText_Cooking_Recipe_Ingredients[];
extern char const gText_Cooking_Recipe_UseIngredients[];
extern char const gText_Cooking_Recipe_IngredientsRequired[];
extern char const gText_Cooking_Recipe_Empty[];
extern char const gText_Cooking_Recipe_StorageHeader[];
extern char const gText_Cooking_Recipe_SelectionNames[13][11];
extern char const gText_Cooking_ResultFailure[];
extern char const gText_Cooking_ResultSuccessNewRecipe[];
extern char const gText_Cooking_ResultSuccess[];
extern char const gText_Cooking_ResultComparison[];

extern char const gText_Cooking_Recipe_LeaveAsIs[];
#if defined(REGION_JP)
extern char const gText_Cooking_Recipe_LeaveAsIs_2[];
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
extern char const gText_Cooking_ImproviseRecipe_2[];
#endif

#pragma interface "scene_cooking.hh"
inline UiTextSubstitution CookingTextVariables::Lookup(u32 code)
{
    switch (static_cast<i32>(code)) {
    case 0xF0:
        return UiTextSubstitution(true, FixedStr<31>(gText_StaminaRecoveryStatus[stamina_description]));
    case 0xF1:
        return UiTextSubstitution(true, FixedStr<31>(gText_FatigueRecoveryStatus[fatigue_description]));
    case 0xFF:
        if (item_code <= 0xAB)
            return UiTextSubstitution(true, FixedStr<31>(Food(item_code - 1).GetName()));
        return UiTextSubstitution(true, FixedStr<31>(Article(item_code - 0xAC).GetName()));
    }
    return UiTextSubstitution(false, FixedStr<31>());
}

extern "C" u8 ReadCookingIngredient(CookingSceneCore *, RucksackItem &, i32 page, i32 slot);

extern "C" i16 SelectMatchingCookingIngredients(CookingSceneCore *, RucksackItem const &);
extern "C" void DeselectMatchingCookingIngredients(CookingSceneCore *, RucksackItem const &);

extern "C" void RenderCookingCursor(CookingSceneCore *);
extern "C" i16 ConfirmCookingRecipe(CookingSceneCore *, u32 current_recipe);
extern "C" void UpdateCookingDialogue(CookingSceneCore *);

extern "C" u16 EvaluateCookingRecipeWithFallback(CookingSceneCore const *,
    CookingRecipeRecord const & recipe, CookingRecipeEvaluation & result);
extern "C" i16 RecordCookingResult(CookingSceneCore *, CookingRecipeEvaluation const &);
extern "C" i16 ExecuteCookingRecipe(CookingSceneCore *);

#endif // SCENE_COOKING_HH
