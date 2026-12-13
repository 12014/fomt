#pragma implementation "farming_tutorial_scene_base.hh"
#include "farming_tutorial.hh"
#include "new.hh"
#include "farming_tutorial_player.hh"
#include "hardware_dma_queue_storage.hh"

// The secondary vtables enter with a base subobject and the original
// destructor flags. Adjust through the declared inheritance before forwarding.
extern "C" void DestroyFarmingTutorialScene(FarmingTutorialScene * scene, u32 flags)
    asm("_._20FarmingTutorialScene");

extern "C" void DestroyFarmingTutorialSceneFromHardware(HardwareContext & base, u32 flags)
    asm("__thunk_4__._20FarmingTutorialScene");

void DestroyFarmingTutorialSceneFromHardware(HardwareContext & base, u32 flags)
{
    DestroyFarmingTutorialScene(&static_cast<FarmingTutorialScene &>(base), flags);
}

extern "C" void DestroyFarmingTutorialSceneFromScript(AScriptEngine & base, u32 flags)
    asm("__thunk_12__._20FarmingTutorialScene");

void DestroyFarmingTutorialSceneFromScript(AScriptEngine & base, u32 flags)
{
    DestroyFarmingTutorialScene(&static_cast<FarmingTutorialScene &>(base), flags);
}

static inline void AdoptTutorialWindow(GameSceneTalkWindowOwner & window, UiStateOwner * input)
{
    // Keep the destination slot live across deletion of the previous window.
    GameSceneTalkWindowOwner * slot = &window;
    UiStateOwner * created = input;
    *slot = created;
}

template<u32 mode>
static inline void MakeTutorialWindow(GameSceneTalkWindowOwner & window)
{
    void * storage = ::operator new(sizeof(UiStateOwner));
    ObjTileCollection tiles;
    ObjPaletteCollection palettes;
    // Materialize the palette argument separately from its constructor call.
    ObjPaletteCollection * colors = &palettes;
    AdoptTutorialWindow(window, new (InPlace, storage) UiStateOwner(0, 31, 0, mode, tiles, *colors));
}

static inline char const * TutorialString(AScriptEngine const & script, u32 index)
{
    // The tutorial accepts the upper bound and has its own error string.
    if (index <= script.string_count)
        return script.string_pool + script.string_offset_table[index];
    return gText_Fallback_Error;
}

static inline i32 OfferTutorialPrompt(FarmingTutorialScene * scene, char const * prompt,
    char const * first, char const * second, char const * third = nullptr, char const * fourth = nullptr)
{
    UiStateOwner * window = scene->talk_window.value;
    if (!window || !first || !second)
        return 0;
    if (!third)
        SetUiWindowPromptChoices(window, prompt, first, second, nullptr, nullptr, nullptr);
    else if (!fourth)
        SetUiWindowPromptChoices(window, prompt, first, second, third, nullptr, nullptr);
    else
        SetUiWindowPromptChoices(window, prompt, first, second, third, fourth, nullptr);
    return 1;
}

static inline i32 OfferTutorialChoices(FarmingTutorialScene * scene,
    char const * first, char const * second, char const * third = nullptr, char const * fourth = nullptr,
    char const * fifth = nullptr, char const * sixth = nullptr)
{
    UiStateOwner * window = scene->talk_window.value;
    if (!window || !first || !second)
        return 0;
    if (!third)
        SetUiWindowChoices(window, first, second, nullptr, nullptr, nullptr, nullptr, nullptr);
    else if (!fourth)
        SetUiWindowChoices(window, first, second, third, nullptr, nullptr, nullptr, nullptr);
    else if (!fifth)
        SetUiWindowChoices(window, first, second, third, fourth, nullptr, nullptr, nullptr);
    else if (!sixth)
        SetUiWindowChoices(window, first, second, third, fourth, fifth, nullptr, nullptr);
    else
        SetUiWindowChoices(window, first, second, third, fourth, fifth, sixth, nullptr);
    return 1;
}

static inline void PlayTutorialSong(HardwareMusicPlayerSlot * player, i32 mode, u16 song)
{
    switch (mode) {
    case 0:
        player->Start(song);
        break;
    case 1:
        player->StartIfChangedOrPaused(song);
        break;
    case 2:
        player->StartOrContinue(song);
        break;
    }
}

// The script vtable passes the AScriptEngine base of the tutorial scene.
extern "C" int DispatchFarmingTutorialCall(AScriptEngine & script, i32 id)
    asm("__thunk_12_OnCall__20FarmingTutorialScenei");

int DispatchFarmingTutorialCall(AScriptEngine & script, i32 id)
{
    FarmingTutorialScene * scene = &static_cast<FarmingTutorialScene &>(script);
    i32 position;
    switch (id) {
    case 0x01F: { // TalkOpen
        UiStateOwner * current = scene->talk_window.value;
        GameSceneTalkWindowOwner & window = scene->talk_window;
        if (!current) {
            if (!scene->world_hidden)
                MakeTutorialWindow<1>(window);
            else
                MakeTutorialWindow<0>(window);
        }
        if (window.Get()->GetState() != 3) {
            OpenUiWindow(window.Get());
            scene->script_state = 2;
        }
        return 1;
    }
    case 0x020: { // TalkClose
        if (scene->talk_window.value) {
            CloseUiWindow(scene->talk_window.value);
            scene->script_state = 3;
        }
        return 1;
    }
    case 0x022: { // TalkMessageSlow
        u32 index = scene->stack.Top();
        scene->stack.Pop();
        char const * text = TutorialString(*scene, index);
        if (scene->talk_window.value) {
            SetUiWindowTextAtSpeed(scene->talk_window.value, text, 0x40);
            scene->script_state = 4;
        }
        return 1;
    }
    case 0x023: { // TalkAppendMessage
        u32 index = scene->stack.Top();
        scene->stack.Pop();
        char const * text = TutorialString(*scene, index);
        if (scene->talk_window.value) {
            SetUiWindowTextAtSpeed(scene->talk_window.value, text, 0);
            scene->script_state = 4;
        }
        return 1;
    }
    case 0x021: { // TalkMessage
        u32 index = scene->stack.Top();
        scene->stack.Pop();
        char const * text = TutorialString(*scene, index);
        if (scene->talk_window.value) {
            SetUiWindowTextAtSpeed(scene->talk_window.value, text, 0x100);
            scene->script_state = 4;
        }
        return 1;
    }
    case 0x024: { // TalkPromptChoice2
        u32 second = scene->stack.Top();
        scene->stack.Pop();
        u32 first = scene->stack.Top();
        scene->stack.Pop();
        u32 prompt = scene->stack.Top();
        scene->stack.Pop();
        if (OfferTutorialPrompt(scene,
            TutorialString(*scene, prompt),
            TutorialString(*scene, first),
            TutorialString(*scene, second)))
            scene->script_state = 7;
        return 1;
    }
    case 0x025: { // TalkPromptChoice3
        u32 third = scene->stack.Top();
        scene->stack.Pop();
        u32 second = scene->stack.Top();
        scene->stack.Pop();
        u32 first = scene->stack.Top();
        scene->stack.Pop();
        u32 prompt = scene->stack.Top();
        scene->stack.Pop();
        if (OfferTutorialPrompt(scene,
            TutorialString(*scene, prompt),
            TutorialString(*scene, first),
            TutorialString(*scene, second),
            TutorialString(*scene, third)))
            scene->script_state = 7;
        return 1;
    }
    case 0x026: { // TalkPromptChoice4
        u32 fourth = scene->stack.Top();
        scene->stack.Pop();
        u32 third = scene->stack.Top();
        scene->stack.Pop();
        u32 second = scene->stack.Top();
        scene->stack.Pop();
        u32 first = scene->stack.Top();
        scene->stack.Pop();
        u32 prompt = scene->stack.Top();
        scene->stack.Pop();
        if (OfferTutorialPrompt(scene,
            TutorialString(*scene, prompt),
            TutorialString(*scene, first),
            TutorialString(*scene, second),
            TutorialString(*scene, third),
            TutorialString(*scene, fourth)))
            scene->script_state = 7;
        return 1;
    }
    case 0x027: { // TalkChoice2
        u32 second = scene->stack.Top();
        scene->stack.Pop();
        u32 first = scene->stack.Top();
        scene->stack.Pop();
        if (OfferTutorialChoices(scene,
            TutorialString(*scene, first),
            TutorialString(*scene, second)))
            scene->script_state = 7;
        return 1;
    }
    case 0x028: { // TalkChoice3
        u32 third = scene->stack.Top();
        scene->stack.Pop();
        u32 second = scene->stack.Top();
        scene->stack.Pop();
        u32 first = scene->stack.Top();
        scene->stack.Pop();
        if (OfferTutorialChoices(scene,
            TutorialString(*scene, first),
            TutorialString(*scene, second),
            TutorialString(*scene, third)))
            scene->script_state = 7;
        return 1;
    }
    case 0x029: { // TalkChoice4
        u32 fourth = scene->stack.Top();
        scene->stack.Pop();
        u32 third = scene->stack.Top();
        scene->stack.Pop();
        u32 second = scene->stack.Top();
        scene->stack.Pop();
        u32 first = scene->stack.Top();
        scene->stack.Pop();
        if (OfferTutorialChoices(scene,
            TutorialString(*scene, first),
            TutorialString(*scene, second),
            TutorialString(*scene, third),
            TutorialString(*scene, fourth)))
            scene->script_state = 7;
        return 1;
    }
    case 0x02A: { // TalkChoice5
        u32 fifth = scene->stack.Top();
        scene->stack.Pop();
        u32 fourth = scene->stack.Top();
        scene->stack.Pop();
        u32 third = scene->stack.Top();
        scene->stack.Pop();
        u32 second = scene->stack.Top();
        scene->stack.Pop();
        u32 first = scene->stack.Top();
        scene->stack.Pop();
        if (OfferTutorialChoices(scene,
            TutorialString(*scene, first),
            TutorialString(*scene, second),
            TutorialString(*scene, third),
            TutorialString(*scene, fourth),
            TutorialString(*scene, fifth)))
            scene->script_state = 7;
        return 1;
    }
    case 0x02B: { // TalkChoice6
        u32 sixth = scene->stack.Top();
        scene->stack.Pop();
        u32 fifth = scene->stack.Top();
        scene->stack.Pop();
        u32 fourth = scene->stack.Top();
        scene->stack.Pop();
        u32 third = scene->stack.Top();
        scene->stack.Pop();
        u32 second = scene->stack.Top();
        scene->stack.Pop();
        u32 first = scene->stack.Top();
        scene->stack.Pop();
        if (OfferTutorialChoices(scene,
            TutorialString(*scene, first),
            TutorialString(*scene, second),
            TutorialString(*scene, third),
            TutorialString(*scene, fourth),
            TutorialString(*scene, fifth),
            TutorialString(*scene, sixth)))
            scene->script_state = 7;
        return 1;
    }
    case 0x036: { // WaitFrames
        scene->wait_frames = scene->stack.Top();
        scene->stack.Pop();
        scene->script_state = 8;
        return 1;
    }
    case 0x033: { // FadeOutScreen
        i32 speed = scene->stack.Top();
        scene->stack.Pop();
        u32 effect = scene->stack.Top();
        scene->stack.Pop();
        u32 mode;
        u32 mosaic;
        // Invalid parameters yield without starting a fade. Keep the common exit local.
        switch (effect) {
        case 0:
            mode = 2;
            mosaic = 0;
            break;
        case 1:
            mode = 1;
            mosaic = 0;
            break;
        case 2:
            mode = 2;
            mosaic = 1;
            break;
        case 3:
            mode = 1;
            mosaic = 1;
            break;
        case 4:
            mode = 0;
            mosaic = 1;
            break;
        default:
            goto finish_fade_out;
        }
        i32 step;
        switch (speed) {
        case 0:
            step = 0x1112;
            break;
        case 1:
            step = 0x889;
            break;
        case 2:
            step = 0x444;
            break;
        default:
            goto finish_fade_out;
        }
        scene->screen_blend.value->End(step, mode, mosaic);
        scene->script_state = 5;
        scene->world_hidden = 0;
        scene->fade_to_black = mode == 2;
    finish_fade_out:
        return 1;
    }
    case 0x034: { // FadeInScreen
        i32 speed = scene->stack.Top();
        scene->stack.Pop();
        u32 effect = scene->stack.Top();
        scene->stack.Pop();
        u32 mode;
        u32 mosaic;
        // Invalid parameters yield without starting a fade. Keep the common exit local.
        switch (effect) {
        case 0:
            mode = 2;
            mosaic = 0;
            break;
        case 1:
            mode = 1;
            mosaic = 0;
            break;
        case 2:
            mode = 2;
            mosaic = 1;
            break;
        case 3:
            mode = 1;
            mosaic = 1;
            break;
        case 4:
            mode = 0;
            mosaic = 1;
            break;
        default:
            goto finish_fade_in;
        }
        i32 step;
        switch (speed) {
        case 0:
            step = 0x1112;
            break;
        case 1:
            step = 0x889;
            break;
        case 2:
            step = 0x444;
            break;
        default:
            goto finish_fade_in;
        }
        scene->screen_blend.value->Begin(step, mode, mosaic);
        scene->script_state = 6;
        scene->world_hidden = 0;
        scene->fade_to_black = mode == 2;
        {
            HardwareCoreState * const * hardware = &scene->state;
            u16 * control = &GetHardwareDisplayState(hardware)->registers.control.dispcnt;
            *control = GetHardwareDisplayState(hardware)->registers.control.dispcnt
                | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON;
            if (mode == 1) {
                u16 * blend = &GetHardwareDisplayState(hardware)->registers.blend_control;
                *blend = GetHardwareDisplayState(hardware)->registers.blend_control
                    | BLDCNT_EFFECT_LIGHTEN;
            } else {
                u16 * blend = &GetHardwareDisplayState(hardware)->registers.blend_control;
                *blend = GetHardwareDisplayState(hardware)->registers.blend_control
                    | BLDCNT_EFFECT_DARKEN;
            }
        }
    finish_fade_in:
        return 1;
    }
    case 0x016: { // ChangeMap
        u32 y = scene->stack.Top();
        scene->stack.Pop();
        u32 x = scene->stack.Top();
        scene->stack.Pop();
        u32 map = scene->stack.Top();
        scene->stack.Pop();
        scene->game_object->ChangeMap(Location(map, x, y));
        break;
    }
    case 0x017: { // PanCameraTo
        i32 speed = scene->stack.Top();
        scene->stack.Pop();
        u32 y = scene->stack.Top();
        scene->stack.Pop();
        u32 x = scene->stack.Top();
        scene->stack.Pop();
        scene->game_object->PanCameraTo(x, y, speed);
        break;
    }
    case 0x018: { // WaitForCameraMovement
        if (!scene->game_object->IsCameraMovementComplete())
            scene->script_state = 10;
        return 1;
    }
    case 0x019: { // PlayBGM
        u32 song = scene->stack.Top();
        scene->stack.Pop();
        u32 mode = scene->stack.Top();
        scene->stack.Pop();
        PlayTutorialSong(&scene->music_player_0, mode, song);
        break;
    }
    case 0x01A: { // StopBGM
        scene->music_player_0.Stop();
        break;
    }
    case 0x01B: { // PlaySong
        u32 song = scene->stack.Top();
        scene->stack.Pop();
        u32 mode = scene->stack.Top();
        scene->stack.Pop();
        HardwareMusicPlayerSlot * player = FindActorSoundPlayer(scene->song_players);
        PlayTutorialSong(player, mode, song);
        break;
    }
    case 0x01C: { // StopAllSongs
        StopAllHardwareMusicPlayers();
        break;
    }
    case 0x002: { // SetEntityPosition
        u32 facing = scene->stack.Top();
        scene->stack.Pop();
        u32 y = scene->stack.Top();
        scene->stack.Pop();
        u32 x = scene->stack.Top();
        scene->stack.Pop();
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor) {
            ActorLocation target;
            Location location(scene->game_object->vfunc_14(), x, y);
            // Copy the six-byte location before writing the facing byte.
            ActorLocation * destination = &target;
            static_cast<Location &>(*destination) = location;
            destination->facing = facing;
            actor->SetLocation(target);
            actor->SuspendNormalUpdates();
        }
        break;
    }
    case 0x143: { // SetActorRenderProfile
        u32 value = scene->stack.Top();
        scene->stack.Pop();
        u32 profile = scene->stack.Top();
        scene->stack.Pop();
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor) {
            SetActorAuxRenderProfile(*actor, profile);
            func_080323F0(*actor, value);
        }
        break;
    }
    case 0x003: { // GetEntityX
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        position = 0;
        if (actor)
            position = actor->GetQ16X();
    }
    push_coordinate:
        // Both axes share the conversion. Keep the shifted value live for the stack write.
        do {
            i32 coordinate = position >> 16;
            scene->stack.Push(coordinate);
        } while (0);
        break;
    case 0x004: { // GetEntityY
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        position = 0;
        if (actor)
            position = actor->GetQ16Y();
        // Use the same Q16 conversion and push as the X query.
        goto push_coordinate;
    }
    case 0x005: { // SetEntityFacing
        u32 facing = scene->stack.Top();
        scene->stack.Pop();
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor && actor->GetFacing() != facing)
            actor->SetAnimFacing(facing);
        break;
    }
    case 0x006: { // GetEntityFacing
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        scene->stack.Push(actor ? actor->GetFacing() : 0);
        break;
    }
    case 0x008: { // MoveEntityXTo
        i32 speed = scene->stack.Top();
        scene->stack.Pop();
        u32 target = scene->stack.Top();
        scene->stack.Pop();
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor)
            StartActorXMotion(*actor, target, speed << 16);
        break;
    }
    case 0x00A: { // MoveEntityYTo
        i32 speed = scene->stack.Top();
        scene->stack.Pop();
        u32 target = scene->stack.Top();
        scene->stack.Pop();
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor)
            StartActorYMotion(*actor, target, speed << 16);
        break;
    }
    case 0x009: { // MoveEntityXToRaw
        i32 speed = scene->stack.Top();
        scene->stack.Pop();
        u32 target = scene->stack.Top();
        scene->stack.Pop();
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor)
            StartActorXMotion(*actor, target, speed);
        break;
    }
    case 0x00B: { // MoveEntityYToRaw
        i32 speed = scene->stack.Top();
        scene->stack.Pop();
        u32 target = scene->stack.Top();
        scene->stack.Pop();
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor)
            StartActorYMotion(*actor, target, speed);
        break;
    }
    case 0x00C: { // WaitForEntityMovement
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        scene->waiting_entity = actor;
        if (actor)
            scene->script_state = 9;
        return 1;
    }
    case 0x00D: { // SetEntityAnim
        u32 animation = scene->stack.Top();
        scene->stack.Pop();
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor && actor->GetAnim() != animation)
            actor->SetAnim(animation);
        break;
    }
    case 0x00E: { // NoOp014
        scene->stack.Pop();
        break;
    }
    case 0x00F: { // HideEntity
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor)
            actor->SetMap(MAP_NONE);
        break;
    }
    case 0x011: { // StartEntityEffect
        u32 persistent = scene->stack.Top();
        scene->stack.Pop();
        u32 effect = scene->stack.Top();
        scene->stack.Pop();
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor)
            StartActorSpriteEffect(*actor, effect, persistent != 0);
        break;
    }
    case 0x012: { // StopEntityEffect
        u32 entity_id = scene->stack.Top();
        scene->stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(scene->game_object->GetEntity(entity_id));
        if (actor)
            StopActorSpriteEffect(*actor);
        break;
    }
    case 0x037: { // CallScript
        u32 script_id = scene->stack.Top();
        scene->stack.Pop();
        scene->Load(gMaryScriptTable[script_id]);
        break;
    }
    case 0x0C0: { // StartShipmentBoxDepositAnimation
        scene->game_object->StartShipmentBoxDepositAnimation();
        break;
    }
    case 0x0BF: { // FillBarnFeedTrough
        u32 trough = scene->stack.Top();
        scene->stack.Pop();
        scene->game_object->RefreshBarnFeedTrough(static_cast<MaryBarnFeedTroughIndex>(trough));
        break;
    }
    case 0x0B8: { // FillChickenFeedTrough
        u32 trough = scene->stack.Top();
        scene->stack.Pop();
        scene->game_object->RefreshChickenFeedTrough(static_cast<MaryChickenCoopFeedTroughIndex>(trough));
        break;
    }
    case 0x0B9: { // BeginEggIncubation
        u32 slot = scene->stack.Top();
        scene->stack.Pop();
        scene->game_object->RefreshChickenCoopIncubator(static_cast<MaryChickenCoopIncubatorIndex>(slot));
        break;
    }
    case 0x13E: { // SetTutorialFieldPlot
        u32 flags = scene->stack.Top();
        scene->stack.Pop();
        u32 stage = scene->stack.Top();
        scene->stack.Pop();
        u32 kind = scene->stack.Top();
        scene->stack.Pop();
        u32 y = scene->stack.Top();
        scene->stack.Pop();
        u32 x = scene->stack.Top();
        scene->stack.Pop();
        scene->game_object->SetPlot(x, y, FieldPlot(kind, stage, flags));
        break;
    }
    case 0x13F: { // SpawnTutorialEffect
        u32 kind = scene->stack.Top();
        scene->stack.Pop();
        u32 y = scene->stack.Top();
        scene->stack.Pop();
        u32 x = scene->stack.Top();
        scene->stack.Pop();
        scene->game_object->SpawnEffect(x, y, kind);
        break;
    }
    case 0x140: { // PlaceTutorialEgg
        u32 index = scene->stack.Top();
        scene->stack.Pop();
        u32 y = scene->stack.Top();
        scene->stack.Pop();
        u32 x = scene->stack.Top();
        scene->stack.Pop();
        AEntity * entity = scene->game_object->GetEntity(index + 98);
        if (entity)
            entity->SetLocation(scene->game_object->vfunc_14(), x, y);
        break;
    }
    case 0x141: { // HideTutorialEgg
        u32 index = scene->stack.Top();
        scene->stack.Pop();
        AEntity * entity = scene->game_object->GetEntity(index + 98);
        if (entity)
            entity->SetLocation(MAP_NONE, 0, 0);
        break;
    }
    case 0x05A: { // ShowPlayerHoldingTool
        u32 tool = scene->stack.Top();
        scene->stack.Pop();
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            scene->game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->ShowHoldingTool(static_cast<MaryItemToolId>(tool));
        scene->script_state = 11;
        return 1;
    }
    case 0x047: { // SetPlayerHeldFood
        u32 food = scene->stack.Top();
        scene->stack.Pop();
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            scene->game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->BeginHoldingGraphic(Food(food).GetIconId(), false);
        scene->script_state = 11;
        return 1;
    }
    case 0x142: { // BeginHoldingActorGraphic
        u32 graphic = scene->stack.Top();
        scene->stack.Pop();
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            scene->game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->BeginHoldingGraphic(graphic, true);
        scene->script_state = 11;
        return 1;
    }
    case 0x048: { // SetPlayerHeldArticle
        u32 article = scene->stack.Top();
        scene->stack.Pop();
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            scene->game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->BeginHoldingGraphic(Article(article).GetIconId(), false);
        scene->script_state = 11;
        return 1;
    }
    case 0x045: { // UsePlayerHeldItem
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            scene->game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->UseHeldItem();
        scene->script_state = 11;
        return 1;
    }
    case 0x04D: { // ThrowPlayerHeldItem
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            scene->game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->ThrowHeldItem();
        scene->script_state = 11;
        return 1;
    }
    }
    return 0;
}

// Bind the pool before taking each slot address, as required by the Thumb append path.
static inline void AddTutorialPlayer(GameSceneSongPlayerPool & pool, HardwareMusicPlayerSlot & slot)
{
    HardwareMusicPlayerSlot * player = &slot;
    pool.PushBack(player);
}

// Bind the address of the update context before filling the input slot.
static inline void SetTutorialInput(GameObjectUpdateContext * context, HardwareInputState * input)
{
    context->input = input;
}

static inline u32 IsTutorialFading(HardwareBlendController * blend)
{
    return blend->GetStep() != 0;
}

static inline void QueueTutorialBackdrop(HardwareDmaQueue * output, DmaTransferDescriptor * fill,
    u16 color)
{
    // Hold the queue across SetFill and bind the completed descriptor afterwards.
    HardwareDmaQueue * queue = output;
    fill->SetFill(color, BG_PLTT_BANKS[0], sizeof(u16));
    DmaTransferDescriptor const & value = *fill;
    queue->PushBack(value);
}

// Test the repeated keys as a word before filtering Start out of the window input.
static inline u32 TutorialStartPressed(HardwareCoreState * const * hardware)
{
    u32 keys = GetHardwareCoreState(hardware)->input.repeated;
    return keys & START_BUTTON;
}

SceneTransitionOwner FarmingTutorialScene::Run()
{
    {
        HardwareDisplayRegisterValue control;
        EnableHardwareForcedBlank(this);
        // Keep the halfword lvalues explicit so agbcp reuses each staged value.
        {
            HardwareDisplayState * display = GetHardwareDisplayState(&state);
            static_cast<volatile u16 &>(control.value) = DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP;
            *&display->registers.control.dispcnt = DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP;
        }
        {
            HardwareDisplayState * display = GetHardwareDisplayState(&state);
            static_cast<volatile u16 &>(control.value) = BLDCNT_TGT1_ALL;
            *&display->registers.blend_control = BLDCNT_TGT1_ALL;
        }

        AddTutorialPlayer(song_players, music_player_1);
        AddTutorialPlayer(song_players, music_player_2);
        AddTutorialPlayer(song_players, music_player_3);
        AddTutorialPlayer(song_players, music_player_4);

        AScriptEngine::Load(gMaryScriptTable[gFarmingTutorialScriptIds[kind]]);
        script_state = 0;
        {
            // Keep the factory temporary alive until the transfer has cleared its source.
            FarmingTutorialWorldOwner * destination = &game_object;
            FarmingTutorialWorldOwner const & owner = CreateFarmingTutorialWorld();
            FarmingTutorialWorldOwner::Transfer transfer = const_cast<FarmingTutorialWorldOwner &>(owner);
            *destination = transfer.release();
        }
    }
    screen_blend = new HardwareBlendController(GetHardwareDisplayState(&state));

    for (;;) {
        UpdateHardwareInput(&state);
        if (
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            script_state != 1 &&
#endif
            TutorialStartPressed(&state) && !IsTutorialFading(screen_blend.value)) {
            if (!talk_window.Get()
                || (talk_window.Get()->GetState() != 1 && talk_window.Get()->GetState() != 2)) {
                screen_blend.value->End(0x889, 1, 1);
                script_state = 1;
            }
        }

        if (talk_window.Get()) {
            u32 keys = GetHardwareCoreState(&state)->input.repeated;
            u32 mask = ~START_BUTTON;
            u32 buttons = static_cast<u8>(keys & mask);
            u32 message_keys = keys & ~0xFFu;
            message_keys |= buttons;
            UiStateOwner const * window = talk_window.Get();
            HardwareInputState input(message_keys);
            HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&state);
            HardwareDisplayState * display = GetHardwareDisplayState(&state);
            HardwareLinkedList * commands = GetHardwareCommandList(&state);
            HardwareInterruptList * interrupts = GetHardwareInterruptList(&state);
            HardwareMusicPlayerSlot * music = &music_player_3;
            window->Update(&input, sprites, display, commands, interrupts, music);
        }

        u32 suspend_world = false;
        switch (script_state) {
        case 0:
            suspend_world = true;
            if (static_cast<AScriptEngine *>(this)->method_0803EFD8() == 0)
                return continuation;
            break;
        case 1:
            suspend_world = true;
            if (!IsTutorialFading(screen_blend.value))
                return continuation;
            break;
        case 2:
            suspend_world = true;
            if (talk_window.Get()->GetState() == 3)
                script_state = 0;
            break;
        case 3:
            suspend_world = true;
            if (talk_window.Get()->GetState() == 0) {
                talk_window = nullptr;
                script_state = 0;
            }
            break;
        case 4:
            suspend_world = true;
            if (talk_window.Get()->GetState() == 3)
                script_state = 0;
            break;
        case 7:
            suspend_world = true;
            if (talk_window.Get()->GetState() != 6) {
                Push(talk_window.Get()->GetChoiceResult());
                script_state = 0;
            }
            break;
        case 5: {
            u32 fading = IsTutorialFading(screen_blend.value);
            if (!fading) {
                world_hidden = 1;
                GetHardwareDisplayState(&state)->registers.control.dispcnt &=
                    ~(DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON);
                GetHardwareDisplayState(&state)->registers.blend_control &= ~BLDCNT_EFFECT_MASK;
                GetHardwareDisplayState(&state)->registers.mosaic = fading;
                script_state = fading;
            }
            break;
        }
        case 6: {
            u32 fading = IsTutorialFading(screen_blend.value);
            if (!fading)
                script_state = fading;
            break;
        }
        case 8:
            if (--wait_frames == 0)
                script_state = 0;
            break;
        case 9:
            if (IsActorAxisMotionComplete(*waiting_entity)) {
                waiting_entity = nullptr;
                script_state = 0;
            }
            break;
        case 10:
            if (game_object->IsCameraMovementComplete())
                script_state = 0;
            break;
        case 11:
            if (!static_cast<FarmingTutorialPlayer *>(game_object->GetEntity(
                ENTITY_TUTORIAL_PLAYER))->IsActionActive())
                script_state = 0;
            break;
        }

        if (!suspend_world) {
            GameObjectUpdateContext context;
            SetTutorialInput(&context, &GetHardwareCoreState(&state)->input);
            game_object->Update(context);
        }

        if (world_hidden) {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&state);
            // Select the backdrop color before constructing the DMA fill.
            u8 black = fade_to_black;
            u32 color = 0xFFFF;
            if (black)
                color = 0;
            DmaTransferDescriptor fill;
            QueueTutorialBackdrop(queue, &fill, color);
        } else {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&state);
            HardwareDisplayState * display = GetHardwareDisplayState(&state);
            HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&state);
            HardwareLinkedList * commands = GetHardwareCommandList(&state);
            GameObjectDrawContext context;
            context.queue = queue;
            context.display = display;
            context.sprites = sprites;
            context.commands = commands;
            game_object->Draw(context);
        }
        screen_blend.value->Update();
        UpdateHardwareFrame(this);
    }
}

FarmingTutorialScene::~FarmingTutorialScene()
{
}

asm_unified(
    ".section .rodata\n"
    ".align 2, 0\n"
    ".global __vt_20FarmingTutorialScene.15HardwareContext\n"
    "__vt_20FarmingTutorialScene.15HardwareContext:\n"
    ".word 0xFFFFFFFC\n"
    ".word 0x00000000\n"
    ".word __thunk_4__._20FarmingTutorialScene\n"
    ".align 2, 0\n"
    ".global __vt_20FarmingTutorialScene.13AScriptEngine\n"
    "__vt_20FarmingTutorialScene.13AScriptEngine:\n"
    ".word 0xFFFFFFF4\n"
    ".word 0x00000000\n"
    ".word __thunk_12__._20FarmingTutorialScene\n"
    ".word method_0803EFD8__13AScriptEngine\n"
    ".word __thunk_12_OnCall__20FarmingTutorialScenei\n"
    ".align 2, 0\n"
    ".global __vt_20FarmingTutorialScene\n"
    "__vt_20FarmingTutorialScene:\n"
    ".word 0x00000000\n"
    ".word 0x00000000\n"
    ".word _._20FarmingTutorialScene\n"
    ".word Run__20FarmingTutorialScene\n"

);
