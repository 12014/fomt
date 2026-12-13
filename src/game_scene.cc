#include "obj_tile_collection.hh"
#include "game_scene.hh"
#include "status_screen_transitions_construction.hh"
#include FOMT_TEXT_INCLUDE(game_scene.cc)
#include "obj_palette_collection.hh"
#include "scene_menu_transitions.hh"
#include "prelude.h"
#include "new_game_name_input.hh"
#include "placeholder.hh"
#include <memory>
#include <new>
#include <string.h>
#include "hardware_blend.hh"
#include "hardware_manager.hh"
#include "hardware_dma.hh"
#include "hardware_context.hh"
#include "game_state.hh"
#include "field_item_data.hh"
#include "field_render_rect_descriptors.hh"
#include "field_render_farm_house_data.hh"
#include "field_render_resource_data.hh"
#include "map_patch_flags.hh"
#include "entity_actor.hh"
#include "npc_entity.hh"
#include "entity_ui.hh"
#include "harvest_sprite_actor.hh"
#include "world_prop_entities.hh"
#include "fomt_constants.hh"
#include "data/scripts/fomt_scripts.mary.h"
#include "hardware_sound.hh"
#include "font.hh"
#include "font_decimal.hh"
#include "gbasvc.h"
#include "gbaio.h"

#include "game_scene.hh"
#include "game_scene_return.hh"
#include "game_scene_state.hh"
#include "animal_memorial.hh"
#include "game_scene_actions.hh"
#include "game_scene_controller.hh"
#include "scene_supermarket.hh"
#include "scene_won_shop.hh"
#include "scene_carpenter_shop.hh"
#include "scene_blacksmith_shop.hh"
#include "scene_clinic_shop.hh"
#include "scene_beach_cafe_shop.hh"
#include "name_entry.hh"
#include "scene_yodel_ranch_shop.hh"
#include "scene_winery_shop.hh"
#include "scene_inn_shop.hh"
#include "scene_poultry_farm_shop.hh"
#include "scene_special_merchant_shop.hh"
#include "scene_gift_wrapping.hh"
#include "scene_reference_page.hh"
#include "scene_calendar.hh"
#include "scene_tool_chest.hh"
#include "scene_refrigerator.hh"
#include "scene_shelf.hh"
#include "scene.hh"
#include "map_clock_status.hh"
#include "new_game_menu.hh"
#include "world_map.hh"
#include "scene_clock.hh"
#include "scene_cooking.hh"
#include "scene_gamecube_link.hh"
#include "scene_minigames.hh"
#include "intro_story_scene.hh"
#include "hardware_input.hh"
#include "scene_rucksack.hh"
#include "town_map.hh"
#include "animal_festival_selection.hh"
#include "staff_credits.hh"
#include "farming_tutorial_transition.hh"
#include "hardware_display_state.hh"
#include "scene_chicken_festival.hh"
#include "harvest_sprite.hh"
#include "horse_race.hh"
#include "frisbee.hh"
#include "frisbee_scoreboard.hh"
#include "calendar.hh"
#include "game_world.hh"
#include "world_sprite_effects.hh"
#include "entity_auxiliary_sprites.hh"
#include "farm_terrain.hh"
#include "npc_collection.hh"
template <u32 Capacity>
inline void GameSceneScriptQueue<Capacity>::Push(GameSceneScriptRequest const & request)
{
    if (count < Capacity) {
        new (End()) GameSceneScriptRequest(request);
        ++count;
    }
}

static inline void StartSceneSong(HardwareMusicPlayerSlot * player, i32 mode, u16 song_id)
{
    switch (mode) {
    case AUDIO_START:
        player->Start(song_id);
        break;
    case AUDIO_START_WEAK:
        player->StartIfChangedOrPaused(song_id);
        break;
    case AUDIO_START_OR_CONTINUE:
        player->StartOrContinue(song_id);
        break;
    }
}

static inline HardwareMusicPlayerSlot * FindAvailableSceneSongPlayer(GameSceneSongPlayerPool & pool)
{
    HardwareMusicPlayerSlot ** it = pool.begin;
    HardwareMusicPlayerSlot ** end = pool.end;
    for (; it != end; ++it) {
        if (static_cast<u8>((*it)->IsUnpaused()) == 0)
            return *it;
    }
    // The native path assumes a nonempty pool and reuses its final entry.
    return *(end - 1);
}

static inline void ApplySceneBgmSettings(GameSceneBgmSettings const & settings, HardwareMusicPlayerSlot * player)
{
    player->InitializeImmediately();
    player->SetTempo(settings.tempo);
    player->SetVolume(settings.volume, 0xFFFF);
    player->SetPitch(settings.pitch, 0xFFFF);
    player->SetPan(settings.pan, 0xFFFF);
    player->SetModulationDepth(settings.modulation_depth, 0xFFFF);
    player->SetLfoSpeed(settings.lfo_speed, 0xFFFF);
}

void UpdateGameSceneHardwareFrame(GameSceneState * state, HardwareSpriteBufferState * buffer)
{
    HardwareDisplayCommand display(&state->display);
    HardwareSpriteBufferCommand sprite(buffer);
    HardwareDmaQueueCommand dma(&state->dma_queue);
    HardwareLinkedList commands;

    commands.Append(&state->links);
    commands.Append(&display);
    commands.Append(&dma);
    commands.Append(&sprite);

    HardwareManagerOwner * manager = &state->manager;
    GetHardwareManagerFrameCommands(manager)->Append(&commands);
    WaitForHardwareVBlank(manager);
    GetHardwareManagerFrameCommands(manager)->Remove(&commands);

    // The temporary list and commands unlink in reverse construction order.
}

GameScene::GameScene(GameStateSaveImage * image, GameSceneResumeRequest const & request)
{
    GameSceneState * core = new GameSceneState(this, image, request);
    u16 status = core->display.registers.status;
    status |= 8;
    core->display.registers.status = status;
    REG_DISPSTAT = status;
    state = core;
    GameSceneScriptController * controller =
        gCurrentGameSceneScriptController;
    controller->script_engine.SetScene(this);
}


#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
GameScene::GameScene(GameStateSaveImage * image)
{
    GameSceneState * core = new GameSceneState(this, image, GameSceneResumeRequest(2));
    u16 status = core->display.registers.status;
    status |= 8;
    core->display.registers.status = status;
    REG_DISPSTAT = status;
    state = core;
    GameSceneScriptController * controller =
        gCurrentGameSceneScriptController;
    controller->script_engine.SetScene(this);
}
#endif

GameScene::~GameScene()
{
    GameSceneScriptController * controller =
        gCurrentGameSceneScriptController;
    controller->script_engine.ClearScene();
    delete state;
}

SceneTransitionOwner GameScene::Run()
{
    return RunGameSceneState(state);
}

void GameScene::SetEntityPosition(u32 id, i32 x, i32 y, u32 facing)
{
    GameSceneState * current = state;
    u32 map = current->game_object.value->vfunc_14();
    ::RelocateEntityToMap(current, id, map, x, y, facing);
}

i32 GameScene::GetEntityX(u32 id)
{
    AEntity * entity = state->game_object.value->GetEntity(id);
    i32 value = 0;
    if (entity != nullptr)
        value = entity->GetQ16X();
    return value >> 16;
}

i32 GameScene::GetEntityY(u32 id)
{
    AEntity * entity = state->game_object.value->GetEntity(id);
    i32 value = 0;
    if (entity != nullptr)
        value = entity->GetQ16Y();
    return value >> 16;
}

void GameScene::SetEntityFacing(u32 id, u32 facing)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    if (entity != nullptr && entity->facing != facing)
        entity->SetAnimFacing(facing);
}

u32 GameScene::GetEntityFacing(u32 id)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    return entity != nullptr ? entity->facing : 0;
}

u32 GameScene::GetEntityMap(u32 id)
{
    AEntity * entity = state->game_object.value->GetEntity(id);
    u32 map = MAP_NONE;
    if (entity != nullptr)
        map = entity->GetMap();
    return map;
}

void GameScene::SetEntitySpritePriority(u32 id, u32 priority)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    if (entity != nullptr)
        entity->unk_21 = priority;
}

void GameScene::MoveEntityXTo(u32 id, u32 target, i32 speed_q16)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    if (entity != nullptr)
        StartActorXMotion(*entity, target, speed_q16);
}

void GameScene::MoveEntityYTo(u32 id, u32 target, i32 speed_q16)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    if (entity != nullptr)
        StartActorYMotion(*entity, target, speed_q16);
}

void GameScene::WaitForEntityMovement(u32 id)
{
    GameSceneState * current = state;
    AActorEntity * entity = static_cast<AActorEntity *>(current->game_object.value->GetEntity(id));
    current->waiting_entity = entity;
    if (entity != nullptr)
        current->script_state = 0x16;
}

void GameScene::SetEntityAnim(u32 id, u32 animation)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    if (entity != nullptr && entity->anim_id != animation)
        entity->SetAnim(animation);
}

void GameScene::NoOp014(i32)
{
}

void GameScene::HideEntity(u32 id)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    if (entity != nullptr)
        entity->PutOutOfTown();
}

void GameScene::OffsetEntityPosition(u32 id, i32 delta_x, i32 delta_y)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    if (entity != nullptr) {
        // This native callback uses the extended +0x30 selector, not the
        // actor's +0x20 facing. It does not write the actor's coordinates.
        HarvestSpriteActor * callback = static_cast<HarvestSpriteActor *>(entity);
        i32 x = entity->GetQ16X() >> 16;
        i32 y = entity->GetQ16Y() >> 16;
        x += delta_x;
        y += delta_y;
        SetEntityUiResource(callback, callback->entry_index, x, y);
    }
}

void GameScene::StartEntityEffect(u32 id, u32 effect, u32 persistent)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    if (entity != nullptr)
        StartActorSpriteEffect(*entity, effect, persistent != 0);
}

void GameScene::StopEntityEffect(u32 id)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    if (entity != nullptr)
        StopActorSpriteEffect(*entity);
}

void GameScene::SetEntityAuxRenderProfile(u32 id, u32 profile)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(id));
    if (entity != nullptr)
        SetActorAuxRenderProfile(*entity, profile);
}

void GameScene::ChangeMap(u32 map, i32 x, i32 y)
{
    GameSceneState * current = state;
    current->game_object.value->ChangeMap(Location(map, x, y), true);
    RefreshSceneNpcSchedules(current);
}

void GameScene::PanCameraTo(i32 x, i32 y, u32 speed)
{
    state->game_object.value->PanCameraTo(x, y, speed);
}

void GameScene::WaitForCameraMovement()
{
    GameSceneState * current = state;
    if (!current->game_object.value->IsCameraMovementComplete())
        current->script_state = 0x17;
}

void GameScene::PlayBGM(i32 mode, u32 sequence, GameSceneBgmSettings const & settings)
{
    GameSceneState * current = state;
    StartSceneSong(&current->bgm_player, mode, static_cast<u16>(sequence));
    ApplySceneBgmSettings(settings, &current->bgm_player);
}

void GameScene::StopBGM()
{
    state->bgm_player.Stop();
}

void GameScene::PlaySong(i32 mode, u32 sequence)
{
    HardwareMusicPlayerSlot * player = FindAvailableSceneSongPlayer(state->song_players);
    StartSceneSong(player, mode, static_cast<u16>(sequence));
}

void GameScene::StopAllSongs()
{
    StopAllHardwareMusicPlayers();
}

static inline void InstallGameTalkWindow(GameSceneTalkWindowOwner & owner, UiStateOwner * next)
{
    GameSceneTalkWindowOwner * slot = &owner;
    UiStateOwner * value = next;
    *slot = value;
}

template<u32 Portrait> static inline void CreateGameTalkWindow(GameSceneTalkWindowOwner & owner)
{
    // Install the window before the temporary resource pools go out of scope.
    InstallGameTalkWindow(owner,
        new UiStateOwner(0, 31, 0, Portrait, ObjTileCollection(), ObjPaletteCollection()));
}
void GameScene::TalkOpen()
{
    GameSceneState * current = state;
    current->time_window = nullptr;
    current->pause_menu_selector = nullptr;
    UiStateOwner * existing = current->talk_window.Get();
    GameSceneTalkWindowOwner & talk_window = current->talk_window;
    if (existing == nullptr) {
        if (current->world_display_hidden == 0)
            CreateGameTalkWindow<1>(talk_window);
        else
            CreateGameTalkWindow<0>(talk_window);
    }
    if (talk_window.Get()->GetState() != 3) {
        OpenUiWindow(talk_window.Get());
        current->script_state = 0x0E;
    }
}




void GameScene::TalkResetUi()
{
    GameSceneState * current = state;
    current->time_window = nullptr;
    current->pause_menu_selector = nullptr;
    current->talk_window = nullptr;
    current->display.registers.control.dispcnt &= ~DISPCNT_BG0_ON;
}

void GameScene::TalkClose()
{
    GameSceneState * current = state;
    if (current->talk_window.Get() != nullptr) {
        CloseUiWindow(current->talk_window.Get());
        ClearSceneDialogueNameplate(current);
        ClearSceneDialoguePortrait(current);
        HideSceneDialogueHeartIndicator(current);
        current->script_state = 0x0F;
    }
}

void GameScene::TalkMessage(char const * text, u32 rate)
{
    GameSceneState * current = state;
    if (current->talk_window.Get() != nullptr) {
        SetUiWindowTextAtSpeedWithVariables(current->talk_window.Get(),
            text, static_cast<u16>(rate), current->text_variables.value);
        current->script_state = 0x10;
    }
}

void GameScene::TalkTelevisionMessage(char const * text)
{
    GameSceneState * current = state;
    if (current->talk_window.Get() != nullptr) {
        SetUiWindowTextAtSpeedWithVariables(current->talk_window.Get(),
            text, 0x40, current->text_variables.value);
        // Television uses a separate completion state, not slow dialogue.
        current->script_state = 0x11;
    }
}

void GameScene::TalkSetNameplateCharacter(u32 id)
{
    GameSceneState * current = state;
    UiStateOwner * window = current->talk_window.Get();
    if (window != nullptr && current->save->display_options.show_nameplate) {
        char const * name = current->save->npcs.GetCharacterName(id);
        SetUiWindowNameplate(window, name);
    }
}

void GameScene::TalkSetNameplateText(char const * text)
{
    GameSceneState * current = state;
    UiStateOwner * window = current->talk_window.Get();
    if (window != nullptr && current->save->display_options.show_nameplate)
        SetUiWindowNameplate(window, text);
}

void GameScene::TalkClearNameplate()
{
    UiStateOwner * window = state->talk_window.Get();
    if (window != nullptr)
        HideUiWindowNameplate(window);
}

void GameScene::TalkSetPortrait(u32 id)
{
    GameSceneState * current = state;
    UiStateOwner * window = current->talk_window.Get();
    if (window != nullptr && current->save->display_options.show_portrait)
        window->ShowPortrait(id);
}

void GameScene::TalkClearPortrait()
{
    UiStateOwner * window = state->talk_window.Get();
    if (window != nullptr)
        HideUiWindowPortrait(window);
}

void GameScene::TalkShowHeartIndicator(u32 id)
{
    GameSceneState * current = state;
    if (current->talk_window.Get() != nullptr &&
        current->save->display_options.show_portrait &&
        id != CHARACTER_HARVEST_GODDESS) {
        Bachelorette * girl = current->save->npcs.GetBachelorette(id);
        if (girl != nullptr) {
            u32 love = girl->GetLove();
            u32 heart;
            if (love >= LOVE_HEART_RED_MIN) heart = 6;
            else if (love >= LOVE_HEART_ORANGE_MIN) heart = 5;
            else if (love >= LOVE_HEART_YELLOW_MIN) heart = 4;
            else if (love >= LOVE_HEART_GREEN_MIN) heart = 3;
            else if (love >= LOVE_HEART_BLUE_MIN) heart = 2;
            else if (love >= LOVE_HEART_PURPLE_MIN) heart = 1;
            else heart = 0;
            current->talk_window.Get()->ShowHeartIndicator(heart);
        }
    }
}

void GameScene::TalkHideHeartIndicator()
{
    UiStateOwner * window = state->talk_window.Get();
    if (window != nullptr)
        window->HideHeartIndicator();
}

void GameScene::TalkPromptChoices(char const * prompt, char const * first, char const * second,
    char const * third, char const * fourth)
{
    GameSceneState * current = state;
    // A missing optional row terminates the list, even if later rows exist.
    if (current->talk_window.Get() != nullptr && first != nullptr && second != nullptr) {
        if (third == nullptr) {
            ScriptTextVariableStore * variables = current->text_variables.value;
            SetUiWindowPromptChoices(current->talk_window.Get(),
                prompt, first, second,
                0, 0, variables);
        } else if (fourth == nullptr) {
            ScriptTextVariableStore * variables = current->text_variables.value;
            SetUiWindowPromptChoices(current->talk_window.Get(),
                prompt, first, second,
                third, 0, variables);
        } else {
            ScriptTextVariableStore * variables = current->text_variables.value;
            SetUiWindowPromptChoices(current->talk_window.Get(),
                prompt, first, second,
                third, fourth, variables);
        }
        current->script_state = 0x14;
    }
}

void GameScene::TalkChoices(char const * first, char const * second, char const * third,
    char const * fourth, char const * fifth, char const * sixth)
{
    GameSceneState * current = state;
    // A missing optional row terminates the list, even if later rows exist.
    if (current->talk_window.Get() != nullptr && first != nullptr && second != nullptr) {
        if (third == nullptr) {
            ScriptTextVariableStore * variables = current->text_variables.value;
            SetUiWindowChoices(current->talk_window.Get(), first,
                second, 0, 0, 0, 0, variables);
        } else if (fourth == nullptr) {
            ScriptTextVariableStore * variables = current->text_variables.value;
            SetUiWindowChoices(current->talk_window.Get(), first,
                second, third, 0, 0, 0, variables);
        } else if (fifth == nullptr) {
            ScriptTextVariableStore * variables = current->text_variables.value;
            SetUiWindowChoices(current->talk_window.Get(), first,
                second, third, fourth,
                0, 0, variables);
        } else if (sixth == nullptr) {
            ScriptTextVariableStore * variables = current->text_variables.value;
            SetUiWindowChoices(current->talk_window.Get(), first,
                second, third, fourth,
                fifth, 0, variables);
        } else {
            ScriptTextVariableStore * variables = current->text_variables.value;
            SetUiWindowChoices(current->talk_window.Get(), first,
                second, third, fourth,
                fifth, sixth, variables);
        }
        current->script_state = 0x14;
    }
}

void GameScene::FadeScreen(u32 style, i32 speed, bool fade_out, bool call_scene_hook)
{
    GameSceneState * current = state;
    u32 mode, mosaic;
    switch (style) {
    case SCREEN_FADE_STYLE_BLACK: mode = 2; mosaic = 0; break;
    case SCREEN_FADE_STYLE_WHITE: mode = 1; mosaic = 0; break;
    case SCREEN_FADE_STYLE_BLACK_MOSAIC: mode = 2; mosaic = 1; break;
    case SCREEN_FADE_STYLE_WHITE_MOSAIC: mode = 1; mosaic = 1; break;
    case SCREEN_FADE_STYLE_MOSAIC: mode = 0; mosaic = 1; break;
    default: return;
    }
    i16 step;
    switch (speed) {
    case SCREEN_FADE_SPEED_FAST: step = 0x1112; break;
    case SCREEN_FADE_SPEED_NORMAL: step = 0x0889; break;
    case SCREEN_FADE_SPEED_SLOW: step = 0x0444; break;
    default: return;
    }
    // Start the original direction-specific controller and wait state.
    if (fade_out != 0) {
        EndHardwareBlend(current->screen_blend.value, step, mode, mosaic);
        current->script_state = 0x12;
        current->world_display_hidden = 0;
        current->fade_uses_black = mode == 2;
    } else {
        // The third callable uses this same path but suppresses the hook.
        if (call_scene_hook != 0)
            current->game_object.value->RefreshMapTimeOfDayPalette();
        BeginHardwareBlend(current->screen_blend.value, step, mode, mosaic);
        current->script_state = 0x13;
        current->world_display_hidden = fade_out;
        current->fade_uses_black = mode == 2;
        // Keep native halfword writes: these are the DISPCNT and BLDCNT
        // shadows, not an unrelated scene flag word or a 32-bit update.
        WriteHardwareDisplayHalfword(current->display.registers.control.dispcnt,
            ReadHardwareDisplayHalfword(current->display.registers.control.dispcnt)
                | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON);
        if (mode == 1)
            WriteHardwareDisplayHalfword(current->display.registers.blend_control,
                ReadHardwareDisplayHalfword(current->display.registers.blend_control) | BLDCNT_EFFECT_LIGHTEN);
        else
            WriteHardwareDisplayHalfword(current->display.registers.blend_control,
                ReadHardwareDisplayHalfword(current->display.registers.blend_control) | BLDCNT_EFFECT_DARKEN);
    }
}

void GameScene::TextVariableSetNumber(u32 slot, i32 value)
{
    GameSceneState * current = state;
    // Preserve the native temporary and regional formatter, without a new clamp.
    char text[52];
#if defined(REGION_JP)
    FormatFullWidthDecimal(value, text, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    FormatSignedDecimal(value, text, 0);
#endif
    current->text_variables.value->Set(slot, text);
}

void GameScene::TextVariableSetString(u32 slot, char const * text)
{
    state->text_variables.value->Set(slot, text);
}

void GameScene::TextVariableSetNumberFieldWidth(u32 slot, i32 value, u32 width)
{
    GameSceneState * current = state;
    // Preserve the native temporary and regional formatter, without a new clamp.
    char text[52];
#if defined(REGION_JP)
    FormatFullWidthDecimal(value, text, width);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    FormatSignedDecimal(value, text, width);
#endif
    current->text_variables.value->Set(slot, text);
}

void GameScene::CallScript(i32 script_id, i32 context_value)
{
    GameSceneState * current = state;
    GameSceneScriptController * controller =
        gCurrentGameSceneScriptController;
    controller->script_engine.LoadById(script_id, context_value);
    SuspendSceneWorldForScript(current);
}

void GameScene::QueueScript(GameSceneScriptRequest const & request, i32 queue_kind)
{
    GameSceneScriptController * controller =
        gCurrentGameSceneScriptController;
    GameSceneScriptQueue<2> & first = controller->queues.queue_0;
    switch (queue_kind) {
    case 0: first.Push(request); break;
    case 1: controller->queues.queue_1.Push(request); break;
    case 2: controller->queues.queue_2.Push(request); break;
    }
}

void GameScene::WaitFrames(i32 frames)
{
    GameSceneState * current = state;
    // Retain only the low halfword. Zero is not an immediate completion.
    current->wait_frames = frames;
    current->script_state = 0x15;
}

void GameScene::OpenSupermarketShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_SUPERMARKET_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new SupermarketTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenSupermarketPurchase(MarySupermarketItemId item)
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_SUPERMARKET_PURCHASE);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new SupermarketPurchaseTransition(continuation, current->save, item);
    current->script_state = 0x18;
}

void GameScene::OpenWonShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_WON_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new WonShopTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenCarpenterShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_CARPENTER_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new CarpenterShopTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenBlacksmithShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_BLACKSMITH_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new BlacksmithShopTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenClinicShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_CLINIC_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new ClinicShopTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenBeachCafeShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_BEACH_CAFE_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new BeachCafeShopTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenYodelRanchShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_YODEL_RANCH_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new YodelRanchShopTransition(continuation, current->save, 0);
    current->script_state = 0x18;
}

void GameScene::OpenWineryShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_WINERY_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new WineryShopTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenInnShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_INN_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new InnShopTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenPoultryFarmShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_POULTRY_FARM_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new PoultryFarmShopTransition(continuation, current->save, 0);
    current->script_state = 0x18;
}

void GameScene::OpenSpecialMerchantShop()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_SPECIAL_MERCHANT_SHOP);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new SpecialMerchantShopTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenGiftWrappingMenu()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_GIFT_WRAPPING);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new GiftWrappingTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::ShowReferencePage(i32 page_id)
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_REFERENCE_PAGE);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new ReferencePageTransition(continuation, current->save, page_id);
    current->script_state = 0x18;
}

void GameScene::OpenBookList()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_REFERENCE_PAGE);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new ReferencePageTransition(
        continuation, current->save, ReferencePageScene::BOOK_LIST);
    current->script_state = 0x18;
}

void GameScene::OpenLetterList()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_REFERENCE_PAGE);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new ReferencePageTransition(
        continuation, current->save, ReferencePageScene::LETTER_LIST);
    current->script_state = 0x18;
}

void GameScene::OpenCalendar()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_CALENDAR);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new CalendarTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenToolChest()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_TOOL_CHEST);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new ToolChestTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenRefrigerator()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_REFRIGERATOR);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new RefrigeratorTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenShelf()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_SHELF);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new ShelfTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenClock()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_CLOCK);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new ClockTransition(current->save, continuation);
    current->script_state = 0x18;
}

void GameScene::OpenCookingMenu()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_COOKING_MENU);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new CookingTransition(continuation, current->save, false);
    current->script_state = 0x18;
}

void GameScene::OpenRecipeList()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_RECIPE_LIST);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new CookingTransition(continuation, current->save, true);
    current->script_state = 0x18;
}

void GameScene::RunGameCubeLink()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_GAMECUBE_LINK);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new GameCubeLinkTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::RunHarvestSpriteAnimalCareMinigame(MaryCharacterId sprite_id)
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_HARVEST_SPRITE_ANIMALCARE_MINIGAME);
    SceneTransitionOwner next(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new HarvestSpriteAnimalCareTransition(next, current->save, sprite_id);
    current->script_state = 0x18;
}

void GameScene::RunHarvestSpriteHarvestingMinigame(MaryCharacterId sprite_id)
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_HARVEST_SPRITE_HARVESTING_MINIGAME);
    SceneTransitionOwner next(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new HarvestSpriteHarvestingTransition(next, current->save, sprite_id);
    current->script_state = 0x18;
}

void GameScene::RunHarvestSpriteWateringMinigame(MaryCharacterId sprite_id)
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_HARVEST_SPRITE_WATERING_MINIGAME);
    SceneTransitionOwner next(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new HarvestSpriteWateringTransition(next, current->save, sprite_id);
    current->script_state = 0x18;
}

void GameScene::StartFarmInheritanceFlashback()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_FARM_INHERITANCE_FLASHBACK);
    SceneTransitionOwner next(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new IntroStoryTransition(next, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenRucksackMenu()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_RUCKSACK_MENU);
    SceneTransitionOwner next(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new RucksackMenuTransition(next, current->save);
    current->script_state = 0x18;
}

void GameScene::OpenTownMap(u8 allow_teleport)
{
    GameSceneState * current = state;
    current->pending_transition = new TownMapTransition(allow_teleport ? 2 : 0, current->GetSave());
    current->script_state = 0x18;
}

void GameScene::SelectFestivalAnimal(MaryFestivalAnimalKind kind)
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_FESTIVAL_ANIMAL_SELECTION);
    SceneTransitionOwner next(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new FestivalAnimalSelectionTransition(next, current->save, kind);
    current->script_state = 0x18;
}

void GameScene::RunStaffCredits()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_STAFF_CREDITS);
    SceneTransitionOwner next(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new StaffCreditsTransition(next);
    current->script_state = 0x18;
}

void GameScene::OpenFarmingTutorial(MaryFarmingTutorialKind kind)
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_FARMING_TUTORIAL);
    SceneTransitionOwner next(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new FarmingTutorialTransition(next, kind);
    current->script_state = 0x18;
}

void GameScene::OpenNameEntry(MaryNameEntryKind kind, MaryNameEntryTargetIndex target_index)
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_NAME_ENTRY);
    SceneTransitionOwner next(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new SavedNameEntryTransition(next, current->save, kind, target_index);
    current->script_state = 0x18;
}

void GameScene::PrepareClockMenuTransition()
{
    state->game_object.value->PrepareClockMenuTransition();
}

void GameScene::RestoreAfterClockMenu()
{
    state->game_object.value->RestoreAfterClockMenu();
}

void GameScene::PrepareCookingMenuTransition()
{
    state->game_object.value->PrepareCookingMenuTransition();
}

void GameScene::RestoreAfterCookingMenu()
{
    state->game_object.value->RestoreAfterCookingMenu();
}

void GameScene::PrepareRecipeMenuTransition()
{
    state->game_object.value->PrepareRecipeMenuTransition();
}

void GameScene::RestoreAfterRecipeMenu()
{
    state->game_object.value->RestoreAfterRecipeMenu();
}

void GameScene::RefreshBarnFeedTrough(MaryBarnFeedTroughIndex trough)
{
    state->game_object.value->RefreshBarnFeedTrough(trough);
}

void GameScene::RefreshChickenFeedTrough(MaryChickenCoopFeedTroughIndex trough)
{
    state->game_object.value->RefreshChickenFeedTrough(trough);
}

void GameScene::StartShipmentBoxDepositAnimation()
{
    state->game_object.value->StartShipmentBoxDepositAnimation();
}

bool GameScene::IsPlayerRidingHorse()
{
    return static_cast<PlayerActor *>(state->game_object.value->GetEntity(ENTITY_PLAYER))->IsRidingHorse();
}

bool GameScene::TryShipPlayerHeldItem()
{
    GameSceneState * current = state;
    bool result;
    if (static_cast<PlayerActor *>(current->game_object.value->GetEntity(ENTITY_PLAYER))->TryShipHeldItem()) {
        current->script_state = 0x19;
        result = true;
    } else {
        result = false;
    }
    return result;
}

bool GameScene::SetPlayerHeldItem(RucksackItem const & item, bool wrapped)
{
    GameSceneState * current = state;
    static_cast<PlayerActor *>(current->game_object.value->GetEntity(ENTITY_PLAYER))->SetHeldItem(item, wrapped);
    current->script_state = 0x19;
    return true;
}

bool GameScene::GivePlayerBasket()
{
    GameSceneState * current = state;
    static_cast<PlayerActor *>(current->game_object.value->GetEntity(ENTITY_PLAYER))->GiveBasket();
    current->script_state = 0x19;
    return true;
}

void GameScene::ThrowPlayerHeldItem()
{
    GameSceneState * current = state;
    static_cast<PlayerActor *>(current->game_object.value->GetEntity(ENTITY_PLAYER))->ThrowHeldItem();
    current->script_state = 0x19;
}

void GameScene::UsePlayerHeldItem()
{
    GameSceneState * current = state;
    static_cast<PlayerActor *>(current->game_object.value->GetEntity(ENTITY_PLAYER))->UseHeldItem();
    current->script_state = 0x19;
}

void GameScene::ClearPlayerHeldItem()
{
    static_cast<PlayerActor *>(state->game_object.value->GetEntity(ENTITY_PLAYER))->ClearHeldItem();
}

MaryItemArticleId GameScene::RemoveRecordPlayerAlbum()
{
    return state->game_object.value->RemoveRecordPlayerAlbum();
}

MaryItemArticleId GameScene::SwapRecordPlayerAlbum(MaryItemArticleId article)
{
    return state->game_object.value->SwapRecordPlayerAlbum(article);
}

void GameScene::SetEntityEventScript(u32 entity_id, MaryScriptId script_id)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(entity_id));
    if (entity != nullptr)
        entity->SetEventScript(script_id);
}

void GameScene::ClearEntityEventScript(u32 entity_id)
{
    AActorEntity * entity = static_cast<AActorEntity *>(state->game_object.value->GetEntity(entity_id));
    if (entity != nullptr)
        entity->SetEventScript(0);
}

void GameScene::SetTelevisionProgram(MaryTelevisionProgramId program)
{
    state->game_object.value->SetTelevisionProgram(program);
}

void GameScene::EndTelevisionProgram()
{
    state->game_object.value->EndTelevisionProgram();
}

void GameScene::EnableScriptedNpcControl()
{
    state->save->scripted_npc_control = 1;
}

void GameScene::DisableScriptedNpcControl()
{
    state->save->scripted_npc_control = 0;
}

static inline bool IsSceneClockColonVisible(GameSceneState * current)
{
    bool visible = false;
    if (current->game_object.value->IsTimePaused()
        || (current->save->clock.calendar.time.clock_minute & 1) != 0)
        visible = true;
    return visible;
}

void GameScene::SetGameTime(GameTime const & time)
{
    GameSceneState * current = state;
    current->game_object.value->AdvanceClockTo(time);
    if (current->time_window.value != nullptr)
    {
        MapClockStatusHudWidget * clock = current->time_window.value;
        bool show_colon = IsSceneClockColonVisible(current);
        clock->UpdateCalendar(current->save->clock.calendar, show_colon);
    }
    RefreshSceneNpcSchedules(current);
}

void GameScene::RunChickenFestivalContest()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_CHICKEN_FESTIVAL_CONTEST);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new ChickenFestivalContestTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::RunHorseRace(MaryFestivalHorseRaceMode mode)
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_HORSE_RACE);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new HorseRaceTransition(continuation, current->save,
        mode != FESTIVAL_HORSE_RACE_MODE_BETTING);
    current->script_state = 0x18;
}

void GameScene::OpenHorseRaceMedalExchange()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_HORSE_RACE_MEDAL_EXCHANGE);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new HorseRaceMedalExchangeTransition(continuation, current->save);
    current->script_state = 0x18;
}

void GameScene::RunFrisbeeGame(bool contest)
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_FRISBEE_GAME);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new FrisbeeTransition(continuation, current->save, contest);
    current->script_state = 0x18;
}

void GameScene::ShowFrisbeeScoreboard()
{
    GameSceneState * current = state;
    GameSceneResumeRequest request(GameSceneResumeRequest::AFTER_FRISBEE_SCOREBOARD);
    SceneTransitionOwner continuation(new ReturnToGameScene(current->GetSave(), request));
    current->pending_transition = new FrisbeeScoreboardTransition(continuation, current->save);
    current->script_state = 0x18;
}

EC GameSceneSongPlayerPool & GetSceneSongPlayerPool(GameScene & scene)
{
    return scene.state->song_players;
}

void GameScene::LightFireplaceAtLocation(MaryMapId map)
{
    static_cast<GameSceneWorld *>(state->game_object.value)->LightFireplaceAtLocation(map);
}

void GameScene::SetVaseArticleId(MaryItemArticleId article)
{
    static_cast<GameSceneWorld *>(state->game_object.value)->SetVaseArticleId(article);
}

void GameScene::BeginEggIncubation(MaryChickenCoopIncubatorIndex incubator)
{
    GameSceneState * current = state;
    // Storage checks capacity, but the native refresh still receives the
    // original full-width index even when that storage operation rejects it.
    current->save->farm.coop.BeginIncubation(incubator);
    current->game_object.value->RefreshChickenCoopIncubator(incubator);
}

static inline void * AllocateFlashDmaBytes(u32 bytes)
{
    void * replacement = malloc(bytes);
    if (replacement == nullptr)
        replacement = RetryMemoryAllocation(bytes);
    return replacement;
}

static inline DmaTransferDescriptor * AllocateFlashDmaDescriptors(u32 count)
{
    return count != 0
        ? static_cast<DmaTransferDescriptor *>(AllocateFlashDmaBytes(count * sizeof(DmaTransferDescriptor)))
        : nullptr;
}

static inline DmaTransferDescriptor * CopyFlashDmaDescriptors(DmaTransferDescriptor * first,
    DmaTransferDescriptor * last, DmaTransferDescriptor * result)
{
    for (; first != last; ++first, ++result) {
        if (result != nullptr)
            new (result) DmaTransferDescriptor(*first);
    }
    return result;
}

static inline DmaTransferDescriptor * FillFlashDmaDescriptors(u32 count,
    DmaTransferDescriptor * first, DmaTransferDescriptor const * value)
{
    for (; count != 0; --count, ++first) {
        if (first != nullptr)
            new (first) DmaTransferDescriptor(*value);
    }
    return first;
}

static inline void DestroyFlashDmaDescriptors(DmaTransferDescriptor * first,
    DmaTransferDescriptor * last)
{
    for (; first != last; ++first)
        first->~DmaTransferDescriptor();
}

static inline void GrowFlashDmaQueue(HardwareDmaQueue * queue, DmaTransferDescriptor * position,
    u32 count, DmaTransferDescriptor const * value)
{
    u32 old_size = queue->last - queue->first;
    u32 capacity = old_size + std::max(old_size, count);
    DmaTransferDescriptor * replacement = AllocateFlashDmaDescriptors(capacity);
    DmaTransferDescriptor * finish = replacement;
    // Reload the queue start after allocation before copying the old entries.
    finish = CopyFlashDmaDescriptors(
        static_cast<HardwareDmaQueue volatile *>(queue)->first, position, finish);

    if (count == 1) {
        if (finish != nullptr)
            new (finish) DmaTransferDescriptor(*value);
        ++finish;
    } else {
        finish = FillFlashDmaDescriptors(count, finish, value);
    }
    {
        DmaTransferDescriptor * last = queue->last;
        DestroyFlashDmaDescriptors(queue->first, last);
    }
    if (queue->first != nullptr)
        free(queue->first);
    {
        DmaTransferDescriptor * end = replacement + capacity;
        queue->first = replacement;
        queue->last = finish;
        queue->allocation.end = end;
    }
}

// Preserve the transfer pointer across the four-word descriptor copy.
static inline DmaTransferDescriptor const * BorrowFlashDmaTransfer(DmaTransferDescriptor const * transfer)
{
    return transfer;
}

static inline void QueueFlashDmaFill(HardwareDmaQueue * queue, DmaTransferDescriptor * transfer,
    u32 value, i32 destination, i32 count)
{
    HardwareDmaQueue * current = queue;
    DmaTransferDescriptor const * source;
    transfer->SetFill(value, reinterpret_cast<void *>(destination), count);
    source = BorrowFlashDmaTransfer(transfer);
    if (queue->last != queue->allocation.end) {
        if (queue->last != nullptr)
            new (queue->last) DmaTransferDescriptor(*source);
        ++queue->last;
    } else {
        GrowFlashDmaQueue(current, queue->last, 1, source);
    }
}

static inline void QueueFlashDmaTile(HardwareDmaQueue * queue, DmaTransferDescriptor * transfer,
    u32 value, u32 tile_index, u32 video_memory, i32 count)
{
    HardwareDmaQueue * current = queue;
    DmaTransferDescriptor const * source;
    transfer->SetFill(value, reinterpret_cast<void *>((tile_index << 5) + video_memory), count);
    source = BorrowFlashDmaTransfer(transfer);
    if (queue->last != queue->allocation.end) {
        if (queue->last != nullptr)
            new (queue->last) DmaTransferDescriptor(*source);
        ++queue->last;
    } else {
        GrowFlashDmaQueue(current, queue->last, 1, source);
    }
}

static inline void SetFlashBackgroundControl(u16 * destination, u16 * shadow, u16 value)
{
    *shadow = value;
    *destination = value;
}

void GameScene::FlashScreenColor(u32 color)
{
    u32 map_entry;
    u32 character_block = 3;
    u32 palette_bank = 0;
    u32 screen_block = 31;
    u32 tile_index = 488;
    u32 video_memory = BG_VRAM;

    GameSceneState * current = state;
    current->screen_flash_active = 1;
    current->screen_flash_color = color;
    HardwareDisplayRegisters * registers = &current->display.registers;
    {
        u32 flags = registers->control.dispcnt;
        registers->control.dispcnt = flags | DISPCNT_BG0_ON;
    }
    {
        HardwareDisplayRegisterValue shadow;
        DmaTransferDescriptor palette;
        SetFlashBackgroundControl(&current->display.registers.background_control[0], &shadow.value,
            BGCNT_CHARBASE(3) | BGCNT_SCREENBASE(31));
        // The two offset writes each pass through the halfword scratch slot.
        static_cast<volatile u16 &>(shadow.value) = 0;
        registers->background_scroll[0][0] = 0;
        static_cast<volatile u16 &>(shadow.value) = 0;
        current->display.registers.background_scroll[0][1] = 0;
        QueueFlashDmaFill(&current->dma_queue, &palette, current->screen_flash_color,
            BG_PLTT + sizeof(u16), sizeof(u16));
    }

    {
        DmaTransferDescriptor transfer;
        {
            // Every pixel uses palette entry 1.
            u32 tile_pixels = 0x11111111u;
            QueueFlashDmaTile(&current->dma_queue, &transfer, tile_pixels,
                (character_block << 9) + tile_index, video_memory, TILE_SIZE_4BPP);
        }
        {
            u16 entry = ((palette_bank << 12) & 0xF000) | tile_index;
            map_entry = entry;
        }
        QueueFlashDmaFill(&current->dma_queue, &transfer, map_entry | (map_entry << 16),
            (screen_block << 11) + video_memory, 32 * 20 * sizeof(u16));

        // Reuse the DMA temporary's storage after its last queue copy.
        {
            u16 * blend = new (static_cast<void *>(&transfer)) u16;
            *blend = BLDCNT_TGT1_BG0 | (1 << 6)
                | ((BLDCNT_TGT1_ALL & ~BLDCNT_TGT1_BG0) << 8);
            current->display.registers.blend_control = *blend;
            {
                u32 frame = 0;
                // Keep the zero in a register before the strength and alpha writes.
                asm ("" : "+l"(frame));
                current->screen_flash_strength = 16;
                {
                    u32 weight = 16 | (16 << 8);
                    *blend = weight;
                    current->display.registers.blend_alpha = weight;
                }
                current->screen_flash_frame = frame;
            }
        }
        current->script_state = 0x1A;
    }

    // This expression is discarded. Keeping it preserves the original
    // spill slots for the tile offset and the two flash counter addresses.
    map_entry = (map_entry + 11) * (map_entry - 5) ^ (map_entry + 22) * (map_entry - 10)
        ^ (map_entry + 33) * (map_entry - 15) ^ (map_entry + 44) * (map_entry - 20)
        ^ (map_entry + 55) * (map_entry - 25) ^ (map_entry + 66) * (map_entry - 30)
        ^ (map_entry + 77) * (map_entry - 35);
}



void GameScene::RebuildMapEntitiesForNewDay()
{
    GameSceneState * current = state;
    current->game_object = nullptr;
    current->save->DayUpdate();
    current->game_object = CreateGameWorld(current->save, current->scene, false);
    current->game_object.value->RecoverWorldEntitiesForNewDay();
    PlayerActor * player = static_cast<PlayerActor *>(current->game_object.value->GetEntity(ENTITY_PLAYER));
    GameScenePreservedPlayerLocation & preserved =
        gCurrentGameSceneScriptController->preserved_player_location;
    if (preserved.active != 0) {
        u32 hour = preserved.time.GetHour();
        i32 elapsed = (hour <= 5 ? 6 : 30) - hour;
        player->ChangeStaminaAndFatigue(7 * elapsed, -2 * elapsed);
    }
}

void GameScene::RefreshAllNpcSchedules()
{
    // Re-read the current world for each slot: a refresh can change it.
    GameSceneState * current = state;
    for (u32 id = ENTITY_LILLIA; id <= ENTITY_CHILD; ++id) {
        GameObject * & world = current->game_object.value;
        ANpcEntity * npc = static_cast<ANpcEntity *>(
            world->GetEntity(id));
        if (npc != nullptr)
            npc->UpdateSchedule(3);
    }
}

void GameScene::ChangePlayerStaminaAndFatigue(MaryStaminaDelta stamina_delta,
    MaryFatigueDelta fatigue_delta)
{
    static_cast<PlayerActor *>(state->game_object.value->GetEntity(
        ENTITY_PLAYER))->ChangeStaminaAndFatigue(stamina_delta, fatigue_delta);
}

void GameScene::CreateFarmHorse(MaryBool skip_creation, MaryAnimalHorseAgeStage age_stage,
    MaryMapId map, MaryMapSpaceX x, MaryMapSpaceY y)
{
    GameSceneState * current = state;
    // The same native guard is also the only reachable facing value (zero).
    if (skip_creation == FALSE) {
        Farm & farm = current->save->farm;
        farm.SetHorse(Horse(ActorLocation(Location(map, x, y), skip_creation),
            static_cast<u32>(age_stage) * 120));
        GameObject * & world = current->game_object.value;
        world->vfunc_38(ENTITY_FARM_HORSE);
        AActorEntity * horse = static_cast<AActorEntity *>(world->GetEntity(ENTITY_FARM_HORSE));
        if (horse != nullptr && !horse->IsNormalUpdateSuspended())
            horse->SuspendNormalUpdates();
    }
}

void GameScene::RemoveFarmHorse(MaryBool skip_removal, i32 unused_value)
{
    GameSceneState * current = state;
    // The VM consumes unused_value, but the native operation never reads it.
    if (skip_removal == FALSE) {
        current->game_object.value->RemoveEntity(ENTITY_FARM_HORSE);
        current->save->farm.RemoveHorse();
    }
}

MaryAnimalSlotIndex GameScene::GetInteractingAnimalIndex()
{
    return static_cast<PlayerActor *>(state->game_object.value->GetEntity(
        ENTITY_PLAYER))->GetInteractingAnimalIndex();
}

bool GameScene::IsPlayerHoldingTool()
{
    return static_cast<PlayerActor *>(state->game_object.value->GetEntity(
        ENTITY_PLAYER))->IsHoldingTool();
}

static inline void RemoveDeadLivestock(GameSceneState * state, MaryLivestockLifeState life_state)
{
    u32 coop_capacity = state->save->farm.coop.GetCapacity();
    for (u32 slot = 0; slot < coop_capacity; ++slot) {
        Chicken * chicken = state->save->farm.coop.GetChicken(slot);
        if (chicken != nullptr && chicken->GetLifeState() == life_state) {
            state->game_object->RemoveEntity(ENTITY_ANIMAL_CHICKEN_SLOT_1 + slot);
            state->save->farm.coop.RemoveAndRecordLifespan(slot);
        }
    }

    HeldItem * held = &state->save->farmer.held_item;
    if (!IsHeldItemEmpty(held) && held->GetKind() == HeldItem::KIND_CHICKEN) {
        if (state->save->farm.coop.GetChicken(GetHeldChickenSlot(held)) == nullptr)
            ClearHeldItem(&state->save->farmer.held_item);
    }

    u32 barn_capacity = state->save->farm.barn.GetCapacity();
    for (u32 slot = 0; slot < barn_capacity; ++slot) {
        BarnAnimal * animal = state->save->farm.barn.GetBarnAnimal(slot);
        if (animal != nullptr && animal->GetLifeState() == life_state) {
            state->game_object->RemoveEntity(ENTITY_BARN_ANIMAL_SLOT_1 + slot);
            state->save->farm.barn.RemoveAndRecordLifespan(slot);
        }
    }
}

// Keep the original library copies of the three encoded control strings.
extern "C" void * CopyMemorialControl(void *, void const *, size_t) asm("memcpy");

template <size_t N>
static inline void CopyControlText(char const * source, char (&storage)[N])
{
    CopyMemorialControl(storage, source, N);
}

static inline void CopyMemorialControls(
    char (&line_break)[sizeof(gText_AnimalMemorial_LineBreak)],
    char (&pause)[sizeof(gText_AnimalMemorial_Continue)],
    char (&page_break)[sizeof(gText_AnimalMemorial_PageBreak)])
{
    CopyControlText(gText_AnimalMemorial_LineBreak, line_break);
    CopyControlText(gText_AnimalMemorial_Continue, pause);
    CopyControlText(gText_AnimalMemorial_PageBreak, page_break);
}

static inline FixedStr<899> & AppendMemorialFarmName(FixedStr<899> & output, char const * name)
{
    FixedStr<899> & message = output;
    // The zero quotient keeps the length and copy operands separate in agbcp.
    char const * name_for_length = name
        + static_cast<u8>(reinterpret_cast<uptr>(name)) / 256u;
    u32 used = strlen(message);
    char * destination = &message[used];
    u32 remaining = message.MAX_LENGTH - used;
    if (remaining != 0) {
        u32 length = min_inl<u32>(strlen(name_for_length), remaining);
        memcpy(destination, name, length);
        destination[length] = '\0';
    }
    return message;
}

static inline void ShowMemorialText(
    UiStateOwner * window, FixedStr<899> const & message, ScriptTextVariableStore * variables)
{
    SetUiWindowTextAtSpeedWithVariables(window, message, 0x100, variables);
}

static inline void ResetMemorialOwner(FixedStr<899> * & owner, FixedStr<899> * next)
{
    if (next != owner)
        delete owner;
    owner = next;
}

extern "C" void ShowLivestockNeglectDeathSummary(GameScene * scene)
{
    GameSceneState * state = scene->state;
    ResetMemorialOwner(state->memorial_text, nullptr);

    FixedStr<899> message;
    char line_break[sizeof(gText_AnimalMemorial_LineBreak)];
    char pause[sizeof(gText_AnimalMemorial_Continue)];
    char page_break[sizeof(gText_AnimalMemorial_PageBreak)];
    CopyMemorialControls(line_break, pause, page_break);

#if defined(REGION_JP)
    FixedStr<899> & prefix = message += gText_AnimalMemorial_Header;
#else
    FixedStr<899> & prefix = message
        .operator+=(gText_AnimalMemorial_Header)
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_FarmPrefix);
#endif
    AppendMemorialFarmName(prefix, state->save->farm.GetName())
#if defined(REGION_JP)
        .operator+=(gText_AnimalMemorial_FarmPrefix)
#elif defined(REGION_US) || defined(REGION_EU)
        .operator+=(gText_AnimalMemorial_FarmSuffix)
#endif
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_PassedAway)
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        .operator+=(gText_AnimalMemorial_Continue)
#endif
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_NamesIntro)
        .operator+=(gText_AnimalMemorial_Continue)
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_PageBreak);
    AppendAnimalMemorialNames(state, LIVESTOCK_LIFE_STATE_DIED_FROM_NEGLECT, message);

    message
        .operator+=(gText_AnimalMemorial_PageBreak)
        .operator+=(gText_AnimalMemorial_PrayerIntro)
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_PrayerEnding)
        .operator+=(gText_AnimalMemorial_Continue);

    FixedStr<899> * next = new FixedStr<899>(message);
    ResetMemorialOwner(state->memorial_text, next);

    if (UiStateOwner * window = state->talk_window.Get()) {
        ShowMemorialText(window, *next, state->text_variables.value);
        state->script_state = 0x10;
    }
}

void RemoveLivestockDeadFromNeglect(GameScene * scene)
{
    RemoveDeadLivestock(scene->state, LIVESTOCK_LIFE_STATE_DIED_FROM_NEGLECT);
}

extern "C" void ShowNaturalLivestockDeathSummary(GameScene * scene)
{
    GameSceneState * state = scene->state;
    ResetMemorialOwner(state->memorial_text, nullptr);

    FixedStr<899> message;
    char line_break[sizeof(gText_AnimalMemorial_LineBreak)];
    char pause[sizeof(gText_AnimalMemorial_Continue)];
    char page_break[sizeof(gText_AnimalMemorial_PageBreak)];
    CopyMemorialControls(line_break, pause, page_break);

#if defined(REGION_JP)
    FixedStr<899> & prefix = message += gText_AnimalMemorial_Header;
#elif defined(REGION_DE)
    FixedStr<899> & prefix = message
        .operator+=(gText_AnimalMemorial_Header_2)
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_FarmPrefix_2);
#elif defined(REGION_US) || defined(REGION_EU)
    FixedStr<899> & prefix = message
        .operator+=(gText_AnimalMemorial_Header)
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_FarmPrefix);
#endif
    AppendMemorialFarmName(prefix, state->save->farm.GetName())
#if defined(REGION_JP)
        .operator+=(gText_AnimalMemorial_FarmPrefix)
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_PassedNaturalLife)
#elif defined(REGION_US) || defined(REGION_EU)
        .operator+=(gText_AnimalMemorial_FarmSuffix)
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_PassedAway)
        .operator+=(gText_AnimalMemorial_Continue)
#endif
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_NamesIntro)
        .operator+=(gText_AnimalMemorial_Continue)
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_PageBreak);
    AppendAnimalMemorialNames(state, LIVESTOCK_LIFE_STATE_DIED_NATURALLY, message);

    message
        .operator+=(gText_AnimalMemorial_PageBreak)
        .operator+=(gText_AnimalMemorial_PrayerIntro)
        .operator+=(gText_AnimalMemorial_LineBreak)
        .operator+=(gText_AnimalMemorial_PrayerEnding)
        .operator+=(gText_AnimalMemorial_Continue);

    FixedStr<899> * next = new FixedStr<899>(message);
    ResetMemorialOwner(state->memorial_text, next);

    if (UiStateOwner * window = state->talk_window.Get()) {
        ShowMemorialText(window, *next, state->text_variables.value);
        state->script_state = 0x10;
    }
}

void RemoveNaturallyDeadLivestock(GameScene * scene)
{
    RemoveDeadLivestock(scene->state, LIVESTOCK_LIFE_STATE_DIED_NATURALLY);
}





void GameScene::BeginHoldingActorGraphic(MaryAnimationId animation_id)
{
    // The native player action consumes only the low 16 animation-ID bits.
    u16 animation = animation_id;
    GameSceneState * current = state;
    static_cast<PlayerActor *>(current->game_object.value->GetEntity(
        ENTITY_PLAYER))->BeginHoldingActorGraphic(animation);
    current->script_state = 0x19;
}

void GameScene::ObtainPowerBerry()
{
    GameSceneState * current = state;
    static_cast<PlayerActor *>(current->game_object.value->GetEntity(
        ENTITY_PLAYER))->ObtainPowerBerry();
    current->script_state = 0x19;
}

void GameScene::ObtainMysticBerry()
{
    GameSceneState * current = state;
    static_cast<PlayerActor *>(current->game_object.value->GetEntity(
        ENTITY_PLAYER))->ObtainMysticBerry();
    current->script_state = 0x19;
}

bool GameScene::IsHarvestSpriteDailyWorkComplete(MaryCharacterId sprite_id)
{
    GameSceneState * current = state;
    // These seven character IDs are also their runtime entity IDs.
    if (static_cast<u32>(sprite_id) - CHARACTER_STAID <= CHARACTER_TIMID - CHARACTER_STAID) {
        AEntity * entity = current->game_object.value->GetEntity(sprite_id);
        if (entity != nullptr)
            return HasNoAvailableHarvestSpriteWorkTarget(static_cast<HarvestSpriteActor *>(entity));
    }
    return false;
}

MaryHeldItemKind GameScene::GetPresentedItemKind()
{
    return static_cast<PlayerActor *>(state->game_object.value->GetEntity(
        ENTITY_PLAYER))->GetPresentedItemKind();
}

i32 GameScene::GetPresentedItemId()
{
    return static_cast<PlayerActor *>(state->game_object.value->GetEntity(
        ENTITY_PLAYER))->GetPresentedItemId();
}

i32 GameScene::IsPresentedItemGiftWrapped()
{
    return static_cast<PlayerActor *>(state->game_object.value->GetEntity(
        ENTITY_PLAYER))->IsPresentedItemGiftWrapped();
}

struct OccupiedMineTiles {
    OccupiedMineTiles() : count(0) {}

    MineFloorPosition * End()
    {
        return slots + count;
    }

    void Append(i32 column, i32 row)
    {
        MineFloorPosition position;
        position.Set(column, row);
        if (count < ARRAY_COUNT(slots)) {
            new (End()) MineFloorPosition(position);
            ++count;
        }
    }

    u32 count;
    MineFloorPosition slots[MINE_EXCLUDED_POSITION_COUNT];
};

static inline bool IsEntityOnMineFloor(AEntity const * entity, MaryMineKind mine_kind, u32 floor)
{
    i32 map = entity->GetMap();
    if (mine_kind == MINE_SPRING && map >= MAP_SPRING_MINE_FLOOR_0
        && map <= MAP_SPRING_MINE_FLOOR_255) {
        if (floor == map - MAP_SPRING_MINE_FLOOR_0)
            return true;
    } else if (mine_kind == MINE_LAKE && map >= MAP_LAKE_MINE_FLOOR_0
        && map <= MAP_LAKE_MINE_FLOOR_255) {
        if (floor == map - MAP_LAKE_MINE_FLOOR_0)
            return true;
    }
    return false;
}

extern "C" void GenerateMineFloorLayout(GameScene * scene, i32 mine, i32 depth)
{
    MaryMineKind mine_kind = static_cast<MaryMineKind>(mine);
    u32 floor = static_cast<u32>(depth);
    GameSceneState * state = scene->state;
    OccupiedMineTiles positions;

    AEntity * basket = state->game_object.value->GetEntity(ENTITY_BASKET);
    if (basket != nullptr && IsEntityOnMineFloor(basket, mine_kind, floor)) {
        Box box = basket->GetBox();
        positions.Append(box.x1 / 8, box.y1 / 8);
        positions.Append(box.x2 / 8, box.y1 / 8);
        positions.Append(box.x1 / 8, box.y2 / 8);
        positions.Append(box.x2 / 8, box.y2 / 8);
    }

    AEntity * dog = state->game_object.value->GetEntity(ENTITY_FARM_DOG);
    if (dog != nullptr && IsEntityOnMineFloor(dog, mine_kind, floor)) {
        Box box = dog->GetBox();
        positions.Append(box.x1 / 8, box.y1 / 8);
        positions.Append(box.x2 / 8, box.y1 / 8);
        positions.Append(box.x1 / 8, box.y2 / 8);
        positions.Append(box.x2 / 8, box.y2 / 8);
    }

    AEntity * ball = state->game_object.value->GetEntity(ENTITY_BALL);
    if (ball != nullptr && IsEntityOnMineFloor(ball, mine_kind, floor)) {
        Box box = ball->GetBox();
        positions.Append(box.x1 / 8, box.y1 / 8);
        positions.Append(box.x2 / 8, box.y1 / 8);
        positions.Append(box.x1 / 8, box.y2 / 8);
        positions.Append(box.x2 / 8, box.y2 / 8);
    }

    MineFloorPosition const * input = positions.count == 0 ? nullptr : positions.slots;
    state->save->mine_floor.GenerateLayout(mine_kind, floor, input, positions.count);
    std::destroy(positions.slots, positions.End());
}

static inline i32 MineCellToPixels(u8 cell, i32 origin)
{
    return cell * (8 << MINE_TILES_PER_CELL_SHIFT) + origin * 8;
}

extern "C" void DescendMineFloor(GameScene * scene)
{
    GameSceneState * state = scene->state;
    u32 map = state->game_object->vfunc_14();
    MineFloorPosition entrance;
    entrance.Set(0, 0);
    u32 next_map;

    if (map - MAP_SPRING_MINE_FLOOR_0 <= MAP_SPRING_MINE_FLOOR_255 - MAP_SPRING_MINE_FLOOR_0) {
        next_map = map + 1;
        u32 floor = next_map - MAP_SPRING_MINE_FLOOR_0;
        OccupiedMineTiles occupied;

        AEntity * basket = state->game_object->GetEntity(ENTITY_BASKET);
        if (basket != nullptr && IsEntityOnMineFloor(basket, MINE_SPRING, floor)) {
            Box box = basket->GetBox();
            occupied.Append(box.x1 / 8, box.y1 / 8);
            occupied.Append(box.x2 / 8, box.y1 / 8);
            occupied.Append(box.x1 / 8, box.y2 / 8);
            occupied.Append(box.x2 / 8, box.y2 / 8);
        }

        AEntity * dog = state->game_object->GetEntity(ENTITY_FARM_DOG);
        if (dog != nullptr && IsEntityOnMineFloor(dog, MINE_SPRING, floor)) {
            Box box = dog->GetBox();
            occupied.Append(box.x1 / 8, box.y1 / 8);
            occupied.Append(box.x2 / 8, box.y1 / 8);
            occupied.Append(box.x1 / 8, box.y2 / 8);
            occupied.Append(box.x2 / 8, box.y2 / 8);
        }

        AEntity * ball = state->game_object->GetEntity(ENTITY_BALL);
        if (ball != nullptr && IsEntityOnMineFloor(ball, MINE_SPRING, floor)) {
            Box box = ball->GetBox();
            occupied.Append(box.x1 / 8, box.y1 / 8);
            occupied.Append(box.x2 / 8, box.y1 / 8);
            occupied.Append(box.x1 / 8, box.y2 / 8);
            occupied.Append(box.x2 / 8, box.y2 / 8);
        }

        MineFloorPosition const * input = nullptr;
        u32 count = occupied.count;
        if (count != 0)
            input = occupied.slots;

        MineFloorPosition landing = state->save->mine_floor.GenerateLayout(MINE_SPRING, floor,
            input, count);

        // Keep the landing address out of saved registers across GenerateLayout.
        // The cleanup label splits the live range without emitting a load.
        register void * cleanup asm("r0") = &&finishSpringLayout;
    finishSpringLayout:
        MineFloorPosition * last = occupied.End();
        MineFloorPosition * first = occupied.slots;

        // Materialize both range bounds before reusing r0 for the landing cell.
        asm("" : "+l"(first), "+l"(last));
        register MineFloorPosition * result asm("r0") = &landing;
        std::destroy(first, last);
        entrance = *result;
    } else if (map - MAP_LAKE_MINE_FLOOR_0 <= MAP_LAKE_MINE_FLOOR_255 - MAP_LAKE_MINE_FLOOR_0) {
        next_map = map + 1;
        u32 floor = next_map - MAP_LAKE_MINE_FLOOR_0;
        OccupiedMineTiles occupied;

        AEntity * basket = state->game_object->GetEntity(ENTITY_BASKET);
        if (basket != nullptr && IsEntityOnMineFloor(basket, MINE_LAKE, floor)) {
            Box box = basket->GetBox();
            occupied.Append(box.x1 / 8, box.y1 / 8);
            occupied.Append(box.x2 / 8, box.y1 / 8);
            occupied.Append(box.x1 / 8, box.y2 / 8);
            occupied.Append(box.x2 / 8, box.y2 / 8);
        }

        AEntity * dog = state->game_object->GetEntity(ENTITY_FARM_DOG);
        if (dog != nullptr && IsEntityOnMineFloor(dog, MINE_LAKE, floor)) {
            Box box = dog->GetBox();
            occupied.Append(box.x1 / 8, box.y1 / 8);
            occupied.Append(box.x2 / 8, box.y1 / 8);
            occupied.Append(box.x1 / 8, box.y2 / 8);
            occupied.Append(box.x2 / 8, box.y2 / 8);
        }

        AEntity * ball = state->game_object->GetEntity(ENTITY_BALL);
        if (ball != nullptr && IsEntityOnMineFloor(ball, MINE_LAKE, floor)) {
            Box box = ball->GetBox();
            occupied.Append(box.x1 / 8, box.y1 / 8);
            occupied.Append(box.x2 / 8, box.y1 / 8);
            occupied.Append(box.x1 / 8, box.y2 / 8);
            occupied.Append(box.x2 / 8, box.y2 / 8);
        }

        MineFloorPosition const * input = nullptr;
        u32 count = occupied.count;
        if (count != 0)
            input = occupied.slots;

        MineFloorPosition landing = state->save->mine_floor.GenerateLayout(MINE_LAKE, floor,
            input, count);

        // Keep the landing address out of saved registers across GenerateLayout.
        // The cleanup label splits the live range without emitting a load.
        register void * cleanup asm("r0") = &&finishLakeLayout;
    finishLakeLayout:
        MineFloorPosition * last = occupied.End();
        MineFloorPosition * first = occupied.slots;

        // Materialize both range bounds before reusing r0 for the landing cell.
        asm("" : "+l"(first), "+l"(last));
        register MineFloorPosition * result asm("r0") = &landing;
        std::destroy(first, last);
        entrance = *result;
    } else {
        return;
    }

    i32 x;
    i32 y;
    // The original dispatch keeps a jump table even though all layouts use the same grid.
    switch (state->save->mine_floor.GetLayoutKind()) {
    case MINE_LAYOUT_TOP_FLOOR:
        x = MineCellToPixels(entrance.column, MINE_FIRST_TILE_COLUMN);
        y = MineCellToPixels(entrance.row, MINE_FIRST_TILE_ROW);
        break;
    case MINE_LAYOUT_LARGE:
        x = MineCellToPixels(entrance.column, MINE_FIRST_TILE_COLUMN);
        y = MineCellToPixels(entrance.row, MINE_FIRST_TILE_ROW);
        break;
    case MINE_LAYOUT_MEDIUM:
        x = MineCellToPixels(entrance.column, MINE_FIRST_TILE_COLUMN);
        y = MineCellToPixels(entrance.row, MINE_FIRST_TILE_ROW);
        break;
    case MINE_LAYOUT_SMALL:
        x = MineCellToPixels(entrance.column, MINE_FIRST_TILE_COLUMN);
        y = MineCellToPixels(entrance.row, MINE_FIRST_TILE_ROW);
        break;
    case MINE_LAYOUT_LAKE_B9:
        x = MineCellToPixels(entrance.column, MINE_FIRST_TILE_COLUMN);
        y = MineCellToPixels(entrance.row, MINE_FIRST_TILE_ROW);
        break;
    default:
        return;
    }

    x += 8;
    y += 8;
    state->game_object->ChangeMap(Location(next_map, x, y), true);
    RefreshSceneNpcSchedules(state);
    MaryFacingDirection facing = FACING_DOWN;
    RelocateEntityToMap(state, ENTITY_PLAYER, state->game_object->vfunc_14(), x, y, facing);
}

void GameScene::StartWorldBackgroundMusic()
{
    GameSceneState * current = state;
    HardwareMusicPlayerSlot & player = current->bgm_player;
    u32 sequence = static_cast<GameSceneWorld *>(current->game_object.value)->GetDefaultAudioSequence();
    player.StartIfChangedOrPaused(static_cast<u16>(sequence));
}

bool GameScene::FadeOutBackgroundMusic()
{
    HardwareMusicPlayerSlot & player = state->bgm_player;
    bool requested;
    if (static_cast<u8>(player.IsUnpaused()) != 0) {
        player.FadeOut(5);
        requested = true;
    } else {
        requested = false;
    }
    return requested;
}

FishingCatchResult const * GameScene::GetCaughtFish()
{
    return static_cast<PlayerActor *>(state->game_object.value->GetEntity(
        ENTITY_PLAYER))->GetCaughtFish();
}

bool GameScene::IsBackgroundMusicActive()
{
    return state->bgm_player.IsUnpaused();
}

void GameScene::CreatePlayerChildEntity()
{
    GameSceneState * current = state;
    GameStateSaveImage * save = current->save;
    save->npcs.CreateChild(save->clock.calendar.date);
    // Refresh may replace the world; resolve the child from the current slot.
    GameObject * & world = current->game_object.value;
    world->vfunc_38(ENTITY_CHILD);
    AActorEntity * child = static_cast<AActorEntity *>(world->GetEntity(ENTITY_CHILD));
    if (child != nullptr && !child->IsNormalUpdateSuspended())
        child->SuspendNormalUpdates();
}

void GameScene::SetContestAnimal(MaryAnimalKind animal_kind, MaryAnimalSlotIndex animal_index)
{
    GameSceneState * current = state;
    switch (animal_kind) {
    case ANIMAL_KIND_HORSE:
        current->game_object.value->RemoveEntity(ENTITY_FARM_HORSE);
        break;
    case ANIMAL_KIND_DOG:
        current->game_object.value->RemoveEntity(ENTITY_FARM_DOG);
        break;
    case ANIMAL_KIND_COW:
    case ANIMAL_KIND_SHEEP:
        current->save->farm.barn.SetContestAnimalIndex(animal_index);
        current->game_object.value->RemoveEntity(ENTITY_BARN_ANIMAL_SLOT_1 + static_cast<u32>(animal_index));
        break;
    case ANIMAL_KIND_CHICKEN:
        current->save->farm.coop.SetContestAnimalIndex(animal_index);
        current->game_object.value->RemoveEntity(ENTITY_ANIMAL_CHICKEN_SLOT_1 + static_cast<u32>(animal_index));
        break;
    }
}

static inline AEntity * SuspendRefreshedContestAnimal(AEntity * entity)
{
    if (entity != nullptr && !entity->IsNormalUpdateSuspended())
        entity->SuspendNormalUpdates();
    return entity;
}

static inline AEntity * RefreshMissingContestAnimal(GameSceneWorldOwner & world, u32 id)
{
    if (world->GetEntity(id) != nullptr)
        return nullptr;
    // Refresh can replace the world instance. Re-read the owner afterwards.
    world->vfunc_38(id);
    return SuspendRefreshedContestAnimal(world->GetEntity(id));
}

static inline void PlaceReturnedFarmAnimal(AEntity * animal, i32 x, i32 y)
{
    if (animal != nullptr)
        animal->SetLocation(MAP_FARM, x, y);
}

void GameScene::ClearContestAnimal(MaryAnimalKind animal_kind)
{
    GameSceneState * current = state;
    switch (animal_kind) {
    case ANIMAL_KIND_HORSE: {
        GameSceneWorldOwner & world = current->game_object;
        AEntity * horse = RefreshMissingContestAnimal(world, ENTITY_FARM_HORSE);
        PlaceReturnedFarmAnimal(horse, 752, 132);
        break;
    }
    case ANIMAL_KIND_COW:
    case ANIMAL_KIND_SHEEP: {
        i32 slot = current->GetSave()->farm.barn.GetContestAnimalIndex();
        if (slot == ANIMAL_SLOT_NOT_SELECTED)
            break;
        current->GetSave()->farm.barn.ClearContestAnimalIndex();
        u32 entity_id = ENTITY_BARN_ANIMAL_SLOT_1 + slot;
        GameSceneWorldOwner & world = current->game_object;
        world->vfunc_38(entity_id);
        AEntity * animal = SuspendRefreshedContestAnimal(world->GetEntity(entity_id));
        Vec2 position = current->GetSave()->farm.barn.method_0800D074(slot);
        if (animal != nullptr)
            animal->SetLocation(MAP_BARN, position.x, position.y);
        break;
    }
    case ANIMAL_KIND_CHICKEN: {
        i32 slot = current->GetSave()->farm.coop.GetContestAnimalIndex();
        if (slot == ANIMAL_SLOT_NOT_SELECTED)
            break;
        current->GetSave()->farm.coop.ClearContestAnimalIndex();
        u32 entity_id = ENTITY_ANIMAL_CHICKEN_SLOT_1 + slot;
        GameSceneWorldOwner & world = current->game_object;
        world->vfunc_38(entity_id);
        AEntity * chicken = SuspendRefreshedContestAnimal(world->GetEntity(entity_id));
        Vec2 position = current->GetSave()->farm.coop.method_0800C6F0(slot);
        if (chicken != nullptr)
            chicken->SetLocation(MAP_CHICKEN_COOP, position.x, position.y);
        break;
    }
    case ANIMAL_KIND_DOG: {
        GameSceneWorldOwner & world = current->game_object;
        AEntity * dog = RefreshMissingContestAnimal(world, ENTITY_FARM_DOG);
        PlaceReturnedFarmAnimal(dog, 382, 82);
        break;
    }
    }
}

MaryAnimalSlotIndex GameScene::GetContestAnimalIndex(MaryAnimalKind animal_kind)
{
    GameSceneState * current = state;
    MaryAnimalSlotIndex result;
    switch (animal_kind) {
    case ANIMAL_KIND_HORSE:
        if (current->save->event_state.festival_horse_race_player_entry_selected
            || current->save->event_state.fall_festival_horse_race_player_entry_selected)
            result = ANIMAL_SLOT_1;
        else
            result = ANIMAL_SLOT_NOT_SELECTED;
        break;
    default:
        result = ANIMAL_SLOT_NOT_SELECTED;
        break;
    case ANIMAL_KIND_DOG:
        if (current->save->event_state.frisbee_tournament_player_dog_entry_selected)
            result = ANIMAL_SLOT_1;
        else
            result = ANIMAL_SLOT_NOT_SELECTED;
        break;
    case ANIMAL_KIND_COW:
    case ANIMAL_KIND_SHEEP:
        result = static_cast<MaryAnimalSlotIndex>(current->save->farm.barn.GetContestAnimalIndex());
        break;
    case ANIMAL_KIND_CHICKEN:
        result = static_cast<MaryAnimalSlotIndex>(current->save->farm.coop.GetContestAnimalIndex());
        break;
    }
    return result;
}



void GameScene::OpenDoor(MaryDoorIndex door_index)
{
    state->game_object.value->OpenDoor(door_index);
}

void GameScene::CloseDoor(MaryDoorIndex door_index)
{
    state->game_object.value->CloseDoor(door_index);
}

void GameScene::RedrawRucksackShelfAfterPurchase()
{
    state->game_object.value->RedrawRucksackShelfAfterPurchase();
}

void GameScene::RedrawBlueFeatherShelfAfterPurchase()
{
    state->game_object.value->RedrawBlueFeatherShelfAfterPurchase();
}

void GameScene::func_08016C10()
{
    state->game_object.value->vfunc_104();
}

void GameScene::CreateNewYearSunriseEffect()
{
    CreateEntityNewYearSunriseEffect(state->game_object.value->GetEntity(0x5D));
}

void GameScene::PlayNewYearSunriseEffect()
{
    GameSceneState * current = state;
    PlayEntityNewYearSunriseEffect(current->game_object.value->GetEntity(0x5D));
    // The callback may change scene.state; the native write uses this state.
    current->script_state = 0x1C;
}

void GameScene::DestroyNewYearSunriseEffect()
{
    DestroyEntityNewYearSunriseEffect(state->game_object.value->GetEntity(0x5D));
}

void GameScene::PlayStarSparkleEffect()
{
    GameSceneState * current = state;
    PlayEntityStarSparkleEffect(current->game_object.value->GetEntity(0x5D));
    current->script_state = 0x1B;
}

void GameScene::EnterHotSpringBathingState()
{
    static_cast<PlayerActor *>(state->game_object.value->GetEntity(ENTITY_PLAYER))
        ->EnterHotSpringBathingState();
}

void GameScene::ExitHotSpringBathingState()
{
    static_cast<PlayerActor *>(state->game_object.value->GetEntity(ENTITY_PLAYER))
        ->ExitHotSpringBathingState();
}

void GameScene::RefreshEntity(MaryEntityId entity_id)
{
    // Refresh may replace the world; re-read its current slot afterwards.
    GameObject * & world = state->game_object.value;
    world->vfunc_38(entity_id);
    AActorEntity * actor = static_cast<AActorEntity *>(world->GetEntity(entity_id));
    if (actor != nullptr && !actor->IsNormalUpdateSuspended())
        actor->SuspendNormalUpdates();
}

void GameScene::RemoveEntity(MaryEntityId entity_id)
{
    state->game_object.value->RemoveEntity(entity_id);
}

void GameScene::PreservePlayerLocationForNextDay()
{
    GameSceneState * current = state;
    AActorEntity * player = static_cast<AActorEntity *>(current->game_object.value->GetEntity(ENTITY_PLAYER));
    // Lookup can replace the global controller; resolve it after the call.
    GameScenePreservedPlayerLocation & saved =
        gCurrentGameSceneScriptController->preserved_player_location;
    u32 map = player->GetMap();
    GameStateSaveImage * save = current->save;
    saved.active = 1;
    saved.map = static_cast<MaryMapId>(map);
    // The native operation copies all 16 encoded clock bits, not the slot's
    // remaining padding. Preserve unknown bits instead of rebuilding the time.
    memcpy(&saved.time, &save->clock.calendar.time, sizeof(GameTime));
}

void GameScene::ClearPreservedPlayerLocation()
{
    GameScenePreservedPlayerLocation & saved =
        gCurrentGameSceneScriptController->preserved_player_location;
    saved.active = 0;
    saved.map = MAP_NONE;
}

MaryMapId GameScene::GetPreservedPlayerMapId()
{
    // This native query returns the stored map even when active is zero.
    GameScenePreservedPlayerLocation const & saved =
        gCurrentGameSceneScriptController->preserved_player_location;
    return saved.map;
}

static inline Food ChooseRandomMeal(GameSceneState const & current)
{
    // Rice ball and bread are always candidates in addition to learned food.
    u32 choices = current.save->cooking_recipes.CountLearnedFoodRecipes() + 2;
    u32 selection = rand() % choices;
    switch (selection) {
    case 0:
        return Food(ITEM_FOOD_RICE_BALL);
    case 1:
        return Food(ITEM_FOOD_BREAD);
    default:
        selection -= 2;
        return current.save->cooking_recipes.GetLearnedFoodRecipe(selection).ToFood();
    }
}

void GameScene::EatRandomMeal()
{
    GameSceneState * current = state;
    // Native order obtains the player/vtable before selecting the meal.
    static_cast<PlayerActor *>(current->game_object.value->GetEntity(ENTITY_PLAYER))
        ->EatFood(ChooseRandomMeal(*current));
    current->script_state = 0x19;
}

void GameScene::PreparePlayerForScriptedAnimation()
{
    static_cast<PlayerActor *>(state->game_object.value->GetEntity(ENTITY_PLAYER))
        ->PrepareForScriptedAnimation();
}

void GameScene::RestorePlayerAfterScriptedAnimation()
{
    GameSceneState * current = state;
    static_cast<PlayerActor *>(current->game_object.value->GetEntity(ENTITY_PLAYER))
        ->RestoreAfterScriptedAnimation();
    current->script_state = 0x19;
}

void GameScene::CreateEventIcon(MaryEventIconSlot slot, MaryMapSpaceX x,
    MaryMapSpaceY y, MaryEventIconLayer layer, MaryEventIconId icon_id)
{
    // Preserve native narrowing before obtaining the world dispatch target.
    u16 id = icon_id;
    static_cast<GameSceneWorld *>(state->game_object.value)
        ->CreateEventIcon(slot, x, y, layer, id);
}

void GameScene::RemoveEventIcon(MaryEventIconSlot slot)
{
    static_cast<GameSceneWorld *>(state->game_object.value)->RemoveEventIcon(slot);
}

void GameScene::SetPlayerActorUpdateSuspended(MaryBool suspended)
{
    // Native entry keeps the low byte; do not replace it with bool normalization.
    u8 value = suspended;
    static_cast<PlayerActor *>(state->game_object.value->GetEntity(ENTITY_PLAYER))
        ->SetUpdateSuspended(value);
}

void GameScene::ShowPlayerHoldingTool(MaryItemToolId tool_id)
{
    GameSceneState * current = state;
    static_cast<PlayerActor *>(current->game_object.value->GetEntity(ENTITY_PLAYER))
        ->ShowHoldingTool(tool_id);
    current->script_state = 0x19;
}

void GameScene::CureAllSickLivestock()
{
    GameSceneState * current = state;
    u32 id = ENTITY_ANIMAL_CHICKEN_SLOT_1;
    // Borrow the slot, not its value: callbacks may replace the current world.
    GameObject * & world = current->game_object.value;
    for (; id <= ENTITY_BARN_ANIMAL_SLOT_16; ++id) {
        AnimalActor * actor = static_cast<AnimalActor *>(
            world->GetEntity(id));
        if (actor != nullptr && actor->IsSick())
            actor->CureSickness();
    }
}

void GameScene::RelocateEntityToMap(i32 entity_id, u32 map,
    i32 x, i32 y, u32 facing)
{
    i32 target_x = x;
    GameSceneState * current = state;
    u32 target_map = map;
    ApplyEntityLocation(current, entity_id, target_map, target_x, y, facing);
}
