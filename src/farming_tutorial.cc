#pragma implementation "farming_tutorial_scene_base.hh"
#include "farming_tutorial.hh"
#include "farming_tutorial_player.hh"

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
    AdoptTutorialWindow(window, ConstructUiStateOwner(storage, 0, 31, 0, mode, tiles, *colors));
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

asm_unified(
    ".text\n"
    ".include \"asm/macro.inc\"\n"
    ".align 2, 0\n"
    "thumb_func_start Run__20FarmingTutorialScene\n"
    "Run__20FarmingTutorialScene:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, r9\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
    "sub sp, #172\n"
    "str r0, [sp, #124]\n"
    "adds r7, r1, #0\n"
    "adds r6, r7, #4\n"
    "adds r0, r6, #0\n"
    "bl EnableHardwareForcedBlank\n"
    "adds r0, r6, #0\n"
    "bl GetHardwareDisplayState\n"
    "add r2, sp, #12\n"
    "movs r3, #130\n"
    "lsls r3, r3, #5\n"
    "adds r1, r3, #0\n"
    "strh r1, [r2, #0]\n"
    "strh r1, [r0, #0]\n"
    "adds r0, r6, #0\n"
    "bl GetHardwareDisplayState\n"
    "add r1, sp, #12\n"
    "movs r2, #63\n"
    "strh r2, [r1, #0]\n"
    "adds r0, #80\n"
    "strh r2, [r0, #0]\n"
    "movs r4, #226\n"
    "lsls r4, r4, #2\n"
    "adds r5, r7, r4\n"
    "movs r0, #222\n"
    "lsls r0, r0, #2\n"
    "adds r1, r7, r0\n"
    "str r1, [sp, #56]\n"
    "mov r2, sp\n"
    "adds r2, #56\n"
    "str r2, [sp, #128]\n"
    "ldr r4, [r5, #4]\n"
    "ldr r0, [r5, #12]\n"
    "cmp r4, r0\n"
    "beq .Ltutorial_run_0088\n"
    "cmp r4, #0\n"
    "beq .Ltutorial_run_005C\n"
    "str r1, [r4, #0]\n"
    ".Ltutorial_run_005C:\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #4\n"
    "str r0, [r5, #4]\n"
    "mov sl, r6\n"
    "add r3, sp, #68\n"
    "mov r8, r3\n"
    "mov r4, sp\n"
    "adds r4, #80\n"
    "str r4, [sp, #156]\n"
    "mov r5, sp\n"
    "adds r5, #92\n"
    "str r5, [sp, #160]\n"
    "adds r0, r7, #0\n"
    "adds r0, #12\n"
    "str r0, [sp, #152]\n"
    "mov r1, sp\n"
    "adds r1, #16\n"
    "str r1, [sp, #148]\n"
    "mov r2, sp\n"
    "adds r2, #104\n"
    "str r2, [sp, #164]\n"
    "b .Ltutorial_run_0128\n"
    ".Ltutorial_run_0088:\n"
    "mov r8, r4\n"
    "movs r0, #1\n"
    "str r0, [sp, #64]\n"
    "ldr r0, [r5, #0]\n"
    "subs r0, r4, r0\n"
    "asrs r4, r0, #2\n"
    "str r4, [sp, #60]\n"
    "add r1, sp, #64\n"
    "add r0, sp, #60\n"
    "cmp r4, #1\n"
    "bcs .Ltutorial_run_00A0\n"
    "adds r0, r1, #0\n"
    ".Ltutorial_run_00A0:\n"
    "ldr r0, [r0, #0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_00BE\n"
    "lsls r4, r0, #2\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r9, r4\n"
    "cmp r0, #0\n"
    "bne .Ltutorial_run_00C2\n"
    "mov r0, r9\n"
    "bl RetryMemoryAllocation\n"
    "b .Ltutorial_run_00C2\n"
    ".Ltutorial_run_00BE:\n"
    "movs r0, #0\n"
    "mov r9, r0\n"
    ".Ltutorial_run_00C2:\n"
    "adds r6, r0, #0\n"
    "ldr r1, [r5, #0]\n"
    "cmp r8, r1\n"
    "beq .Ltutorial_run_00D8\n"
    "mov r3, r8\n"
    "subs r4, r3, r1\n"
    "adds r2, r4, #0\n"
    "bl memmove\n"
    "adds r0, r0, r4\n"
    "b .Ltutorial_run_00DA\n"
    ".Ltutorial_run_00D8:\n"
    "adds r0, r6, #0\n"
    ".Ltutorial_run_00DA:\n"
    "adds r4, r0, #0\n"
    "ldr r1, [sp, #64]\n"
    "adds r0, r7, #4\n"
    "mov sl, r0\n"
    "ldr r2, [r5, #0]\n"
    "add r3, sp, #68\n"
    "mov r8, r3\n"
    "mov r0, sp\n"
    "adds r0, #80\n"
    "str r0, [sp, #156]\n"
    "mov r3, sp\n"
    "adds r3, #92\n"
    "str r3, [sp, #160]\n"
    "adds r0, r7, #0\n"
    "adds r0, #12\n"
    "str r0, [sp, #152]\n"
    "subs r3, #76\n"
    "str r3, [sp, #148]\n"
    "mov r0, sp\n"
    "adds r0, #104\n"
    "str r0, [sp, #164]\n"
    "cmp r1, #0\n"
    "beq .Ltutorial_run_0114\n"
    ".Ltutorial_run_0108:\n"
    "ldr r3, [sp, #128]\n"
    "ldr r0, [r3, #0]\n"
    "stmia r4!, {r0}\n"
    "subs r1, #1\n"
    "cmp r1, #0\n"
    "bne .Ltutorial_run_0108\n"
    ".Ltutorial_run_0114:\n"
    "cmp r2, #0\n"
    "beq .Ltutorial_run_011E\n"
    "adds r0, r2, #0\n"
    "bl free\n"
    ".Ltutorial_run_011E:\n"
    "mov r1, r9\n"
    "adds r0, r1, r6\n"
    "str r6, [r5, #0]\n"
    "str r4, [r5, #4]\n"
    "str r0, [r5, #12]\n"
    ".Ltutorial_run_0128:\n"
    "movs r2, #226\n"
    "lsls r2, r2, #2\n"
    "adds r5, r7, r2\n"
    "movs r3, #223\n"
    "lsls r3, r3, #2\n"
    "adds r1, r7, r3\n"
    "str r1, [sp, #68]\n"
    "mov r4, r8\n"
    "str r4, [sp, #132]\n"
    "ldr r4, [r5, #4]\n"
    "ldr r0, [r5, #12]\n"
    "cmp r4, r0\n"
    "beq .Ltutorial_run_0150\n"
    "cmp r4, #0\n"
    "beq .Ltutorial_run_0148\n"
    "str r1, [r4, #0]\n"
    ".Ltutorial_run_0148:\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #4\n"
    "str r0, [r5, #4]\n"
    "b .Ltutorial_run_01CE\n"
    ".Ltutorial_run_0150:\n"
    "mov r8, r4\n"
    "movs r0, #1\n"
    "str r0, [sp, #76]\n"
    "ldr r0, [r5, #0]\n"
    "subs r0, r4, r0\n"
    "asrs r4, r0, #2\n"
    "str r4, [sp, #72]\n"
    "add r1, sp, #76\n"
    "add r0, sp, #72\n"
    "cmp r4, #1\n"
    "bcs .Ltutorial_run_0168\n"
    "adds r0, r1, #0\n"
    ".Ltutorial_run_0168:\n"
    "ldr r0, [r0, #0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_0186\n"
    "lsls r4, r0, #2\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r9, r4\n"
    "cmp r0, #0\n"
    "bne .Ltutorial_run_018A\n"
    "mov r0, r9\n"
    "bl RetryMemoryAllocation\n"
    "b .Ltutorial_run_018A\n"
    ".Ltutorial_run_0186:\n"
    "movs r0, #0\n"
    "mov r9, r0\n"
    ".Ltutorial_run_018A:\n"
    "adds r6, r0, #0\n"
    "ldr r1, [r5, #0]\n"
    "cmp r8, r1\n"
    "beq .Ltutorial_run_01A2\n"
    "mov r0, r8\n"
    "subs r4, r0, r1\n"
    "adds r0, r6, #0\n"
    "adds r2, r4, #0\n"
    "bl memmove\n"
    "adds r0, r0, r4\n"
    "b .Ltutorial_run_01A4\n"
    ".Ltutorial_run_01A2:\n"
    "adds r0, r6, #0\n"
    ".Ltutorial_run_01A4:\n"
    "adds r4, r0, #0\n"
    "ldr r1, [sp, #76]\n"
    "ldr r2, [r5, #0]\n"
    "cmp r1, #0\n"
    "beq .Ltutorial_run_01BA\n"
    ".Ltutorial_run_01AE:\n"
    "ldr r3, [sp, #132]\n"
    "ldr r0, [r3, #0]\n"
    "stmia r4!, {r0}\n"
    "subs r1, #1\n"
    "cmp r1, #0\n"
    "bne .Ltutorial_run_01AE\n"
    ".Ltutorial_run_01BA:\n"
    "cmp r2, #0\n"
    "beq .Ltutorial_run_01C4\n"
    "adds r0, r2, #0\n"
    "bl free\n"
    ".Ltutorial_run_01C4:\n"
    "mov r1, r9\n"
    "adds r0, r1, r6\n"
    "str r6, [r5, #0]\n"
    "str r4, [r5, #4]\n"
    "str r0, [r5, #12]\n"
    ".Ltutorial_run_01CE:\n"
    "movs r2, #226\n"
    "lsls r2, r2, #2\n"
    "adds r5, r7, r2\n"
    "movs r3, #224\n"
    "lsls r3, r3, #2\n"
    "adds r1, r7, r3\n"
    "str r1, [sp, #80]\n"
    "ldr r4, [sp, #156]\n"
    "str r4, [sp, #136]\n"
    "ldr r4, [r5, #4]\n"
    "ldr r0, [r5, #12]\n"
    "cmp r4, r0\n"
    "beq .Ltutorial_run_01F6\n"
    "cmp r4, #0\n"
    "beq .Ltutorial_run_01EE\n"
    "str r1, [r4, #0]\n"
    ".Ltutorial_run_01EE:\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #4\n"
    "str r0, [r5, #4]\n"
    "b .Ltutorial_run_0274\n"
    ".Ltutorial_run_01F6:\n"
    "mov r8, r4\n"
    "movs r0, #1\n"
    "str r0, [sp, #88]\n"
    "ldr r0, [r5, #0]\n"
    "subs r0, r4, r0\n"
    "asrs r4, r0, #2\n"
    "str r4, [sp, #84]\n"
    "add r1, sp, #88\n"
    "add r0, sp, #84\n"
    "cmp r4, #1\n"
    "bcs .Ltutorial_run_020E\n"
    "adds r0, r1, #0\n"
    ".Ltutorial_run_020E:\n"
    "ldr r0, [r0, #0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_022C\n"
    "lsls r4, r0, #2\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r9, r4\n"
    "cmp r0, #0\n"
    "bne .Ltutorial_run_0230\n"
    "mov r0, r9\n"
    "bl RetryMemoryAllocation\n"
    "b .Ltutorial_run_0230\n"
    ".Ltutorial_run_022C:\n"
    "movs r0, #0\n"
    "mov r9, r0\n"
    ".Ltutorial_run_0230:\n"
    "adds r6, r0, #0\n"
    "ldr r1, [r5, #0]\n"
    "cmp r8, r1\n"
    "beq .Ltutorial_run_0248\n"
    "mov r0, r8\n"
    "subs r4, r0, r1\n"
    "adds r0, r6, #0\n"
    "adds r2, r4, #0\n"
    "bl memmove\n"
    "adds r0, r0, r4\n"
    "b .Ltutorial_run_024A\n"
    ".Ltutorial_run_0248:\n"
    "adds r0, r6, #0\n"
    ".Ltutorial_run_024A:\n"
    "adds r4, r0, #0\n"
    "ldr r1, [sp, #88]\n"
    "ldr r2, [r5, #0]\n"
    "cmp r1, #0\n"
    "beq .Ltutorial_run_0260\n"
    ".Ltutorial_run_0254:\n"
    "ldr r3, [sp, #136]\n"
    "ldr r0, [r3, #0]\n"
    "stmia r4!, {r0}\n"
    "subs r1, #1\n"
    "cmp r1, #0\n"
    "bne .Ltutorial_run_0254\n"
    ".Ltutorial_run_0260:\n"
    "cmp r2, #0\n"
    "beq .Ltutorial_run_026A\n"
    "adds r0, r2, #0\n"
    "bl free\n"
    ".Ltutorial_run_026A:\n"
    "mov r1, r9\n"
    "adds r0, r1, r6\n"
    "str r6, [r5, #0]\n"
    "str r4, [r5, #4]\n"
    "str r0, [r5, #12]\n"
    ".Ltutorial_run_0274:\n"
    "movs r2, #226\n"
    "lsls r2, r2, #2\n"
    "adds r5, r7, r2\n"
    "movs r3, #225\n"
    "lsls r3, r3, #2\n"
    "adds r1, r7, r3\n"
    "str r1, [sp, #92]\n"
    "ldr r4, [sp, #160]\n"
    "str r4, [sp, #140]\n"
    "ldr r4, [r5, #4]\n"
    "ldr r0, [r5, #12]\n"
    "cmp r4, r0\n"
    "beq .Ltutorial_run_029C\n"
    "cmp r4, #0\n"
    "beq .Ltutorial_run_0294\n"
    "str r1, [r4, #0]\n"
    ".Ltutorial_run_0294:\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #4\n"
    "str r0, [r5, #4]\n"
    "b .Ltutorial_run_031A\n"
    ".Ltutorial_run_029C:\n"
    "mov r8, r4\n"
    "movs r0, #1\n"
    "str r0, [sp, #100]\n"
    "ldr r0, [r5, #0]\n"
    "subs r0, r4, r0\n"
    "asrs r4, r0, #2\n"
    "str r4, [sp, #96]\n"
    "add r1, sp, #100\n"
    "add r0, sp, #96\n"
    "cmp r4, #1\n"
    "bcs .Ltutorial_run_02B4\n"
    "adds r0, r1, #0\n"
    ".Ltutorial_run_02B4:\n"
    "ldr r0, [r0, #0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_02D2\n"
    "lsls r4, r0, #2\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r9, r4\n"
    "cmp r0, #0\n"
    "bne .Ltutorial_run_02D6\n"
    "mov r0, r9\n"
    "bl RetryMemoryAllocation\n"
    "b .Ltutorial_run_02D6\n"
    ".Ltutorial_run_02D2:\n"
    "movs r0, #0\n"
    "mov r9, r0\n"
    ".Ltutorial_run_02D6:\n"
    "adds r6, r0, #0\n"
    "ldr r1, [r5, #0]\n"
    "cmp r8, r1\n"
    "beq .Ltutorial_run_02EE\n"
    "mov r0, r8\n"
    "subs r4, r0, r1\n"
    "adds r0, r6, #0\n"
    "adds r2, r4, #0\n"
    "bl memmove\n"
    "adds r0, r0, r4\n"
    "b .Ltutorial_run_02F0\n"
    ".Ltutorial_run_02EE:\n"
    "adds r0, r6, #0\n"
    ".Ltutorial_run_02F0:\n"
    "adds r4, r0, #0\n"
    "ldr r1, [sp, #100]\n"
    "ldr r2, [r5, #0]\n"
    "cmp r1, #0\n"
    "beq .Ltutorial_run_0306\n"
    ".Ltutorial_run_02FA:\n"
    "ldr r3, [sp, #140]\n"
    "ldr r0, [r3, #0]\n"
    "stmia r4!, {r0}\n"
    "subs r1, #1\n"
    "cmp r1, #0\n"
    "bne .Ltutorial_run_02FA\n"
    ".Ltutorial_run_0306:\n"
    "cmp r2, #0\n"
    "beq .Ltutorial_run_0310\n"
    "adds r0, r2, #0\n"
    "bl free\n"
    ".Ltutorial_run_0310:\n"
    "mov r1, r9\n"
    "adds r0, r1, r6\n"
    "str r6, [r5, #0]\n"
    "str r4, [r5, #4]\n"
    "str r0, [r5, #12]\n"
    ".Ltutorial_run_031A:\n"
    "ldr r2, .Ltutorial_run_0498\n"
    "ldr r1, .Ltutorial_run_049C\n"
    "movs r3, #216\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0, #0]\n"
    "lsls r0, r0, #1\n"
    "adds r0, r0, r1\n"
    "ldrh r0, [r0, #0]\n"
    "lsls r0, r0, #2\n"
    "adds r0, r0, r2\n"
    "ldr r1, [r0, #0]\n"
    "ldr r0, [sp, #152]\n"
    "bl Load__13AScriptEnginePCUc\n"
    "movs r4, #217\n"
    "lsls r4, r4, #2\n"
    "adds r0, r7, r4\n"
    "movs r4, #0\n"
    "str r4, [r0, #0]\n"
    "movs r0, #218\n"
    "lsls r0, r0, #2\n"
    "adds r5, r7, r0\n"
    "ldr r0, [sp, #148]\n"
    "bl CreateFarmingTutorialWorld\n"
    "ldr r0, [sp, #16]\n"
    "ldr r1, [sp, #148]\n"
    "str r1, [sp, #104]\n"
    "ldr r2, [sp, #164]\n"
    "str r0, [r2, #4]\n"
    "str r4, [r1, #0]\n"
    "adds r4, r0, #0\n"
    "ldr r1, [r5, #0]\n"
    "cmp r4, r1\n"
    "beq .Ltutorial_run_0372\n"
    "cmp r1, #0\n"
    "beq .Ltutorial_run_0372\n"
    "ldr r0, [r1, #0]\n"
    "ldr r2, [r0, #8]\n"
    "adds r0, r1, #0\n"
    "movs r1, #3\n"
    "bl _call_via_r2\n"
    ".Ltutorial_run_0372:\n"
    "str r4, [r5, #0]\n"
    "ldr r1, [sp, #16]\n"
    "cmp r1, #0\n"
    "beq .Ltutorial_run_0386\n"
    "ldr r0, [r1, #0]\n"
    "ldr r2, [r0, #8]\n"
    "adds r0, r1, #0\n"
    "movs r1, #3\n"
    "bl _call_via_r2\n"
    ".Ltutorial_run_0386:\n"
    "movs r0, #4\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareDisplayState\n"
    "adds r1, r0, #0\n"
    "adds r0, r4, #0\n"
    "bl __23HardwareBlendControllerP20HardwareDisplayState\n"
    "movs r3, #220\n"
    "lsls r3, r3, #2\n"
    "adds r5, r7, r3\n"
    "adds r4, r0, #0\n"
    "ldr r0, [r5, #0]\n"
    "cmp r4, r0\n"
    "beq .Ltutorial_run_03B4\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_03B4\n"
    "movs r1, #3\n"
    "bl _._23HardwareBlendController\n"
    ".Ltutorial_run_03B4:\n"
    "str r4, [r5, #0]\n"
    ".Ltutorial_run_03B6:\n"
    "mov r0, sl\n"
    "bl UpdateHardwareInput\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r4, #217\n"
    "lsls r4, r4, #2\n"
    "adds r6, r7, r4\n"
    "ldr r0, [r6, #0]\n"
    "cmp r0, #1\n"
    "beq .Ltutorial_run_overseas_041E\n"
#endif
    "mov r0, sl\n"
    "bl GetHardwareCoreState\n"
    "ldrh r0, [r0, #8]\n"
    "movs r1, #8\n"
    "ands r0, r1\n"
    "cmp r0, #0\n"
#if defined(REGION_JP)
    "beq .Ltutorial_run_0418\n"
    "movs r4, #220\n"
    "lsls r4, r4, #2\n"
    "adds r5, r7, r4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Ltutorial_run_overseas_041E\n"
    "movs r0, #220\n"
    "lsls r0, r0, #2\n"
    "adds r5, r7, r0\n"
#endif
    "ldr r0, [r5, #0]\n"
    "bl GetStep__C23HardwareBlendController\n"
    "lsls r0, r0, #16\n"
    "asrs r0, r0, #16\n"
    "negs r1, r0\n"
    "orrs r1, r0\n"
    "cmp r1, #0\n"
#if defined(REGION_JP)
    "blt .Ltutorial_run_0418\n"
    "movs r0, #219\n"
    "lsls r0, r0, #2\n"
    "adds r4, r7, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "blt .Ltutorial_run_overseas_041E\n"
    "movs r1, #219\n"
    "lsls r1, r1, #2\n"
    "adds r4, r7, r1\n"
#endif
    "ldr r0, [r4, #0]\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_0402\n"
    "bl GetState__C12UiStateOwner\n"
    "cmp r0, #1\n"
#if defined(REGION_JP)
    "beq .Ltutorial_run_0418\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Ltutorial_run_overseas_041E\n"
#endif
    "ldr r0, [r4, #0]\n"
    "bl GetState__C12UiStateOwner\n"
    "cmp r0, #2\n"
#if defined(REGION_JP)
    "beq .Ltutorial_run_0418\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "beq .Ltutorial_run_overseas_041E\n"
#endif
    ".Ltutorial_run_0402:\n"
    "ldr r0, [r5, #0]\n"
    "ldr r1, .Ltutorial_run_04A0\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl EndHardwareBlend\n"
#if defined(REGION_JP)
    "movs r2, #217\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r0, #1\n"
    "str r0, [r6, #0]\n"
    ".Ltutorial_run_overseas_041E:\n"
    "movs r2, #219\n"
#endif
    "lsls r2, r2, #2\n"
#if defined(REGION_JP)
    "adds r1, r7, r2\n"
    "movs r0, #1\n"
    "str r0, [r1, #0]\n"
    ".Ltutorial_run_0418:\n"
    "movs r3, #219\n"
    "lsls r3, r3, #2\n"
    "adds r4, r7, r3\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r4, r7, r2\n"
#endif
    "ldr r0, [r4, #0]\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_047E\n"
    "mov r0, sl\n"
    "bl GetHardwareCoreState\n"
    "ldrh r2, [r0, #8]\n"
    "movs r0, #9\n"
    "negs r0, r0\n"
    "ands r0, r2\n"
    "lsls r0, r0, #24\n"
    "lsrs r0, r0, #24\n"
    "ldr r1, .Ltutorial_run_04A4\n"
    "ands r1, r2\n"
    "orrs r1, r0\n"
    "ldr r4, [r4, #0]\n"
    "mov r9, r4\n"
    "add r5, sp, #20\n"
    "adds r0, r5, #0\n"
    "bl __18HardwareInputStateUi\n"
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
    "mov r8, r0\n"
    "mov r0, sl\n"
    "bl GetHardwareDisplayState\n"
    "adds r6, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareCommandList\n"
    "adds r4, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareInterruptList\n"
#if defined(REGION_JP)
    "movs r2, #224\n"
    "lsls r2, r2, #2\n"
    "adds r1, r7, r2\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r3, #224\n"
    "lsls r3, r3, #2\n"
    "adds r1, r7, r3\n"
#endif
    "str r4, [sp, #0]\n"
    "str r0, [sp, #4]\n"
    "str r1, [sp, #8]\n"
    "mov r0, r9\n"
    "adds r1, r5, #0\n"
    "mov r2, r8\n"
    "adds r3, r6, #0\n"
    "bl Update__C12UiStateOwnerP18HardwareInputStateP25HardwareSpriteBufferStateP20HardwareDisplayStateP18HardwareLinkedListP21HardwareInterruptListP23HardwareMusicPlayerSlot\n"
    ".Ltutorial_run_047E:\n"
    "movs r6, #0\n"
#if defined(REGION_JP)
    "movs r3, #217\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r4, #217\n"
    "lsls r4, r4, #2\n"
    "adds r0, r7, r4\n"
#endif
    "ldr r0, [r0, #0]\n"
    "cmp r0, #11\n"
    "bls .Ltutorial_run_048E\n"
    "b .Ltutorial_run_06B6\n"
    ".Ltutorial_run_048E:\n"
    "lsls r0, r0, #2\n"
    "ldr r1, .Ltutorial_run_04A8\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0, #0]\n"
    "mov pc, r0\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Ltutorial_run_0498: .word gMaryScriptTable\n"
    ".Ltutorial_run_049C: .word gFarmingTutorialScriptIds\n"
    ".Ltutorial_run_04A0: .word 0x00000889\n"
    ".Ltutorial_run_04A4: .word 0xFFFFFF00\n"
    ".Ltutorial_run_04A8: .word .Ltutorial_run_04AC\n"
    ".Ltutorial_run_04AC: .word .Ltutorial_run_04DC\n"
    ".Ltutorial_run_04B0: .word .Ltutorial_run_0506\n"
    ".Ltutorial_run_04B4: .word .Ltutorial_run_0534\n"
    ".Ltutorial_run_04B8: .word .Ltutorial_run_054A\n"
    ".Ltutorial_run_04BC: .word .Ltutorial_run_057A\n"
    ".Ltutorial_run_04C0: .word .Ltutorial_run_05BA\n"
    ".Ltutorial_run_04C4: .word .Ltutorial_run_0618\n"
    ".Ltutorial_run_04C8: .word .Ltutorial_run_0596\n"
#if defined(REGION_JP)
    ".Ltutorial_run_04CC: .word .Ltutorial_run_063A\n"
    ".Ltutorial_run_04D0: .word .Ltutorial_run_064C\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Ltutorial_run_04CC: .word .Ltutorial_run_overseas_064A\n"
    ".Ltutorial_run_04D0: .word .Ltutorial_run_063A\n"
#endif
    ".Ltutorial_run_04D4: .word .Ltutorial_run_066A\n"
    ".Ltutorial_run_04D8: .word .Ltutorial_run_068C\n"
    ".Ltutorial_run_04DC:\n"
    "movs r6, #1\n"
#if defined(REGION_JP)
    "movs r4, #214\n"
    "lsls r4, r4, #2\n"
    "adds r0, r7, r4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r5, #214\n"
    "lsls r5, r5, #2\n"
    "adds r0, r7, r5\n"
#endif
    "ldr r0, [r0, #0]\n"
    "ldr r1, [r0, #12]\n"
    "ldr r0, [sp, #152]\n"
    "bl _call_via_r1\n"
    "adds r2, r0, #0\n"
    "cmp r2, #0\n"
    "beq .Ltutorial_run_04F6\n"
    "b .Ltutorial_run_06B6\n"
    ".Ltutorial_run_04F6:\n"
#if defined(REGION_JP)
    "movs r5, #215\n"
    "lsls r5, r5, #2\n"
    "adds r0, r7, r5\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r1, #215\n"
    "lsls r1, r1, #2\n"
    "adds r0, r7, r1\n"
#endif
    "ldr r1, [r0, #0]\n"
    "str r2, [r0, #0]\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #124]\n"
    "str r1, [r0, #0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r2, [sp, #124]\n"
    "str r1, [r2, #0]\n"
#endif
    "b .Ltutorial_run_084C\n"
    ".Ltutorial_run_0506:\n"
    "movs r6, #1\n"
#if defined(REGION_JP)
    "movs r1, #220\n"
    "lsls r1, r1, #2\n"
    "adds r0, r7, r1\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r3, #220\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
#endif
    "ldr r0, [r0, #0]\n"
    "bl GetStep__C23HardwareBlendController\n"
    "lsls r0, r0, #16\n"
    "asrs r0, r0, #16\n"
    "negs r1, r0\n"
    "orrs r1, r0\n"
    "lsrs r2, r1, #31\n"
    "cmp r2, #0\n"
    "beq .Ltutorial_run_0524\n"
    "b .Ltutorial_run_06B6\n"
    ".Ltutorial_run_0524:\n"
#if defined(REGION_JP)
    "movs r3, #215\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r4, #215\n"
    "lsls r4, r4, #2\n"
    "adds r0, r7, r4\n"
#endif
    "ldr r1, [r0, #0]\n"
    "str r2, [r0, #0]\n"
#if defined(REGION_JP)
    "ldr r4, [sp, #124]\n"
    "str r1, [r4, #0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r5, [sp, #124]\n"
    "str r1, [r5, #0]\n"
#endif
    "b .Ltutorial_run_084C\n"
    ".Ltutorial_run_0534:\n"
    "movs r6, #1\n"
#if defined(REGION_JP)
    "movs r5, #219\n"
    "lsls r5, r5, #2\n"
    "adds r0, r7, r5\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r1, #219\n"
    "lsls r1, r1, #2\n"
    "adds r0, r7, r1\n"
#endif
    "ldr r0, [r0, #0]\n"
    "bl GetState__C12UiStateOwner\n"
    "cmp r0, #3\n"
    "beq .Ltutorial_run_0548\n"
    "b .Ltutorial_run_06B6\n"
    ".Ltutorial_run_0548:\n"
#if defined(REGION_JP)
    "b .Ltutorial_run_0680\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r2, #217\n"
    "lsls r2, r2, #2\n"
    "adds r1, r7, r2\n"
    "b .Ltutorial_run_0686\n"
#endif
    ".Ltutorial_run_054A:\n"
    "movs r6, #1\n"
#if defined(REGION_JP)
    "movs r1, #219\n"
    "lsls r1, r1, #2\n"
    "adds r4, r7, r1\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r3, #219\n"
    "lsls r3, r3, #2\n"
    "adds r4, r7, r3\n"
#endif
    "ldr r0, [r4, #0]\n"
    "bl GetState__C12UiStateOwner\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_055E\n"
    "b .Ltutorial_run_06B6\n"
    ".Ltutorial_run_055E:\n"
    "movs r5, #0\n"
    "ldr r0, [r4, #0]\n"
    "cmp r5, r0\n"
    "beq .Ltutorial_run_0570\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_0570\n"
    "movs r1, #3\n"
    "bl _._12UiStateOwner\n"
    ".Ltutorial_run_0570:\n"
    "str r5, [r4, #0]\n"
#if defined(REGION_JP)
    "movs r2, #217\n"
    "lsls r2, r2, #2\n"
    "adds r1, r7, r2\n"
    "b .Ltutorial_run_0686\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Ltutorial_run_0680\n"
#endif
    ".Ltutorial_run_057A:\n"
    "movs r6, #1\n"
#if defined(REGION_JP)
    "movs r3, #219\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r5, #219\n"
    "lsls r5, r5, #2\n"
    "adds r0, r7, r5\n"
#endif
    "ldr r0, [r0, #0]\n"
    "bl GetState__C12UiStateOwner\n"
    "cmp r0, #3\n"
    "beq .Ltutorial_run_058E\n"
    "b .Ltutorial_run_06B6\n"
    ".Ltutorial_run_058E:\n"
#if defined(REGION_JP)
    "movs r4, #217\n"
    "lsls r4, r4, #2\n"
    "adds r1, r7, r4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r0, #217\n"
    "lsls r0, r0, #2\n"
    "adds r1, r7, r0\n"
#endif
    "b .Ltutorial_run_0686\n"
    ".Ltutorial_run_0596:\n"
    "movs r6, #1\n"
#if defined(REGION_JP)
    "movs r5, #219\n"
    "lsls r5, r5, #2\n"
    "adds r4, r7, r5\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r1, #219\n"
    "lsls r1, r1, #2\n"
    "adds r4, r7, r1\n"
#endif
    "ldr r0, [r4, #0]\n"
    "bl GetState__C12UiStateOwner\n"
    "cmp r0, #6\n"
    "bne .Ltutorial_run_05AA\n"
    "b .Ltutorial_run_06B6\n"
    ".Ltutorial_run_05AA:\n"
    "ldr r0, [r4, #0]\n"
    "bl GetChoiceResult__C12UiStateOwner\n"
    "adds r1, r0, #0\n"
    "adds r0, r7, #0\n"
    "bl Push__20FarmingTutorialScenei\n"
#if defined(REGION_JP)
    "b .Ltutorial_run_0680\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r2, #217\n"
    "lsls r2, r2, #2\n"
    "adds r1, r7, r2\n"
    "b .Ltutorial_run_0686\n"
#endif
    ".Ltutorial_run_05BA:\n"
#if defined(REGION_JP)
    "movs r1, #220\n"
    "lsls r1, r1, #2\n"
    "adds r0, r7, r1\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r3, #220\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
#endif
    "ldr r0, [r0, #0]\n"
    "bl GetStep__C23HardwareBlendController\n"
    "lsls r0, r0, #16\n"
    "asrs r0, r0, #16\n"
    "negs r1, r0\n"
    "orrs r1, r0\n"
    "lsrs r4, r1, #31\n"
    "cmp r4, #0\n"
    "bne .Ltutorial_run_06B6\n"
#if defined(REGION_JP)
    "movs r2, #232\n"
    "lsls r2, r2, #2\n"
    "adds r1, r7, r2\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r5, #232\n"
    "lsls r5, r5, #2\n"
    "adds r1, r7, r5\n"
#endif
    "movs r0, #1\n"
    "strb r0, [r1, #0]\n"
    "mov r0, sl\n"
    "bl GetHardwareDisplayState\n"
    "ldrh r2, [r0, #0]\n"
    "ldr r1, .Ltutorial_run_0610\n"
    "ands r1, r2\n"
    "strh r1, [r0, #0]\n"
    "mov r0, sl\n"
    "bl GetHardwareDisplayState\n"
    "adds r0, #80\n"
    "ldrh r2, [r0, #0]\n"
    "ldr r1, .Ltutorial_run_0614\n"
    "ands r1, r2\n"
    "strh r1, [r0, #0]\n"
    "mov r0, sl\n"
    "bl GetHardwareDisplayState\n"
    "adds r0, #76\n"
    "strh r4, [r0, #0]\n"
#if defined(REGION_JP)
    "movs r3, #217\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r1, #217\n"
    "lsls r1, r1, #2\n"
    "adds r0, r7, r1\n"
#endif
    "str r4, [r0, #0]\n"
    "b .Ltutorial_run_06B6\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".align 2, 0\n"
#endif
    ".Ltutorial_run_0610: .word 0x0000F0FF\n"
    ".Ltutorial_run_0614: .word 0x0000FF3F\n"
    ".Ltutorial_run_0618:\n"
#if defined(REGION_JP)
    "movs r4, #220\n"
    "lsls r4, r4, #2\n"
    "adds r0, r7, r4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r2, #220\n"
    "lsls r2, r2, #2\n"
    "adds r0, r7, r2\n"
#endif
    "ldr r0, [r0, #0]\n"
    "bl GetStep__C23HardwareBlendController\n"
    "lsls r0, r0, #16\n"
    "asrs r0, r0, #16\n"
    "negs r1, r0\n"
    "orrs r1, r0\n"
    "lsrs r1, r1, #31\n"
    "cmp r1, #0\n"
    "bne .Ltutorial_run_06B6\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r3, #217\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
    "b .Ltutorial_run_06B4\n"
    ".Ltutorial_run_overseas_064A:\n"
    "movs r4, #230\n"
    "lsls r4, r4, #2\n"
    "adds r1, r7, r4\n"
    "ldrh r0, [r1, #0]\n"
    "subs r0, #1\n"
    "strh r0, [r1, #0]\n"
    "lsls r0, r0, #16\n"
    "lsrs r1, r0, #16\n"
    "cmp r1, #0\n"
    "bne .Ltutorial_run_06B6\n"
#endif
    "movs r5, #217\n"
    "lsls r5, r5, #2\n"
    "adds r0, r7, r5\n"
    "b .Ltutorial_run_06B4\n"
    ".Ltutorial_run_063A:\n"
#if defined(REGION_JP)
    "movs r0, #230\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r0, #231\n"
#endif
    "lsls r0, r0, #2\n"
#if defined(REGION_JP)
    "adds r1, r7, r0\n"
    "ldrh r0, [r1, #0]\n"
    "subs r0, #1\n"
    "strh r0, [r1, #0]\n"
    "lsls r0, r0, #16\n"
    "lsrs r1, r0, #16\n"
    "b .Ltutorial_run_06AA\n"
    ".Ltutorial_run_064C:\n"
    "movs r3, #231\n"
    "lsls r3, r3, #2\n"
    "adds r4, r7, r3\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r4, r7, r0\n"
#endif
    "ldr r0, [r4, #0]\n"
    "bl IsActorAxisMotionComplete\n"
    "lsls r0, r0, #24\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_06B6\n"
    "movs r1, #0\n"
    "str r1, [r4, #0]\n"
#if defined(REGION_JP)
    "movs r4, #217\n"
    "lsls r4, r4, #2\n"
    "adds r0, r7, r4\n"
    "b .Ltutorial_run_06B4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "b .Ltutorial_run_overseas_06C2\n"
#endif
    ".Ltutorial_run_066A:\n"
#if defined(REGION_JP)
    "movs r5, #218\n"
    "lsls r5, r5, #2\n"
    "adds r0, r7, r5\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r3, #218\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
#endif
    "ldr r0, [r0, #0]\n"
    "ldr r1, [r0, #0]\n"
    "ldr r1, [r1, #40]\n"
    "bl _call_via_r1\n"
    "lsls r0, r0, #24\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_06B6\n"
    ".Ltutorial_run_0680:\n"
#if defined(REGION_JP)
    "movs r0, #217\n"
    "lsls r0, r0, #2\n"
    "adds r1, r7, r0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r4, #217\n"
    "lsls r4, r4, #2\n"
    "adds r1, r7, r4\n"
#endif
    ".Ltutorial_run_0686:\n"
    "movs r0, #0\n"
    "str r0, [r1, #0]\n"
    "b .Ltutorial_run_06B6\n"
    ".Ltutorial_run_068C:\n"
#if defined(REGION_JP)
    "movs r1, #218\n"
    "lsls r1, r1, #2\n"
    "adds r0, r7, r1\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "movs r5, #218\n"
    "lsls r5, r5, #2\n"
    "adds r0, r7, r5\n"
#endif
    "ldr r0, [r0, #0]\n"
    "ldr r1, [r0, #0]\n"
    "ldr r2, [r1, #64]\n"
    "movs r1, #94\n"
    "bl _call_via_r2\n"
    "ldr r1, [r0, #20]\n"
    "ldr r1, [r1, #60]\n"
    "bl _call_via_r1\n"
    "lsls r0, r0, #24\n"
    "lsrs r1, r0, #24\n"
#if defined(REGION_JP)
    ".Ltutorial_run_06AA:\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
#endif
    "cmp r1, #0\n"
    "bne .Ltutorial_run_06B6\n"
#if defined(REGION_JP)
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ".Ltutorial_run_overseas_06C2:\n"
#endif
    "movs r2, #217\n"
    "lsls r2, r2, #2\n"
    "adds r0, r7, r2\n"
    ".Ltutorial_run_06B4:\n"
    "str r1, [r0, #0]\n"
    ".Ltutorial_run_06B6:\n"
    "cmp r6, #0\n"
    "bne .Ltutorial_run_06D4\n"
    "mov r0, sl\n"
    "bl GetHardwareCoreState\n"
    "add r1, sp, #112\n"
    "str r0, [sp, #112]\n"
    "movs r3, #218\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0, #0]\n"
    "ldr r2, [r0, #0]\n"
    "ldr r2, [r2, #12]\n"
    "bl _call_via_r2\n"
    ".Ltutorial_run_06D4:\n"
    "movs r4, #232\n"
    "lsls r4, r4, #2\n"
    "adds r0, r7, r4\n"
    "ldrb r0, [r0, #0]\n"
    "cmp r0, #0\n"
    "bne .Ltutorial_run_06E2\n"
    "b .Ltutorial_run_0800\n"
    ".Ltutorial_run_06E2:\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r2, r0, #0\n"
    "ldr r5, .Ltutorial_run_072C\n"
    "adds r0, r7, r5\n"
    "ldrb r0, [r0, #0]\n"
    "ldr r1, .Ltutorial_run_0730\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_06F8\n"
    "movs r1, #0\n"
    ".Ltutorial_run_06F8:\n"
    "adds r6, r2, #0\n"
    "add r0, sp, #12\n"
    "movs r2, #160\n"
    "lsls r2, r2, #19\n"
    "movs r3, #2\n"
    "bl __21DmaTransferDescriptorUiPvUi\n"
    "mov r0, sp\n"
    "adds r0, #12\n"
    "str r0, [sp, #144]\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #12]\n"
    "cmp r1, r0\n"
    "beq .Ltutorial_run_0734\n"
    "cmp r1, #0\n"
    "beq .Ltutorial_run_0724\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #12\n"
    "ldmia r1!, {r2, r3, r4}\n"
    "stmia r0!, {r2, r3, r4}\n"
    "ldr r1, [r1, #0]\n"
    "str r1, [r0, #0]\n"
    ".Ltutorial_run_0724:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #16\n"
    "str r0, [r6, #4]\n"
    "b .Ltutorial_run_0838\n"
    ".Ltutorial_run_072C: .word 0x000003A1\n"
    ".Ltutorial_run_0730: .word 0x0000FFFF\n"
    ".Ltutorial_run_0734:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #120]\n"
    "ldr r0, [r6, #0]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #116]\n"
    "add r1, sp, #120\n"
    "add r0, sp, #116\n"
    "cmp r4, #1\n"
    "bcs .Ltutorial_run_074C\n"
    "adds r0, r1, #0\n"
    ".Ltutorial_run_074C:\n"
    "ldr r0, [r0, #0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_076A\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r9, r4\n"
    "cmp r0, #0\n"
    "bne .Ltutorial_run_076E\n"
    "mov r0, r9\n"
    "bl RetryMemoryAllocation\n"
    "b .Ltutorial_run_076E\n"
    ".Ltutorial_run_076A:\n"
    "movs r0, #0\n"
    "mov r9, r0\n"
    ".Ltutorial_run_076E:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #168]\n"
    "ldr r2, [r6, #0]\n"
    "mov ip, r5\n"
    "cmp r2, r8\n"
    "beq .Ltutorial_run_0796\n"
    ".Ltutorial_run_077A:\n"
    "mov r5, ip\n"
    "cmp r5, #0\n"
    "beq .Ltutorial_run_078C\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldmia r1!, {r3, r4, r5}\n"
    "stmia r0!, {r3, r4, r5}\n"
    "ldr r1, [r1, #0]\n"
    "str r1, [r0, #0]\n"
    ".Ltutorial_run_078C:\n"
    "adds r2, #16\n"
    "movs r0, #16\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Ltutorial_run_077A\n"
    ".Ltutorial_run_0796:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #120]\n"
    "cmp r0, #1\n"
    "bne .Ltutorial_run_07B2\n"
    "cmp r5, #0\n"
    "beq .Ltutorial_run_07AE\n"
    "adds r0, r5, #0\n"
    "ldr r1, [sp, #144]\n"
    "ldmia r1!, {r2, r3, r4}\n"
    "stmia r0!, {r2, r3, r4}\n"
    "ldr r1, [r1, #0]\n"
    "str r1, [r0, #0]\n"
    ".Ltutorial_run_07AE:\n"
    "adds r5, #16\n"
    "b .Ltutorial_run_07DA\n"
    ".Ltutorial_run_07B2:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_07D8\n"
    ".Ltutorial_run_07BA:\n"
    "cmp r2, #0\n"
    "beq .Ltutorial_run_07CA\n"
    "adds r0, r2, #0\n"
    "ldr r1, [sp, #144]\n"
    "ldmia r1!, {r3, r4, r5}\n"
    "stmia r0!, {r3, r4, r5}\n"
    "ldr r1, [r1, #0]\n"
    "str r1, [r0, #0]\n"
    ".Ltutorial_run_07CA:\n"
    "movs r5, #1\n"
    "negs r5, r5\n"
    "add r8, r5\n"
    "adds r2, #16\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Ltutorial_run_07BA\n"
    ".Ltutorial_run_07D8:\n"
    "adds r5, r2, #0\n"
    ".Ltutorial_run_07DA:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6, #0]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Ltutorial_run_07EA\n"
    ".Ltutorial_run_07E4:\n"
    "adds r1, #16\n"
    "cmp r1, r2\n"
    "bne .Ltutorial_run_07E4\n"
    ".Ltutorial_run_07EA:\n"
    "cmp r0, #0\n"
    "beq .Ltutorial_run_07F2\n"
    "bl free\n"
    ".Ltutorial_run_07F2:\n"
    "ldr r0, [sp, #168]\n"
    "add r0, r9\n"
    "ldr r1, [sp, #168]\n"
    "str r1, [r6, #0]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #12]\n"
    "b .Ltutorial_run_0838\n"
    ".Ltutorial_run_0800:\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareDisplayState\n"
    "adds r5, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareCommandList\n"
    "str r6, [sp, #12]\n"
    "str r5, [sp, #16]\n"
    "str r4, [sp, #20]\n"
    "str r0, [sp, #24]\n"
    "movs r2, #218\n"
    "lsls r2, r2, #2\n"
    "adds r0, r7, r2\n"
    "ldr r0, [r0, #0]\n"
    "ldr r1, [r0, #0]\n"
    "ldr r2, [r1, #16]\n"
    "add r1, sp, #12\n"
    "bl _call_via_r2\n"
    ".Ltutorial_run_0838:\n"
    "movs r3, #220\n"
    "lsls r3, r3, #2\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0, #0]\n"
    "bl Update__23HardwareBlendController\n"
    "mov r0, sl\n"
    "bl UpdateHardwareFrame\n"
    "b .Ltutorial_run_03B6\n"
    ".Ltutorial_run_084C:\n"
    "ldr r0, [sp, #124]\n"
    "add sp, #172\n"
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov r9, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r1}\n"
    "bx r1\n"
    ".align 2, 0\n"
);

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
