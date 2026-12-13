#pragma implementation "farming_tutorial.hh"
#include "farming_tutorial.hh"
#include "new.hh"
#include "farming_tutorial_player.hh"

template<u32 mode>
static inline void MakeTutorialWindow(GameSceneTalkWindowOwner & window)
{
    void * storage = ::operator new(sizeof(UiStateOwner));
    ObjTileCollection tiles;
    ObjPaletteCollection palettes;
    // Materialize the palette argument separately from its constructor call.
    ObjPaletteCollection * colors = &palettes;
    UiStateOwner * created = new (InPlace, storage) UiStateOwner(0, 31, 0, mode, tiles, *colors);
    // Keep the owner and its new window live across deletion of the old window.
    GameSceneTalkWindowOwner * slot = &window;
    UiStateOwner * replacement = created;
    *slot = replacement;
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

// Only the AScriptEngine entry invokes this callback. Inline it into the adjusting thunk.
#pragma interface
inline int FarmingTutorialScene::OnCall(int id)
{
    i32 position;
    switch (id) {
    case 0x01F: { // TalkOpen
        UiStateOwner * current = talk_window.value;
        GameSceneTalkWindowOwner & window = talk_window;
        if (!current) {
            if (!world_hidden)
                MakeTutorialWindow<1>(window);
            else
                MakeTutorialWindow<0>(window);
        }
        if (window.Get()->GetState() != 3) {
            OpenUiWindow(window.Get());
            script_state = 2;
        }
        return 1;
    }
    case 0x020: { // TalkClose
        if (talk_window.value) {
            CloseUiWindow(talk_window.value);
            script_state = 3;
        }
        return 1;
    }
    case 0x022: { // TalkMessageSlow
        u32 index = stack.Top();
        stack.Pop();
        char const * text = TutorialString(*this, index);
        if (talk_window.value) {
            SetUiWindowTextAtSpeed(talk_window.value, text, 0x40);
            script_state = 4;
        }
        return 1;
    }
    case 0x023: { // TalkAppendMessage
        u32 index = stack.Top();
        stack.Pop();
        char const * text = TutorialString(*this, index);
        if (talk_window.value) {
            SetUiWindowTextAtSpeed(talk_window.value, text, 0);
            script_state = 4;
        }
        return 1;
    }
    case 0x021: { // TalkMessage
        u32 index = stack.Top();
        stack.Pop();
        char const * text = TutorialString(*this, index);
        if (talk_window.value) {
            SetUiWindowTextAtSpeed(talk_window.value, text, 0x100);
            script_state = 4;
        }
        return 1;
    }
    case 0x024: { // TalkPromptChoice2
        u32 second = stack.Top();
        stack.Pop();
        u32 first = stack.Top();
        stack.Pop();
        u32 prompt = stack.Top();
        stack.Pop();
        if (OfferTutorialPrompt(this,
            TutorialString(*this, prompt),
            TutorialString(*this, first),
            TutorialString(*this, second)))
            script_state = 7;
        return 1;
    }
    case 0x025: { // TalkPromptChoice3
        u32 third = stack.Top();
        stack.Pop();
        u32 second = stack.Top();
        stack.Pop();
        u32 first = stack.Top();
        stack.Pop();
        u32 prompt = stack.Top();
        stack.Pop();
        if (OfferTutorialPrompt(this,
            TutorialString(*this, prompt),
            TutorialString(*this, first),
            TutorialString(*this, second),
            TutorialString(*this, third)))
            script_state = 7;
        return 1;
    }
    case 0x026: { // TalkPromptChoice4
        u32 fourth = stack.Top();
        stack.Pop();
        u32 third = stack.Top();
        stack.Pop();
        u32 second = stack.Top();
        stack.Pop();
        u32 first = stack.Top();
        stack.Pop();
        u32 prompt = stack.Top();
        stack.Pop();
        if (OfferTutorialPrompt(this,
            TutorialString(*this, prompt),
            TutorialString(*this, first),
            TutorialString(*this, second),
            TutorialString(*this, third),
            TutorialString(*this, fourth)))
            script_state = 7;
        return 1;
    }
    case 0x027: { // TalkChoice2
        u32 second = stack.Top();
        stack.Pop();
        u32 first = stack.Top();
        stack.Pop();
        if (OfferTutorialChoices(this,
            TutorialString(*this, first),
            TutorialString(*this, second)))
            script_state = 7;
        return 1;
    }
    case 0x028: { // TalkChoice3
        u32 third = stack.Top();
        stack.Pop();
        u32 second = stack.Top();
        stack.Pop();
        u32 first = stack.Top();
        stack.Pop();
        if (OfferTutorialChoices(this,
            TutorialString(*this, first),
            TutorialString(*this, second),
            TutorialString(*this, third)))
            script_state = 7;
        return 1;
    }
    case 0x029: { // TalkChoice4
        u32 fourth = stack.Top();
        stack.Pop();
        u32 third = stack.Top();
        stack.Pop();
        u32 second = stack.Top();
        stack.Pop();
        u32 first = stack.Top();
        stack.Pop();
        if (OfferTutorialChoices(this,
            TutorialString(*this, first),
            TutorialString(*this, second),
            TutorialString(*this, third),
            TutorialString(*this, fourth)))
            script_state = 7;
        return 1;
    }
    case 0x02A: { // TalkChoice5
        u32 fifth = stack.Top();
        stack.Pop();
        u32 fourth = stack.Top();
        stack.Pop();
        u32 third = stack.Top();
        stack.Pop();
        u32 second = stack.Top();
        stack.Pop();
        u32 first = stack.Top();
        stack.Pop();
        if (OfferTutorialChoices(this,
            TutorialString(*this, first),
            TutorialString(*this, second),
            TutorialString(*this, third),
            TutorialString(*this, fourth),
            TutorialString(*this, fifth)))
            script_state = 7;
        return 1;
    }
    case 0x02B: { // TalkChoice6
        u32 sixth = stack.Top();
        stack.Pop();
        u32 fifth = stack.Top();
        stack.Pop();
        u32 fourth = stack.Top();
        stack.Pop();
        u32 third = stack.Top();
        stack.Pop();
        u32 second = stack.Top();
        stack.Pop();
        u32 first = stack.Top();
        stack.Pop();
        if (OfferTutorialChoices(this,
            TutorialString(*this, first),
            TutorialString(*this, second),
            TutorialString(*this, third),
            TutorialString(*this, fourth),
            TutorialString(*this, fifth),
            TutorialString(*this, sixth)))
            script_state = 7;
        return 1;
    }
    case 0x036: { // WaitFrames
        wait_frames = stack.Top();
        stack.Pop();
        script_state = 8;
        return 1;
    }
    case 0x033: { // FadeOutScreen
        i32 speed = stack.Top();
        stack.Pop();
        u32 effect = stack.Top();
        stack.Pop();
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
        screen_blend.value->End(step, mode, mosaic);
        script_state = 5;
        world_hidden = 0;
        fade_to_black = mode == 2;
    finish_fade_out:
        return 1;
    }
    case 0x034: { // FadeInScreen
        i32 speed = stack.Top();
        stack.Pop();
        u32 effect = stack.Top();
        stack.Pop();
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
        screen_blend.value->Begin(step, mode, mosaic);
        script_state = 6;
        world_hidden = 0;
        fade_to_black = mode == 2;
        {
            HardwareCoreState * const * hardware = &state;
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
        u32 y = stack.Top();
        stack.Pop();
        u32 x = stack.Top();
        stack.Pop();
        u32 map = stack.Top();
        stack.Pop();
        game_object->ChangeMap(Location(map, x, y));
        break;
    }
    case 0x017: { // PanCameraTo
        i32 speed = stack.Top();
        stack.Pop();
        u32 y = stack.Top();
        stack.Pop();
        u32 x = stack.Top();
        stack.Pop();
        game_object->PanCameraTo(x, y, speed);
        break;
    }
    case 0x018: { // WaitForCameraMovement
        if (!game_object->IsCameraMovementComplete())
            script_state = 10;
        return 1;
    }
    case 0x019: { // PlayBGM
        u32 song = stack.Top();
        stack.Pop();
        u32 mode = stack.Top();
        stack.Pop();
        PlayTutorialSong(&music_player_0, mode, song);
        break;
    }
    case 0x01A: { // StopBGM
        music_player_0.Stop();
        break;
    }
    case 0x01B: { // PlaySong
        u32 song = stack.Top();
        stack.Pop();
        u32 mode = stack.Top();
        stack.Pop();
        HardwareMusicPlayerSlot * player = FindActorSoundPlayer(song_players);
        PlayTutorialSong(player, mode, song);
        break;
    }
    case 0x01C: { // StopAllSongs
        StopAllHardwareMusicPlayers();
        break;
    }
    case 0x002: { // SetEntityPosition
        u32 facing = stack.Top();
        stack.Pop();
        u32 y = stack.Top();
        stack.Pop();
        u32 x = stack.Top();
        stack.Pop();
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor) {
            ActorLocation target;
            Location location(game_object->vfunc_14(), x, y);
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
        u32 offset_kind = stack.Top();
        stack.Pop();
        u32 profile = stack.Top();
        stack.Pop();
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor) {
            SetActorAuxRenderProfile(*actor, profile);
            SetActorEffectOffsetKind(*actor, offset_kind);
        }
        break;
    }
    case 0x003: { // GetEntityX
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        position = 0;
        if (actor)
            position = actor->GetQ16X();
    }
    push_coordinate:
        // Both axes share the conversion. Keep the shifted value live for the stack write.
        do {
            i32 coordinate = position >> 16;
            stack.Push(coordinate);
        } while (0);
        break;
    case 0x004: { // GetEntityY
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        position = 0;
        if (actor)
            position = actor->GetQ16Y();
        // Use the same Q16 conversion and push as the X query.
        goto push_coordinate;
    }
    case 0x005: { // SetEntityFacing
        u32 facing = stack.Top();
        stack.Pop();
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor && actor->GetFacing() != facing)
            actor->SetAnimFacing(facing);
        break;
    }
    case 0x006: { // GetEntityFacing
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        stack.Push(actor ? actor->GetFacing() : 0);
        break;
    }
    case 0x008: { // MoveEntityXTo
        i32 speed = stack.Top();
        stack.Pop();
        u32 target = stack.Top();
        stack.Pop();
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor)
            StartActorXMotion(*actor, target, speed << 16);
        break;
    }
    case 0x00A: { // MoveEntityYTo
        i32 speed = stack.Top();
        stack.Pop();
        u32 target = stack.Top();
        stack.Pop();
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor)
            StartActorYMotion(*actor, target, speed << 16);
        break;
    }
    case 0x009: { // MoveEntityXToRaw
        i32 speed = stack.Top();
        stack.Pop();
        u32 target = stack.Top();
        stack.Pop();
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor)
            StartActorXMotion(*actor, target, speed);
        break;
    }
    case 0x00B: { // MoveEntityYToRaw
        i32 speed = stack.Top();
        stack.Pop();
        u32 target = stack.Top();
        stack.Pop();
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor)
            StartActorYMotion(*actor, target, speed);
        break;
    }
    case 0x00C: { // WaitForEntityMovement
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        waiting_entity = actor;
        if (actor)
            script_state = 9;
        return 1;
    }
    case 0x00D: { // SetEntityAnim
        u32 animation = stack.Top();
        stack.Pop();
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor && actor->GetAnim() != animation)
            actor->SetAnim(animation);
        break;
    }
    case 0x00E: { // NoOp014
        stack.Pop();
        break;
    }
    case 0x00F: { // HideEntity
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor)
            actor->SetMap(MAP_NONE);
        break;
    }
    case 0x011: { // StartEntityEffect
        u32 persistent = stack.Top();
        stack.Pop();
        u32 effect = stack.Top();
        stack.Pop();
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor)
            StartActorSpriteEffect(*actor, effect, persistent != 0);
        break;
    }
    case 0x012: { // StopEntityEffect
        u32 entity_id = stack.Top();
        stack.Pop();
        AActorEntity * actor = static_cast<AActorEntity *>(game_object->GetEntity(entity_id));
        if (actor)
            StopActorSpriteEffect(*actor);
        break;
    }
    case 0x037: { // CallScript
        u32 script_id = stack.Top();
        stack.Pop();
        Load(gMaryScriptTable[script_id]);
        break;
    }
    case 0x0C0: { // StartShipmentBoxDepositAnimation
        game_object->StartShipmentBoxDepositAnimation();
        break;
    }
    case 0x0BF: { // FillBarnFeedTrough
        u32 trough = stack.Top();
        stack.Pop();
        game_object->RefreshBarnFeedTrough(static_cast<MaryBarnFeedTroughIndex>(trough));
        break;
    }
    case 0x0B8: { // FillChickenFeedTrough
        u32 trough = stack.Top();
        stack.Pop();
        game_object->RefreshChickenFeedTrough(static_cast<MaryChickenCoopFeedTroughIndex>(trough));
        break;
    }
    case 0x0B9: { // BeginEggIncubation
        u32 slot = stack.Top();
        stack.Pop();
        game_object->RefreshChickenCoopIncubator(static_cast<MaryChickenCoopIncubatorIndex>(slot));
        break;
    }
    case 0x13E: { // SetTutorialFieldPlot
        u32 flags = stack.Top();
        stack.Pop();
        u32 stage = stack.Top();
        stack.Pop();
        u32 kind = stack.Top();
        stack.Pop();
        u32 y = stack.Top();
        stack.Pop();
        u32 x = stack.Top();
        stack.Pop();
        game_object->SetPlot(x, y, FieldPlot(kind, stage, flags));
        break;
    }
    case 0x13F: { // SpawnTutorialEffect
        u32 kind = stack.Top();
        stack.Pop();
        u32 y = stack.Top();
        stack.Pop();
        u32 x = stack.Top();
        stack.Pop();
        game_object->SpawnEffect(x, y, kind);
        break;
    }
    case 0x140: { // PlaceTutorialEgg
        u32 index = stack.Top();
        stack.Pop();
        u32 y = stack.Top();
        stack.Pop();
        u32 x = stack.Top();
        stack.Pop();
        AEntity * entity = game_object->GetEntity(index + 98);
        if (entity)
            entity->SetLocation(game_object->vfunc_14(), x, y);
        break;
    }
    case 0x141: { // HideTutorialEgg
        u32 index = stack.Top();
        stack.Pop();
        AEntity * entity = game_object->GetEntity(index + 98);
        if (entity)
            entity->SetLocation(MAP_NONE, 0, 0);
        break;
    }
    case 0x05A: { // ShowPlayerHoldingTool
        u32 tool = stack.Top();
        stack.Pop();
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->ShowHoldingTool(static_cast<MaryItemToolId>(tool));
        script_state = 11;
        return 1;
    }
    case 0x047: { // SetPlayerHeldFood
        u32 food = stack.Top();
        stack.Pop();
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->BeginHoldingGraphic(Food(food).GetIconId(), false);
        script_state = 11;
        return 1;
    }
    case 0x142: { // BeginHoldingActorGraphic
        u32 graphic = stack.Top();
        stack.Pop();
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->BeginHoldingGraphic(graphic, true);
        script_state = 11;
        return 1;
    }
    case 0x048: { // SetPlayerHeldArticle
        u32 article = stack.Top();
        stack.Pop();
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->BeginHoldingGraphic(Article(article).GetIconId(), false);
        script_state = 11;
        return 1;
    }
    case 0x045: { // UsePlayerHeldItem
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->UseHeldItem();
        script_state = 11;
        return 1;
    }
    case 0x04D: { // ThrowPlayerHeldItem
        FarmingTutorialPlayer * player = static_cast<FarmingTutorialPlayer *>(
            game_object->GetEntity(ENTITY_TUTORIAL_PLAYER));
        player->ThrowHeldItem();
        script_state = 11;
        return 1;
    }
    }
    return 0;
}
