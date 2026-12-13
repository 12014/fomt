#include "script_engine.hh"
#include "config.h"
#include "child.hh"
#include "game_scene_controller.hh"
#include "game_scene.hh"
#include "game_scene_state.hh"
#include "game_state_types.hh"
#include <string.h>
#include "thomas_stocking.hh"
#include "cooking_festival.hh"
#include "spouse_gift.hh"
#include "scene_text_variables.hh"
#include <stdlib.h>
#include "horse_race.hh"
#include "held_item.hh"
#include "gbaio.h"
#include "fishing.hh"

ScriptEngine::ScriptEngine(GameStateSaveImage * image)
{
    save = image;
    scene = nullptr;
    event_context = 0;
}

ScriptEngine::ScriptEngine(GameStateSaveImage * image, GameScene * current_scene)
{
    save = image;
    scene = current_scene;
    event_context = 0;
}

void ScriptEngine::LoadById(int id, int context_value)
{
    Load(gMaryScriptTable[id]);
    event_context = context_value;
}

void ScriptEngine::SetScene(GameScene * current_scene)
{
    scene = current_scene;
}

void ScriptEngine::ClearScene()
{
    scene = nullptr;
}

void ScriptEngine::Push(i32 value)
{
    stack.Push(value);
}

extern "C" bool HasScriptTool(ScriptEngine * engine, u32 item_id);
extern "C" bool CanStoreScriptTool(ScriptEngine * engine, u32 item_id);
extern "C" bool HasScriptFood(ScriptEngine * engine, u32 item_id);
extern "C" bool CanStoreScriptFood(ScriptEngine * engine, u32 item_id);
extern "C" bool HasScriptArticle(ScriptEngine * engine, u32 item_id);
extern "C" bool CanStoreScriptArticle(ScriptEngine * engine, u32 item_id);
extern "C" Animal * GetScriptAnimal(ScriptEngine * engine, MaryAnimalKind kind, i32 index);
extern "C" void ShowLivestockNeglectDeathSummary(GameScene *);
extern "C" void ShowNaturalLivestockDeathSummary(GameScene *);
extern "C" void GenerateMineFloorLayout(GameScene *, i32, i32);
extern "C" void DescendMineFloor(GameScene *);


template<class T>
static inline T const & min_ref_inl(T const & first, T const & second)
{
    return second < first ? second : first;
}

static inline char const * ScriptCallText(ScriptEngine const & engine, u32 id)
{
    if (id <= engine.string_count)
        return engine.string_pool + engine.string_offset_table[id];
    return gText_ScriptEngineUi_Error;
}

static inline bool HasScriptMinigameExperience(HarvestSprite const & sprite, HarvestSprite::Task task)
{
    return sprite.GetMinigameExp(task) != 0;
}

int ScriptEngine::OnCall(int id)
{
    ScriptEngine * const engine = this;
    switch (id) {
    case 0x000:
        engine->stack.Pop();
        break;
    case 0x001:
        engine->stack.Pop();
        break;
    case 0x002: { // SetEntityPosition
        i32 facing = engine->stack.Top();
        engine->stack.Pop();
        i32 y = engine->stack.Top();
        engine->stack.Pop();
        i32 x = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SetEntityPosition(static_cast<u32>(entity_id), x, y, static_cast<u32>(facing));
        return 0;
    }
    case 0x003: { // GetEntityX
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            engine->stack.Push(scene->GetEntityX(static_cast<u32>(entity_id)));
        else
            engine->stack.Push(0);
        break;
    }
    case 0x004: { // GetEntityY
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            engine->stack.Push(scene->GetEntityY(static_cast<u32>(entity_id)));
        else
            engine->stack.Push(0);
        break;
    }
    case 0x005: { // SetEntityFacing
        i32 facing = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SetEntityFacing(static_cast<u32>(entity_id), static_cast<u32>(facing));
        return 0;
    }
    case 0x015: { // OffsetEntityPosition
        i32 delta_y = engine->stack.Top();
        engine->stack.Pop();
        i32 delta_x = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OffsetEntityPosition(static_cast<u32>(entity_id), delta_x, delta_y);
        return 0;
    }
    case 0x007: { // SetEntitySpritePriority
        i32 priority = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SetEntitySpritePriority(static_cast<u32>(entity_id), static_cast<u32>(priority));
        return 0;
    }
    case 0x006: { // GetEntityFacing
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            engine->stack.Push(scene->GetEntityFacing(static_cast<u32>(entity_id)));
        else
            engine->stack.Push(0);
        break;
    }
    case 0x008: { // MoveEntityXTo
        i32 speed = engine->stack.Top();
        engine->stack.Pop();
        i32 x = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->MoveEntityXTo(static_cast<u32>(entity_id), static_cast<u32>(x), static_cast<i32>(static_cast<u32>(speed) << 16));
        return 0;
    }
    case 0x009: { // MoveEntityXToRaw
        i32 speed_q16 = engine->stack.Top();
        engine->stack.Pop();
        i32 x = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->MoveEntityXTo(static_cast<u32>(entity_id), static_cast<u32>(x), speed_q16);
        return 0;
    }
    case 0x00A: { // MoveEntityYTo
        i32 speed = engine->stack.Top();
        engine->stack.Pop();
        i32 y = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->MoveEntityYTo(static_cast<u32>(entity_id), static_cast<u32>(y), static_cast<i32>(static_cast<u32>(speed) << 16));
        return 0;
    }
    case 0x00B: { // MoveEntityYToRaw
        i32 speed_q16 = engine->stack.Top();
        engine->stack.Pop();
        i32 y = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->MoveEntityYTo(static_cast<u32>(entity_id), static_cast<u32>(y), speed_q16);
        return 0;
    }
    case 0x00C: { // WaitForEntityMovement
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->WaitForEntityMovement(static_cast<u32>(entity_id));
        return 1;
    }
    case 0x00D: { // SetEntityAnim
        i32 animation_id = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SetEntityAnim(static_cast<u32>(entity_id), static_cast<u32>(animation_id));
        return 0;
    }
    case 0x00E: { // NoOp014
        i32 unused_value = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->NoOp014(unused_value);
        return 0;
    }
    case 0x00F: { // HideEntity
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->HideEntity(static_cast<u32>(entity_id));
        return 0;
    }
    case 0x011: { // StartEntityEffect
        i32 persistent = engine->stack.Top();
        engine->stack.Pop();
        i32 effect_id = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->StartEntityEffect(static_cast<u32>(entity_id), static_cast<u32>(effect_id), static_cast<u32>(persistent));
        return 0;
    }
    case 0x012: { // StopEntityEffect
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->StopEntityEffect(static_cast<u32>(entity_id));
        return 0;
    }
    case 0x010: { // SetEntityAuxRenderProfile
        i32 render_profile = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SetEntityAuxRenderProfile(static_cast<u32>(entity_id), static_cast<u32>(render_profile));
        return 0;
    }
    case 0x016: { // ChangeMap
        i32 y = engine->stack.Top();
        engine->stack.Pop();
        i32 x = engine->stack.Top();
        engine->stack.Pop();
        u32 map = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->ChangeMap(map, x, y);
        engine->save->map_patch_flags.ClearAll();
        return 0;
    }
    case 0x017: { // PanCameraTo
        i32 speed = engine->stack.Top();
        engine->stack.Pop();
        i32 y = engine->stack.Top();
        engine->stack.Pop();
        i32 x = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->PanCameraTo(x, y, static_cast<u32>(speed));
        return 0;
    }
    case 0x018: { // WaitForCameraMovement
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->WaitForCameraMovement();
        return 1;
    }
    case 0x019: { // PlayBGM
        i32 song_id = engine->stack.Top();
        engine->stack.Pop();
        i32 start_mode = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr) {
            GameSceneBgmSettings settings;
            scene->PlayBGM(start_mode, song_id, settings);
        }
        return 0;
    }
    case 0x01A: { // StopBGM
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->StopBGM();
        return 0;
    }
    case 0x01B: { // PlaySong
        i32 sequence_id = engine->stack.Top();
        engine->stack.Pop();
        i32 start_mode = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->PlaySong(start_mode, static_cast<u32>(sequence_id));
        return 0;
    }
    case 0x01C: { // StopAllSongs
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->StopAllSongs();
        return 0;
    }
    case 0x01E: { // ResetTalkUi
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TalkResetUi();
        return 0;
    }
    case 0x01F: { // TalkOpen
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TalkOpen();
        return 1;
    }
    case 0x020: { // TalkClose
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TalkClose();
        return 1;
    }
    case 0x022: { // TalkMessageSlow
        i32 message = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkMessage(ScriptCallText(*engine, message), static_cast<u32>(64));
        return 1;
    }
    case 0x023: { // TalkAppendMessage
        i32 message = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkMessage(ScriptCallText(*engine, message), static_cast<u32>(0));
        return 1;
    }
    case 0x021: { // TalkMessage
        i32 message = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkMessage(ScriptCallText(*engine, message), static_cast<u32>(256));
        return 1;
    }
    case 0x02C: { // SetTalkNameplateCharacter
        i32 character_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TalkSetNameplateCharacter(static_cast<u32>(character_id));
        return 0;
    }
    case 0x02D: { // SetTalkNameplateText
        i32 text = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkSetNameplateText(ScriptCallText(*engine, text));
        return 0;
    }
    case 0x02E: { // ClearTalkNameplate
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TalkClearNameplate();
        return 0;
    }
    case 0x024: { // TalkPromptChoice2
        i32 option_2 = engine->stack.Top();
        engine->stack.Pop();
        i32 option_1 = engine->stack.Top();
        engine->stack.Pop();
        i32 prompt = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkPromptChoices(ScriptCallText(*engine, prompt), ScriptCallText(*engine, option_1), ScriptCallText(*engine, option_2), nullptr, nullptr);
        return 1;
    }
    case 0x025: { // TalkPromptChoice3
        i32 option_3 = engine->stack.Top();
        engine->stack.Pop();
        i32 option_2 = engine->stack.Top();
        engine->stack.Pop();
        i32 option_1 = engine->stack.Top();
        engine->stack.Pop();
        i32 prompt = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkPromptChoices(ScriptCallText(*engine, prompt), ScriptCallText(*engine, option_1), ScriptCallText(*engine, option_2), ScriptCallText(*engine, option_3), nullptr);
        return 1;
    }
    case 0x026: { // TalkPromptChoice4
        i32 option_4 = engine->stack.Top();
        engine->stack.Pop();
        i32 option_3 = engine->stack.Top();
        engine->stack.Pop();
        i32 option_2 = engine->stack.Top();
        engine->stack.Pop();
        i32 option_1 = engine->stack.Top();
        engine->stack.Pop();
        i32 prompt = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkPromptChoices(ScriptCallText(*engine, prompt), ScriptCallText(*engine, option_1), ScriptCallText(*engine, option_2), ScriptCallText(*engine, option_3), ScriptCallText(*engine, option_4));
        return 1;
    }
    case 0x027: { // TalkChoice2
        i32 choice_2 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_1 = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkChoices(ScriptCallText(*engine, choice_1), ScriptCallText(*engine, choice_2), nullptr, nullptr, nullptr, nullptr);
        return 1;
    }
    case 0x028: { // TalkChoice3
        i32 choice_3 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_2 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_1 = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkChoices(ScriptCallText(*engine, choice_1), ScriptCallText(*engine, choice_2), ScriptCallText(*engine, choice_3), nullptr, nullptr, nullptr);
        return 1;
    }
    case 0x029: { // TalkChoice4
        i32 choice_4 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_3 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_2 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_1 = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkChoices(ScriptCallText(*engine, choice_1), ScriptCallText(*engine, choice_2), ScriptCallText(*engine, choice_3), ScriptCallText(*engine, choice_4), nullptr, nullptr);
        return 1;
    }
    case 0x02A: { // TalkChoice5
        i32 choice_5 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_4 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_3 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_2 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_1 = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkChoices(ScriptCallText(*engine, choice_1), ScriptCallText(*engine, choice_2), ScriptCallText(*engine, choice_3), ScriptCallText(*engine, choice_4), ScriptCallText(*engine, choice_5), nullptr);
        return 1;
    }
    case 0x02B: { // TalkChoice6
        i32 choice_6 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_5 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_4 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_3 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_2 = engine->stack.Top();
        engine->stack.Pop();
        i32 choice_1 = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkChoices(ScriptCallText(*engine, choice_1), ScriptCallText(*engine, choice_2), ScriptCallText(*engine, choice_3), ScriptCallText(*engine, choice_4), ScriptCallText(*engine, choice_5), ScriptCallText(*engine, choice_6));
        return 1;
    }
    case 0x02F: { // SetTalkPortrait
        i32 portrait_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TalkSetPortrait(static_cast<u32>(portrait_id));
        return 0;
    }
    case 0x030: { // ClearTalkPortrait
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TalkClearPortrait();
        return 0;
    }
    case 0x031: { // ShowTalkHeartIndicator
        i32 character_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TalkShowHeartIndicator(static_cast<u32>(character_id));
        return 0;
    }
    case 0x032: { // HideTalkHeartIndicator
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TalkHideHeartIndicator();
        return 0;
    }
    case 0x033: { // FadeOutScreen
        i32 fade_speed = engine->stack.Top();
        engine->stack.Pop();
        i32 fade_style = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->FadeScreen(static_cast<u32>(fade_style), fade_speed, true, true);
        return 1;
    }
    case 0x034: { // FadeInScreen
        i32 fade_speed = engine->stack.Top();
        engine->stack.Pop();
        i32 fade_style = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->FadeScreen(static_cast<u32>(fade_style), fade_speed, false, true);
        return 1;
    }
    case 0x035: { // FadeInScreenWithoutSceneHook
        i32 fade_speed = engine->stack.Top();
        engine->stack.Pop();
        i32 fade_style = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->FadeScreen(static_cast<u32>(fade_style), fade_speed, false, false);
        return 1;
    }
    case 0x036: { // WaitFrames
        i32 frame_count = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->WaitFrames(frame_count);
        return 1;
    }
    case 0x037: { // CallScript
        i32 script_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->CallScript(script_id, 0);
        return 0;
    }
    case 0x038: { // SetTextVariableNumber
        i32 value = engine->stack.Top();
        engine->stack.Pop();
        i32 variable_index = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TextVariableSetNumber(static_cast<u32>(variable_index), value);
        return 0;
    }
    case 0x039: { // SetTextVariableNumberFieldWidth
        i32 field_width = engine->stack.Top();
        engine->stack.Pop();
        i32 value = engine->stack.Top();
        engine->stack.Pop();
        i32 variable_index = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TextVariableSetNumberFieldWidth(static_cast<u32>(variable_index), value, static_cast<u32>(field_width));
        return 0;
    }
    case 0x03A: { // SetTextVariableString
        i32 text = engine->stack.Top();
        engine->stack.Pop();
        i32 variable_index = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TextVariableSetString(static_cast<u32>(variable_index), ScriptCallText(*engine, text));
        break;
    }
    case 0x03B: // RandomU15
        engine->stack.Push(rand() & 0x7fff);
        return 0;
    case 0x03C: { // RandomIntInclusive
        i32 maximum = engine->stack.Top();
        engine->stack.Pop();
        i32 minimum = engine->stack.Top();
        engine->stack.Pop();
        if (minimum <= maximum)
            engine->stack.Push(rand() % (maximum - minimum + 1) + minimum);
        else
            engine->stack.Push(0);
        break;
    }
    case 0x03D: { // VarGet
        u32 variable_id = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(engine->VarGet(variable_id));
        break;
    }
    case 0x03E: { // VarSet
        i32 value = engine->stack.Top();
        engine->stack.Pop();
        u32 variable_id = engine->stack.Top();
        engine->stack.Pop();
        engine->VarSet(variable_id, value);
        break;
    }
    case 0x013: { // GetOppositeFacing
        i32 facing = engine->stack.Top();
        engine->stack.Pop();
        switch (facing) {
        case FACING_DOWN:
            engine->stack.Push(FACING_UP);
            break;
        case FACING_UP:
            engine->stack.Push(FACING_DOWN);
            break;
        case FACING_LEFT:
            engine->stack.Push(FACING_RIGHT);
            break;
        case FACING_RIGHT:
            engine->stack.Push(FACING_LEFT);
            break;
        default:
            engine->stack.Push(FACING_UP);
            break;
        }
        break;
    }
    case 0x014: { // GetEntityLocation
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            engine->stack.Push(scene->GetEntityMap(static_cast<u32>(entity_id)));
        else
            engine->stack.Push(0);
        break;
    }
    case 0x03F: { // IsPlayerHoldingNothing
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(IsHeldItemEmpty(&save->farmer.held_item));
        return 0;
    }
    case 0x04B: { // CanDiscardPlayerHeldArticle
        HeldItem const & item = engine->save->farmer.held_item;
        if (!IsHeldItemEmpty(&item)) {
            HeldItem::Kind kind = item.GetKind();
            if (kind == HeldItem::KIND_ARTICLE && item.GetArticle().CanBeDiscarded()) {
                engine->stack.Push(kind);
                break;
            }
        }
        engine->stack.Push(0);
        break;
    }
    case 0x040: { // GetPlayerHeldItemKind
        HeldItem const & item = engine->save->farmer.held_item;
        if (!IsHeldItemEmpty(&item))
            engine->stack.Push(item.GetKind());
        else
            engine->stack.Push(HELD_ITEM_KIND_NONE);
        return 0;
    }
    case 0x041: { // IsPlayerHeldItemWrapped
        HeldItem const & item = engine->save->farmer.held_item;
        if (!IsHeldItemEmpty(&item))
            engine->stack.Push(IsHeldItemWrapped(&item));
        else
            engine->stack.Push(false);
        return 0;
    }
    case 0x042: { // GetPlayerHeldFoodId
        HeldItem const & item = engine->save->farmer.held_item;
        if (!IsHeldItemEmpty(&item) && item.GetKind() == HeldItem::KIND_FOOD)
            engine->stack.Push(GetHeldFood(&item).GetId());
        else
            engine->stack.Push(-1);
        return 0;
    }
    case 0x043: { // GetPlayerHeldArticleId
        HeldItem const & item = engine->save->farmer.held_item;
        if (!IsHeldItemEmpty(&item) && item.GetKind() == HeldItem::KIND_ARTICLE)
            engine->stack.Push(item.GetArticle().GetId());
        else
            engine->stack.Push(-1);
        return 0;
    }
    case 0x044: { // GetPlayerHeldChickenId
        HeldItem const & item = engine->save->farmer.held_item;
        if (!IsHeldItemEmpty(&item) && item.GetKind() == HeldItem::KIND_CHICKEN)
            engine->stack.Push(GetHeldChickenSlot(&item));
        else
            engine->stack.Push(-1);
        return 0;
    }
    case 0x045: { // UsePlayerHeldItem
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->UsePlayerHeldItem();
        return 1;
    }
    case 0x046: { // ClearPlayerHeldItem
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ClearPlayerHeldItem();
        return 0;
    }
    case 0x047: { // SetPlayerHeldFood
        u32 item = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->SetPlayerHeldItem(RucksackItem(Food(item)), false);
        return 1;
    }
    case 0x048: { // SetPlayerHeldArticle
        u32 item = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->SetPlayerHeldItem(RucksackItem(Article(item)), false);
        return 1;
    }
    case 0x049: { // SetPlayerHeldWrappedFood
        u32 item = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->SetPlayerHeldItem(RucksackItem(Food(item)), true);
        return 1;
    }
    case 0x04A: { // SetPlayerHeldWrappedArticle
        u32 item = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->SetPlayerHeldItem(RucksackItem(Article(item)), true);
        return 1;
    }
    case 0x04C: { // TryShipPlayerHeldItem
        i32 shipped = 0;
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            shipped = static_cast<u8>(scene->TryShipPlayerHeldItem());
        engine->stack.Push(shipped);
        if (shipped == 0)
            break;
        return 1;
    }
    case 0x04D: { // ThrowPlayerHeldItem
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ThrowPlayerHeldItem();
        return 1;
    }
    case 0x04E: { // GetPlayerHeldToolId
        ToolStack const & held_tool = engine->save->farmer.held_tool;
        i32 tool_id = -1;
        if (!held_tool.IsEmpty())
            tool_id = held_tool.GetTool().GetId();
        engine->stack.Push(tool_id);
        return 0;
    }
    case 0x04F: { // GetPlayerHeldToolStackCount
        ToolStack const & held_tool = engine->save->farmer.held_tool;
        i32 amount = -1;
        if (!held_tool.IsEmpty())
            amount = held_tool.GetAmount();
        engine->stack.Push(amount);
        return 0;
    }
    case 0x050: { // SetPlayerHeldTool
        u32 amount = engine->stack.Top();
        engine->stack.Pop();
        u32 id = engine->stack.Top();
        engine->stack.Pop();
        engine->save->farmer.held_tool = ToolStack(Tool(id), amount);
        return 0;
    }
    case 0x146: { // CycleBackwardToNonCursedTool
        Farmer & farmer = engine->save->farmer;
        for (u32 slot = 0; slot < 10; ++slot) {
            CycleFarmerToolBackward(farmer);
            ToolStack const & tool = engine->save->farmer.held_tool;
            if (tool.IsEmpty())
                break;
            if (tool.GetTool().GetId() == ITEM_TOOL_SICKLE_CURSED)
                continue;
            if (tool.GetTool().GetId() == ITEM_TOOL_HOE_CURSED)
                continue;
            if (tool.GetTool().GetId() == ITEM_TOOL_AXE_CURSED)
                continue;
            if (tool.GetTool().GetId() == ITEM_TOOL_HAMMER_CURSED)
                continue;
            if (tool.GetTool().GetId() == ITEM_TOOL_WATERING_CAN_CURSED)
                continue;
            if (tool.GetTool().GetId() == ITEM_TOOL_FISHING_ROD_CURSED)
                continue;
            break;
        }
        return 0;
    }
    case 0x051: // ClearPlayerHeldTool
        engine->save->farmer.held_tool = ToolStack();
        break;
    case 0x052: { // FindFoodInRucksack
        i32 food_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farmer.rucksack.GetFirstSlotWithFood(static_cast<u32>(food_id)));
        return 0;
    }
    case 0x053: { // FindArticleInRucksack
        i32 article_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farmer.rucksack.GetFirstSlotWithArticle(static_cast<u32>(article_id)));
        return 0;
    }
    case 0x054: { // ClearRucksackItemSlot
        u32 slot = engine->stack.Top();
        engine->stack.Pop();
        RucksackItem & item = engine->save->farmer.rucksack.GetItemAt(slot);
        item = RucksackItem();
        return 0;
    }
    case 0x055: { // GetFirstFreeRucksackToolSlot
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farmer.rucksack.GetFirstFreeToolSlot());
        return 0;
    }
    case 0x056: { // GetFirstFreeRucksackItemSlot
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farmer.rucksack.GetFirstFreeItemSlot());
        return 0;
    }
    case 0x057: { // AddArticleToRucksack
        i32 requested_count = engine->stack.Top();
        engine->stack.Pop();
        i32 article_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farmer.rucksack.AddAmountOfArticle(static_cast<u32>(article_id), static_cast<u32>(requested_count)));
        return 0;
    }
    case 0x058: { // AddFoodToRucksack
        i32 requested_count = engine->stack.Top();
        engine->stack.Pop();
        i32 food_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farmer.rucksack.AddAmountOfFood(static_cast<u32>(food_id), static_cast<u32>(requested_count)));
        return 0;
    }
    case 0x059: { // AddToolToRucksack
        i32 requested_count = engine->stack.Top();
        engine->stack.Pop();
        i32 tool_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farmer.rucksack.AddAmountOfTool(static_cast<u32>(tool_id), static_cast<u32>(requested_count)));
        return 0;
    }
    case 0x077: { // HasLocalLinkMilestone
        i32 id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage const * save = engine->save;
        i32 byte_index = id / 8;
        i32 bit_index = id % 8;
        i32 bits = save->link_record.local_milestones[byte_index];
        engine->stack.Push((bits >> bit_index) & 1);
        break;
    }
    case 0x078: { // HasReceivedLinkMilestone
        i32 id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage const * save = engine->save;
        i32 byte_index = id / 8;
        i32 bit_index = id % 8;
        i32 bits = save->link_record.received_milestones[byte_index];
        engine->stack.Push((bits >> bit_index) & 1);
        break;
    }
    case 0x079: { // SetLocalLinkMilestone
        i32 id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * save = engine->save;
        i32 byte_index = id / 8;
        i32 bit_index = id % 8;
        save->link_record.local_milestones[byte_index] |= 1u << bit_index;
        break;
    }
    case 0x07A: { // ClearLocalLinkMilestone
        i32 id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * save = engine->save;
        i32 byte_index = id / 8;
        i32 bit_index = id % 8;
        save->link_record.local_milestones[byte_index] &= ~(1u << bit_index);
        break;
    }
    case 0x07B: { // IsCharacterBirthdayToday
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage const & save = *engine->save;
        GameDate current_date = save.clock.calendar.date;
        GameDate birthday = save.npcs.GetCharacterBirthday(character_id, save.farmer.GetBirthday());
        engine->stack.Push(current_date == birthday);
        break;
    }
    case 0x07C: { // GetNpcFriendship
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Npc * character = engine->save->npcs.GetNpc(character_id);
        i32 result = 0;
        if (character != nullptr)
            result = character->GetFriendship();
        engine->stack.Push(result);
        break;
    }
    case 0x07D: { // AddNpcFriendship
        i32 amount = engine->stack.Top();
        engine->stack.Pop();
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Npc * character = engine->save->npcs.GetNpc(character_id);
        if (character != nullptr)
            character->AddFriendship(amount);
        break;
    }
    case 0x07E: { // SetNpcFriendship
        i32 amount = engine->stack.Top();
        engine->stack.Pop();
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Npc * character = engine->save->npcs.GetNpc(character_id);
        if (character != nullptr)
            character->SetFriendship(amount);
        break;
    }
    case 0x07F: { // GetDaysSinceLastSpokenToNpc
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Npc * character = engine->save->npcs.GetNpc(character_id);
        i32 result = 0;
        if (character != nullptr)
            result = character->GetDaysSinceLastSpoken();
        engine->stack.Push(result);
        break;
    }
    case 0x080: { // MarkNpcSpokenTo
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Npc * character = engine->save->npcs.GetNpc(character_id);
        if (character != nullptr)
            character->SetSpokenTo();
        break;
    }
    case 0x081: { // WasNpcSpokenToToday
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Npc * character = engine->save->npcs.GetNpc(character_id);
        i32 result = 0;
        if (character != nullptr)
            result = character->HasBeenSpokenToToday();
        engine->stack.Push(result);
        break;
    }
    case 0x082: { // WasNpcSpokenToJustNow
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Npc * character = engine->save->npcs.GetNpc(character_id);
        i32 result = 0;
        if (character != nullptr)
            result = character->HasBeenSpokenToJustNow();
        engine->stack.Push(result);
        break;
    }
    case 0x083: { // HasMetNpc
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Npc * character = engine->save->npcs.GetNpc(character_id);
        i32 result = 0;
        if (character != nullptr)
            result = character->HasBeenMet();
        engine->stack.Push(result);
        break;
    }
    case 0x084: { // MarkNpcGifted
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Npc * character = engine->save->npcs.GetNpc(character_id);
        if (character != nullptr)
            character->SetGifted();
        break;
    }
    case 0x085: { // WasNpcGiftedToday
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Npc * character = engine->save->npcs.GetNpc(character_id);
        i32 result = 0;
        if (character != nullptr)
            result = character->HasBeenGiftedToday();
        engine->stack.Push(result);
        break;
    }
    case 0x086: { // GetCharacterLove
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Bachelorette * character = engine->save->npcs.GetBachelorette(character_id);
        i32 result = 0;
        if (character != nullptr)
            result = character->GetLove();
        engine->stack.Push(result);
        break;
    }
    case 0x087: { // AddCharacterLove
        i32 amount = engine->stack.Top();
        engine->stack.Pop();
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Bachelorette * character = engine->save->npcs.GetBachelorette(character_id);
        if (character != nullptr)
            character->AddLove(amount);
        break;
    }
    case 0x088: { // SetCharacterLove
        i32 amount = engine->stack.Top();
        engine->stack.Pop();
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        Bachelorette * character = engine->save->npcs.GetBachelorette(character_id);
        if (character != nullptr)
            character->SetLove(amount);
        break;
    }
    case 0x089: { // SetEntityEventScript
        i32 script_id = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SetEntityEventScript(static_cast<u32>(entity_id), static_cast<MaryScriptId>(script_id));
        return 0;
    }
    case 0x08A: { // ClearEntityEventScript
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ClearEntityEventScript(static_cast<u32>(entity_id));
        return 0;
    }
    case 0x08B: { // OpenSupermarketShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenSupermarketShop();
        return 1;
    }
    case 0x08C: { // PurchaseSupermarketItem
        i32 item_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenSupermarketPurchase(static_cast<MarySupermarketItemId>(item_id));
        return 1;
    }
    case 0x096: { // OpenSpecialMerchantShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenSpecialMerchantShop();
        return 1;
    }
    case 0x097: { // OpenGiftWrappingMenu
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenGiftWrappingMenu();
        return 1;
    }
    case 0x08D: { // OpenWonShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenWonShop();
        return 1;
    }
    case 0x08E: { // OpenCarpenterShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenCarpenterShop();
        return 1;
    }
    case 0x08F: { // OpenBlacksmithShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenBlacksmithShop();
        return 1;
    }
    case 0x090: { // OpenClinicShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenClinicShop();
        return 1;
    }
    case 0x091: { // OpenBeachCafeShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenBeachCafeShop();
        return 1;
    }
    case 0x092: { // OpenYodelRanchShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenYodelRanchShop();
        return 1;
    }
    case 0x093: { // OpenWineryShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenWineryShop();
        return 1;
    }
    case 0x094: { // OpenInnShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenInnShop();
        return 1;
    }
    case 0x095: { // OpenPoultryFarmShop
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenPoultryFarmShop();
        return 1;
    }
    case 0x098: { // ShowReferencePage
        i32 page_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ShowReferencePage(page_id);
        return 1;
    }
    case 0x099: { // OpenBookList
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenBookList();
        return 1;
    }
    case 0x09A: { // OpenLetterList
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenLetterList();
        return 1;
    }
    case 0x09B: { // OpenCalendar
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenCalendar();
        return 1;
    }
    case 0x09C: { // OpenToolChest
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenToolChest();
        return 1;
    }
    case 0x09D: { // OpenRefrigerator
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenRefrigerator();
        return 1;
    }
    case 0x09E: { // OpenShelf
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenShelf();
        return 1;
    }
    case 0x09F: { // OpenClock
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenClock();
        return 1;
    }
    case 0x0AA: { // PrepareClockMenuTransition
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->PrepareClockMenuTransition();
        return 0;
    }
    case 0x0AB: { // RestoreAfterClockMenu
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RestoreAfterClockMenu();
        return 0;
    }
    case 0x0AC: { // PrepareCookingMenuTransition
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->PrepareCookingMenuTransition();
        return 0;
    }
    case 0x0AD: { // RestoreAfterCookingMenu
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RestoreAfterCookingMenu();
        return 0;
    }
    case 0x0AE: { // PrepareRecipeMenuTransition
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->PrepareRecipeMenuTransition();
        return 0;
    }
    case 0x0AF: { // RestoreAfterRecipeMenu
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RestoreAfterRecipeMenu();
        return 0;
    }
    case 0x0B7: { // IsChickenFeedTroughFilled
        i32 trough_index = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.coop.HasBushelForEnt(static_cast<u32>(trough_index)));
        return 0;
    }
    case 0x0B8: { // FillChickenFeedTrough
        i32 trough_index = engine->stack.Top();
        engine->stack.Pop();
        engine->save->farm.coop.SetEntBushel(trough_index);
        if (engine->scene != nullptr)
            engine->scene->RefreshChickenFeedTrough(static_cast<MaryChickenCoopFeedTroughIndex>(trough_index));
        return 0;
    }
    case 0x0BE: { // IsBarnFeedTroughFilled
        i32 trough_index = engine->stack.Top();
        engine->stack.Pop();
        if (trough_index >= BARN_PREGNANCY_FEED_TROUGH_NORTH)
            engine->stack.Push(engine->save->farm.barn.HasBushelForPregnancyStall(trough_index - BARN_PREGNANCY_FEED_TROUGH_NORTH));
        else
            engine->stack.Push(engine->save->farm.barn.HasBushelForStall(trough_index));
        break;
    }
    case 0x0BF: { // FillBarnFeedTrough
        i32 trough_index = engine->stack.Top();
        engine->stack.Pop();
        if (trough_index >= BARN_PREGNANCY_FEED_TROUGH_NORTH)
            engine->save->farm.barn.SetBushelForPregnancyStall(trough_index - BARN_PREGNANCY_FEED_TROUGH_NORTH);
        else
            engine->save->farm.barn.SetBushelForStall(trough_index);
        GameScene * scene = engine->scene;
        if (scene != nullptr)
            scene->RefreshBarnFeedTrough(static_cast<MaryBarnFeedTroughIndex>(trough_index));
        break;
    }
    case 0x0C0: { // StartShipmentBoxDepositAnimation
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->StartShipmentBoxDepositAnimation();
        return 0;
    }
    case 0x0FC: { // SetTelevisionProgram
        i32 program_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SetTelevisionProgram(static_cast<MaryTelevisionProgramId>(program_id));
        return 0;
    }
    case 0x0FD: { // EndTelevisionProgram
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->EndTelevisionProgram();
        return 0;
    }
    case 0x0B0: // RecordPlayerHasAlbum
        engine->stack.Push(engine->save->farm.farm_house.GetRecordPlayer()->HasAlbum());
        break;
    case 0x0B1: { // SwapRecordPlayerAlbum
        i32 article = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            article = scene->SwapRecordPlayerAlbum(static_cast<MaryItemArticleId>(article));
        engine->stack.Push(article);
        return 0;
    }
    case 0x0C9: { // RedrawRucksackShelfAfterPurchase
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RedrawRucksackShelfAfterPurchase();
        return 0;
    }
    case 0x0CA: { // RedrawBlueFeatherShelfAfterPurchase
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RedrawBlueFeatherShelfAfterPurchase();
        return 0;
    }
    case 0x0B2: { // RemoveRecordPlayerAlbum
        i32 result = 0;
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            result = scene->RemoveRecordPlayerAlbum();
        engine->stack.Push(result);
        return 0;
    }
    case 0x0A0: { // OpenCookingMenu
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenCookingMenu();
        return 1;
    }
    case 0x0A1: { // OpenRecipeList
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenRecipeList();
        return 1;
    }
    case 0x0A2: { // RunGameCubeLink
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RunGameCubeLink();
        return 1;
    }
    case 0x0A4: { // StartFarmInheritanceFlashback
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->StartFarmInheritanceFlashback();
        return 1;
    }
    case 0x0A5: { // OpenNameEntryKeyboard
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenRucksackMenu();
        return 1;
    }
    case 0x0A6: { // OpenTownMap
        i32 allow_teleport = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenTownMap(allow_teleport != 0);
        return 1;
    }
    case 0x0A7: { // SelectFestivalAnimal
        i32 festival_kind = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SelectFestivalAnimal(static_cast<MaryFestivalAnimalKind>(festival_kind));
        return 1;
    }
    case 0x0A8: { // RunStaffCredits
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RunStaffCredits();
        return 1;
    }
    case 0x0A9: { // OpenFarmingTutorial
        i32 tutorial_kind = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenFarmingTutorial(static_cast<MaryFarmingTutorialKind>(tutorial_kind));
        return 1;
    }
    case 0x0CB: { // GetHarvestSpriteCurrentTask
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        HarvestSprite * character = engine->save->npcs.GetHarvestSpriteByCharacterId(character_id);
        HarvestSprite::Task task = HarvestSprite::TASK_NONE;
        if (character != nullptr)
            task = character->GetCurrentTask();
        engine->stack.Push(task);
        break;
    }
    case 0x0CC: { // GetHarvestSpriteWorkDaysLeft
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        HarvestSprite * character = engine->save->npcs.GetHarvestSpriteByCharacterId(character_id);
        i32 result = 0;
        if (character != nullptr)
            result = character->GetWorkDaysLeft();
        engine->stack.Push(result);
        break;
    }
    case 0x0CD: { // GetHarvestSpriteTaskExperience
        HarvestSprite::Task task = static_cast<HarvestSprite::Task>(engine->stack.Top());
        engine->stack.Pop();
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        HarvestSprite * character = engine->save->npcs.GetHarvestSpriteByCharacterId(character_id);
        i32 result = 0;
        if (character != nullptr)
            result = character->GetTaskExp(task);
        engine->stack.Push(result);
        break;
    }
    case 0x0CE: { // HasHarvestSpritePlayedMinigameToday
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        HarvestSprite * character = engine->save->npcs.GetHarvestSpriteByCharacterId(character_id);
        i32 result = 0;
        if (character != nullptr)
            result = character->HasPlayedMinigameToday();
        engine->stack.Push(result);
        break;
    }
    case 0x0CF: { // HasHarvestSpriteMinigameExperience
        HarvestSprite::Task task = static_cast<HarvestSprite::Task>(engine->stack.Top());
        engine->stack.Pop();
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        HarvestSprite * character = engine->save->npcs.GetHarvestSpriteByCharacterId(character_id);
        i32 experienced = 0;
        if (character != nullptr)
            experienced = HasScriptMinigameExperience(*character, task);
        engine->stack.Push(experienced);
        break;
    }
    case 0x0D0: { // StartHarvestSpriteTask
        i32 days = engine->stack.Top();
        engine->stack.Pop();
        HarvestSprite::Task task = static_cast<HarvestSprite::Task>(engine->stack.Top());
        engine->stack.Pop();
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        HarvestSprite * character = engine->save->npcs.GetHarvestSpriteByCharacterId(character_id);
        if (character != nullptr)
            character->StartTask(task, days);
        break;
    }
    case 0x0D1: { // ScheduleHarvestSpriteTaskToEndAfterToday
        u32 character_id = engine->stack.Top();
        engine->stack.Pop();
        HarvestSprite * character = engine->save->npcs.GetHarvestSpriteByCharacterId(character_id);
        if (character != nullptr)
            character->method_0809E6EC();
        break;
    }
    case 0x0D2: { // IsHarvestSpriteDailyWorkComplete
        i32 sprite_id = engine->stack.Top();
        engine->stack.Pop();
        i32 result = 0;
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            result = scene->IsHarvestSpriteDailyWorkComplete(static_cast<MaryCharacterId>(sprite_id));
        engine->stack.Push(result);
        break;
    }
    case 0x0D3: { // RunHarvestSpriteAnimalCareMinigame
        i32 sprite_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RunHarvestSpriteAnimalCareMinigame(static_cast<MaryCharacterId>(sprite_id));
        return 1;
    }
    case 0x0D5: { // RunHarvestSpriteWateringMinigame
        i32 sprite_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RunHarvestSpriteWateringMinigame(static_cast<MaryCharacterId>(sprite_id));
        return 1;
    }
    case 0x0D4: { // RunHarvestSpriteHarvestingMinigame
        i32 sprite_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RunHarvestSpriteHarvestingMinigame(static_cast<MaryCharacterId>(sprite_id));
        return 1;
    }
    case 0x0D6: { // RunChickenFestivalContest
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RunChickenFestivalContest();
        return 1;
    }
    case 0x0D7: { // RunHorseRace
        i32 race_mode = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RunHorseRace(static_cast<MaryFestivalHorseRaceMode>(race_mode));
        return 1;
    }
    case 0x0D8: { // PrepareHorseRaceEntries
        i32 entry_mode = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        PrepareHorseRaceEntries(&save->horse_race, entry_mode != 0, min_ref_inl<u32>(200, save->clock.calendar.GetYear()));
        return 0;
    }
    case 0x0D9: { // OpenHorseRaceMedalExchange
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenHorseRaceMedalExchange();
        return 1;
    }
    case 0x0DA: { // RunFrisbeeGame
        i32 game_mode = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RunFrisbeeGame(game_mode != 0);
        return 1;
    }
    case 0x0DB: { // RunFrisbeeTournamentRound
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ShowFrisbeeScoreboard();
        return 1;
    }
    case 0x0DC: { // PrepareAnimalFestivalOpponents
        GameStateSaveImage * const save = engine->save;
        save->animal_festival_opponents.Generate(save->dog.frisbee_gauge_limit);
        return 0;
    }
    case 0x0DD: { // GetTVShoppingSelection
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(GetTVShoppingSelection(&save->tv_shopping));
        return 0;
    }
    case 0x0DE: { // GetPendingTVShoppingItem
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(GetTVShoppingPendingItem(&save->tv_shopping));
        return 0;
    }
    case 0x0DF: { // IsTVShoppingDeliveryReady
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(IsTVShoppingDeliveryReady(&save->tv_shopping));
        return 0;
    }
    case 0x0E0: { // SetTVShoppingSelection
        i32 item_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        SetTVShoppingSelection(&save->tv_shopping, static_cast<u32>(item_id));
        return 0;
    }
    case 0x0E1: { // ConfirmTVShoppingOrder
        GameStateSaveImage * const save = engine->save;
        ConfirmTVShoppingOrder(&save->tv_shopping);
        return 0;
    }
    case 0x0E2: { // CompleteTVShoppingDelivery
        switch (GetTVShoppingPendingItem(&engine->save->tv_shopping)) {
        case TV_SHOPPING_ITEM_CLOCK: engine->save->farm.farm_house.AddClock(); break;
        case TV_SHOPPING_ITEM_MIRROR: engine->save->farm.farm_house.AddMirror(); break;
        case TV_SHOPPING_ITEM_REFRIGERATOR: engine->save->farm.farm_house.AddFridge(); break;
        case TV_SHOPPING_ITEM_SHELF: engine->save->farm.farm_house.AddShelf(); break;
        case TV_SHOPPING_ITEM_KITCHEN: engine->save->farm.farm_house.AddKitchen(); break;
        case TV_SHOPPING_ITEM_CARPET: engine->save->farm.farm_house.AddCarpet(); break;
        case TV_SHOPPING_ITEM_LARGE_BED: engine->save->farm.farm_house.AddLargeBed(); break;
        case TV_SHOPPING_ITEM_KNIFE: engine->save->farm.farm_house.AddKitchenKnife(); break;
        case TV_SHOPPING_ITEM_FRYING_PAN: engine->save->farm.farm_house.AddKitchenFryingPan(); break;
        case TV_SHOPPING_ITEM_POT: engine->save->farm.farm_house.AddKitchenPot(); break;
        case TV_SHOPPING_ITEM_MIXER: engine->save->farm.farm_house.AddKitchenMixer(); break;
        case TV_SHOPPING_ITEM_WHISK: engine->save->farm.farm_house.AddKitchenWhisk(); break;
        case TV_SHOPPING_ITEM_ROLLING_PIN: engine->save->farm.farm_house.KitchenRollingPin(); break;
        case TV_SHOPPING_ITEM_OVEN: engine->save->farm.farm_house.AddKitchenOven(); break;
        case TV_SHOPPING_ITEM_SEASONING_SET: engine->save->farm.farm_house.AddKitchenSeasoningSet(); break;
        case TV_SHOPPING_ITEM_POWER_BERRY: break;
        }
        CompleteTVShoppingDelivery(&engine->save->tv_shopping);
        return 0;
    }
    case 0x0E3: { // IsVacationVillaBuilt
        MoneyAccount const & account = engine->save->money_account;
        // The original script reads the balance milestone for this check.
        engine->stack.Push(account.balance_exceeded_eight_digits);
        break;
    }
    case 0x0E4: { // AreAllRequiredVillagersAtMaxFriendship
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->npcs.HasRequiredFriendshipLevels());
        return 0;
    }
    case 0x0E5: { // HasShippedOneOfEachCrop
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.shipping_bin.HasShippedOneOfEachCrop());
        return 0;
    }
    case 0x0EB: { // HasShippedOneOfEachProduct
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.shipping_bin.HasShippedOneOfEachProduct());
        return 0;
    }
    case 0x0E6: { // AreAllFarmAnimalsAtMaxAffection
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->AllAnimalsHaveHighAffection());
        return 0;
    }
    case 0x0E7: { // HasShippedOneOfEachMineral
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.shipping_bin.HasShippedOneOfEachMineral());
        return 0;
    }
    case 0x0E8: { // HasCaughtEveryFishSpecies
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->fishing_records.HasCaughtEveryFishSpecies());
        return 0;
    }
    case 0x0E9: { // GetTotalFishCaught
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->fishing_records.GetTotalFishCaught());
        return 0;
    }
    case 0x0EA: { // HasObtainedMythicTool
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->HasObtainedMythicTool());
        return 0;
    }
    case 0x0EC: // GetMoney
        engine->stack.Push(engine->save->money_account.GetBalance());
        break;
    case 0x0ED: { // AddMoney
        i32 amount = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        AddMoneyToAccount(&save->money_account, static_cast<u32>(amount));
        return 0;
    }
    case 0x0EE: { // SubtractMoney
        i32 amount = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        SubtractMoneyFromAccount(&save->money_account, static_cast<u32>(amount));
        return 0;
    }
    case 0x11F: { // SelectMoonViewingPartner
        enum { NO_PARTNER = 100 };
        u32 partner = NO_PARTNER;
        if (engine->save->npcs.GetSpouseCharacterId() == 0) {
            u16 love[5];
            if (engine->save->npcs.popuri.GetRivalEventCount() <= 4)
                love[0] = engine->save->npcs.popuri.GetLove();
            else
                love[0] = 0;
            if (engine->save->npcs.mary.GetRivalEventCount() <= 4)
                love[1] = engine->save->npcs.mary.GetLove();
            else
                love[1] = 0;
            if (engine->save->npcs.karen.GetRivalEventCount() <= 4)
                love[2] = engine->save->npcs.karen.GetLove();
            else
                love[2] = 0;
            if (engine->save->npcs.elli.GetRivalEventCount() <= 4)
                love[3] = engine->save->npcs.elli.GetLove();
            else
                love[3] = 0;
            if (engine->save->npcs.ann.GetRivalEventCount() <= 4)
                love[4] = engine->save->npcs.ann.GetLove();
            else
                love[4] = 0;
            i32 best = -1;
            u32 highest_love = 30000;
            i32 candidate = 0;
            for (; candidate < 5; ++candidate) {
                if (love[candidate] > highest_love) {
                    best = candidate;
                    highest_love = love[candidate];
                } else if (love[candidate] == highest_love && (best == -1 || ((rand() >> 8) & 1) == 0)) {
                    best = candidate;
                }
            }
            switch (best) {
            case 0: partner = CHARACTER_POPURI; break;
            case 1: partner = CHARACTER_MARY; break;
            case 2: partner = CHARACTER_KAREN; break;
            case 3: partner = CHARACTER_ELLI; break;
            case 4: partner = CHARACTER_ANN; break;
            }
        } else {
            switch (engine->save->npcs.GetSpouseCharacterId()) {
            case CHARACTER_POPURI: partner = CHARACTER_POPURI; break;
            case CHARACTER_MARY: partner = CHARACTER_MARY; break;
            case CHARACTER_KAREN: partner = CHARACTER_KAREN; break;
            case CHARACTER_ELLI: partner = CHARACTER_ELLI; break;
            case CHARACTER_ANN: partner = CHARACTER_ANN; break;
            }
        }
        if (partner == NO_PARTNER)
            partner = CHARACTER_POPURI;
        switch (partner) {
        case CHARACTER_KAREN:
        default: engine->stack.Push(FESTIVAL_MOON_VIEWING_PARTNER_KAREN); break;
        case CHARACTER_ANN: engine->stack.Push(FESTIVAL_MOON_VIEWING_PARTNER_ANN); break;
        case CHARACTER_POPURI: engine->stack.Push(FESTIVAL_MOON_VIEWING_PARTNER_POPURI); break;
        case CHARACTER_MARY: engine->stack.Push(FESTIVAL_MOON_VIEWING_PARTNER_MARY); break;
        case CHARACTER_ELLI: engine->stack.Push(FESTIVAL_MOON_VIEWING_PARTNER_ELLI); break;
        }
        break;
    }
    case 0x120: { // GetCookingFestivalDishRating
        GameStateSaveImage const * save = engine->save;
        HeldItem const & held = save->farmer.held_item;
        u32 rating = FESTIVAL_COOKING_DISH_RATING_INELIGIBLE;
        if (IsHeldItemEmpty(&held))
            goto no_cooking_entry;
        switch (held.GetKind()) {
        default:
        no_cooking_entry:
            gCurrentGameSceneScriptController->cooking_festival_player_dish_id = ITEM_FOOD_NONE;
            break;
        case HeldItem::KIND_FOOD: {
            Food const & food = GetHeldFood(&held);
            u32 & entered_dish = gCurrentGameSceneScriptController->cooking_festival_player_dish_id;
            entered_dish = food.GetId();
            u32 category = save->event_state.cooking_festival_dish_category;
            bool eligible = false;
            switch (category) {
            case FESTIVAL_COOKING_DISH_CATEGORY_JUICE:
                switch (food.GetId()) {
                case ITEM_FOOD_GRAPE_JUICE:
                case ITEM_FOOD_FRUIT_JUICE:
                case ITEM_FOOD_VEGETABLE_JUICE:
                case ITEM_FOOD_MIXED_JUICE:
                case ITEM_FOOD_FRUIT_LATTE:
                case ITEM_FOOD_VEGETABLE_LATTE:
                case ITEM_FOOD_MIXED_LATTE:
                case ITEM_FOOD_STRAWBERRY_MILK:
                case ITEM_FOOD_TOMATO_JUICE:
                case ITEM_FOOD_PINEAPPLE_JUICE:
                case ITEM_FOOD_HOT_MILK:
                case ITEM_FOOD_RELAXATION_TEA:
                case ITEM_FOOD_FAILED_DRINK:
                    eligible = true;
                    break;
                }
                break;
            case FESTIVAL_COOKING_DISH_CATEGORY_DESSERT:
                switch (food.GetId()) {
                case ITEM_FOOD_PUMPKIN_PUDDING:
                case ITEM_FOOD_SWEET_POTATOES:
                case ITEM_FOOD_BAKED_SWEET_POTATO:
                case ITEM_FOOD_CHEESE_CAKE:
                case ITEM_FOOD_APPLE_PIE:
                case ITEM_FOOD_BAKED_APPLE:
                case ITEM_FOOD_COOKIES:
                case ITEM_FOOD_CHOCOLATE_COOKIES:
                case ITEM_FOOD_ICE_CREAM:
                case ITEM_FOOD_CAKE:
                case ITEM_FOOD_CHOCOLATE_CAKE:
                case ITEM_FOOD_PUDDING:
                case ITEM_FOOD_MOON_DUMPLINGS:
                case ITEM_FOOD_RICE_CAKE:
                case ITEM_FOOD_ROASTED_RICE_CAKE:
                case ITEM_FOOD_FAILED_DESSERT:
                case ITEM_FOOD_PANCAKES:
                case ITEM_FOOD_CANDIED_POTATO:
                    eligible = true;
                    break;
                }
                break;
            case FESTIVAL_COOKING_DISH_CATEGORY_BREAD:
                switch (food.GetId()) {
                case ITEM_FOOD_BREAD:
                case ITEM_FOOD_SANDWICH:
                case ITEM_FOOD_JAM_BUN:
                case ITEM_FOOD_DINNER_ROLL:
                case ITEM_FOOD_RAISIN_BREAD:
                case ITEM_FOOD_CURRY_BREAD:
                case ITEM_FOOD_TOAST:
                case ITEM_FOOD_FRENCH_TOAST:
                case ITEM_FOOD_FAILED_BREAD:
                    eligible = true;
                    break;
                }
                break;
            case FESTIVAL_COOKING_DISH_CATEGORY_NOODLES:
                switch (food.GetId()) {
                case ITEM_FOOD_NOODLES:
                case ITEM_FOOD_CURRY_NOODLES:
                case ITEM_FOOD_TEMPURA_NOODLES:
                case ITEM_FOOD_FRIED_NOODLES:
                case ITEM_FOOD_FAILED_NOODLES:
                    eligible = true;
                    break;
                }
                break;
            case FESTIVAL_COOKING_DISH_CATEGORY_RICE:
                switch (food.GetId()) {
                case ITEM_FOOD_RICE_BALL:
                case ITEM_FOOD_CURRY_RICE:
                case ITEM_FOOD_FRIED_RICE:
                case ITEM_FOOD_OMELET_RICE:
                case ITEM_FOOD_MUSHROOM_RICE:
                case ITEM_FOOD_BAMBOO_RICE:
                case ITEM_FOOD_TRUFFLE_RICE:
                case ITEM_FOOD_SUSHI:
                case ITEM_FOOD_CHIRASHI_SUSHI:
                case ITEM_FOOD_TOASTED_RICE_BALL:
                case ITEM_FOOD_TEMPURA_RICE:
                case ITEM_FOOD_EGG_OVER_RICE_OR_EGG_BOWL:
                case ITEM_FOOD_RICE_GRUEL:
                    eligible = true;
                    break;
                }
                break;
            }
            if (eligible) {
                i32 stamina = food.GetStaminaGain();
                i32 score = stamina - food.GetFatigueGain();
                if (score > gCookingFestivalDishCategoryRatingThresholds[category][0])
                    rating = FESTIVAL_COOKING_DISH_RATING_EXCELLENT;
                else if (score > gCookingFestivalDishCategoryRatingThresholds[category][1])
                    rating = FESTIVAL_COOKING_DISH_RATING_GREAT;
                else if (score > gCookingFestivalDishCategoryRatingThresholds[category][2])
                    rating = FESTIVAL_COOKING_DISH_RATING_GOOD;
                else if (score > gCookingFestivalDishCategoryRatingThresholds[category][3])
                    rating = FESTIVAL_COOKING_DISH_RATING_FAIR;
                else
                    rating = FESTIVAL_COOKING_DISH_RATING_POOR;
            } else {
                rating = FESTIVAL_COOKING_DISH_RATING_INELIGIBLE;
            }
        }
        }
        engine->stack.Push(rating);
        return 0;
    }
    case 0x121: { // SelectThomasStockingGift
        u32 roll = (rand() >> 4) & 0xFF;
        for (u32 i = 0; i < ARRAY_COUNT(gThomasStockingGiftSelectionWeights); ++i) {
            if (roll <= gThomasStockingGiftSelectionWeights[i]) {
                engine->stack.Push(i + THOMAS_STOCKING_GIFT_MYSTRILE);
                break;
            }
            roll -= gThomasStockingGiftSelectionWeights[i];
        }
        return 0;
    }
    case 0x122: { // GetRandomSpouseGiftArticleId
        u32 roll = (rand() >> 4) & 0xFF;
        u32 i = 0;
        SpouseGiftArticleWeightEntry const * gift = gSpouseGiftArticleSelectionEntries;
        for (; i < ARRAY_COUNT(gSpouseGiftArticleSelectionEntries); ++gift, ++i) {
            if (roll <= gift->weight) {
                engine->stack.Push(gift->article_id);
                break;
            }
            roll -= gift->weight;
        }
        return 0;
    }
    case 0x123: { // UnlockNextVanAlbum
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->npcs.van.UnlockNextAlbum());
        return 0;
    }
    case 0x124: { // AreAllVanAlbumsAvailable
        bool all_available = true;
        Van const & van = engine->save->npcs.van;
        for (u32 album = 0; album < 10; ++album) {
            if (!van.IsAlbumAvailable(album)) {
                all_available = false;
                break;
            }
        }
        engine->stack.Push(all_available);
        break;
    }
    case 0x0A3: { // OpenNameEntry
        i32 target_index = engine->stack.Top();
        engine->stack.Pop();
        i32 kind = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenNameEntry(static_cast<MaryNameEntryKind>(kind), static_cast<MaryNameEntryTargetIndex>(target_index));
        return 1;
    }
    case 0x0C6: { // HasGoldenLumberOnFarm
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.HasGoldenLumber());
        return 0;
    }
    case 0x125: { // SetPlayerNicknameForSpouse
        u32 id = engine->stack.Top();
        engine->stack.Pop();
        char const * nickname = ScriptCallText(*engine, id);
        if (strlen(nickname) > 1
            && ((static_cast<u8>(nickname[0]) << 8) + static_cast<u8>(nickname[1])) == GameSceneTextVariables::PLAYER)
            engine->save->farmer.SetSpouseNickname(engine->save->farmer.GetName());
        else
            engine->save->farmer.SetSpouseNickname(nickname);
        return 0;
    }
    case 0x0EF: { // EnableScriptedNpcControl
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->EnableScriptedNpcControl();
        return 0;
    }
    case 0x0F0: { // DisableScriptedNpcControl
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->DisableScriptedNpcControl();
        return 0;
    }
    case 0x0B3: { // LightFireplaceAtLocation
        i32 map_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->LightFireplaceAtLocation(static_cast<MaryMapId>(map_id));
        return 0;
    }
    case 0x0B4: { // IsFireplaceLitAtLocation
        i32 map_id = engine->stack.Top();
        engine->stack.Pop();
        switch (map_id) {
        default:
            engine->stack.Push(false);
            break;
        case MAP_FARMHOUSE:
            engine->stack.Push(engine->save->farm.farm_house.IsFireplaceLighted());
            return 0;
        case MAP_MOUNTAIN_COTTAGE:
            engine->stack.Push(engine->save->mountain_cottage_fireplace_lit);
            break;
        case MAP_TOWN_COTTAGE:
            engine->stack.Push(engine->save->town_cottage_fireplace_lit);
            break;
        }
        break;
    }
    case 0x0B5: { // SetVaseArticleId
        i32 article_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SetVaseArticleId(static_cast<MaryItemArticleId>(article_id));
        return 0;
    }
    case 0x0B6: { // GetVaseArticleId
        if (engine->save->farm.farm_house.GetVaseArticleId() == ITEM_ARTICLE_NONE) {
            engine->stack.Push(-1);
            return 0;
        }
        engine->stack.Push(engine->save->farm.farm_house.GetVaseArticleId());
        break;
    }
    case 0x0B9: { // BeginEggIncubation
        i32 incubator_index = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->BeginEggIncubation(static_cast<MaryChickenCoopIncubatorIndex>(incubator_index));
        return 0;
    }
    case 0x0BA: { // IsIncubatorOccupied
        i32 incubator_index = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.coop.IsIncubatorOccupied(static_cast<u32>(incubator_index)));
        return 0;
    }
    case 0x0F1: { // GetBlacksmithOrderId
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->npcs.saibara.GetOrder());
        return 0;
    }
    case 0x0F2: { // IsBlacksmithOrderReady
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->npcs.saibara.IsOrderComplete());
        return 0;
    }
    case 0x0F3: { // CollectBlacksmithOrder
        u32 order = engine->save->npcs.saibara.GetOrder();
        u32 tool = ITEM_TOOL_NONE;
        u32 article = ITEM_ARTICLE_NONE;
        switch (order) {
        case BLACKSMITH_ORDER_SICKLE_COPPER:
        case BLACKSMITH_ORDER_SICKLE_SILVER:
        case BLACKSMITH_ORDER_SICKLE_GOLD:
        case BLACKSMITH_ORDER_SICKLE_MYSTRILE:
        case BLACKSMITH_ORDER_SICKLE_MYTHIC:
            if (HasScriptTool(engine, ITEM_TOOL_SICKLE_IRON)) {
                switch (order) {
                case BLACKSMITH_ORDER_SICKLE_COPPER:
                default: tool = ITEM_TOOL_SICKLE_COPPER; break;
                case BLACKSMITH_ORDER_SICKLE_SILVER: tool = ITEM_TOOL_SICKLE_SILVER; break;
                case BLACKSMITH_ORDER_SICKLE_GOLD: tool = ITEM_TOOL_SICKLE_GOLD; break;
                case BLACKSMITH_ORDER_SICKLE_MYSTRILE: tool = ITEM_TOOL_SICKLE_MYSTRILE; break;
                case BLACKSMITH_ORDER_SICKLE_MYTHIC: tool = ITEM_TOOL_SICKLE_MYTHIC; break;
                }
            } else {
                ApplyPendingToolUpgrade(GetMutableFarmerToolLevel(engine->save->farmer, 1));
                tool = ITEM_TOOL_SICKLE_IRON;
            }
            break;
        case BLACKSMITH_ORDER_HOE_COPPER:
        case BLACKSMITH_ORDER_HOE_SILVER:
        case BLACKSMITH_ORDER_HOE_GOLD:
        case BLACKSMITH_ORDER_HOE_MYSTRILE:
        case BLACKSMITH_ORDER_HOE_MYTHIC:
            if (HasScriptTool(engine, ITEM_TOOL_HOE_IRON)) {
                switch (order) {
                case BLACKSMITH_ORDER_HOE_COPPER:
                default: tool = ITEM_TOOL_HOE_COPPER; break;
                case BLACKSMITH_ORDER_HOE_SILVER: tool = ITEM_TOOL_HOE_SILVER; break;
                case BLACKSMITH_ORDER_HOE_GOLD: tool = ITEM_TOOL_HOE_GOLD; break;
                case BLACKSMITH_ORDER_HOE_MYSTRILE: tool = ITEM_TOOL_HOE_MYSTRILE; break;
                case BLACKSMITH_ORDER_HOE_MYTHIC: tool = ITEM_TOOL_HOE_MYTHIC; break;
                }
            } else {
                ApplyPendingToolUpgrade(GetMutableFarmerToolLevel(engine->save->farmer, 0));
                tool = ITEM_TOOL_HOE_IRON;
            }
            break;
        case BLACKSMITH_ORDER_AXE_COPPER:
        case BLACKSMITH_ORDER_AXE_SILVER:
        case BLACKSMITH_ORDER_AXE_GOLD:
        case BLACKSMITH_ORDER_AXE_MYSTRILE:
        case BLACKSMITH_ORDER_AXE_MYTHIC:
            if (HasScriptTool(engine, ITEM_TOOL_AXE_IRON)) {
                switch (order) {
                case BLACKSMITH_ORDER_AXE_COPPER:
                default: tool = ITEM_TOOL_AXE_COPPER; break;
                case BLACKSMITH_ORDER_AXE_SILVER: tool = ITEM_TOOL_AXE_SILVER; break;
                case BLACKSMITH_ORDER_AXE_GOLD: tool = ITEM_TOOL_AXE_GOLD; break;
                case BLACKSMITH_ORDER_AXE_MYSTRILE: tool = ITEM_TOOL_AXE_MYSTRILE; break;
                case BLACKSMITH_ORDER_AXE_MYTHIC: tool = ITEM_TOOL_AXE_MYTHIC; break;
                }
            } else {
                ApplyPendingToolUpgrade(GetMutableFarmerToolLevel(engine->save->farmer, 2));
                tool = ITEM_TOOL_AXE_IRON;
            }
            break;
        case BLACKSMITH_ORDER_HAMMER_COPPER:
        case BLACKSMITH_ORDER_HAMMER_SILVER:
        case BLACKSMITH_ORDER_HAMMER_GOLD:
        case BLACKSMITH_ORDER_HAMMER_MYSTRILE:
        case BLACKSMITH_ORDER_HAMMER_MYTHIC:
            if (HasScriptTool(engine, ITEM_TOOL_HAMMER_IRON)) {
                switch (order) {
                case BLACKSMITH_ORDER_HAMMER_COPPER:
                default: tool = ITEM_TOOL_HAMMER_COPPER; break;
                case BLACKSMITH_ORDER_HAMMER_SILVER: tool = ITEM_TOOL_HAMMER_SILVER; break;
                case BLACKSMITH_ORDER_HAMMER_GOLD: tool = ITEM_TOOL_HAMMER_GOLD; break;
                case BLACKSMITH_ORDER_HAMMER_MYSTRILE: tool = ITEM_TOOL_HAMMER_MYSTRILE; break;
                case BLACKSMITH_ORDER_HAMMER_MYTHIC: tool = ITEM_TOOL_HAMMER_MYTHIC; break;
                }
            } else {
                ApplyPendingToolUpgrade(GetMutableFarmerToolLevel(engine->save->farmer, 3));
                tool = ITEM_TOOL_HAMMER_IRON;
            }
            break;
        case BLACKSMITH_ORDER_WATERING_CAN_COPPER:
        case BLACKSMITH_ORDER_WATERING_CAN_SILVER:
        case BLACKSMITH_ORDER_WATERING_CAN_GOLD:
        case BLACKSMITH_ORDER_WATERING_CAN_MYSTRILE:
        case BLACKSMITH_ORDER_WATERING_CAN_MYTHIC:
            if (HasScriptTool(engine, ITEM_TOOL_WATERING_CAN_IRON)) {
                switch (order) {
                case BLACKSMITH_ORDER_WATERING_CAN_COPPER:
                default: tool = ITEM_TOOL_WATERING_CAN_COPPER; break;
                case BLACKSMITH_ORDER_WATERING_CAN_SILVER: tool = ITEM_TOOL_WATERING_CAN_SILVER; break;
                case BLACKSMITH_ORDER_WATERING_CAN_GOLD: tool = ITEM_TOOL_WATERING_CAN_GOLD; break;
                case BLACKSMITH_ORDER_WATERING_CAN_MYSTRILE: tool = ITEM_TOOL_WATERING_CAN_MYSTRILE; break;
                case BLACKSMITH_ORDER_WATERING_CAN_MYTHIC: tool = ITEM_TOOL_WATERING_CAN_MYTHIC; break;
                }
            } else {
                ApplyPendingToolUpgrade(GetMutableFarmerToolLevel(engine->save->farmer, 4));
                tool = ITEM_TOOL_WATERING_CAN_IRON;
            }
            break;
        case BLACKSMITH_ORDER_FISHING_ROD_COPPER:
        case BLACKSMITH_ORDER_FISHING_ROD_SILVER:
        case BLACKSMITH_ORDER_FISHING_ROD_GOLD:
        case BLACKSMITH_ORDER_FISHING_ROD_MYSTRILE:
        case BLACKSMITH_ORDER_FISHING_ROD_MYTHIC:
            if (HasScriptTool(engine, ITEM_TOOL_FISHING_ROD_IRON)) {
                switch (order) {
                case BLACKSMITH_ORDER_FISHING_ROD_COPPER:
                default: tool = ITEM_TOOL_FISHING_ROD_COPPER; break;
                case BLACKSMITH_ORDER_FISHING_ROD_SILVER: tool = ITEM_TOOL_FISHING_ROD_SILVER; break;
                case BLACKSMITH_ORDER_FISHING_ROD_GOLD: tool = ITEM_TOOL_FISHING_ROD_GOLD; break;
                case BLACKSMITH_ORDER_FISHING_ROD_MYSTRILE: tool = ITEM_TOOL_FISHING_ROD_MYSTRILE; break;
                case BLACKSMITH_ORDER_FISHING_ROD_MYTHIC: tool = ITEM_TOOL_FISHING_ROD_MYTHIC; break;
                }
            } else {
                ApplyPendingToolUpgrade(GetMutableFarmerToolLevel(engine->save->farmer, 5));
                tool = ITEM_TOOL_FISHING_ROD_IRON;
            }
            break;
        case BLACKSMITH_ORDER_BRACELET: article = ITEM_ARTICLE_BRACELET; break;
        case BLACKSMITH_ORDER_NECKLACE: article = ITEM_ARTICLE_NECKLACE; break;
        case BLACKSMITH_ORDER_EARRINGS: article = ITEM_ARTICLE_EARRINGS; break;
        case BLACKSMITH_ORDER_BROOCH: article = ITEM_ARTICLE_BROOCH; break;
        case BLACKSMITH_ORDER_MAYONNAISE_MAKER:
        case BLACKSMITH_ORDER_CHEESE_MAKER:
        case BLACKSMITH_ORDER_YARN_MAKER:
            break;
        }
        u32 result = BLACKSMITH_COLLECTION_NO_SPACE;
        bool complete = false;
        if (tool != ITEM_TOOL_NONE) {
            ToolStack & held = engine->save->farmer.held_tool;
            if (held.IsEmpty()) {
                held = ToolStack(Tool(tool), 1);
                result = BLACKSMITH_COLLECTION_HELD;
                complete = true;
            } else if (held.GetTool().GetId() == tool && held.GetAmount() < 99) {
                held.AddAmount(1);
                result = BLACKSMITH_COLLECTION_HELD;
                complete = true;
            } else if (engine->save->farmer.rucksack.AddAmountOfTool(tool, 1) == 0) {
                result = BLACKSMITH_COLLECTION_RUCKSACK;
                complete = true;
            } else if (engine->save->farm.farm_house.tool_chest.AddAmountOf(tool, 1) == 0) {
                result = BLACKSMITH_COLLECTION_STORAGE;
                complete = true;
            }
            if (complete) {
                switch (order) {
                case BLACKSMITH_ORDER_SICKLE_MYTHIC:
                case BLACKSMITH_ORDER_HOE_MYTHIC:
                case BLACKSMITH_ORDER_AXE_MYTHIC:
                case BLACKSMITH_ORDER_HAMMER_MYTHIC:
                case BLACKSMITH_ORDER_WATERING_CAN_MYTHIC:
                case BLACKSMITH_ORDER_FISHING_ROD_MYTHIC:
                    engine->save->MarkMythicToolObtained();
                    break;
                }
            }
        } else if (article != ITEM_ARTICLE_NONE) {
            HeldItem & held = engine->save->farmer.held_item;
            if (IsHeldItemEmpty(&held)) {
                SetHeldArticle(&held, Article(article));
                result = BLACKSMITH_COLLECTION_HELD;
                complete = true;
            } else if (engine->save->farmer.rucksack.AddAmountOfArticle(article, 1) == 0) {
                result = BLACKSMITH_COLLECTION_RUCKSACK;
                complete = true;
            } else {
                Shelf * shelf = engine->save->farm.farm_house.GetShelf();
                if (shelf != nullptr && shelf->AddAmountOf(article, 1) == 0) {
                    result = BLACKSMITH_COLLECTION_STORAGE;
                    complete = true;
                }
            }
        } else {
            complete = true;
        }
        if (complete)
            engine->save->npcs.saibara.CollectOrder();
        engine->stack.Push(result);
        return 0;
    }
    case 0x0F4: { // SetGameTime
        i32 minute = engine->stack.Top();
        engine->stack.Pop();
        i32 hour = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr) {
            GameTime time(hour, minute);
            scene->SetGameTime(time);
        }
        return 0;
    }
    case 0x0F5: { // IsLetterWaiting
        i32 letter_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.farm_house.mailbox.IsLetterWaiting(static_cast<u32>(letter_id)));
        return 0;
    }
    case 0x0F6: { // HasReceivedLetter
        i32 letter_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.farm_house.mailbox.HasReceivedLetter(static_cast<u32>(letter_id)));
        return 0;
    }
    case 0x0F7: { // DeliverLetter
        i32 letter_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        save->farm.farm_house.mailbox.DeliverLetter(static_cast<u32>(letter_id));
        return 0;
    }
    case 0x0F8: { // MarkLetterRead
        i32 letter_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        save->farm.farm_house.mailbox.MarkLetterRead(static_cast<u32>(letter_id));
        return 0;
    }
    case 0x0F9: { // GetWaitingLetterCount
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.farm_house.mailbox.GetWaitingLetterCount());
        return 0;
    }
    case 0x0FA: { // GetSavedLetterCount
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.farm_house.mailbox.GetSavedLetterCount());
        return 0;
    }
    case 0x126: { // PlacePlayerAtFarmhouseBed
        if (engine->scene != nullptr) {
            u32 level = engine->save->farm.farm_house.GetUpgradeLevel();
            GameScene * scene = engine->scene;
            i32 x = gFarmHouseBedXPositions[level];
            scene->ChangeMap(MAP_FARMHOUSE, x, 112);
            engine->scene->SetEntityPosition(ENTITY_PLAYER, x, 112, FACING_LEFT);
        }
        return 0;
    }
    case 0x127: { // FlashScreenColor
        u32 blue = engine->stack.Top();
        engine->stack.Pop();
        u32 green = engine->stack.Top();
        engine->stack.Pop();
        u32 red = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->FlashScreenColor(RGB(red, green, blue));
        return 1;
    }
    case 0x05C: { // IsPlayerHoldingTool
        engine->stack.Push(engine->scene->IsPlayerHoldingTool());
        return 0;
    }
    case 0x134: { // GenerateMineFloorLayout
        i32 floor = engine->stack.Top();
        engine->stack.Pop();
        i32 mine = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            GenerateMineFloorLayout(engine->scene, mine, floor);
        return 0;
    }
    case 0x128: { // RebuildMapEntitiesForNewDay
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RebuildMapEntitiesForNewDay();
        return 0;
    }
    case 0x06F: { // CanReceiveTool
        i32 tool_id = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(CanStoreScriptTool(engine, static_cast<u32>(tool_id)));
        return 0;
    }
    case 0x070: { // CanReceiveFood
        i32 food_id = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(CanStoreScriptFood(engine, static_cast<u32>(food_id)));
        return 0;
    }
    case 0x071: { // CanReceiveArticle
        i32 article_id = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(CanStoreScriptArticle(engine, static_cast<u32>(article_id)));
        return 0;
    }
    case 0x05D: { // PlayerOwnsTool
        i32 tool_id = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(HasScriptTool(engine, static_cast<u32>(tool_id)));
        return 0;
    }
    case 0x05E: { // PlayerOwnsFood
        i32 food_id = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(HasScriptFood(engine, static_cast<u32>(food_id)));
        return 0;
    }
    case 0x05F: { // PlayerOwnsArticle
        i32 article_id = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(HasScriptArticle(engine, static_cast<u32>(article_id)));
        return 0;
    }
    case 0x12B: // EnableShootingStarShippingBonus
        engine->save->shooting_star_shipping_bonus = true;
        break;
    case 0x12C: { // GetAmountShipped
        i32 product_id = engine->stack.Top();
        engine->stack.Pop();
        if (engine->save->farm.shipping_bin.IsDisplayEnabled(product_id))
            engine->stack.Push(engine->save->farm.shipping_bin.GetAmountShipped(product_id));
        else
            engine->stack.Push(0);
        break;
    }
    case 0x115: { // GetCowCount
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.barn.CountCows());
        return 0;
    }
    case 0x116: { // GetSheepCount
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.barn.CountSheeps());
        return 0;
    }
    case 0x117: { // GetChickenCount
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.coop.CountChickens());
        return 0;
    }
    case 0x072: // GivePlayerBasket
        engine->save->farmer.MarkShippingBasketOwned();
        if (engine->scene != nullptr)
            engine->scene->GivePlayerBasket();
        return 1;
    case 0x073: { // PlayerHasBasket
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farmer.HasShippingBasket());
        return 0;
    }
    case 0x074: { // UpgradeRucksack
        GameStateSaveImage * const save = engine->save;
        save->farmer.rucksack.Upgrade();
        return 0;
    }
    case 0x075: { // GetRucksackUpgradeLevel
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farmer.rucksack.GetUpgradeLevel());
        return 0;
    }
    case 0x05B: { // ChangePlayerStaminaAndFatigue
        i32 fatigue_delta = engine->stack.Top();
        engine->stack.Pop();
        i32 stamina_delta = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ChangePlayerStaminaAndFatigue(static_cast<MaryStaminaDelta>(stamina_delta), static_cast<MaryFatigueDelta>(fatigue_delta));
        return 0;
    }
    case 0x0FE: { // RefreshAllNpcSchedules
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RefreshAllNpcSchedules();
        return 0;
    }
    case 0x0FF: { // DoesAnimalExist
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        i32 animal_kind = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(GetScriptAnimal(engine, static_cast<MaryAnimalKind>(animal_kind), animal_index) != nullptr);
        return 0;
    }
    case 0x100: { // CreateFarmHorse
        i32 y = engine->stack.Top();
        engine->stack.Pop();
        i32 x = engine->stack.Top();
        engine->stack.Pop();
        i32 map_id = engine->stack.Top();
        engine->stack.Pop();
        i32 age_stage = engine->stack.Top();
        engine->stack.Pop();
        i32 skip_creation = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->CreateFarmHorse(static_cast<MaryBool>(skip_creation), static_cast<MaryAnimalHorseAgeStage>(age_stage), static_cast<MaryMapId>(map_id), static_cast<MaryMapSpaceX>(x), static_cast<MaryMapSpaceY>(y));
        return 0;
    }
    case 0x101: { // RemoveFarmHorse
        i32 unused_value = engine->stack.Top();
        engine->stack.Pop();
        i32 skip_removal = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RemoveFarmHorse(static_cast<MaryBool>(skip_removal), unused_value);
        return 0;
    }
    case 0x102: { // GetAnimalName
        i32 index = engine->stack.Top();
        engine->stack.Pop();
        MaryAnimalKind kind = static_cast<MaryAnimalKind>(engine->stack.Top());
        engine->stack.Pop();
        u32 text_slot = engine->stack.Top();
        engine->stack.Pop();
        Animal * animal = GetScriptAnimal(engine, kind, index);
        if (animal != nullptr && engine->scene != nullptr)
            engine->scene->TextVariableSetString(text_slot, animal->GetName());
        break;
    }
    case 0x103: { // GetInteractingAnimalIndex
        i32 slot = 0;
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            slot = scene->GetInteractingAnimalIndex();
        engine->stack.Push(slot);
        return 0;
    }
    case 0x104: { // HasAnimalBeenTalkedTo
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        MaryAnimalKind animal_kind = static_cast<MaryAnimalKind>(engine->stack.Top());
        engine->stack.Pop();
        Animal * animal = GetScriptAnimal(engine, animal_kind, animal_index);
        if (animal != nullptr)
            engine->stack.Push(animal->HasBeenTalkedTo());
        else
            engine->stack.Push(0);
        break;
    }
    case 0x105: { // SetAnimalTalkedTo
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        MaryAnimalKind animal_kind = static_cast<MaryAnimalKind>(engine->stack.Top());
        engine->stack.Pop();
        Animal * animal = GetScriptAnimal(engine, animal_kind, animal_index);
        if (animal != nullptr)
            animal->SetTalkedTo();
        break;
    }
    case 0x10B: { // GetAnimalAge
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        MaryAnimalKind animal_kind = static_cast<MaryAnimalKind>(engine->stack.Top());
        engine->stack.Pop();
        Animal * animal = GetScriptAnimal(engine, animal_kind, animal_index);
        if (animal != nullptr)
            engine->stack.Push(animal->GetAge());
        else
            engine->stack.Push(0);
        break;
    }
    case 0x106: { // AddAnimalAffection
        i32 amount = engine->stack.Top();
        engine->stack.Pop();
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        MaryAnimalKind animal_kind = static_cast<MaryAnimalKind>(engine->stack.Top());
        engine->stack.Pop();
        Animal * animal = GetScriptAnimal(engine, animal_kind, animal_index);
        if (animal != nullptr)
            animal->AddAffection(amount);
        break;
    }
    case 0x107: { // IsAnimalUnhappy
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        MaryAnimalKind animal_kind = static_cast<MaryAnimalKind>(engine->stack.Top());
        engine->stack.Pop();
        Livestock * animal = static_cast<Livestock *>(GetScriptAnimal(engine, animal_kind, animal_index));
        if (animal != nullptr)
            engine->stack.Push(animal->IsUnhappy());
        else
            engine->stack.Push(0);
        break;
    }
    case 0x108: { // IsAnimalSick
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        MaryAnimalKind animal_kind = static_cast<MaryAnimalKind>(engine->stack.Top());
        engine->stack.Pop();
        Livestock * animal = static_cast<Livestock *>(GetScriptAnimal(engine, animal_kind, animal_index));
        if (animal != nullptr)
            engine->stack.Push(animal->IsSick());
        else
            engine->stack.Push(0);
        break;
    }
    case 0x109: { // IsAnimalPregnant
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        MaryAnimalKind animal_kind = static_cast<MaryAnimalKind>(engine->stack.Top());
        engine->stack.Pop();
        BarnAnimal * animal = static_cast<BarnAnimal *>(GetScriptAnimal(engine, animal_kind, animal_index));
        if (animal != nullptr)
            engine->stack.Push(animal->IsPregnant());
        else
            engine->stack.Push(0);
        break;
    }
    case 0x10A: { // GetAnimalHealthyPregnancyDays
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        MaryAnimalKind animal_kind = static_cast<MaryAnimalKind>(engine->stack.Top());
        engine->stack.Pop();
        BarnAnimal * animal = static_cast<BarnAnimal *>(GetScriptAnimal(engine, animal_kind, animal_index));
        if (animal != nullptr)
            engine->stack.Push(animal->GetDaysPregnantHealthy());
        else
            engine->stack.Push(0);
        break;
    }
    case 0x10C: { // GetAnimalAffection
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        MaryAnimalKind animal_kind = static_cast<MaryAnimalKind>(engine->stack.Top());
        engine->stack.Pop();
        Animal * animal = GetScriptAnimal(engine, animal_kind, animal_index);
        i32 result = 0;
        if (animal != nullptr)
            result = animal->GetAffection();
        engine->stack.Push(result);
        break;
    }
    case 0x10D: { // GetAnimalGrowthStage
        u32 slot = engine->stack.Top();
        engine->stack.Pop();
        u32 kind = engine->stack.Top();
        engine->stack.Pop();
        u32 stage = 0;
        switch (kind) {
        case ANIMAL_KIND_HORSE: {
            Horse const * horse = engine->save->farm.GetHorse();
            if (horse != nullptr)
                stage = horse->GetGrowthStage();
            break;
        }
        case ANIMAL_KIND_DOG:
            stage = engine->save->dog.GetGrowthStage();
            break;
        case ANIMAL_KIND_COW: {
            Cow const * cow = engine->save->farm.barn.GetCow(slot);
            if (cow != nullptr)
                stage = cow->GetGrowthStage();
            break;
        }
        case ANIMAL_KIND_SHEEP: {
            Sheep const * sheep = engine->save->farm.barn.GetSheep(slot);
            if (sheep != nullptr)
                stage = sheep->GetGrowthStage();
            break;
        }
        case ANIMAL_KIND_CHICKEN: {
            Chicken const * chicken = engine->save->farm.coop.GetChicken(slot);
            if (chicken != nullptr)
                stage = chicken->GetGrowthStage();
            break;
        }
        }
        engine->stack.Push(stage);
        return 0;
    }
    case 0x10E: { // IsSheepSheared
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        Sheep * animal = static_cast<Sheep *>(GetScriptAnimal(engine, ANIMAL_KIND_SHEEP, animal_index));
        if (animal != nullptr)
            engine->stack.Push(animal->IsSheared());
        else
            engine->stack.Push(0);
        break;
    }
    case 0x118: { // SetContestAnimal
        i32 animal_index = engine->stack.Top();
        engine->stack.Pop();
        i32 animal_kind = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SetContestAnimal(static_cast<MaryAnimalKind>(animal_kind), static_cast<MaryAnimalSlotIndex>(animal_index));
        return 0;
    }
    case 0x119: { // ClearContestAnimal
        i32 animal_kind = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ClearContestAnimal(static_cast<MaryAnimalKind>(animal_kind));
        return 0;
    }
    case 0x11A: { // GetContestAnimalIndex
        i32 animal_kind = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            engine->stack.Push(scene->GetContestAnimalIndex(static_cast<MaryAnimalKind>(animal_kind)));
        else
            engine->stack.Push(0);
        break;
    }
    case 0x10F: { // CountAnimalsByLifeState
        u32 state = engine->stack.Top();
        engine->stack.Pop();
        u32 kind = engine->stack.Top();
        engine->stack.Pop();
        u32 count = 0;
        switch (kind) {
        case ANIMAL_KIND_COW:
            for (u32 slot = 0; slot < engine->save->farm.barn.GetCapacity(); ++slot) {
                Cow const * cow = engine->save->farm.barn.GetCow(slot);
                if (cow != nullptr && cow->GetLifeState() == state)
                    ++count;
            }
            break;
        case ANIMAL_KIND_SHEEP:
            for (u32 slot = 0; slot < engine->save->farm.barn.GetCapacity(); ++slot) {
                Sheep const * sheep = engine->save->farm.barn.GetSheep(slot);
                if (sheep != nullptr && sheep->GetLifeState() == state)
                    ++count;
            }
            break;
        case ANIMAL_KIND_CHICKEN:
            for (u32 slot = 0; slot < engine->save->farm.coop.GetCapacity(); ++slot) {
                Chicken const * chicken = engine->save->farm.coop.GetChicken(slot);
                if (chicken != nullptr && chicken->GetLifeState() == state)
                    ++count;
            }
            break;
        case ANIMAL_KIND_HORSE:
        case ANIMAL_KIND_DOG:
            break;
        }
        engine->stack.Push(count);
        return 0;
    }
    case 0x110: // ShowLivestockNeglectDeathSummary
        if (engine->scene != nullptr)
            ShowLivestockNeglectDeathSummary(engine->scene);
        return 1;
    case 0x111: // RemoveLivestockDeadFromNeglect
        if (engine->scene != nullptr)
            RemoveLivestockDeadFromNeglect(engine->scene);
        return 0;
    case 0x112: // ShowNaturalLivestockDeathSummary
        if (engine->scene != nullptr)
            ShowNaturalLivestockDeathSummary(engine->scene);
        return 1;
    case 0x113: // RemoveNaturallyDeadLivestock
        if (engine->scene != nullptr)
            RemoveNaturallyDeadLivestock(engine->scene);
        return 0;
    case 0x061: { // ObtainPowerBerry
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ObtainPowerBerry();
        return 1;
    }
    case 0x062: { // ObtainMysticBerry
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ObtainMysticBerry();
        return 1;
    }
    case 0x063: { // IsPlayerRidingHorse
        i32 result = 0;
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            result = scene->IsPlayerRidingHorse();
        engine->stack.Push(result);
        break;
    }
    case 0x06C: { // GetPresentedItemKind
        i32 result = 0;
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            result = scene->GetPresentedItemKind();
        engine->stack.Push(result);
        break;
    }
    case 0x06D: { // GetPresentedItemId
        i32 result = 0;
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            result = scene->GetPresentedItemId();
        engine->stack.Push(result);
        break;
    }
    case 0x06E: { // IsPresentedItemGiftWrapped
        i32 result = 0;
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            result = scene->IsPresentedItemGiftWrapped();
        engine->stack.Push(result);
        break;
    }
    case 0x0BB: { // GetIncubatorCapacity
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.coop.GetIncubatorCapacity());
        return 0;
    }
    case 0x0BC: { // IsEggReadyToHatch
        u32 incubator_index = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(engine->save->farm.coop.ShouldHatch(incubator_index));
        break;
    }
    case 0x0BD: { // AttemptEggHatch
        u32 incubator_index = engine->stack.Top();
        engine->stack.Pop();
        i32 slot = engine->save->farm.coop.AttemptHatch(incubator_index);
        engine->stack.Push(slot);
        if (engine->scene != nullptr)
            engine->scene->RefreshEntity(static_cast<MaryEntityId>(ENTITY_ANIMAL_CHICKEN_SLOT_1 + slot));
        return 0;
    }
    case 0x0C1: { // GetPregnancyStallCapacity
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.barn.GetPregnancyStallCapacity());
        return 0;
    }
    case 0x0C2: { // IsBarnAnimalReadyToGiveBirth
        i32 pregnancy_stall_index = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->farm.barn.IsReadyToGiveBirth(static_cast<u32>(pregnancy_stall_index)));
        return 0;
    }
    case 0x0C3: { // AttemptBarnAnimalBirth
        u32 stall_index = engine->stack.Top();
        engine->stack.Pop();
        i32 slot = engine->save->farm.barn.AttemptBirth(stall_index);
        engine->stack.Push(slot);
        if (engine->scene != nullptr)
            engine->scene->RefreshEntity(static_cast<MaryEntityId>(ENTITY_BARN_ANIMAL_SLOT_1 + slot));
        return 0;
    }
    case 0x114: { // IsCowAtBarnSlot
        u32 barn_slot = engine->stack.Top();
        engine->stack.Pop();
        if (engine->save->farm.barn.GetCow(barn_slot) != nullptr) {
            engine->stack.Push(TRUE);
            return 0;
        }
        if (engine->save->farm.barn.GetSheep(barn_slot) != nullptr)
            engine->stack.Push(FALSE);
        else
            engine->stack.Push(0);
        break;
    }
    case 0x12D: { // CreatePlayerChildEntity
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->CreatePlayerChildEntity();
        return 0;
    }
    case 0x135: // DescendMineFloor
        if (engine->scene != nullptr)
            DescendMineFloor(engine->scene);
        return 0;
    case 0x11B: { // SetTextVariableToCaughtFishName
        u32 text_slot = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->TextVariableSetString(text_slot, scene->GetCaughtFish()->name);
        break;
    }
    case 0x11C: { // GetCaughtFishSize
        i32 result = 0;
        if (GameScene * scene = engine->scene)
            result = scene->GetCaughtFish()->size;
        engine->stack.Push(result);
        break;
    }
    case 0x11D: { // IsCaughtFishMaximumSize
        i32 result = 0;
        if (GameScene * scene = engine->scene)
            result = scene->GetCaughtFish()->new_size_record;
        engine->stack.Push(result);
        break;
    }
    case 0x11E: { // IsCaughtFishKing
        i32 result = 0;
        if (GameScene * scene = engine->scene)
            result = scene->GetCaughtFish()->king_fish;
        engine->stack.Push(result);
        break;
    }
    case 0x0FB: { // ShowTelevisionMessage
        i32 message = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TalkTelevisionMessage(ScriptCallText(*engine, message));
        return 1;
    }
    case 0x0C4: { // BuildMountainCottage
        GameStateSaveImage * const save = engine->save;
        save->MarkMountainCottageOwned();
        return 0;
    }
    case 0x0C5: { // BuildSeasideCottage
        GameStateSaveImage * const save = engine->save;
        save->MarkSeasideCottageOwned();
        return 0;
    }
    case 0x0C7: { // OpenDoor
        i32 door_index = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->OpenDoor(static_cast<MaryDoorIndex>(door_index));
        return 0;
    }
    case 0x0C8: { // CloseDoor
        i32 door_index = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->CloseDoor(static_cast<MaryDoorIndex>(door_index));
        return 0;
    }
    case 0x136: { // IsToolCursed
        i32 tool_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->cursed_tools.IsCursed(static_cast<u32>(tool_id)));
        return 0;
    }
    case 0x137: { // AdvanceCursedToolLiftProgress
        i32 tool_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->cursed_tools.AdvanceEquippedDays(static_cast<u32>(tool_id)));
        return 0;
    }
    case 0x138: { // AttemptChurchCursedToolRemoval
        i32 tool_id = engine->stack.Top();
        engine->stack.Pop();
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->cursed_tools.AttemptChurchRemoval(static_cast<u32>(tool_id)));
        return 0;
    }
    case 0x12F: { // CreateNewYearSunriseEffect
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->CreateNewYearSunriseEffect();
        return 0;
    }
    case 0x130: { // PlayNewYearSunriseEffect
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->PlayNewYearSunriseEffect();
        return 1;
    }
    case 0x131: { // DestroyNewYearSunriseEffect
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->DestroyNewYearSunriseEffect();
        return 0;
    }
    case 0x132: { // PlayStarSparkleEffect
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->PlayStarSparkleEffect();
        return 1;
    }
    case 0x064: { // EnterHotSpringBathingState
        if (engine->scene != nullptr)
            engine->scene->EnterHotSpringBathingState();
        return 2;
    }
    case 0x065: { // ExitHotSpringBathingState
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ExitHotSpringBathingState();
        return 0;
    }
    case 0x066: { // PreservePlayerLocationForNextDay
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->PreservePlayerLocationForNextDay();
        return 0;
    }
    case 0x067: { // ClearPreservedPlayerLocation
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ClearPreservedPlayerLocation();
        return 0;
    }
    case 0x068: { // GetPreservedPlayerMapId
        i32 result = MAP_FARMHOUSE;
        if (GameScene * scene = engine->scene)
            result = scene->GetPreservedPlayerMapId();
        engine->stack.Push(result);
        break;
    }
    case 0x069: { // EatRandomMeal
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->EatRandomMeal();
        return 1;
    }
    case 0x06A: { // PreparePlayerForScriptedAnimation
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->PreparePlayerForScriptedAnimation();
        return 0;
    }
    case 0x06B: { // RestorePlayerAfterScriptedAnimation
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RestorePlayerAfterScriptedAnimation();
        return 1;
    }
    case 0x139: { // CreateEventIcon
        i32 icon_id = engine->stack.Top();
        engine->stack.Pop();
        i32 layer = engine->stack.Top();
        engine->stack.Pop();
        i32 y = engine->stack.Top();
        engine->stack.Pop();
        i32 x = engine->stack.Top();
        engine->stack.Pop();
        i32 slot = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->CreateEventIcon(static_cast<MaryEventIconSlot>(slot), static_cast<MaryMapSpaceX>(x), static_cast<MaryMapSpaceY>(y), static_cast<MaryEventIconLayer>(layer), static_cast<MaryEventIconId>(static_cast<u16>(icon_id)));
        return 0;
    }
    case 0x13A: { // RemoveEventIcon
        i32 slot = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RemoveEventIcon(static_cast<MaryEventIconSlot>(slot));
        return 0;
    }
    case 0x13D: { // GetToolIconId
        u32 id = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(Tool(id).GetIconId());
        return 0;
    }
    case 0x13B: { // GetFoodIconId
        u32 id = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(Food(id).GetIconId());
        return 0;
    }
    case 0x13C: { // GetArticleIconId
        u32 id = engine->stack.Top();
        engine->stack.Pop();
        engine->stack.Push(Article(id).GetIconId());
        return 0;
    }
    case 0x076: { // SetPlayerActorUpdateSuspended
        i32 suspended = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->SetPlayerActorUpdateSuspended(suspended != 0 ? TRUE : FALSE);
        return 0;
    }
    case 0x060: { // RemoveAllOwnedArticles
        u32 article_id = engine->stack.Top();
        engine->stack.Pop();
        HeldItem & held = engine->save->farmer.held_item;
        if (!IsHeldItemEmpty(&held) && held.GetKind() == HeldItem::KIND_ARTICLE
            && held.GetArticle().GetId() == article_id)
            ClearHeldItem(&held);

        Rucksack & rucksack = engine->save->farmer.rucksack;
        for (u32 slot = 0; slot < rucksack.GetSize(); ++slot) {
            RucksackItem & item = rucksack.GetItemAt(slot);
            if (!item.IsEmpty() && item.GetKind() == RucksackItem::KIND_ARTICLE
                && item.GetArticle().GetId() == article_id)
                item = RucksackItem();
        }

        if (engine->save->farm.farm_house.GetShelf() != nullptr) {
            Shelf & shelf = *engine->save->farm.farm_house.GetShelf();
            for (u32 slot = 0; slot < Shelf::CAPACITY; ++slot) {
                ArticleStack & item = *shelf.GetArticleStackAt(slot);
                if (!item.IsEmpty() && item.GetArticle().GetId() == article_id)
                    item = ArticleStack();
            }
        }
        return 0;
    }
    case 0x12A: { // AddAffectionToAllFarmAnimals
        i32 amount = engine->stack.Top();
        engine->stack.Pop();
        engine->save->dog.AddAffection(amount);
        if (engine->save->farm.GetHorse() != nullptr)
            engine->save->farm.GetHorse()->AddAffection(amount);

        Coop & coop = engine->save->farm.coop;
        for (u32 slot = 0; slot < coop.GetCapacity(); ++slot) {
            Chicken * chicken = coop.GetChicken(slot);
            if (chicken != nullptr)
                chicken->AddAffection(amount);
        }
        Barn & barn = engine->save->farm.barn;
        for (u32 slot = 0; slot < barn.GetCapacity(); ++slot) {
            BarnAnimal * animal = barn.GetBarnAnimal(slot);
            if (animal != nullptr)
                animal->AddAffection(amount);
        }
        return 0;
    }
    case 0x129: { // CureAllSickLivestock
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->CureAllSickLivestock();
        return 0;
    }
    case 0x12E: { // RelocateEntityToMap
        i32 y = engine->stack.Top();
        engine->stack.Pop();
        i32 x = engine->stack.Top();
        engine->stack.Pop();
        i32 map_id = engine->stack.Top();
        engine->stack.Pop();
        i32 entity_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->RelocateEntityToMap(entity_id, static_cast<u32>(map_id), x, y, static_cast<u32>(0));
        return 0;
    }
    case 0x05A: { // ShowPlayerHoldingTool
        i32 tool_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->ShowPlayerHoldingTool(static_cast<MaryItemToolId>(tool_id));
        return 1;
    }
    case 0x01D: { // FadeOutBGM
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->FadeOutBackgroundMusic();
        return 0;
    }
    case 0x133: { // GetKnownRecipeCount
        GameStateSaveImage * const save = engine->save;
        engine->stack.Push(save->cooking_recipes.CountLearnedRecipes());
        return 0;
    }
    case 0x142: { // BeginHoldingActorGraphic
        i32 animation_id = engine->stack.Top();
        engine->stack.Pop();
        GameScene * const scene = engine->scene;
        if (scene != nullptr)
            scene->BeginHoldingActorGraphic(static_cast<MaryAnimationId>(static_cast<u16>(animation_id)));
        return 1;
    }
    case 0x145: // GetEventContextValue
        engine->stack.Push(engine->event_context);
        return 0;
    case 0x144: { // SetTextVariableToProductName
        u32 product_id = engine->stack.Top();
        engine->stack.Pop();
        u32 text_slot = engine->stack.Top();
        engine->stack.Pop();
        if (engine->scene != nullptr)
            engine->scene->TextVariableSetString(text_slot, Product(product_id).GetName());
        return 0;
    }
    case 0x13E: // NoOpTutorialFieldTile
    case 0x13F: // NoOpTutorialFieldObject
    case 0x140: // NoOpTutorialEggDefinition
    case 0x141: // NoOpTutorialEggSelection
    case 0x143: // NoOpAnimalEventEntityInitialization
        break;
    }
    return 0;
}

#include "wedding_date.hh"

extern "C" u32 GetScriptDaysSinceFinalRomanceEvent(ScriptEngine * engine, u32 character_id, bool rival)
{
    Bachelorette * candidate = engine->save->npcs.GetBachelorette(character_id);
    if (candidate == nullptr)
        return 0;
    if (!rival)
    {
        if (candidate->GetPlayerEventCount() == 5)
            return candidate->GetDaysSincePlayerEvent_bugged();
    }
    else if (candidate->GetRivalEventCount() == 4)
        return candidate->GetDaysSinceRivalEvent();
    return 0;
}

extern "C" u32 GetScriptRomanceEventProgress(ScriptEngine * engine, u16 event_id,
    u32 character_id, u32 required_count, bool rival)
{
    if (engine->save->event_state.IsActiveRomanceEvent(event_id))
        return 1;
    Bachelorette * candidate = engine->save->npcs.GetBachelorette(character_id);
    if (candidate == nullptr)
        return 0;
    u32 count = !rival ? candidate->GetPlayerEventCount() : candidate->GetRivalEventCount();
    if (count >= required_count)
        return 2;
    return 0;
}

static inline void AdvanceWeddingYear(EncodedGameYear & year)
{
    u32 next = year.digits.remainder + 1;
    if (next > 6) {
        next = 0;
        u32 quotient = year.encoded >> 3;
        if (quotient <= 28)
            year.digits.quotient = quotient + 1;
    }
    year.digits.remainder = next;
}

static inline bool ConflictsWithWeddingDate(GameDate const & date,
    GameDate const & candidate_birthday, GameDate const & player_birthday)
{
    return date == candidate_birthday || date == player_birthday || IsWeddingDateUnavailable(date);
}

extern "C" void UpdateScriptRomanceEvent(ScriptEngine * engine, u16 event_id,
    MaryCharacterId character_id, i32 mode, u32 required_count, bool rival)
{
    GameStateSaveImage * save = engine->save;
    GameEventState * events = &save->event_state;
    Bachelorette * candidate = save->npcs.GetBachelorette(character_id);
    if (candidate == nullptr)
        return;
    switch (mode) {
    case 0:
        if (events->IsActiveRomanceEvent(event_id))
            events->ClearActiveRomanceEvent(event_id);
        break;
    case 1: {
        u32 count = !rival ? candidate->GetPlayerEventCount() : candidate->GetRivalEventCount();
        if (count < required_count)
            events->SetActiveRomanceEvent(event_id);
        break;
    }
    case 2:
        while ((!rival ? candidate->GetPlayerEventCount() : candidate->GetRivalEventCount()) < required_count) {
            if (!rival)
                candidate->PlayerEventUpdate();
            else
                candidate->RivalEventUpdate();
        }
        if (events->IsActiveRomanceEvent(event_id))
            events->ClearActiveRomanceEvent(event_id);
        if (!rival && candidate->GetPlayerEventCount() == 5) {
            GameCalendar const & calendar = engine->save->clock.calendar;
#if defined(BUGFIX) || defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            EncodedGameYear year = calendar.year;
            GameDate date = calendar.date + 7;
            if (date.GetSeason() == SEASON_SPRING && date.GetDay() + 1 <= 7)
                AdvanceWeddingYear(year);
            GameDate player_birthday = engine->save->farmer.GetBirthday();
            GameDate candidate_birthday = engine->save->npcs.GetCharacterBirthday(character_id, player_birthday);
            GameDate const first_day(SEASON_SPRING, 0);
            while (ConflictsWithWeddingDate(date, candidate_birthday, player_birthday)) {
                if (++date == first_day)
                    AdvanceWeddingYear(year);
            }
#elif defined(REGION_JP)
            GameDate date = calendar.date + 7;
            EncodedGameYear year = calendar.year;
            if (calendar.date.GetSeason() == SEASON_WINTER && date.GetSeason() == SEASON_SPRING)
                AdvanceWeddingYear(year);
            // The original check looks up the spouse and advances only once per birthday.
            NpcCollection * npcs = &engine->save->npcs;
            u32 spouse = npcs->GetSpouseCharacterId();
            if (spouse != 0) {
                GameDate player_birthday = engine->save->farmer.GetBirthday();
                if (date == npcs->GetCharacterBirthday(spouse, player_birthday)) {
                    Season previous = date.GetSeason();
                    Season next = (++date).GetSeason();
                    if (previous == SEASON_WINTER && next == SEASON_SPRING)
                        AdvanceWeddingYear(year);
                }
            }
            if (date == engine->save->farmer.GetBirthday()) {
                Season previous = date.GetSeason();
                Season next = (++date).GetSeason();
                if (previous == SEASON_WINTER && next == SEASON_SPRING)
                    AdvanceWeddingYear(year);
            }
            if (IsWeddingDateUnavailable(date)) {
                Season previous = date.GetSeason();
                Season next = (++date).GetSeason();
                if (previous == SEASON_WINTER && next == SEASON_SPRING)
                    AdvanceWeddingYear(year);
            }
            if (IsWeddingDateUnavailable(date)) {
                Season previous = date.GetSeason();
                Season next = (++date).GetSeason();
                if (previous == SEASON_WINTER && next == SEASON_SPRING)
                    AdvanceWeddingYear(year);
            }
#endif
            engine->save->npcs.SetWeddingDate(WeddingDate(year, date));
        }
        break;
    }
}


int ScriptEngine::VarGet(u32 variable_id)
{
    ScriptEngine * const engine = this;
    switch (variable_id) {
    case VAR_YEAR: {
        GameCalendar const & calendar = engine->save->clock.calendar;
        return min_ref_inl<u32>(200, calendar.GetYear());
    }
    case VAR_SEASON:
        return engine->save->clock.calendar.date.GetSeason();
    case VAR_DAY:
        return engine->save->clock.calendar.date.GetDay() + 1;
    case VAR_HOUR:
        return static_cast<u8>(engine->save->clock.calendar.time.clock_hour);
    case VAR_MINUTE:
        return engine->save->clock.calendar.time.clock_minute;
    case VAR_DAY_OF_WEEK:
        return engine->save->clock.calendar.GetWeekday().value;
    case VAR_WEATHER_TODAY:
        return engine->save->clock.weather_today;
    case VAR_WEATHER_TOMORROW:
        return engine->save->clock.weather_tomorrow;
    case VAR_PLAYER_BIRTHDAY_SEASON:
        return engine->save->farmer.GetBirthday().GetSeason();
    case VAR_PLAYER_BIRTHDAY_DAY:
        return engine->save->farmer.GetBirthday().GetDay() + 1;
    case VAR_PLAYER_STAMINA:
        return GetFarmerStamina(engine->save->farmer);
    case VAR_PLAYER_MAX_STAMINA:
        return GetFarmerMaxStamina(engine->save->farmer);
    case VAR_PLAYER_FATIGUE:
        return GetFarmerFatigue(engine->save->farmer);
    case VAR_HAS_MYSTIC_BERRY:
        return HasFarmerMysticBerry(engine->save->farmer);
    case VAR_STORED_LUMBER:
        return engine->save->farm.GetStoredLumberCount();
    case VAR_BARN_STORED_FODDER:
        return engine->save->farm.barn.GetStoredBushelCount();
    case VAR_COOP_STORED_CHICKEN_FEED:
        return engine->save->farm.coop.GetStoredBushelCount();
    case VAR_BEEHIVE_HONEY_AVAILABLE:
        return engine->save->farm.HasBeehiveHoney();
    case VAR_FARMHOUSE_UPGRADE_LEVEL:
        return engine->save->farm.farm_house.GetUpgradeLevel();
    case VAR_COOP_UPGRADE_LEVEL:
        return engine->save->farm.coop.GetUpgradeLevel();
    case VAR_BARN_UPGRADE_LEVEL:
        return engine->save->farm.barn.GetUpgradeLevel();
    case VAR_HAS_MOUNTAIN_COTTAGE:
        return engine->save->HasMountainCottage();
    case VAR_HAS_TOWN_COTTAGE:
        return engine->save->HasTownCottage();
    case VAR_HAS_SEASIDE_COTTAGE:
        return engine->save->HasSeasideCottage();
    case VAR_HAS_BATHROOM:
        return engine->save->farm.farm_house.HasBathroom();
    case VAR_HAS_REFRIGERATOR:
        return engine->save->farm.farm_house.GetFridge() != nullptr;
    case VAR_HAS_SHELF:
        return engine->save->farm.farm_house.GetShelf() != nullptr;
    case VAR_HAS_CARPET:
        return engine->save->farm.farm_house.HasCarpet();
    case VAR_HAS_LARGE_BED:
        return engine->save->farm.farm_house.HasLargeBed();
    case VAR_HAS_MIRROR:
        return engine->save->farm.farm_house.HasMirror();
    case VAR_HAS_CLOCK:
        return engine->save->farm.farm_house.HasClock();
    case VAR_HAS_VASE:
        return engine->save->farm.farm_house.HasVase();
    case VAR_HAS_RECORD_PLAYER:
        return engine->save->farm.farm_house.GetRecordPlayer() != nullptr;
    case VAR_HAS_KITCHEN:
        return engine->save->farm.farm_house.HasKitchen();
    case VAR_HAS_KITCHEN_KNIFE:
        return engine->save->farm.farm_house.HasKitchenKnife();
    case VAR_HAS_KITCHEN_FRYING_PAN:
        return engine->save->farm.farm_house.HasKitchenFryingPan();
    case VAR_HAS_KITCHEN_POT:
        return engine->save->farm.farm_house.HasKitchenPot();
    case VAR_HAS_KITCHEN_MIXER:
        return engine->save->farm.farm_house.HasKitchenMixer();
    case VAR_HAS_KITCHEN_WHISK:
        return engine->save->farm.farm_house.HasKitchenWhisk();
    case VAR_HAS_KITCHEN_ROLLING_PIN:
        return engine->save->farm.farm_house.HasKitchenRollingPin();
    case VAR_HAS_KITCHEN_OVEN:
        return engine->save->farm.farm_house.HasKitchenOven();
    case VAR_HAS_KITCHEN_SEASONING_SET:
        return engine->save->farm.farm_house.HasKitchenSeasoningSet();
    case VAR_HAS_STOCKING:
        return engine->save->farm.farm_house.HasStocking();
    case VAR_RUCKSACK_UPGRADE_LEVEL:
        return engine->save->farmer.rucksack.GetUpgradeLevel();
    case VAR_DOG_GROWTH_STAGE:
        return engine->save->dog.GetGrowthStage();
    case VAR_DOG_AFFECTION:
        return engine->save->dog.GetAffection();
    case VAR_PLAYER_STEP_COUNT:
        return engine->save->farmer.GetStepCount();
    case VAR_STOCKING_ARTICLE_ID:
        return engine->save->farm.farm_house.GetStockingArticleId();
    case VAR_ZACK_EMPTY_SHIPPING_BIN_ADVICE_CYCLE:
        return engine->save->npcs.GetUnk03_2();
    case VAR_CHILD_AGE_DAYS: {
        Child * child = engine->save->npcs.GetChild();
        if (child == nullptr)
            return 0;
        return child->GetAgeDays();
    }
    case VAR_CHILD_CAN_WALK: {
        Child * child = engine->save->npcs.GetChild();
        if (child == nullptr)
            return 0;
        return child->CanWalk();
    }
    case VAR_CHILD_BIRTHDAY_SEASON: {
        Child * child = engine->save->npcs.GetChild();
        if (child == nullptr)
            return 0;
        return child->GetBirthday().GetSeason();
    }
    case VAR_CHILD_BIRTHDAY_DAY: {
        Child * child = engine->save->npcs.GetChild();
        if (child == nullptr)
            return 0;
        return child->GetBirthday().GetDay() + 1;
    }
    case VAR_BUGGED_KAREN_FINAL_PLAYER_EVENT_TIMER_READS_RIVAL_TIMER:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_KAREN, false);
    case VAR_BUGGED_POPURI_FINAL_PLAYER_EVENT_TIMER_READS_RIVAL_TIMER:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_POPURI, false);
    case VAR_BUGGED_MARY_FINAL_PLAYER_EVENT_TIMER_READS_RIVAL_TIMER:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_MARY, false);
    case VAR_BUGGED_ELLI_FINAL_PLAYER_EVENT_TIMER_READS_RIVAL_TIMER:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_ELLI, false);
    case VAR_BUGGED_ANN_FINAL_PLAYER_EVENT_TIMER_READS_RIVAL_TIMER:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_ANN, false);
    case VAR_BUGGED_HARVEST_GODDESS_FINAL_PLAYER_EVENT_TIMER_READS_RIVAL_TIMER:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_HARVEST_GODDESS, false);
    case VAR_DAYS_SINCE_KAREN_FINAL_RIVAL_EVENT:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_KAREN, true);
    case VAR_DAYS_SINCE_POPURI_FINAL_RIVAL_EVENT:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_POPURI, true);
    case VAR_DAYS_SINCE_MARY_FINAL_RIVAL_EVENT:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_MARY, true);
    case VAR_DAYS_SINCE_ELLI_FINAL_RIVAL_EVENT:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_ELLI, true);
    case VAR_DAYS_SINCE_ANN_FINAL_RIVAL_EVENT:
        return GetScriptDaysSinceFinalRomanceEvent(engine, CHARACTER_ANN, true);
    case VAR_DAYS_SINCE_PREGNANCY_EVENT: {
        GameEventState const & event = engine->save->event_state;
        if (event.popuri_pregnancy_event_state == 2
            || event.ann_pregnancy_event_state == 2
            || event.elli_pregnancy_event_state == 2
            || event.karen_pregnancy_event_state == 2
            || event.mary_pregnancy_event_state == 2
            || event.harvest_goddess_pregnancy_event_state == 2)
            return engine->save->npcs.days_since_pregnancy_event;
        return 0;
    }
    case VAR_WEDDING_SEASON:
        return engine->save->npcs.GetWeddingDate().date.GetSeason();
    case VAR_WEDDING_DAY:
        return engine->save->npcs.GetWeddingDate().date.GetDay() + 1;
    case VAR_SPOUSE_CONTINUES_FAMILY_WORK:
        return engine->save->npcs.spouse_continues_family_work;
    case VAR_HAS_HORSE:
        return engine->save->farm.GetHorse() != nullptr;
    case VAR_HORSE_GROWTH_STAGE: {
        Horse * horse = engine->save->farm.GetHorse();
        if (horse == nullptr)
            return 0;
        return horse->GetGrowthStage();
    }
    case VAR_HORSE_AFFECTION: {
        if (Horse const * horse = engine->save->farm.GetHorse())
            return horse->GetAffection();
        return 0;
    }
    case VAR_COOKING_FESTIVAL_PLAYER_DISH_FOOD_ID:
        return gCurrentGameSceneScriptController->cooking_festival_player_dish_id;
    case VAR_KAREN_BLACK_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_KAREN_BLACK_HEART_EVENT_STATE, CHARACTER_KAREN, 1, false);
    case VAR_KAREN_PURPLE_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_KAREN_PURPLE_HEART_EVENT_STATE, CHARACTER_KAREN, 2, false);
    case VAR_KAREN_BLUE_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_KAREN_BLUE_HEART_EVENT_STATE, CHARACTER_KAREN, 3, false);
    case VAR_KAREN_YELLOW_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_KAREN_YELLOW_HEART_EVENT_STATE, CHARACTER_KAREN, 4, false);
    case VAR_KAREN_PROPOSAL_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_KAREN_PROPOSAL_EVENT_STATE, CHARACTER_KAREN, 5, false);
    case VAR_KAREN_MARRIAGE_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_KAREN_MARRIAGE_STATE, CHARACTER_KAREN, 6, false);
    case VAR_POPURI_BLACK_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_BLACK_HEART_EVENT_STATE, CHARACTER_POPURI, 1, false);
    case VAR_POPURI_PURPLE_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_PURPLE_HEART_EVENT_STATE, CHARACTER_POPURI, 2, false);
    case VAR_POPURI_BLUE_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_BLUE_HEART_EVENT_STATE, CHARACTER_POPURI, 3, false);
    case VAR_POPURI_YELLOW_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_YELLOW_HEART_EVENT_STATE, CHARACTER_POPURI, 4, false);
    case VAR_POPURI_PROPOSAL_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_PROPOSAL_EVENT_STATE, CHARACTER_POPURI, 5, false);
    case VAR_POPURI_MARRIAGE_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_MARRIAGE_STATE, CHARACTER_POPURI, 6, false);
    case VAR_ANN_BLACK_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_BLACK_HEART_EVENT_STATE, CHARACTER_ANN, 1, false);
    case VAR_ANN_PURPLE_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_PURPLE_HEART_EVENT_STATE, CHARACTER_ANN, 2, false);
    case VAR_ANN_BLUE_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_BLUE_HEART_EVENT_STATE, CHARACTER_ANN, 3, false);
    case VAR_ANN_YELLOW_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_YELLOW_HEART_EVENT_STATE, CHARACTER_ANN, 4, false);
    case VAR_ANN_PROPOSAL_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_PROPOSAL_EVENT_STATE, CHARACTER_ANN, 5, false);
    case VAR_ANN_MARRIAGE_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_MARRIAGE_STATE, CHARACTER_ANN, 6, false);
    case VAR_MARY_BLACK_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_BLACK_HEART_EVENT_STATE, CHARACTER_MARY, 1, false);
    case VAR_MARY_PURPLE_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_PURPLE_HEART_EVENT_STATE, CHARACTER_MARY, 2, false);
    case VAR_MARY_BLUE_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_BLUE_HEART_EVENT_STATE, CHARACTER_MARY, 3, false);
    case VAR_MARY_YELLOW_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_YELLOW_HEART_EVENT_STATE, CHARACTER_MARY, 4, false);
    case VAR_MARY_PROPOSAL_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_PROPOSAL_EVENT_STATE, CHARACTER_MARY, 5, false);
    case VAR_MARY_MARRIAGE_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_MARRIAGE_STATE, CHARACTER_MARY, 6, false);
    case VAR_ELLI_BLACK_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_BLACK_HEART_EVENT_STATE, CHARACTER_ELLI, 1, false);
    case VAR_ELLI_PURPLE_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_PURPLE_HEART_EVENT_STATE, CHARACTER_ELLI, 2, false);
    case VAR_ELLI_BLUE_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_BLUE_HEART_EVENT_STATE, CHARACTER_ELLI, 3, false);
    case VAR_ELLI_YELLOW_HEART_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_YELLOW_HEART_EVENT_STATE, CHARACTER_ELLI, 4, false);
    case VAR_ELLI_PROPOSAL_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_PROPOSAL_EVENT_STATE, CHARACTER_ELLI, 5, false);
    case VAR_ELLI_MARRIAGE_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_MARRIAGE_STATE, CHARACTER_ELLI, 6, false);
    case VAR_HARVEST_GODDESS_PROPOSAL_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_HARVEST_GODDESS_PROPOSAL_EVENT_STATE, CHARACTER_HARVEST_GODDESS, 5, false);
    case VAR_HARVEST_GODDESS_WEDDING_AND_NICKNAME_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_HARVEST_GODDESS_WEDDING_AND_NICKNAME_EVENT_STATE, CHARACTER_HARVEST_GODDESS, 6, false);
    case VAR_RICK_KAREN_RIVAL_EVENT_1_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_RICK_KAREN_RIVAL_EVENT_1_STATE, CHARACTER_KAREN, 1, true);
    case VAR_RICK_KAREN_RIVAL_EVENT_2_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_RICK_KAREN_RIVAL_EVENT_2_STATE, CHARACTER_KAREN, 2, true);
    case VAR_RICK_KAREN_RIVAL_EVENT_3_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_RICK_KAREN_RIVAL_EVENT_3_STATE, CHARACTER_KAREN, 3, true);
    case VAR_RICK_KAREN_RIVAL_EVENT_4_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_RICK_KAREN_RIVAL_EVENT_4_STATE, CHARACTER_KAREN, 4, true);
    case VAR_RICK_KAREN_WEDDING_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_RICK_KAREN_WEDDING_EVENT_STATE, CHARACTER_KAREN, 5, true);
    case VAR_RICK_KAREN_WEDDING_POPURI_INTRO_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_RICK_KAREN_WEDDING_POPURI_INTRO_EVENT_STATE, CHARACTER_KAREN, 5, true);
    case VAR_RICK_KAREN_RIVAL_MARRIAGE_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_RICK_KAREN_RIVAL_MARRIAGE_STATE, CHARACTER_KAREN, 5, true);
    case VAR_POPURI_KAI_RIVAL_EVENT_1_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_KAI_RIVAL_EVENT_1_STATE, CHARACTER_POPURI, 1, true);
    case VAR_POPURI_KAI_RIVAL_EVENT_2_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_KAI_RIVAL_EVENT_2_STATE, CHARACTER_POPURI, 2, true);
    case VAR_POPURI_KAI_RIVAL_EVENT_3_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_KAI_RIVAL_EVENT_3_STATE, CHARACTER_POPURI, 3, true);
    case VAR_POPURI_KAI_RIVAL_EVENT_4_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_KAI_RIVAL_EVENT_4_STATE, CHARACTER_POPURI, 4, true);
    case VAR_POPURI_KAI_WEDDING_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_KAI_WEDDING_EVENT_STATE, CHARACTER_POPURI, 5, true);
    case VAR_POPURI_KAI_RIVAL_MARRIAGE_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_POPURI_KAI_RIVAL_MARRIAGE_STATE, CHARACTER_POPURI, 5, true);
    case VAR_ANN_CLIFF_RIVAL_EVENT_1_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_CLIFF_RIVAL_EVENT_1_STATE, CHARACTER_ANN, 1, true);
    case VAR_ANN_CLIFF_RIVAL_EVENT_2_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_CLIFF_RIVAL_EVENT_2_STATE, CHARACTER_ANN, 2, true);
    case VAR_ANN_CLIFF_RIVAL_EVENT_3_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_CLIFF_RIVAL_EVENT_3_STATE, CHARACTER_ANN, 3, true);
    case VAR_ANN_CLIFF_RIVAL_EVENT_4_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_CLIFF_RIVAL_EVENT_4_STATE, CHARACTER_ANN, 4, true);
    case VAR_ANN_CLIFF_WEDDING_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_CLIFF_WEDDING_EVENT_STATE, CHARACTER_ANN, 5, true);
    case VAR_ANN_CLIFF_RIVAL_MARRIAGE_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ANN_CLIFF_RIVAL_MARRIAGE_STATE, CHARACTER_ANN, 5, true);
    case VAR_MARY_GRAY_RIVAL_EVENT_1_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_GRAY_RIVAL_EVENT_1_STATE, CHARACTER_MARY, 1, true);
    case VAR_MARY_GRAY_RIVAL_EVENT_2_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_GRAY_RIVAL_EVENT_2_STATE, CHARACTER_MARY, 2, true);
    case VAR_MARY_GRAY_RIVAL_EVENT_3_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_GRAY_RIVAL_EVENT_3_STATE, CHARACTER_MARY, 3, true);
    case VAR_MARY_GRAY_RIVAL_EVENT_4_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_GRAY_RIVAL_EVENT_4_STATE, CHARACTER_MARY, 4, true);
    case VAR_MARY_GRAY_WEDDING_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_GRAY_WEDDING_EVENT_STATE, CHARACTER_MARY, 5, true);
    case VAR_MARY_GRAY_RIVAL_MARRIAGE_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_MARY_GRAY_RIVAL_MARRIAGE_STATE, CHARACTER_MARY, 5, true);
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_1_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_DOCTOR_RIVAL_EVENT_1_STATE, CHARACTER_ELLI, 1, true);
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_2_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_DOCTOR_RIVAL_EVENT_2_STATE, CHARACTER_ELLI, 2, true);
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_3_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_DOCTOR_RIVAL_EVENT_3_STATE, CHARACTER_ELLI, 3, true);
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_4_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_DOCTOR_RIVAL_EVENT_4_STATE, CHARACTER_ELLI, 4, true);
    case VAR_ELLI_DOCTOR_WEDDING_EVENT_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_DOCTOR_WEDDING_EVENT_STATE, CHARACTER_ELLI, 5, true);
    case VAR_ELLI_DOCTOR_RIVAL_MARRIAGE_STATE:
        return GetScriptRomanceEventProgress(engine, VAR_ELLI_DOCTOR_RIVAL_MARRIAGE_STATE, CHARACTER_ELLI, 5, true);
    case VAR_KAREN_NICKNAME_EVENT_STATE:
        return engine->save->event_state.karen_nickname_event_state;
    case VAR_POPURI_NICKNAME_EVENT_STATE:
        return engine->save->event_state.popuri_nickname_event_state;
    case VAR_ANN_NICKNAME_EVENT_STATE:
        return engine->save->event_state.ann_nickname_event_state;
    case VAR_MARY_NICKNAME_EVENT_STATE:
        return engine->save->event_state.mary_nickname_event_state;
    case VAR_ELLI_NICKNAME_EVENT_STATE:
        return engine->save->event_state.elli_nickname_event_state;
    case VAR_KAREN_PURPLE_HEART_EVENT_CHOICE:
        return engine->save->event_state.karen_purple_heart_event_choice;
    case VAR_POPURI_BLUE_HEART_EVENT_CHOICE:
        return engine->save->event_state.popuri_blue_heart_event_choice;
    case VAR_POPURI_YELLOW_HEART_EVENT_CHOICE:
        return engine->save->event_state.popuri_yellow_heart_event_choice;
    case VAR_ANN_PURPLE_HEART_EVENT_CHOICE:
        return engine->save->event_state.ann_purple_heart_event_choice;
    case VAR_ANN_BLUE_HEART_EVENT_CHOICE:
        return engine->save->event_state.ann_blue_heart_event_choice;
    case VAR_ANN_YELLOW_HEART_EVENT_CHOICE:
        return engine->save->event_state.ann_yellow_heart_event_choice;
    case VAR_MARY_PURPLE_HEART_EVENT_CHOICE:
        return engine->save->event_state.mary_purple_heart_event_choice;
    case VAR_ELLI_BLUE_HEART_EVENT_CHOICE:
        return engine->save->event_state.elli_blue_heart_event_choice;
    case VAR_RICK_KAREN_WEDDING_ATTENDANCE_DEFERRED:
        return engine->save->event_state.rick_karen_wedding_attendance_deferred;
    case VAR_POPURI_KAI_WEDDING_ATTENDANCE_DEFERRED:
        return engine->save->event_state.popuri_kai_wedding_attendance_deferred;
    case VAR_ANN_CLIFF_WEDDING_ATTENDANCE_DEFERRED:
        return engine->save->event_state.ann_cliff_wedding_attendance_deferred;
    case VAR_MARY_GRAY_WEDDING_ATTENDANCE_DEFERRED:
        return engine->save->event_state.mary_gray_wedding_attendance_deferred;
    case VAR_ELLI_DOCTOR_WEDDING_ATTENDANCE_DEFERRED:
        return engine->save->event_state.elli_doctor_wedding_attendance_deferred;
    case VAR_RICK_KAREN_WEDDING_MISSED:
        return engine->save->event_state.rick_karen_wedding_missed;
    case VAR_POPURI_KAI_WEDDING_MISSED:
        return engine->save->event_state.popuri_kai_wedding_missed;
    case VAR_ANN_CLIFF_WEDDING_MISSED:
        return engine->save->event_state.ann_cliff_wedding_missed;
    case VAR_MARY_GRAY_WEDDING_MISSED:
        return engine->save->event_state.mary_gray_wedding_missed;
    case VAR_ELLI_DOCTOR_WEDDING_MISSED:
        return engine->save->event_state.elli_doctor_wedding_missed;
    case VAR_TV_SHOPPING_REFRIGERATOR_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_refrigerator_delivery_state;
    case VAR_TV_SHOPPING_SHELF_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_shelf_delivery_state;
    case VAR_TV_SHOPPING_KITCHEN_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_kitchen_delivery_state;
    case VAR_TV_SHOPPING_CARPET_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_carpet_delivery_state;
    case VAR_TV_SHOPPING_LARGE_BED_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_large_bed_delivery_state;
    case VAR_TV_SHOPPING_KNIFE_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_knife_delivery_state;
    case VAR_TV_SHOPPING_FRYING_PAN_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_frying_pan_delivery_state;
    case VAR_TV_SHOPPING_POT_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_pot_delivery_state;
    case VAR_TV_SHOPPING_MIXER_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_mixer_delivery_state;
    case VAR_TV_SHOPPING_WHISK_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_whisk_delivery_state;
    case VAR_TV_SHOPPING_ROLLING_PIN_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_rolling_pin_delivery_state;
    case VAR_TV_SHOPPING_OVEN_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_oven_delivery_state;
    case VAR_TV_SHOPPING_SEASONING_SET_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_seasoning_set_delivery_state;
    case VAR_TV_SHOPPING_POWER_BERRY_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_power_berry_delivery_state;
    case VAR_TV_SHOPPING_MIRROR_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_mirror_delivery_state;
    case VAR_TV_SHOPPING_CLOCK_DELIVERY_STATE:
        return engine->save->event_state.tv_shopping_clock_delivery_state;
    case VAR_POPURI_ANNIVERSARY_EVENT_STATE:
        return engine->save->event_state.popuri_anniversary_event_state;
    case VAR_POPURI_ANNIVERSARY_MORNING_REMINDER_STATE:
        return engine->save->event_state.popuri_anniversary_morning_reminder_state;
    case VAR_ANN_ANNIVERSARY_EVENT_STATE:
        return engine->save->event_state.ann_anniversary_event_state;
    case VAR_ANN_ANNIVERSARY_MORNING_REMINDER_STATE:
        return engine->save->event_state.ann_anniversary_morning_reminder_state;
    case VAR_ELLI_ANNIVERSARY_EVENT_STATE:
        return engine->save->event_state.elli_anniversary_event_state;
    case VAR_ELLI_ANNIVERSARY_MORNING_REMINDER_STATE:
        return engine->save->event_state.elli_anniversary_morning_reminder_state;
    case VAR_KAREN_ANNIVERSARY_EVENT_STATE:
        return engine->save->event_state.karen_anniversary_event_state;
    case VAR_KAREN_ANNIVERSARY_MORNING_REMINDER_STATE:
        return engine->save->event_state.karen_anniversary_morning_reminder_state;
    case VAR_MARY_ANNIVERSARY_EVENT_STATE:
        return engine->save->event_state.mary_anniversary_event_state;
    case VAR_MARY_ANNIVERSARY_MORNING_REMINDER_STATE:
        return engine->save->event_state.mary_anniversary_morning_reminder_state;
    case VAR_POPURI_CHILD_BIRTHDAY_EVENT_STATE:
        return engine->save->event_state.popuri_child_birthday_event_state;
    case VAR_ANN_CHILD_BIRTHDAY_EVENT_STATE:
        return engine->save->event_state.ann_child_birthday_event_state;
    case VAR_ELLI_CHILD_BIRTHDAY_EVENT_STATE:
        return engine->save->event_state.elli_child_birthday_event_state;
    case VAR_KAREN_CHILD_BIRTHDAY_EVENT_STATE:
        return engine->save->event_state.karen_child_birthday_event_state;
    case VAR_MARY_CHILD_BIRTHDAY_EVENT_STATE:
        return engine->save->event_state.mary_child_birthday_event_state;
    case VAR_POPURI_FAMILY_EVENT_CHILD_STAGE_1_STATE:
        return engine->save->event_state.popuri_family_event_child_stage_1_state;
    case VAR_ANN_FAMILY_EVENT_CHILD_STAGE_1_STATE:
        return engine->save->event_state.ann_family_event_child_stage_1_state;
    case VAR_ELLI_FAMILY_EVENT_CHILD_STAGE_1_STATE:
        return engine->save->event_state.elli_family_event_child_stage_1_state;
    case VAR_KAREN_FAMILY_EVENT_CHILD_STAGE_1_STATE:
        return engine->save->event_state.karen_family_event_child_stage_1_state;
    case VAR_MARY_FAMILY_EVENT_CHILD_STAGE_1_STATE:
        return engine->save->event_state.mary_family_event_child_stage_1_state;
    case VAR_POPURI_FAMILY_EVENT_CHILD_STAGE_2_STATE:
        return engine->save->event_state.popuri_family_event_child_stage_2_state;
    case VAR_ANN_FAMILY_EVENT_CHILD_STAGE_2_STATE:
        return engine->save->event_state.ann_family_event_child_stage_2_state;
    case VAR_ELLI_FAMILY_EVENT_CHILD_STAGE_2_STATE:
        return engine->save->event_state.elli_family_event_child_stage_2_state;
    case VAR_KAREN_FAMILY_EVENT_CHILD_STAGE_2_STATE:
        return engine->save->event_state.karen_family_event_child_stage_2_state;
    case VAR_MARY_FAMILY_EVENT_CHILD_STAGE_2_STATE:
        return engine->save->event_state.mary_family_event_child_stage_2_state;
    case VAR_POPURI_PREGNANCY_EVENT_STATE:
        return engine->save->event_state.popuri_pregnancy_event_state;
    case VAR_ANN_PREGNANCY_EVENT_STATE:
        return engine->save->event_state.ann_pregnancy_event_state;
    case VAR_ELLI_PREGNANCY_EVENT_STATE:
        return engine->save->event_state.elli_pregnancy_event_state;
    case VAR_KAREN_PREGNANCY_EVENT_STATE:
        return engine->save->event_state.karen_pregnancy_event_state;
    case VAR_MARY_PREGNANCY_EVENT_STATE:
        return engine->save->event_state.mary_pregnancy_event_state;
    case VAR_POPURI_CHILDBIRTH_EVENT_STATE:
        return engine->save->event_state.popuri_childbirth_event_state;
    case VAR_ANN_CHILDBIRTH_EVENT_STATE:
        return engine->save->event_state.ann_childbirth_event_state;
    case VAR_ELLI_CHILDBIRTH_EVENT_STATE:
        return engine->save->event_state.elli_childbirth_event_state;
    case VAR_KAREN_CHILDBIRTH_EVENT_STATE:
        return engine->save->event_state.karen_childbirth_event_state;
    case VAR_MARY_CHILDBIRTH_EVENT_STATE:
        return engine->save->event_state.mary_childbirth_event_state;
    case VAR_POPURI_CHILD_FIRST_STEPS_EVENT_STATE:
        return engine->save->event_state.popuri_child_first_steps_event_state;
    case VAR_ANN_CHILD_FIRST_STEPS_EVENT_STATE:
        return engine->save->event_state.ann_child_first_steps_event_state;
    case VAR_ELLI_CHILD_FIRST_STEPS_EVENT_STATE:
        return engine->save->event_state.elli_child_first_steps_event_state;
    case VAR_KAREN_CHILD_FIRST_STEPS_EVENT_STATE:
        return engine->save->event_state.karen_child_first_steps_event_state;
    case VAR_MARY_CHILD_FIRST_STEPS_EVENT_STATE:
        return engine->save->event_state.mary_child_first_steps_event_state;
    case VAR_POPURI_SPOUSE_COLLAPSE_EVENT_STATE:
        return engine->save->event_state.popuri_spouse_collapse_event_state;
    case VAR_ANN_SPOUSE_COLLAPSE_EVENT_STATE:
        return engine->save->event_state.ann_spouse_collapse_event_state;
    case VAR_ELLI_SPOUSE_COLLAPSE_EVENT_STATE:
        return engine->save->event_state.elli_spouse_collapse_event_state;
    case VAR_KAREN_SPOUSE_COLLAPSE_EVENT_STATE:
        return engine->save->event_state.karen_spouse_collapse_event_state;
    case VAR_MARY_SPOUSE_COLLAPSE_EVENT_STATE:
        return engine->save->event_state.mary_spouse_collapse_event_state;
    case VAR_POPURI_CHILD_INJURY_EVENT_STATE:
        return engine->save->event_state.popuri_child_injury_event_state;
    case VAR_ANN_CHILD_INJURY_EVENT_STATE:
        return engine->save->event_state.ann_child_injury_event_state;
    case VAR_ELLI_CHILD_INJURY_EVENT_STATE:
        return engine->save->event_state.elli_child_injury_event_state;
    case VAR_KAREN_CHILD_INJURY_EVENT_STATE:
        return engine->save->event_state.karen_child_injury_event_state;
    case VAR_MARY_CHILD_INJURY_EVENT_STATE:
        return engine->save->event_state.mary_child_injury_event_state;
    case VAR_BARLEY_FOAL_OFFER_EVENT_STATE:
        return engine->save->event_state.barley_foal_offer_event_state;
    case VAR_BARLEY_HORSE_YEAR_EVALUATION_EVENT_STATE:
        return engine->save->event_state.barley_horse_year_evaluation_event_state;
    case VAR_DAYS_SINCE_FAILED_HORSE_YEAR_EVALUATION:
        return engine->save->event_state.days_since_failed_horse_year_evaluation;
    case VAR_BARLEY_REPLACEMENT_FOAL_EVENT_STATE:
        return engine->save->event_state.barley_replacement_foal_event_state;
    case VAR_UNKNOWN_001:
        return engine->save->event_state.unknown_001;
    case VAR_UNKNOWN_002:
        return engine->save->event_state.unknown_002;
    case VAR_FESTIVAL_DAY_ANNOUNCEMENT_EVENT_STATE:
        return engine->save->event_state.festival_day_announcement_event_state;
    case VAR_PLAYER_COLLAPSE_RECOVERY_EVENT_STATE:
        return engine->save->event_state.player_collapse_recovery_event_state;
    case VAR_RICK_AND_POPURI_RUSH_TO_SICK_LILLIA_EVENT_STATE:
        return engine->save->event_state.rick_and_popuri_rush_to_sick_lillia_event_state;
    case VAR_RICK_AND_POPURI_SICK_LILLIA_FOLLOWUP_STATE:
        return engine->save->event_state.rick_and_popuri_sick_lillia_followup_state;
    case VAR_LILLIA_READS_RODS_LETTER_EVENT_STATE:
        return engine->save->event_state.lillia_reads_rods_letter_event_state;
    case VAR_RICK_CONFRONTS_KAI_ABOUT_POPURI_EVENT_STATE:
        return engine->save->event_state.rick_confronts_kai_about_popuri_event_state;
    case VAR_KAREN_COMFORTS_LONELY_RICK_EVENT_STATE:
        return engine->save->event_state.karen_comforts_lonely_rick_event_state;
    case VAR_POPURI_ASKS_KAI_FOR_NECKLACE_EVENT_STATE:
        return engine->save->event_state.popuri_asks_kai_for_necklace_event_state;
    case VAR_POPURI_PLANS_LILLIA_BIRTHDAY_GIFT_EVENT_STATE:
        return engine->save->event_state.popuri_plans_lillia_birthday_gift_event_state;
    case VAR_BARLEY_AND_DOUG_DISCUSS_JOANNAS_PHONE_CALL_EVENT_STATE:
        return engine->save->event_state.barley_and_doug_discuss_joannas_phone_call_event_state;
    case VAR_UNKNOWN_003:
        return engine->save->event_state.unknown_003;
    case VAR_UNKNOWN_004:
        return engine->save->event_state.unknown_004;
    case VAR_MAY_PHONE_CALL_WITH_JOANNA_EVENT_STATE:
        return engine->save->event_state.may_phone_call_with_joanna_event_state;
    case VAR_SAIBARA_VISITS_ELLEN_EVENT_1_STATE:
        return engine->save->event_state.saibara_visits_ellen_event_1_state;
    case VAR_SAIBARA_VISITS_ELLEN_EVENT_2_STATE:
        return engine->save->event_state.saibara_visits_ellen_event_2_state;
    case VAR_GRAY_AND_KAI_FRIENDSHIP_EVENT_STATE:
        return engine->save->event_state.gray_and_kai_friendship_event_state;
    case VAR_UNKNOWN_005:
        return engine->save->event_state.unknown_005;
    case VAR_DUKE_GRAPE_HARVEST_INVITATION_EVENT_STATE:
        return engine->save->event_state.duke_grape_harvest_invitation_event_state;
    case VAR_TOLD_CLIFF_ABOUT_GRAPE_HARVEST_JOB:
        return engine->save->event_state.told_cliff_about_grape_harvest_job;
    case VAR_TOLD_GRAY_ABOUT_GRAPE_HARVEST_JOB:
        return engine->save->event_state.told_gray_about_grape_harvest_job;
    case VAR_TOLD_BASIL_ABOUT_GRAPE_HARVEST_JOB:
        return engine->save->event_state.told_basil_about_grape_harvest_job;
    case VAR_TOLD_JEFF_ABOUT_GRAPE_HARVEST_JOB:
        return engine->save->event_state.told_jeff_about_grape_harvest_job;
    case VAR_TOLD_CARTER_ABOUT_GRAPE_HARVEST_JOB:
        return engine->save->event_state.told_carter_about_grape_harvest_job;
    case VAR_CLIFF_PERMANENT_WINERY_JOB_EVENT_STATE:
        return engine->save->event_state.cliff_permanent_winery_job_event_state;
    case VAR_CLIFF_WINERY_EMPLOYMENT_STATUS:
        return engine->save->event_state.cliff_winery_employment_status;
    case VAR_DUKE_AND_MANNA_MISSING_JUICE_ARGUMENT_EVENT_STATE:
        return engine->save->event_state.duke_and_manna_missing_juice_argument_event_state;
    case VAR_MANNA_FLATTERS_JEFF_EVENT_STATE:
        return engine->save->event_state.manna_flatters_jeff_event_state;
    case VAR_BASIL_LETTER_ADVICE_EVENT_STATE:
        return engine->save->event_state.basil_letter_advice_event_state;
    case VAR_BASIL_LETTER_ADVICE_CHOICE:
        return engine->save->event_state.basil_letter_advice_choice;
    case VAR_BASIL_PUBLISHING_AWARD_EVENT_STATE:
        return engine->save->event_state.basil_publishing_award_event_state;
    case VAR_ANNA_COOKING_LESSONS_INVITATION_EVENT_STATE:
        return engine->save->event_state.anna_cooking_lessons_invitation_event_state;
    case VAR_ANNA_COOKING_LESSONS_ACCEPTED:
        return engine->save->event_state.anna_cooking_lessons_accepted;
    case VAR_ANNA_COOKING_LESSON_EVENT_STATE:
        return engine->save->event_state.anna_cooking_lesson_event_state;
    case VAR_ANNA_COOKING_LESSONS_COMPLETED_COUNT:
        return engine->save->event_state.anna_cooking_lessons_completed_count;
    case VAR_MARY_AND_GRAY_BOOK_AND_HEALTH_EVENT_STATE:
        return engine->save->event_state.mary_and_gray_book_and_health_event_state;
    case VAR_MARY_MARRIED_LIFE_AND_WRITING_EVENT_STATE:
        return engine->save->event_state.mary_married_life_and_writing_event_state;
    case VAR_FARM_INTRODUCTION_AND_SHIPPING_TUTORIAL_STATE:
        return engine->save->event_state.farm_introduction_and_shipping_tutorial_state;
    case VAR_THOMAS_RANDOM_ITEM_REQUEST_EVENT_STATE:
        return engine->save->event_state.thomas_random_item_request_event_state;
    case VAR_THOMAS_RANDOM_ITEM_REQUESTED_ITEM_INDEX:
        return engine->save->event_state.thomas_random_item_requested_item_index;
    case VAR_THOMAS_RANDOM_ITEM_REQUEST_CHOICE:
        return engine->save->event_state.thomas_random_item_request_choice;
    case VAR_THOMAS_RANDOM_ITEM_REQUEST_DELIVERY_STATE:
        return engine->save->event_state.thomas_random_item_request_delivery_state;
    case VAR_HARRIS_AJA_LETTER_ADVICE_EVENT_STATE:
        return engine->save->event_state.harris_aja_letter_advice_event_state;
    case VAR_HARRIS_AJA_LETTER_ADVICE_CHOICE:
        return engine->save->event_state.harris_aja_letter_advice_choice;
    case VAR_DAYS_SINCE_HARRIS_AJA_LETTER_ADVICE:
        return engine->save->event_state.days_since_harris_aja_letter_advice;
    case VAR_HARRIS_AJA_LETTER_REJECTION_FOLLOWUP_STATE:
        return engine->save->event_state.harris_aja_letter_rejection_followup_state;
    case VAR_ELLEN_WHITE_FLOWER_LEGEND_EVENT_STATE:
        return engine->save->event_state.ellen_white_flower_legend_event_state;
    case VAR_ELLEN_WHITE_FLOWER_DISCOVERY_EVENT_STATE:
        return engine->save->event_state.ellen_white_flower_discovery_event_state;
    case VAR_ELLEN_GRANDFATHERS_HIDDEN_LETTER_EVENT_STATE:
        return engine->save->event_state.ellen_grandfathers_hidden_letter_event_state;
    case VAR_ELLEN_KNITS_STOCKING_EVENT_STATE:
        return engine->save->event_state.ellen_knits_stocking_event_state;
    case VAR_ELLEN_STOCKING_YARN_SPECIAL_RESPONSE_BLOCKED:
        return engine->save->event_state.ellen_stocking_yarn_special_response_blocked;
    case VAR_UNKNOWN_006:
        return engine->save->event_state.unknown_006;
    case VAR_ELLI_AND_STU_PLAY_TOGETHER_EVENT_STATE:
        return engine->save->event_state.elli_and_stu_play_together_event_state;
    case VAR_WON_OFFERS_TO_BUY_JEFFS_PAINTING_EVENT_STATE:
        return engine->save->event_state.won_offers_to_buy_jeffs_painting_event_state;
    case VAR_JEFF_AND_SASHA_STORE_CREDIT_LESSON_EVENT_STATE:
        return engine->save->event_state.jeff_and_sasha_store_credit_lesson_event_state;
    case VAR_MANNA_AJAS_DEPARTURE_ADVICE_FROM_FRIENDS_EVENT_STATE:
        return engine->save->event_state.manna_ajas_departure_advice_from_friends_event_state;
    case VAR_LILLIA_AND_SASHA_REMINISCE_ABOUT_JEFFS_MARRIAGE_EVENT_STATE:
        return engine->save->event_state.lillia_and_sasha_reminisce_about_jeffs_marriage_event_state;
    case VAR_KAREN_AND_DUKE_DRINKING_CONTEST_EVENT_STATE:
        return engine->save->event_state.karen_and_duke_drinking_contest_event_state;
    case VAR_WON_AND_KAREN_FIRST_MEETING_AT_ZACKS_HOUSE_EVENT_STATE:
        return engine->save->event_state.won_and_karen_first_meeting_at_zacks_house_event_state;
    case VAR_DOCTOR_REFLECTS_ON_PARENTS_AND_MEDICAL_CALLING_EVENT_STATE:
        return engine->save->event_state.doctor_reflects_on_parents_and_medical_calling_event_state;
    case VAR_JEFF_BLOOD_TYPE_CORRECTION_EVENT_STATE:
        return engine->save->event_state.jeff_blood_type_correction_event_state;
    case VAR_ELLI_STUDIES_MEDICINE_FOR_ELLENS_LEGS_EVENT_STATE:
        return engine->save->event_state.elli_studies_medicine_for_ellens_legs_event_state;
    case VAR_ELLI_TREATS_STUS_COLD_EVENT_STATE:
        return engine->save->event_state.elli_treats_stus_cold_event_state;
    case VAR_CARTER_CONFESSIONAL_DREAM_PREDICTS_GOOD_FORTUNE_EVENT_STATE:
        return engine->save->event_state.carter_confessional_dream_predicts_good_fortune_event_state;
    case VAR_CARTER_CHURCH_BACK_DOOR_MUSHROOM_SECRET_EVENT_STATE:
        return engine->save->event_state.carter_church_back_door_mushroom_secret_event_state;
    case VAR_PLAYER_SNEAKS_PAST_SLEEPING_CARTER_EVENT_STATE:
        return engine->save->event_state.player_sneaks_past_sleeping_carter_event_state;
    case VAR_CLIFF_COLLAPSES_IN_SNOW_EVENT_STATE:
        return engine->save->event_state.cliff_collapses_in_snow_event_state;
    case VAR_CLIFF_COLLAPSE_FOLLOWUP_EVENT_STATE:
        return engine->save->event_state.cliff_collapse_followup_event_state;
    case VAR_CLIFF_COLLAPSE_FOLLOWUP_DELAY_DAY_COUNTER:
        return engine->save->event_state.cliff_collapse_followup_delay_day_counter;
    case VAR_CLIFF_LEAVES_MINERAL_TOWN_EVENT_STATE:
        return engine->save->event_state.cliff_leaves_mineral_town_event_state;
    case VAR_ANN_MOTHERS_DEATH_ANNIVERSARY_EVENT_STATE:
        return engine->save->event_state.ann_mothers_death_anniversary_event_state;
    case VAR_DOUG_AND_DUKE_ARGUMENT_EVENT_STATE:
        return engine->save->event_state.doug_and_duke_argument_event_state;
    case VAR_DOUG_AND_DUKE_ARGUMENT_CHOICE:
        return engine->save->event_state.doug_and_duke_argument_choice;
    case VAR_ANN_GIVES_DOUG_BIRTHDAY_PRESENT_EVENT_STATE:
        return engine->save->event_state.ann_gives_doug_birthday_present_event_state;
    case VAR_ANN_AND_CLIFF_SIBLING_COMPARISON_ARGUMENT_EVENT_STATE:
        return engine->save->event_state.ann_and_cliff_sibling_comparison_argument_event_state;
    case VAR_POPURI_BRINGS_CUSTOMERS_TO_KAIS_BEACH_CAFE_EVENT_STATE:
        return engine->save->event_state.popuri_brings_customers_to_kais_beach_cafe_event_state;
    case VAR_KAI_RETURNS_FOR_SUMMER_EVENT_STATE:
        return engine->save->event_state.kai_returns_for_summer_event_state;
    case VAR_KAI_RETURN_GREETING_EVENT_STATE:
        return engine->save->event_state.kai_return_greeting_event_state;
    case VAR_KAI_LEAVES_AFTER_SUMMER_EVENT_STATE:
        return engine->save->event_state.kai_leaves_after_summer_event_state;
    case VAR_GOTZ_LOSES_MOTIVATION_EVENT_STATE:
        return engine->save->event_state.gotz_loses_motivation_event_state;
    case VAR_GOTZ_WORK_SUSPENDED:
        return engine->save->event_state.gotz_work_suspended;
    case VAR_GOTZ_REGAINS_MOTIVATION_EVENT_STATE:
        return engine->save->event_state.gotz_regains_motivation_event_state;
    case VAR_GOTZ_AND_HARRIS_PATROL_DISCUSSION_EVENT_STATE:
        return engine->save->event_state.gotz_and_harris_patrol_discussion_event_state;
    case VAR_ZACK_VISITS_SICK_LILLIA_EVENT_STATE:
        return engine->save->event_state.zack_visits_sick_lillia_event_state;
    case VAR_ZACK_GIVES_FISHING_ROD_EVENT_STATE:
        return engine->save->event_state.zack_gives_fishing_rod_event_state;
    case VAR_ZACK_CONGRATULATES_CATCHING_EVERY_FISH_EVENT_STATE:
        return engine->save->event_state.zack_congratulates_catching_every_fish_event_state;
    case VAR_WON_INTRODUCTION_EVENT_STATE:
        return engine->save->event_state.won_introduction_event_state;
    case VAR_WON_APPLE_CHALLENGE_EVENT_STATE:
        return engine->save->event_state.won_apple_challenge_event_state;
    case VAR_WON_VASE_PURCHASE_EVENT_STATE:
        return engine->save->event_state.won_vase_purchase_event_state;
    case VAR_UNKNOWN_007:
        return engine->save->event_state.unknown_007;
    case VAR_VAN_INTRODUCTION_EVENT_STATE:
        return engine->save->event_state.van_introduction_event_state;
    case VAR_UNKNOWN_008:
        return engine->save->event_state.unknown_008;
    case VAR_UNKNOWN_009:
        return engine->save->event_state.unknown_009;
    case VAR_LOU_OR_RUBY_INTRODUCTION_EVENT_STATE:
        return engine->save->event_state.lou_or_ruby_introduction_event_state;
    case VAR_UNKNOWN_010:
        return engine->save->event_state.unknown_010;
    case VAR_UNKNOWN_011:
        return engine->save->event_state.unknown_011;
    case VAR_HARVEST_SPRITE_TEA_PARTY_EVENT_STATE:
        return engine->save->event_state.harvest_sprite_tea_party_event_state;
    case VAR_HARVEST_GODDESS_FIRST_OFFERING_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_first_offering_event_state;
    case VAR_HARVEST_GODDESS_TEN_OFFERINGS_MATCHMAKING_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_ten_offerings_matchmaking_event_state;
    case VAR_HARVEST_GODDESS_CHOSEN_AS_FAVORITE_VALUE:
        return engine->save->event_state.harvest_goddess_chosen_as_favorite_value;
    case VAR_HARVEST_GODDESS_TEN_OFFERINGS_POWER_BERRY_STATE:
        return engine->save->event_state.harvest_goddess_ten_offerings_power_berry_state;
    case VAR_HARVEST_GODDESS_JEWEL_EXCHANGE_STATE:
        return engine->save->event_state.harvest_goddess_jewel_exchange_state;
    case VAR_UNKNOWN_012:
        return engine->save->event_state.unknown_012;
    case VAR_KAPPA_FIRST_CUCUMBER_OFFERING_STATE:
        return engine->save->event_state.kappa_first_cucumber_offering_state;
    case VAR_COLLECT_POWER_BERRY_EVENT_STATE:
        return engine->save->event_state.collect_power_berry_event_state;
    case VAR_KAPPA_MYSTIC_BERRY_REWARD_STATE:
        return engine->save->event_state.kappa_mystic_berry_reward_state;
    case VAR_KAPPA_DAILY_APPEARANCE_EVENT_STATE:
        return engine->save->event_state.kappa_daily_appearance_event_state;
    case VAR_KAPPA_JEWEL_EXCHANGE_STATE:
        return engine->save->event_state.kappa_jewel_exchange_state;
    case VAR_UNKNOWN_013:
        return engine->save->event_state.unknown_013;
    case VAR_UNKNOWN_SLOT_334:
        return engine->save->event_state.unknown_slot_334;
    case VAR_UNKNOWN_014:
        return engine->save->event_state.unknown_014;
    case VAR_UNKNOWN_015:
        return engine->save->event_state.unknown_015;
    case VAR_GOLDEN_LUMBER_ANGER_DIALOGUE_VARIANT_STATE:
        return engine->save->event_state.golden_lumber_anger_dialogue_variant_state;
    case VAR_GOLDEN_LUMBER_ANGER_EVENT_TODAY_STATE:
        return engine->save->event_state.golden_lumber_anger_event_today_state;
    case VAR_JEWELS_OF_TRUTH_EXCHANGE_RETRY_STATE:
        return engine->save->event_state.jewels_of_truth_exchange_retry_state;
    case VAR_JEWELS_OF_TRUTH_FOUND_COUNT:
        return engine->save->event_state.jewels_of_truth_found_count;
    case VAR_JEWELS_OF_TRUTH_REWARD_STATE:
        return engine->save->event_state.jewels_of_truth_reward_state;
    case VAR_SHOOTING_STAR_WISH_EVENT_STATE:
        return engine->save->event_state.shooting_star_wish_event_state;
    case VAR_UNKNOWN_016:
        return engine->save->event_state.unknown_016;
    case VAR_UNKNOWN_017:
        return engine->save->event_state.unknown_017;
    case VAR_ACHIEVEMENT_WALKED_10000_STEPS_STATE:
        return engine->save->event_state.achievement_walked_10000_steps_state;
    case VAR_ACHIEVEMENT_WALKED_100000_STEPS_STATE:
        return engine->save->event_state.achievement_walked_100000_steps_state;
    case VAR_ACHIEVEMENT_WALKED_1000000_STEPS_STATE:
        return engine->save->event_state.achievement_walked_1000000_steps_state;
    case VAR_ACHIEVEMENT_WALKED_10000000_STEPS_STATE:
        return engine->save->event_state.achievement_walked_10000000_steps_state;
    case VAR_ACHIEVEMENT_WALKED_100000000_STEPS_STATE:
        return engine->save->event_state.achievement_walked_100000000_steps_state;
    case VAR_ACHIEVEMENT_WALKED_1000000000_STEPS_STATE:
        return engine->save->event_state.achievement_walked_1000000000_steps_state;
    case VAR_ACHIEVEMENT_SHIPPED_10000_ITEMS_STATE:
        return engine->save->event_state.achievement_shipped_10000_items_state;
    case VAR_ACHIEVEMENT_SHIPPED_100000_ITEMS_STATE:
        return engine->save->event_state.achievement_shipped_100000_items_state;
    case VAR_ACHIEVEMENT_SHIPPED_1000000_ITEMS_STATE:
        return engine->save->event_state.achievement_shipped_1000000_items_state;
    case VAR_ACHIEVEMENT_SHIPPED_10000000_ITEMS_STATE:
        return engine->save->event_state.achievement_shipped_10000000_items_state;
    case VAR_ACHIEVEMENT_SHIPPED_100000000_ITEMS_STATE:
        return engine->save->event_state.achievement_shipped_100000000_items_state;
    case VAR_ACHIEVEMENT_SHIPPED_1000000000_ITEMS_STATE:
        return engine->save->event_state.achievement_shipped_1000000000_items_state;
    case VAR_ACHIEVEMENT_SHIPPED_EVERY_ITEM_KIND_STATE:
        return engine->save->event_state.achievement_shipped_every_item_kind_state;
    case VAR_ACHIEVEMENT_CAUGHT_10000_FISH_STATE:
        return engine->save->event_state.achievement_caught_10000_fish_state;
    case VAR_ACHIEVEMENT_CAUGHT_100000_FISH_STATE:
        return engine->save->event_state.achievement_caught_100000_fish_state;
    case VAR_ACHIEVEMENT_CAUGHT_1000000_FISH_STATE:
        return engine->save->event_state.achievement_caught_1000000_fish_state;
    case VAR_ACHIEVEMENT_CAUGHT_10000000_FISH_STATE:
        return engine->save->event_state.achievement_caught_10000000_fish_state;
    case VAR_ACHIEVEMENT_CAUGHT_100000000_FISH_STATE:
        return engine->save->event_state.achievement_caught_100000000_fish_state;
    case VAR_ACHIEVEMENT_CAUGHT_1000000000_FISH_STATE:
        return engine->save->event_state.achievement_caught_1000000000_fish_state;
    case VAR_ACHIEVEMENT_CAUGHT_EVERY_FISH_SPECIES_STATE:
        return engine->save->event_state.achievement_caught_every_fish_species_state;
    case VAR_ACHIEVEMENT_REACHED_SPRING_MINE_B100_STATE:
        return engine->save->event_state.achievement_reached_spring_mine_b100_state;
    case VAR_ACHIEVEMENT_REACHED_SPRING_MINE_B200_STATE:
        return engine->save->event_state.achievement_reached_spring_mine_b200_state;
    case VAR_ACHIEVEMENT_REACHED_SPRING_MINE_BOTTOM_STATE:
        return engine->save->event_state.achievement_reached_spring_mine_bottom_state;
    case VAR_ACHIEVEMENT_COLLECTED_EVERY_SPRING_MINE_ITEM_STATE:
        return engine->save->event_state.achievement_collected_every_spring_mine_item_state;
    case VAR_ACHIEVEMENT_COLLECTED_EVERY_LAKE_MINE_ITEM_STATE:
        return engine->save->event_state.achievement_collected_every_lake_mine_item_state;
    case VAR_HARVEST_GODDESS_ANNIVERSARY_AND_BIRTHDAY_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_anniversary_and_birthday_event_state;
    case VAR_HARVEST_GODDESS_FIFTIETH_ANNIVERSARY_GIFT_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_fiftieth_anniversary_gift_event_state;
    case VAR_HARVEST_GODDESS_CHILD_BIRTHDAY_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_child_birthday_event_state;
    case VAR_HARVEST_GODDESS_FAMILY_EVENING_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_family_evening_event_state;
    case VAR_HARVEST_GODDESS_PLAYER_BIRTHDAY_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_player_birthday_event_state;
    case VAR_HARVEST_GODDESS_PREGNANCY_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_pregnancy_event_state;
    case VAR_HARVEST_GODDESS_CHILDBIRTH_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_childbirth_event_state;
    case VAR_HARVEST_GODDESS_CHILD_FIRST_STEPS_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_child_first_steps_event_state;
    case VAR_HARVEST_GODDESS_CHILD_INJURY_EVENT_STATE:
        return engine->save->event_state.harvest_goddess_child_injury_event_state;
    case VAR_UNKNOWN_018:
        return engine->save->event_state.unknown_018;
    case VAR_UNKNOWN_019:
        return engine->save->event_state.unknown_019;
    case VAR_UNKNOWN_020:
        return engine->save->event_state.unknown_020;
    case VAR_NEW_YEAR_RICE_CAKE_FESTIVAL_EVENT_STATE:
        return engine->save->event_state.new_year_rice_cake_festival_event_state;
    case VAR_UNKNOWN_021:
        return engine->save->event_state.unknown_021;
    case VAR_THANKSGIVING_GIFT_EXCHANGED_WITH_KAREN:
        return engine->save->event_state.thanksgiving_gift_exchanged_with_karen;
    case VAR_THANKSGIVING_GIFT_EXCHANGED_WITH_POPURI:
        return engine->save->event_state.thanksgiving_gift_exchanged_with_popuri;
    case VAR_THANKSGIVING_GIFT_EXCHANGED_WITH_MARY:
        return engine->save->event_state.thanksgiving_gift_exchanged_with_mary;
    case VAR_THANKSGIVING_GIFT_EXCHANGED_WITH_ELLI:
        return engine->save->event_state.thanksgiving_gift_exchanged_with_elli;
    case VAR_THANKSGIVING_GIFT_EXCHANGED_WITH_ANN:
        return engine->save->event_state.thanksgiving_gift_exchanged_with_ann;
    case VAR_FESTIVAL_HORSE_RACE_INVITATION_EVENT_STATE:
        return engine->save->event_state.festival_horse_race_invitation_event_state;
    case VAR_FESTIVAL_HORSE_RACE_PLAYER_ENTRY_SELECTED:
        return engine->save->event_state.festival_horse_race_player_entry_selected;
    case VAR_SPRING_FESTIVAL_HORSE_RACE_FESTIVAL_ACTIVE:
        return engine->save->event_state.spring_festival_horse_race_festival_active;
    case VAR_SPRING_FESTIVAL_HORSE_RACE_RESULT:
        return engine->save->event_state.spring_festival_horse_race_result;
    case VAR_COOKING_FESTIVAL_INVITATION_EVENT_STATE:
        return engine->save->event_state.cooking_festival_invitation_event_state;
    case VAR_COOKING_FESTIVAL_ACTIVE:
        return engine->save->event_state.cooking_festival_active;
    case VAR_COOKING_FESTIVAL_DISH_CATEGORY:
        return engine->save->event_state.cooking_festival_dish_category;
    case VAR_COOKING_FESTIVAL_COMPLETED:
        return engine->save->event_state.cooking_festival_completed;
    case VAR_COOKING_FESTIVAL_PLAYER_ENTERED:
        return engine->save->event_state.cooking_festival_player_entered;
    case VAR_COOKING_FESTIVAL_PLAYER_DISH_RATING:
        return engine->save->event_state.cooking_festival_player_dish_rating;
    case VAR_FRISBEE_TOURNAMENT_INVITATION_EVENT_STATE:
        return engine->save->event_state.frisbee_tournament_invitation_event_state;
    case VAR_FRISBEE_TOURNAMENT_PLAYER_DOG_ENTRY_SELECTED:
        return engine->save->event_state.frisbee_tournament_player_dog_entry_selected;
    case VAR_BEACH_DAY_FESTIVAL_ACTIVE:
        return engine->save->event_state.beach_day_festival_active;
    case VAR_FRISBEE_TOURNAMENT_RESULT:
        return engine->save->event_state.frisbee_tournament_result;
    case VAR_CHICKEN_FESTIVAL_INVITATION_EVENT_STATE:
        return engine->save->event_state.chicken_festival_invitation_event_state;
    case VAR_CHICKEN_FESTIVAL_PLAYER_ENTRY_SELECTED:
        return engine->save->event_state.chicken_festival_player_entry_selected;
    case VAR_CHICKEN_FESTIVAL_ACTIVE:
        return engine->save->event_state.chicken_festival_active;
    case VAR_CHICKEN_FESTIVAL_RESULT:
        return engine->save->event_state.chicken_festival_result;
    case VAR_COW_FESTIVAL_INVITATION_EVENT_STATE:
        return engine->save->event_state.cow_festival_invitation_event_state;
    case VAR_COW_FESTIVAL_PLAYER_ENTRY_SELECTED:
        return engine->save->event_state.cow_festival_player_entry_selected;
    case VAR_COW_FESTIVAL_SESSION_STATE:
        return engine->save->event_state.cow_festival_session_state;
    case VAR_COW_FESTIVAL_PLAYER_RESULT:
        return engine->save->event_state.cow_festival_player_result;
    case VAR_FIREWORKS_FESTIVAL_ACTIVE:
        return engine->save->event_state.fireworks_festival_active;
    case VAR_FIREWORKS_FESTIVAL_PARTNER:
        return engine->save->event_state.fireworks_festival_partner;
    case VAR_MUSIC_FESTIVAL_INVITATION_EVENT_STATE:
        return engine->save->event_state.music_festival_invitation_event_state;
    case VAR_MUSIC_FESTIVAL_PLAYER_PERFORMANCE_ACCEPTED:
        return engine->save->event_state.music_festival_player_performance_accepted;
    case VAR_MUSIC_FESTIVAL_ACTIVE:
        return engine->save->event_state.music_festival_active;
    case VAR_HARVEST_FESTIVAL_INVITATION_EVENT_STATE:
        return engine->save->event_state.harvest_festival_invitation_event_state;
    case VAR_HARVEST_FESTIVAL_ACTIVE:
        return engine->save->event_state.harvest_festival_active;
    case VAR_HARVEST_FESTIVAL_CONTRIBUTED_INGREDIENT_ACCEPTED:
        return engine->save->event_state.harvest_festival_contributed_ingredient_accepted;
    case VAR_HARVEST_FESTIVAL_SESSION_PHASE:
        return engine->save->event_state.harvest_festival_session_phase;
    case VAR_UNKNOWN_022:
        return engine->save->event_state.unknown_022;
    case VAR_MOON_VIEWING_FESTIVAL_EVENT_STATE:
        return engine->save->event_state.moon_viewing_festival_event_state;
    case VAR_FESTIVAL_MOON_VIEWING_PARTNER_INDEX:
        return engine->save->event_state.festival_moon_viewing_partner_index;
    case VAR_FALL_FESTIVAL_HORSE_RACE_INVITATION_EVENT_STATE:
        return engine->save->event_state.fall_festival_horse_race_invitation_event_state;
    case VAR_FALL_FESTIVAL_HORSE_RACE_PLAYER_ENTRY_SELECTED:
        return engine->save->event_state.fall_festival_horse_race_player_entry_selected;
    case VAR_FALL_FESTIVAL_HORSE_RACE_FESTIVAL_ACTIVE:
        return engine->save->event_state.fall_festival_horse_race_festival_active;
    case VAR_FALL_FESTIVAL_HORSE_RACE_RESULT:
        return engine->save->event_state.fall_festival_horse_race_result;
    case VAR_SHEEP_FESTIVAL_INVITATION_EVENT_STATE:
        return engine->save->event_state.sheep_festival_invitation_event_state;
    case VAR_SHEEP_FESTIVAL_PLAYER_ENTRY_SELECTED:
        return engine->save->event_state.sheep_festival_player_entry_selected;
    case VAR_SHEEP_FESTIVAL_ACTIVE:
        return engine->save->event_state.sheep_festival_active;
    case VAR_SHEEP_FESTIVAL_RESULT:
        return engine->save->event_state.sheep_festival_result;
    case VAR_PUMPKIN_FESTIVAL_MAY_TREAT_VISIT_STATE:
        return engine->save->event_state.pumpkin_festival_may_treat_visit_state;
    case VAR_PUMPKIN_FESTIVAL_STU_TREAT_VISIT_STATE:
        return engine->save->event_state.pumpkin_festival_stu_treat_visit_state;
    case VAR_PUMPKIN_FESTIVAL_POPURI_TREAT_VISIT_STATE:
        return engine->save->event_state.pumpkin_festival_popuri_treat_visit_state;
    case VAR_PUMPKIN_FESTIVAL_FARMHOUSE_SPOUSE_EVENT_STATE:
        return engine->save->event_state.pumpkin_festival_farmhouse_spouse_event_state;
    case VAR_WINTER_THANKSGIVING_POPURI_VISIT_EVENT_STATE:
        return engine->save->event_state.winter_thanksgiving_popuri_visit_event_state;
    case VAR_WINTER_THANKSGIVING_GIFT_RECEIVED_FROM_POPURI:
        return engine->save->event_state.winter_thanksgiving_gift_received_from_popuri;
    case VAR_WINTER_THANKSGIVING_ANN_VISIT_EVENT_STATE:
        return engine->save->event_state.winter_thanksgiving_ann_visit_event_state;
    case VAR_WINTER_THANKSGIVING_GIFT_RECEIVED_FROM_ANN:
        return engine->save->event_state.winter_thanksgiving_gift_received_from_ann;
    case VAR_WINTER_THANKSGIVING_ELLI_VISIT_EVENT_STATE:
        return engine->save->event_state.winter_thanksgiving_elli_visit_event_state;
    case VAR_WINTER_THANKSGIVING_GIFT_RECEIVED_FROM_ELLI:
        return engine->save->event_state.winter_thanksgiving_gift_received_from_elli;
    case VAR_WINTER_THANKSGIVING_KAREN_VISIT_EVENT_STATE:
        return engine->save->event_state.winter_thanksgiving_karen_visit_event_state;
    case VAR_WINTER_THANKSGIVING_GIFT_RECEIVED_FROM_KAREN:
        return engine->save->event_state.winter_thanksgiving_gift_received_from_karen;
    case VAR_WINTER_THANKSGIVING_MARY_VISIT_EVENT_STATE:
        return engine->save->event_state.winter_thanksgiving_mary_visit_event_state;
    case VAR_WINTER_THANKSGIVING_GIFT_RECEIVED_FROM_MARY:
        return engine->save->event_state.winter_thanksgiving_gift_received_from_mary;
    case VAR_WINTER_THANKSGIVING_FARMHOUSE_SPOUSE_GIFT_EVENT_STATE:
        return engine->save->event_state.winter_thanksgiving_farmhouse_spouse_gift_event_state;
    case VAR_UNKNOWN_SLOT_449:
        return engine->save->event_state.unknown_slot_449;
    case VAR_FESTIVAL_STARRY_NIGHT_HOST_INDEX:
        return engine->save->event_state.festival_starry_night_host_index;
    case VAR_STARRY_NIGHT_POPURI_INVITATION_HANDLED:
        return engine->save->event_state.starry_night_popuri_invitation_handled;
    case VAR_STARRY_NIGHT_ANN_INVITATION_HANDLED:
        return engine->save->event_state.starry_night_ann_invitation_handled;
    case VAR_STARRY_NIGHT_ELLI_INVITATION_HANDLED:
        return engine->save->event_state.starry_night_elli_invitation_handled;
    case VAR_STARRY_NIGHT_KAREN_INVITATION_HANDLED:
        return engine->save->event_state.starry_night_karen_invitation_handled;
    case VAR_STARRY_NIGHT_MARY_INVITATION_HANDLED:
        return engine->save->event_state.starry_night_mary_invitation_handled;
    case VAR_STARRY_NIGHT_POPURI_EVENT_STATE:
        return engine->save->event_state.starry_night_popuri_event_state;
    case VAR_STARRY_NIGHT_ANN_EVENT_STATE:
        return engine->save->event_state.starry_night_ann_event_state;
    case VAR_STARRY_NIGHT_ELLI_EVENT_STATE:
        return engine->save->event_state.starry_night_elli_event_state;
    case VAR_STARRY_NIGHT_KAREN_EVENT_STATE:
        return engine->save->event_state.starry_night_karen_event_state;
    case VAR_STARRY_NIGHT_MARY_EVENT_STATE:
        return engine->save->event_state.starry_night_mary_event_state;
    case VAR_STARRY_NIGHT_FARMHOUSE_SPOUSE_EVENT_STATE:
        return engine->save->event_state.starry_night_farmhouse_spouse_event_state;
    case VAR_THOMAS_STOCKING_DELIVERY_EVENT_STATE:
        return engine->save->event_state.thomas_stocking_delivery_event_state;
    case VAR_THOMAS_STOCKING_GIFT_SELECTION:
        return engine->save->event_state.thomas_stocking_gift_selection;
    case VAR_NEW_YEARS_EVE_NOODLE_FESTIVAL_EVENT_STATE:
        return engine->save->event_state.new_years_eve_noodle_festival_event_state;
    case VAR_NEW_YEAR_SUNRISE_EVENT_STATE:
        return engine->save->event_state.new_year_sunrise_event_state;
    case VAR_NEW_YEAR_SUNRISE_SCENE_WRITE_MARKER:
        return engine->save->event_state.new_year_sunrise_scene_write_marker;
    case VAR_RECIPE_LEARNED_FROM_LILLIA:
        return engine->save->event_state.recipe_learned_from_lillia;
    case VAR_RECIPE_LEARNED_FROM_BARLEY:
        return engine->save->event_state.recipe_learned_from_barley;
    case VAR_RECIPE_LEARNED_FROM_SAIBARA:
        return engine->save->event_state.recipe_learned_from_saibara;
    case VAR_RECIPE_LEARNED_FROM_MANNA:
        return engine->save->event_state.recipe_learned_from_manna;
    case VAR_RECIPE_LEARNED_FROM_BASIL:
        return engine->save->event_state.recipe_learned_from_basil;
    case VAR_RECIPE_LEARNED_FROM_HARRIS:
        return engine->save->event_state.recipe_learned_from_harris;
    case VAR_RECIPE_LEARNED_FROM_ELLEN:
        return engine->save->event_state.recipe_learned_from_ellen;
    case VAR_RECIPE_LEARNED_FROM_SASHA:
        return engine->save->event_state.recipe_learned_from_sasha;
    case VAR_RECIPE_LEARNED_FROM_DOCTOR:
        return engine->save->event_state.recipe_learned_from_doctor;
    case VAR_RECIPE_LEARNED_FROM_CARTER:
        return engine->save->event_state.recipe_learned_from_carter;
    case VAR_RECIPE_LEARNED_FROM_DOUG:
        return engine->save->event_state.recipe_learned_from_doug;
    case VAR_RECIPE_LEARNED_FROM_KAI:
        return engine->save->event_state.recipe_learned_from_kai;
    case VAR_RECIPE_LEARNED_FROM_GOTZ:
        return engine->save->event_state.recipe_learned_from_gotz;
    case VAR_RECIPE_LEARNED_FROM_ZACK:
        return engine->save->event_state.recipe_learned_from_zack;
    case VAR_RECIPE_LEARNED_FROM_CHEF:
        return engine->save->event_state.recipe_learned_from_chef;
    case VAR_TV_CARD_COLLECTOR_CHISATO_EPISODE_INDEX:
        return engine->save->event_state.tv_card_collector_chisato_episode_index;
    case VAR_TV_MY_DEAR_PRINCESS_EPISODE_INDEX:
        return engine->save->event_state.tv_my_dear_princess_episode_index;
    case VAR_TV_DUELING_CHEFS_EPISODE_INDEX:
        return engine->save->event_state.tv_dueling_chefs_episode_index;
    case VAR_TV_FAIRY_AND_ME_HIS_STORY_EPISODE_INDEX:
        return engine->save->event_state.tv_fairy_and_me_his_story_episode_index;
    case VAR_TV_FAIRY_AND_ME_HER_STORY_EPISODE_INDEX:
        return engine->save->event_state.tv_fairy_and_me_her_story_episode_index;
    case VAR_TV_AARON_CHANGES_EPISODE_INDEX:
        return engine->save->event_state.tv_aaron_changes_episode_index;
    case VAR_TV_MECHABOT_ULTROR_EPISODE_INDEX:
        return engine->save->event_state.tv_mechabot_ultror_episode_index;
    case VAR_TV_MECHABOT_ULTROR_ZERO_REMINDER_INDEX:
        return engine->save->event_state.tv_mechabot_ultror_zero_reminder_index;
    case VAR_TV_STAR_LILY_BANDIT_GIRL_EPISODE_INDEX:
        return engine->save->event_state.tv_star_lily_bandit_girl_episode_index;
    case VAR_TV_ST_EMERALD_ACADEMY_EPISODE_INDEX:
        return engine->save->event_state.tv_st_emerald_academy_episode_index;
    case VAR_TV_MINE_RESEARCH_GROUP_EPISODE_INDEX:
        return engine->save->event_state.tv_mine_research_group_episode_index;
    case VAR_TV_MINERAL_TOWN_FRIENDS_PROFILE_INDEX:
        return engine->save->event_state.tv_mineral_town_friends_profile_index;
    case VAR_TV_HARVEST_GODDESS_NUMBER_GAME_PROGRESS:
        return engine->save->event_state.tv_harvest_goddess_number_game_progress;
    case VAR_TV_FISHING_HOUR_SEGMENT_INDEX:
        return engine->save->event_state.tv_fishing_hour_segment_index;
    case VAR_GAMECUBE_LINK_VAN_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_van_dialogue_pending;
    case VAR_GAMECUBE_LINK_LOU_OR_RUBY_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_lou_or_ruby_dialogue_pending;
    case VAR_GAMECUBE_LINK_ELLEN_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_ellen_dialogue_pending;
    case VAR_GAMECUBE_LINK_BARLEY_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_barley_dialogue_pending;
    case VAR_GAMECUBE_LINK_RICK_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_rick_dialogue_pending;
    case VAR_GAMECUBE_LINK_THOMAS_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_thomas_dialogue_pending;
    case VAR_GAMECUBE_LINK_JEFF_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_jeff_dialogue_pending;
    case VAR_GAMECUBE_LINK_CARTER_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_carter_dialogue_pending;
    case VAR_GAMECUBE_LINK_GOTZ_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_gotz_dialogue_pending;
    case VAR_GAMECUBE_LINK_HARVEST_SPRITES_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_harvest_sprites_dialogue_pending;
    case VAR_GAMECUBE_LINK_VAN_ALBUM_UNLOCK_DIALOGUE_PENDING:
        return engine->save->event_state.gamecube_link_van_album_unlock_dialogue_pending;
    case VAR_GAMECUBE_LINK_UPDATE_IN_PROGRESS:
        return engine->save->event_state.gamecube_link_update_in_progress;
    case VAR_GAMECUBE_LINK_LOU_OR_RUBY_RECIPES_LEARNED:
        return engine->save->event_state.gamecube_link_lou_or_ruby_recipes_learned;
    case VAR_GAMECUBE_LINK_LOU_OR_RUBY_REWARD_DIALOGUES_PENDING:
        return engine->save->event_state.gamecube_link_lou_or_ruby_reward_dialogues_pending;
    case VAR_GAMECUBE_LINK_LOU_OR_RUBY_RECIPE_UNLOCKS_PENDING:
        return engine->save->event_state.gamecube_link_lou_or_ruby_recipe_unlocks_pending;
    case VAR_GAMECUBE_LINK_VAN_INTRODUCTION_AVAILABLE:
        return engine->save->event_state.gamecube_link_van_introduction_available;
    case VAR_GAMECUBE_LINK_LOU_OR_RUBY_INTRODUCTION_AVAILABLE:
        return engine->save->event_state.gamecube_link_lou_or_ruby_introduction_available;
    case VAR_GAMECUBE_LINK_VACATION_VILLA_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_vacation_villa_milestone_recorded;
    case VAR_GAMECUBE_LINK_ALL_VILLAGERS_MAX_FRIENDSHIP_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_all_villagers_max_friendship_milestone_recorded;
    case VAR_GAMECUBE_LINK_ALL_CROPS_SHIPPED_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_all_crops_shipped_milestone_recorded;
    case VAR_GAMECUBE_LINK_ALL_FARM_ANIMALS_MAX_AFFECTION_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_all_farm_animals_max_affection_milestone_recorded;
    case VAR_GAMECUBE_LINK_ALL_MINERALS_SHIPPED_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_all_minerals_shipped_milestone_recorded;
    case VAR_GAMECUBE_LINK_ALL_FISH_SPECIES_CAUGHT_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_all_fish_species_caught_milestone_recorded;
    case VAR_GAMECUBE_LINK_ONE_MILLION_STEPS_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_one_million_steps_milestone_recorded;
    case VAR_GAMECUBE_LINK_FIFTY_YEARS_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_fifty_years_milestone_recorded;
    case VAR_GAMECUBE_LINK_TEN_THOUSAND_FISH_CAUGHT_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_ten_thousand_fish_caught_milestone_recorded;
    case VAR_GAMECUBE_LINK_GOLDEN_LUMBER_ON_FARM_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_golden_lumber_on_farm_milestone_recorded;
    case VAR_GAMECUBE_LINK_MOUNTAIN_AND_SEASIDE_COTTAGES_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_mountain_and_seaside_cottages_milestone_recorded;
    case VAR_GAMECUBE_LINK_MYTHIC_TOOL_MILESTONE_RECORDED:
        return engine->save->event_state.gamecube_link_mythic_tool_milestone_recorded;
    case VAR_GAMECUBE_LINK_LEVEL:
        return engine->save->event_state.gamecube_link_level;
    case VAR_JEWEL_OF_TRUTH_FROM_REFRIGERATOR_COLLECTED:
        return engine->save->event_state.jewel_of_truth_from_refrigerator_collected;
    case VAR_JEWEL_OF_TRUTH_FROM_FESTIVAL_HORSE_RACE_PRIZE_EXCHANGE_COLLECTED:
        return engine->save->event_state.jewel_of_truth_from_festival_horse_race_prize_exchange_collected;
    case VAR_JEWEL_OF_TRUTH_PURCHASED_FROM_WON:
        return engine->save->event_state.jewel_of_truth_purchased_from_won;
    case VAR_JEWEL_OF_TRUTH_FROM_CALENDAR_COLLECTED:
        return engine->save->event_state.jewel_of_truth_from_calendar_collected;
    case VAR_JEWEL_OF_TRUTH_FROM_BOOKSHELF_COLLECTED:
        return engine->save->event_state.jewel_of_truth_from_bookshelf_collected;
    case VAR_JEWEL_OF_TRUTH_FROM_HARVEST_GODDESS_MATH_QUIZ_COLLECTED:
        return engine->save->event_state.jewel_of_truth_from_harvest_goddess_math_quiz_collected;
    case VAR_JEWEL_OF_TRUTH_FROM_DOG_HOUSE_COLLECTED:
        return engine->save->event_state.jewel_of_truth_from_dog_house_collected;
    case VAR_JEWEL_OF_TRUTH_FROM_STREET_LAMP_COLLECTED:
        return engine->save->event_state.jewel_of_truth_from_street_lamp_collected;
    case VAR_JEWEL_OF_TRUTH_FROM_WATER_TANK_COLLECTED:
        return engine->save->event_state.jewel_of_truth_from_water_tank_collected;
    case VAR_GAMECUBE_LINK_AWL_PLAYER_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_player_profile_level;
    case VAR_GAMECUBE_LINK_AWL_CHILD_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_child_profile_level;
    case VAR_GAMECUBE_LINK_AWL_TAKAKURA_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_takakura_profile_level;
    case VAR_GAMECUBE_LINK_AWL_ROMANA_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_romana_profile_level;
    case VAR_GAMECUBE_LINK_AWL_LUMINA_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_lumina_profile_level;
    case VAR_GAMECUBE_LINK_AWL_SEBASTIAN_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_sebastian_profile_level;
    case VAR_GAMECUBE_LINK_AWL_WALLY_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_wally_profile_level;
    case VAR_GAMECUBE_LINK_AWL_CHRIS_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_chris_profile_level;
    case VAR_GAMECUBE_LINK_AWL_HUGH_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_hugh_profile_level;
    case VAR_GAMECUBE_LINK_AWL_GRANT_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_grant_profile_level;
    case VAR_GAMECUBE_LINK_AWL_SAMANTHA_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_samantha_profile_level;
    case VAR_GAMECUBE_LINK_AWL_KATE_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_kate_profile_level;
    case VAR_GAMECUBE_LINK_AWL_GALEN_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_galen_profile_level;
    case VAR_GAMECUBE_LINK_AWL_NINA_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_nina_profile_level;
    case VAR_GAMECUBE_LINK_AWL_DARYL_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_daryl_profile_level;
    case VAR_GAMECUBE_LINK_AWL_GUSTAFA_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_gustafa_profile_level;
    case VAR_GAMECUBE_LINK_AWL_CODY_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_cody_profile_level;
    case VAR_GAMECUBE_LINK_AWL_KASSEY_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_kassey_profile_level;
    case VAR_GAMECUBE_LINK_AWL_PATRICK_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_patrick_profile_level;
    case VAR_GAMECUBE_LINK_AWL_MURREY_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_murrey_profile_level;
    case VAR_GAMECUBE_LINK_AWL_TIM_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_tim_profile_level;
    case VAR_GAMECUBE_LINK_AWL_LOU_OR_RUBY_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_lou_or_ruby_profile_level;
    case VAR_GAMECUBE_LINK_AWL_NAMI_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_nami_profile_level;
    case VAR_GAMECUBE_LINK_AWL_ROCK_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_rock_profile_level;
    case VAR_GAMECUBE_LINK_AWL_GRIFFIN_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_griffin_profile_level;
    case VAR_GAMECUBE_LINK_AWL_MUFFY_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_muffy_profile_level;
    case VAR_GAMECUBE_LINK_AWL_CARTER_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_carter_profile_level;
    case VAR_GAMECUBE_LINK_AWL_FLORA_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_flora_profile_level;
    case VAR_GAMECUBE_LINK_AWL_VESTA_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_vesta_profile_level;
    case VAR_GAMECUBE_LINK_AWL_MARLIN_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_marlin_profile_level;
    case VAR_GAMECUBE_LINK_AWL_CELIA_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_celia_profile_level;
    case VAR_GAMECUBE_LINK_AWL_HARDY_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_hardy_profile_level;
    case VAR_GAMECUBE_LINK_AWL_VAN_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_van_profile_level;
    case VAR_GAMECUBE_LINK_AWL_MOOKY_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_mooky_profile_level;
    case VAR_GAMECUBE_LINK_AWL_NAK_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_nak_profile_level;
    case VAR_GAMECUBE_LINK_AWL_NIC_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_nic_profile_level;
    case VAR_GAMECUBE_LINK_AWL_FLAK_PROFILE_LEVEL:
        return engine->save->event_state.gamecube_link_awl_flak_profile_level;
    case VAR_GOLDEN_LUMBER_WAS_ON_FARM_AT_DAY_START:
        return engine->save->event_state.golden_lumber_was_on_farm_at_day_start;
    case VAR_HARVEST_GODDESS_OFFERING_MADE_TODAY:
        return engine->save->event_state.harvest_goddess_offering_made_today;
    case VAR_HARVEST_GODDESS_OFFERING_REWARD_CYCLE:
        return engine->save->event_state.harvest_goddess_offering_reward_cycle;
    case VAR_KAPPA_CUCUMBER_OFFERING_MADE_TODAY:
        return engine->save->event_state.kappa_cucumber_offering_made_today;
    case VAR_KAPPA_CUCUMBER_OFFERING_REWARD_CYCLE:
        return engine->save->event_state.kappa_cucumber_offering_reward_cycle;
    case VAR_CHURCH_CONFESSION_USED_TODAY:
        return engine->save->event_state.church_confession_used_today;
    case VAR_ENTERED_FARMHOUSE_TODAY:
        return engine->save->event_state.entered_farmhouse_today;
    case VAR_HARVEST_GODDESS_MARRIAGE_BLESSING_RECEIVED:
        return engine->save->event_state.harvest_goddess_marriage_blessing_received;
    case VAR_SHARED_CALLED_SCRIPT_ARGUMENT:
        return engine->save->event_state.shared_called_script_argument;
    case VAR_RICK_AND_KAREN_RIVAL_WEDDING_ROUTING_STATE:
        return engine->save->event_state.rick_and_karen_rival_wedding_routing_state;
    case VAR_POPURI_AND_KAI_RIVAL_WEDDING_ROUTING_STATE:
        return engine->save->event_state.popuri_and_kai_rival_wedding_routing_state;
    case VAR_MARY_AND_GRAY_RIVAL_WEDDING_ROUTING_STATE:
        return engine->save->event_state.mary_and_gray_rival_wedding_routing_state;
    case VAR_ELLI_AND_DOCTOR_RIVAL_WEDDING_ROUTING_STATE:
        return engine->save->event_state.elli_and_doctor_rival_wedding_routing_state;
    case VAR_ANN_AND_CLIFF_RIVAL_WEDDING_ROUTING_STATE:
        return engine->save->event_state.ann_and_cliff_rival_wedding_routing_state;
    case VAR_WEDDING_ANNIVERSARIES_ELAPSED:
        return engine->save->event_state.wedding_anniversaries_elapsed;
    case VAR_FESTIVAL_HORSE_RACE_POWER_BERRY_OBTAINED:
        return engine->save->event_state.festival_horse_race_power_berry_obtained;
    case VAR_FRISBEE_TOURNAMENT_POWER_BERRY_OBTAINED:
        return engine->save->event_state.frisbee_tournament_power_berry_obtained;
    }
    return 0;
}


extern "C" Animal * GetScriptAnimal(ScriptEngine * engine, MaryAnimalKind kind, i32 index);
extern "C" void UpdateScriptRomanceEvent(ScriptEngine * engine, u16 event_id,
    MaryCharacterId character, i32 value, u32 event_number, bool rival);

void ScriptEngine::VarSet(u32 variable_id, int value)
{
    int const previous = VarGet(variable_id);
    switch (variable_id) {
    case VAR_BEEHIVE_HONEY_AVAILABLE:
        if (value == 0 && save->farm.HasBeehiveHoney())
            save->farm.ClearBeehiveHoney();
        break;
    case VAR_STORED_LUMBER: {
        i32 const delta = static_cast<u32>(value) - save->farm.GetStoredLumberCount();
        if (delta >= 0)
            save->farm.AddStoredLumber(delta);
        else
            save->farm.SubtractStoredLumber(0u - static_cast<u32>(delta));
        break;
    }
    case VAR_BARN_STORED_FODDER: {
        i32 const delta = static_cast<u32>(value) - save->farm.barn.GetStoredBushelCount();
        if (delta >= 0)
            save->farm.barn.AddStoredBushels(delta);
        else
            save->farm.barn.SubtractStoredBushels(0u - static_cast<u32>(delta));
        break;
    }
    case VAR_COOP_STORED_CHICKEN_FEED: {
        i32 const delta = static_cast<u32>(value) - save->farm.coop.GetStoredBushelCount();
        if (delta >= 0)
            save->farm.coop.AddStoredBushels(delta);
        else
            save->farm.coop.SubtractStoredBushels(0u - static_cast<u32>(delta));
        break;
    }
    case VAR_SPOUSE_CONTINUES_FAMILY_WORK:
        save->npcs.spouse_continues_family_work = value != 0;
        break;
    case VAR_CHILD_CAN_WALK: {
        Child * child = save->npcs.GetChild();
        if (child != nullptr && value != 0 && !child->CanWalk())
            child->SetCanWalk();
        break;
    }
    case VAR_HAS_VASE:
        if (!save->farm.farm_house.HasVase() && value != 0)
            save->farm.farm_house.AddVase();
        break;
    case VAR_FRISBEE_TOURNAMENT_PLAYER_DOG_ENTRY_SELECTED:
        save->event_state.frisbee_tournament_player_dog_entry_selected = value;
        if (value != 0) {
            if (scene != nullptr)
                scene->SetContestAnimal(ANIMAL_KIND_DOG, ANIMAL_SLOT_1);
        } else {
            if (scene != nullptr)
                scene->ClearContestAnimal(ANIMAL_KIND_DOG);
        }
        break;
    case VAR_FESTIVAL_HORSE_RACE_PLAYER_ENTRY_SELECTED:
        save->event_state.festival_horse_race_player_entry_selected = value;
        if (value != 0) {
            if (scene != nullptr)
                scene->SetContestAnimal(ANIMAL_KIND_HORSE, ANIMAL_SLOT_1);
        } else {
            if (scene != nullptr)
                scene->ClearContestAnimal(ANIMAL_KIND_HORSE);
        }
        break;
    case VAR_FALL_FESTIVAL_HORSE_RACE_PLAYER_ENTRY_SELECTED:
        save->event_state.fall_festival_horse_race_player_entry_selected = value;
        if (value != 0) {
            if (scene != nullptr)
                scene->SetContestAnimal(ANIMAL_KIND_HORSE, ANIMAL_SLOT_1);
        } else {
            if (scene != nullptr)
                scene->ClearContestAnimal(ANIMAL_KIND_HORSE);
        }
        break;
    case VAR_HAS_STOCKING:
        save->farm.farm_house.AddStocking();
        if (scene != nullptr)
            scene->func_08016C10();
        break;
    case VAR_STOCKING_ARTICLE_ID:
        save->farm.farm_house.SetStockingArticleId(value);
        if (scene != nullptr)
            scene->func_08016C10();
        break;
    case VAR_ZACK_EMPTY_SHIPPING_BIN_ADVICE_CYCLE:
        save->npcs.SetUnk03_2(value);
        break;
    case VAR_SPRING_FESTIVAL_HORSE_RACE_RESULT:
        save->event_state.spring_festival_horse_race_result = value;
        if (value != 0 && scene != nullptr) {
            MaryAnimalSlotIndex index = scene->GetContestAnimalIndex(ANIMAL_KIND_HORSE);
            Animal * animal = GetScriptAnimal(this, ANIMAL_KIND_HORSE, index);
            if (animal != nullptr)
                animal->SetFestivalWinner();
        }
        break;
    case VAR_FRISBEE_TOURNAMENT_RESULT:
        save->event_state.frisbee_tournament_result = value;
        if (value != 0 && scene != nullptr) {
            MaryAnimalSlotIndex index = scene->GetContestAnimalIndex(ANIMAL_KIND_DOG);
            Animal * animal = GetScriptAnimal(this, ANIMAL_KIND_DOG, index);
            if (animal != nullptr)
                animal->SetFestivalWinner();
        }
        break;
    case VAR_CHICKEN_FESTIVAL_RESULT:
        save->event_state.chicken_festival_result = value;
        if (value != 0 && scene != nullptr) {
            MaryAnimalSlotIndex index = scene->GetContestAnimalIndex(ANIMAL_KIND_CHICKEN);
            Animal * animal = GetScriptAnimal(this, ANIMAL_KIND_CHICKEN, index);
            if (animal != nullptr)
                animal->SetFestivalWinner();
        }
        break;
    case VAR_COW_FESTIVAL_PLAYER_RESULT:
        save->event_state.cow_festival_player_result = value;
        if (value != 0 && scene != nullptr) {
            MaryAnimalSlotIndex index = scene->GetContestAnimalIndex(ANIMAL_KIND_COW);
            Animal * animal = GetScriptAnimal(this, ANIMAL_KIND_COW, index);
            if (animal != nullptr)
                animal->SetFestivalWinner();
        }
        break;
    case VAR_FALL_FESTIVAL_HORSE_RACE_RESULT:
        save->event_state.fall_festival_horse_race_result = value;
        if (value != 0 && scene != nullptr) {
            MaryAnimalSlotIndex index = scene->GetContestAnimalIndex(ANIMAL_KIND_HORSE);
            Animal * animal = GetScriptAnimal(this, ANIMAL_KIND_HORSE, index);
            if (animal != nullptr)
                animal->SetFestivalWinner();
        }
        break;
    case VAR_SHEEP_FESTIVAL_RESULT:
        save->event_state.sheep_festival_result = value;
        if (value != 0 && scene != nullptr) {
            MaryAnimalSlotIndex index = scene->GetContestAnimalIndex(ANIMAL_KIND_SHEEP);
            Animal * animal = GetScriptAnimal(this, ANIMAL_KIND_SHEEP, index);
            if (animal != nullptr)
                animal->SetFestivalWinner();
        }
        break;
    case VAR_KAREN_BLACK_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_KAREN_BLACK_HEART_EVENT_STATE, CHARACTER_KAREN, value, 1, false);
        break;
    case VAR_KAREN_PURPLE_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_KAREN_PURPLE_HEART_EVENT_STATE, CHARACTER_KAREN, value, 2, false);
        break;
    case VAR_KAREN_BLUE_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_KAREN_BLUE_HEART_EVENT_STATE, CHARACTER_KAREN, value, 3, false);
        break;
    case VAR_KAREN_YELLOW_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_KAREN_YELLOW_HEART_EVENT_STATE, CHARACTER_KAREN, value, 4, false);
        break;
    case VAR_KAREN_PROPOSAL_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_KAREN_PROPOSAL_EVENT_STATE, CHARACTER_KAREN, value, 5, false);
        break;
    case VAR_KAREN_MARRIAGE_STATE:
        UpdateScriptRomanceEvent(this, VAR_KAREN_MARRIAGE_STATE, CHARACTER_KAREN, value, 6, false);
        break;
    case VAR_POPURI_BLACK_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_BLACK_HEART_EVENT_STATE, CHARACTER_POPURI, value, 1, false);
        break;
    case VAR_POPURI_PURPLE_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_PURPLE_HEART_EVENT_STATE, CHARACTER_POPURI, value, 2, false);
        break;
    case VAR_POPURI_BLUE_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_BLUE_HEART_EVENT_STATE, CHARACTER_POPURI, value, 3, false);
        break;
    case VAR_POPURI_YELLOW_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_YELLOW_HEART_EVENT_STATE, CHARACTER_POPURI, value, 4, false);
        break;
    case VAR_POPURI_PROPOSAL_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_PROPOSAL_EVENT_STATE, CHARACTER_POPURI, value, 5, false);
        break;
    case VAR_POPURI_MARRIAGE_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_MARRIAGE_STATE, CHARACTER_POPURI, value, 6, false);
        break;
    case VAR_ANN_BLACK_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_BLACK_HEART_EVENT_STATE, CHARACTER_ANN, value, 1, false);
        break;
    case VAR_ANN_PURPLE_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_PURPLE_HEART_EVENT_STATE, CHARACTER_ANN, value, 2, false);
        break;
    case VAR_ANN_BLUE_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_BLUE_HEART_EVENT_STATE, CHARACTER_ANN, value, 3, false);
        break;
    case VAR_ANN_YELLOW_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_YELLOW_HEART_EVENT_STATE, CHARACTER_ANN, value, 4, false);
        break;
    case VAR_ANN_PROPOSAL_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_PROPOSAL_EVENT_STATE, CHARACTER_ANN, value, 5, false);
        break;
    case VAR_ANN_MARRIAGE_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_MARRIAGE_STATE, CHARACTER_ANN, value, 6, false);
        break;
    case VAR_MARY_BLACK_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_BLACK_HEART_EVENT_STATE, CHARACTER_MARY, value, 1, false);
        break;
    case VAR_MARY_PURPLE_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_PURPLE_HEART_EVENT_STATE, CHARACTER_MARY, value, 2, false);
        break;
    case VAR_MARY_BLUE_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_BLUE_HEART_EVENT_STATE, CHARACTER_MARY, value, 3, false);
        break;
    case VAR_MARY_YELLOW_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_YELLOW_HEART_EVENT_STATE, CHARACTER_MARY, value, 4, false);
        break;
    case VAR_MARY_PROPOSAL_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_PROPOSAL_EVENT_STATE, CHARACTER_MARY, value, 5, false);
        break;
    case VAR_MARY_MARRIAGE_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_MARRIAGE_STATE, CHARACTER_MARY, value, 6, false);
        break;
    case VAR_ELLI_BLACK_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_BLACK_HEART_EVENT_STATE, CHARACTER_ELLI, value, 1, false);
        break;
    case VAR_ELLI_PURPLE_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_PURPLE_HEART_EVENT_STATE, CHARACTER_ELLI, value, 2, false);
        break;
    case VAR_ELLI_BLUE_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_BLUE_HEART_EVENT_STATE, CHARACTER_ELLI, value, 3, false);
        break;
    case VAR_ELLI_YELLOW_HEART_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_YELLOW_HEART_EVENT_STATE, CHARACTER_ELLI, value, 4, false);
        break;
    case VAR_ELLI_PROPOSAL_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_PROPOSAL_EVENT_STATE, CHARACTER_ELLI, value, 5, false);
        break;
    case VAR_ELLI_MARRIAGE_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_MARRIAGE_STATE, CHARACTER_ELLI, value, 6, false);
        break;
    case VAR_HARVEST_GODDESS_PROPOSAL_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_HARVEST_GODDESS_PROPOSAL_EVENT_STATE, CHARACTER_HARVEST_GODDESS, value, 5, false);
        break;
    case VAR_HARVEST_GODDESS_WEDDING_AND_NICKNAME_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_HARVEST_GODDESS_WEDDING_AND_NICKNAME_EVENT_STATE, CHARACTER_HARVEST_GODDESS, value, 6, false);
        break;
    case VAR_RICK_KAREN_RIVAL_EVENT_1_STATE:
        UpdateScriptRomanceEvent(this, VAR_RICK_KAREN_RIVAL_EVENT_1_STATE, CHARACTER_KAREN, value, 1, true);
        break;
    case VAR_RICK_KAREN_RIVAL_EVENT_2_STATE:
        UpdateScriptRomanceEvent(this, VAR_RICK_KAREN_RIVAL_EVENT_2_STATE, CHARACTER_KAREN, value, 2, true);
        break;
    case VAR_RICK_KAREN_RIVAL_EVENT_3_STATE:
        UpdateScriptRomanceEvent(this, VAR_RICK_KAREN_RIVAL_EVENT_3_STATE, CHARACTER_KAREN, value, 3, true);
        break;
    case VAR_RICK_KAREN_RIVAL_EVENT_4_STATE:
        UpdateScriptRomanceEvent(this, VAR_RICK_KAREN_RIVAL_EVENT_4_STATE, CHARACTER_KAREN, value, 4, true);
        break;
    case VAR_RICK_KAREN_WEDDING_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_RICK_KAREN_WEDDING_EVENT_STATE, CHARACTER_KAREN, value, 5, true);
        break;
    case VAR_RICK_KAREN_WEDDING_POPURI_INTRO_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_RICK_KAREN_WEDDING_POPURI_INTRO_EVENT_STATE, CHARACTER_KAREN, value, 5, true);
        break;
    case VAR_RICK_KAREN_RIVAL_MARRIAGE_STATE:
        UpdateScriptRomanceEvent(this, VAR_RICK_KAREN_RIVAL_MARRIAGE_STATE, CHARACTER_KAREN, value, 5, true);
        break;
    case VAR_POPURI_KAI_RIVAL_EVENT_1_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_KAI_RIVAL_EVENT_1_STATE, CHARACTER_POPURI, value, 1, true);
        break;
    case VAR_POPURI_KAI_RIVAL_EVENT_2_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_KAI_RIVAL_EVENT_2_STATE, CHARACTER_POPURI, value, 2, true);
        break;
    case VAR_POPURI_KAI_RIVAL_EVENT_3_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_KAI_RIVAL_EVENT_3_STATE, CHARACTER_POPURI, value, 3, true);
        break;
    case VAR_POPURI_KAI_RIVAL_EVENT_4_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_KAI_RIVAL_EVENT_4_STATE, CHARACTER_POPURI, value, 4, true);
        break;
    case VAR_POPURI_KAI_WEDDING_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_KAI_WEDDING_EVENT_STATE, CHARACTER_POPURI, value, 5, true);
        break;
    case VAR_POPURI_KAI_RIVAL_MARRIAGE_STATE:
        UpdateScriptRomanceEvent(this, VAR_POPURI_KAI_RIVAL_MARRIAGE_STATE, CHARACTER_POPURI, value, 5, true);
        break;
    case VAR_ANN_CLIFF_RIVAL_EVENT_1_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_CLIFF_RIVAL_EVENT_1_STATE, CHARACTER_ANN, value, 1, true);
        break;
    case VAR_ANN_CLIFF_RIVAL_EVENT_2_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_CLIFF_RIVAL_EVENT_2_STATE, CHARACTER_ANN, value, 2, true);
        break;
    case VAR_ANN_CLIFF_RIVAL_EVENT_3_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_CLIFF_RIVAL_EVENT_3_STATE, CHARACTER_ANN, value, 3, true);
        break;
    case VAR_ANN_CLIFF_RIVAL_EVENT_4_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_CLIFF_RIVAL_EVENT_4_STATE, CHARACTER_ANN, value, 4, true);
        break;
    case VAR_ANN_CLIFF_WEDDING_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_CLIFF_WEDDING_EVENT_STATE, CHARACTER_ANN, value, 5, true);
        break;
    case VAR_ANN_CLIFF_RIVAL_MARRIAGE_STATE:
        UpdateScriptRomanceEvent(this, VAR_ANN_CLIFF_RIVAL_MARRIAGE_STATE, CHARACTER_ANN, value, 5, true);
        break;
    case VAR_MARY_GRAY_RIVAL_EVENT_1_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_GRAY_RIVAL_EVENT_1_STATE, CHARACTER_MARY, value, 1, true);
        break;
    case VAR_MARY_GRAY_RIVAL_EVENT_2_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_GRAY_RIVAL_EVENT_2_STATE, CHARACTER_MARY, value, 2, true);
        break;
    case VAR_MARY_GRAY_RIVAL_EVENT_3_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_GRAY_RIVAL_EVENT_3_STATE, CHARACTER_MARY, value, 3, true);
        break;
    case VAR_MARY_GRAY_RIVAL_EVENT_4_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_GRAY_RIVAL_EVENT_4_STATE, CHARACTER_MARY, value, 4, true);
        break;
    case VAR_MARY_GRAY_WEDDING_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_GRAY_WEDDING_EVENT_STATE, CHARACTER_MARY, value, 5, true);
        break;
    case VAR_MARY_GRAY_RIVAL_MARRIAGE_STATE:
        UpdateScriptRomanceEvent(this, VAR_MARY_GRAY_RIVAL_MARRIAGE_STATE, CHARACTER_MARY, value, 5, true);
        break;
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_1_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_DOCTOR_RIVAL_EVENT_1_STATE, CHARACTER_ELLI, value, 1, true);
        break;
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_2_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_DOCTOR_RIVAL_EVENT_2_STATE, CHARACTER_ELLI, value, 2, true);
        break;
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_3_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_DOCTOR_RIVAL_EVENT_3_STATE, CHARACTER_ELLI, value, 3, true);
        break;
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_4_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_DOCTOR_RIVAL_EVENT_4_STATE, CHARACTER_ELLI, value, 4, true);
        break;
    case VAR_ELLI_DOCTOR_WEDDING_EVENT_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_DOCTOR_WEDDING_EVENT_STATE, CHARACTER_ELLI, value, 5, true);
        break;
    case VAR_ELLI_DOCTOR_RIVAL_MARRIAGE_STATE:
        UpdateScriptRomanceEvent(this, VAR_ELLI_DOCTOR_RIVAL_MARRIAGE_STATE, CHARACTER_ELLI, value, 5, true);
        break;
    case VAR_KAREN_NICKNAME_EVENT_STATE:
        save->event_state.karen_nickname_event_state = value;
        break;
    case VAR_POPURI_NICKNAME_EVENT_STATE:
        save->event_state.popuri_nickname_event_state = value;
        break;
    case VAR_ANN_NICKNAME_EVENT_STATE:
        save->event_state.ann_nickname_event_state = value;
        break;
    case VAR_MARY_NICKNAME_EVENT_STATE:
        save->event_state.mary_nickname_event_state = value;
        break;
    case VAR_ELLI_NICKNAME_EVENT_STATE:
        save->event_state.elli_nickname_event_state = value;
        break;
    case VAR_KAREN_PURPLE_HEART_EVENT_CHOICE:
        save->event_state.karen_purple_heart_event_choice = value;
        break;
    case VAR_POPURI_BLUE_HEART_EVENT_CHOICE:
        save->event_state.popuri_blue_heart_event_choice = value;
        break;
    case VAR_POPURI_YELLOW_HEART_EVENT_CHOICE:
        save->event_state.popuri_yellow_heart_event_choice = value;
        break;
    case VAR_ANN_PURPLE_HEART_EVENT_CHOICE:
        save->event_state.ann_purple_heart_event_choice = value;
        break;
    case VAR_ANN_BLUE_HEART_EVENT_CHOICE:
        save->event_state.ann_blue_heart_event_choice = value;
        break;
    case VAR_ANN_YELLOW_HEART_EVENT_CHOICE:
        save->event_state.ann_yellow_heart_event_choice = value;
        break;
    case VAR_MARY_PURPLE_HEART_EVENT_CHOICE:
        save->event_state.mary_purple_heart_event_choice = value;
        break;
    case VAR_ELLI_BLUE_HEART_EVENT_CHOICE:
        save->event_state.elli_blue_heart_event_choice = value;
        break;
    case VAR_RICK_KAREN_WEDDING_ATTENDANCE_DEFERRED:
        save->event_state.rick_karen_wedding_attendance_deferred = value;
        break;
    case VAR_POPURI_KAI_WEDDING_ATTENDANCE_DEFERRED:
        save->event_state.popuri_kai_wedding_attendance_deferred = value;
        break;
    case VAR_ANN_CLIFF_WEDDING_ATTENDANCE_DEFERRED:
        save->event_state.ann_cliff_wedding_attendance_deferred = value;
        break;
    case VAR_MARY_GRAY_WEDDING_ATTENDANCE_DEFERRED:
        save->event_state.mary_gray_wedding_attendance_deferred = value;
        break;
    case VAR_ELLI_DOCTOR_WEDDING_ATTENDANCE_DEFERRED:
        save->event_state.elli_doctor_wedding_attendance_deferred = value;
        break;
    case VAR_RICK_KAREN_WEDDING_MISSED:
        save->event_state.rick_karen_wedding_missed = value;
        break;
    case VAR_POPURI_KAI_WEDDING_MISSED:
        save->event_state.popuri_kai_wedding_missed = value;
        break;
    case VAR_ANN_CLIFF_WEDDING_MISSED:
        save->event_state.ann_cliff_wedding_missed = value;
        break;
    case VAR_MARY_GRAY_WEDDING_MISSED:
        save->event_state.mary_gray_wedding_missed = value;
        break;
    case VAR_ELLI_DOCTOR_WEDDING_MISSED:
        save->event_state.elli_doctor_wedding_missed = value;
        break;
    case VAR_TV_SHOPPING_REFRIGERATOR_DELIVERY_STATE:
        save->event_state.tv_shopping_refrigerator_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_SHELF_DELIVERY_STATE:
        save->event_state.tv_shopping_shelf_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_KITCHEN_DELIVERY_STATE:
        save->event_state.tv_shopping_kitchen_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_CARPET_DELIVERY_STATE:
        save->event_state.tv_shopping_carpet_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_LARGE_BED_DELIVERY_STATE:
        save->event_state.tv_shopping_large_bed_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_KNIFE_DELIVERY_STATE:
        save->event_state.tv_shopping_knife_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_FRYING_PAN_DELIVERY_STATE:
        save->event_state.tv_shopping_frying_pan_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_POT_DELIVERY_STATE:
        save->event_state.tv_shopping_pot_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_MIXER_DELIVERY_STATE:
        save->event_state.tv_shopping_mixer_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_WHISK_DELIVERY_STATE:
        save->event_state.tv_shopping_whisk_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_ROLLING_PIN_DELIVERY_STATE:
        save->event_state.tv_shopping_rolling_pin_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_OVEN_DELIVERY_STATE:
        save->event_state.tv_shopping_oven_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_SEASONING_SET_DELIVERY_STATE:
        save->event_state.tv_shopping_seasoning_set_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_POWER_BERRY_DELIVERY_STATE:
        save->event_state.tv_shopping_power_berry_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_MIRROR_DELIVERY_STATE:
        save->event_state.tv_shopping_mirror_delivery_state = value;
        break;
    case VAR_TV_SHOPPING_CLOCK_DELIVERY_STATE:
        save->event_state.tv_shopping_clock_delivery_state = value;
        break;
    case VAR_POPURI_ANNIVERSARY_EVENT_STATE:
        save->event_state.popuri_anniversary_event_state = value;
        break;
    case VAR_POPURI_ANNIVERSARY_MORNING_REMINDER_STATE:
        save->event_state.popuri_anniversary_morning_reminder_state = value;
        break;
    case VAR_ANN_ANNIVERSARY_EVENT_STATE:
        save->event_state.ann_anniversary_event_state = value;
        break;
    case VAR_ANN_ANNIVERSARY_MORNING_REMINDER_STATE:
        save->event_state.ann_anniversary_morning_reminder_state = value;
        break;
    case VAR_ELLI_ANNIVERSARY_EVENT_STATE:
        save->event_state.elli_anniversary_event_state = value;
        break;
    case VAR_ELLI_ANNIVERSARY_MORNING_REMINDER_STATE:
        save->event_state.elli_anniversary_morning_reminder_state = value;
        break;
    case VAR_KAREN_ANNIVERSARY_EVENT_STATE:
        save->event_state.karen_anniversary_event_state = value;
        break;
    case VAR_KAREN_ANNIVERSARY_MORNING_REMINDER_STATE:
        save->event_state.karen_anniversary_morning_reminder_state = value;
        break;
    case VAR_MARY_ANNIVERSARY_EVENT_STATE:
        save->event_state.mary_anniversary_event_state = value;
        break;
    case VAR_MARY_ANNIVERSARY_MORNING_REMINDER_STATE:
        save->event_state.mary_anniversary_morning_reminder_state = value;
        break;
    case VAR_POPURI_CHILD_BIRTHDAY_EVENT_STATE:
        save->event_state.popuri_child_birthday_event_state = value;
        break;
    case VAR_ANN_CHILD_BIRTHDAY_EVENT_STATE:
        save->event_state.ann_child_birthday_event_state = value;
        break;
    case VAR_ELLI_CHILD_BIRTHDAY_EVENT_STATE:
        save->event_state.elli_child_birthday_event_state = value;
        break;
    case VAR_KAREN_CHILD_BIRTHDAY_EVENT_STATE:
        save->event_state.karen_child_birthday_event_state = value;
        break;
    case VAR_MARY_CHILD_BIRTHDAY_EVENT_STATE:
        save->event_state.mary_child_birthday_event_state = value;
        break;
    case VAR_POPURI_FAMILY_EVENT_CHILD_STAGE_1_STATE:
        save->event_state.popuri_family_event_child_stage_1_state = value;
        break;
    case VAR_ANN_FAMILY_EVENT_CHILD_STAGE_1_STATE:
        save->event_state.ann_family_event_child_stage_1_state = value;
        break;
    case VAR_ELLI_FAMILY_EVENT_CHILD_STAGE_1_STATE:
        save->event_state.elli_family_event_child_stage_1_state = value;
        break;
    case VAR_KAREN_FAMILY_EVENT_CHILD_STAGE_1_STATE:
        save->event_state.karen_family_event_child_stage_1_state = value;
        break;
    case VAR_MARY_FAMILY_EVENT_CHILD_STAGE_1_STATE:
        save->event_state.mary_family_event_child_stage_1_state = value;
        break;
    case VAR_POPURI_FAMILY_EVENT_CHILD_STAGE_2_STATE:
        save->event_state.popuri_family_event_child_stage_2_state = value;
        break;
    case VAR_ANN_FAMILY_EVENT_CHILD_STAGE_2_STATE:
        save->event_state.ann_family_event_child_stage_2_state = value;
        break;
    case VAR_ELLI_FAMILY_EVENT_CHILD_STAGE_2_STATE:
        save->event_state.elli_family_event_child_stage_2_state = value;
        break;
    case VAR_KAREN_FAMILY_EVENT_CHILD_STAGE_2_STATE:
        save->event_state.karen_family_event_child_stage_2_state = value;
        break;
    case VAR_MARY_FAMILY_EVENT_CHILD_STAGE_2_STATE:
        save->event_state.mary_family_event_child_stage_2_state = value;
        break;
    case VAR_POPURI_PREGNANCY_EVENT_STATE:
        save->event_state.popuri_pregnancy_event_state = value;
        break;
    case VAR_ANN_PREGNANCY_EVENT_STATE:
        save->event_state.ann_pregnancy_event_state = value;
        break;
    case VAR_ELLI_PREGNANCY_EVENT_STATE:
        save->event_state.elli_pregnancy_event_state = value;
        break;
    case VAR_KAREN_PREGNANCY_EVENT_STATE:
        save->event_state.karen_pregnancy_event_state = value;
        break;
    case VAR_MARY_PREGNANCY_EVENT_STATE:
        save->event_state.mary_pregnancy_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_PREGNANCY_EVENT_STATE:
        save->event_state.harvest_goddess_pregnancy_event_state = value;
        break;
    case VAR_POPURI_CHILDBIRTH_EVENT_STATE:
        save->event_state.popuri_childbirth_event_state = value;
        break;
    case VAR_ANN_CHILDBIRTH_EVENT_STATE:
        save->event_state.ann_childbirth_event_state = value;
        break;
    case VAR_ELLI_CHILDBIRTH_EVENT_STATE:
        save->event_state.elli_childbirth_event_state = value;
        break;
    case VAR_KAREN_CHILDBIRTH_EVENT_STATE:
        save->event_state.karen_childbirth_event_state = value;
        break;
    case VAR_MARY_CHILDBIRTH_EVENT_STATE:
        save->event_state.mary_childbirth_event_state = value;
        break;
    case VAR_POPURI_CHILD_FIRST_STEPS_EVENT_STATE:
        save->event_state.popuri_child_first_steps_event_state = value;
        break;
    case VAR_ANN_CHILD_FIRST_STEPS_EVENT_STATE:
        save->event_state.ann_child_first_steps_event_state = value;
        break;
    case VAR_ELLI_CHILD_FIRST_STEPS_EVENT_STATE:
        save->event_state.elli_child_first_steps_event_state = value;
        break;
    case VAR_KAREN_CHILD_FIRST_STEPS_EVENT_STATE:
        save->event_state.karen_child_first_steps_event_state = value;
        break;
    case VAR_MARY_CHILD_FIRST_STEPS_EVENT_STATE:
        save->event_state.mary_child_first_steps_event_state = value;
        break;
    case VAR_POPURI_SPOUSE_COLLAPSE_EVENT_STATE:
        save->event_state.popuri_spouse_collapse_event_state = value;
        break;
    case VAR_ANN_SPOUSE_COLLAPSE_EVENT_STATE:
        save->event_state.ann_spouse_collapse_event_state = value;
        break;
    case VAR_ELLI_SPOUSE_COLLAPSE_EVENT_STATE:
        save->event_state.elli_spouse_collapse_event_state = value;
        break;
    case VAR_KAREN_SPOUSE_COLLAPSE_EVENT_STATE:
        save->event_state.karen_spouse_collapse_event_state = value;
        break;
    case VAR_MARY_SPOUSE_COLLAPSE_EVENT_STATE:
        save->event_state.mary_spouse_collapse_event_state = value;
        break;
    case VAR_POPURI_CHILD_INJURY_EVENT_STATE:
        save->event_state.popuri_child_injury_event_state = value;
        break;
    case VAR_ANN_CHILD_INJURY_EVENT_STATE:
        save->event_state.ann_child_injury_event_state = value;
        break;
    case VAR_ELLI_CHILD_INJURY_EVENT_STATE:
        save->event_state.elli_child_injury_event_state = value;
        break;
    case VAR_KAREN_CHILD_INJURY_EVENT_STATE:
        save->event_state.karen_child_injury_event_state = value;
        break;
    case VAR_MARY_CHILD_INJURY_EVENT_STATE:
        save->event_state.mary_child_injury_event_state = value;
        break;
    case VAR_BARLEY_FOAL_OFFER_EVENT_STATE:
        save->event_state.barley_foal_offer_event_state = value;
        break;
    case VAR_BARLEY_HORSE_YEAR_EVALUATION_EVENT_STATE:
        save->event_state.barley_horse_year_evaluation_event_state = value;
        break;
    case VAR_DAYS_SINCE_FAILED_HORSE_YEAR_EVALUATION:
        save->event_state.days_since_failed_horse_year_evaluation = value;
        break;
    case VAR_BARLEY_REPLACEMENT_FOAL_EVENT_STATE:
        save->event_state.barley_replacement_foal_event_state = value;
        break;
    case VAR_UNKNOWN_001:
        save->event_state.unknown_001 = value;
        break;
    case VAR_UNKNOWN_002:
        save->event_state.unknown_002 = value;
        break;
    case VAR_FESTIVAL_DAY_ANNOUNCEMENT_EVENT_STATE:
        save->event_state.festival_day_announcement_event_state = value;
        break;
    case VAR_PLAYER_COLLAPSE_RECOVERY_EVENT_STATE:
        save->event_state.player_collapse_recovery_event_state = value;
        break;
    case VAR_RICK_AND_POPURI_RUSH_TO_SICK_LILLIA_EVENT_STATE:
        save->event_state.rick_and_popuri_rush_to_sick_lillia_event_state = value;
        break;
    case VAR_RICK_AND_POPURI_SICK_LILLIA_FOLLOWUP_STATE:
        save->event_state.rick_and_popuri_sick_lillia_followup_state = value;
        break;
    case VAR_LILLIA_READS_RODS_LETTER_EVENT_STATE:
        save->event_state.lillia_reads_rods_letter_event_state = value;
        break;
    case VAR_RICK_CONFRONTS_KAI_ABOUT_POPURI_EVENT_STATE:
        save->event_state.rick_confronts_kai_about_popuri_event_state = value;
        break;
    case VAR_KAREN_COMFORTS_LONELY_RICK_EVENT_STATE:
        save->event_state.karen_comforts_lonely_rick_event_state = value;
        break;
    case VAR_POPURI_ASKS_KAI_FOR_NECKLACE_EVENT_STATE:
        save->event_state.popuri_asks_kai_for_necklace_event_state = value;
        break;
    case VAR_POPURI_PLANS_LILLIA_BIRTHDAY_GIFT_EVENT_STATE:
        save->event_state.popuri_plans_lillia_birthday_gift_event_state = value;
        break;
    case VAR_BARLEY_AND_DOUG_DISCUSS_JOANNAS_PHONE_CALL_EVENT_STATE:
        save->event_state.barley_and_doug_discuss_joannas_phone_call_event_state = value;
        break;
    case VAR_UNKNOWN_003:
        save->event_state.unknown_003 = value;
        break;
    case VAR_UNKNOWN_004:
        save->event_state.unknown_004 = value;
        break;
    case VAR_MAY_PHONE_CALL_WITH_JOANNA_EVENT_STATE:
        save->event_state.may_phone_call_with_joanna_event_state = value;
        break;
    case VAR_SAIBARA_VISITS_ELLEN_EVENT_1_STATE:
        save->event_state.saibara_visits_ellen_event_1_state = value;
        break;
    case VAR_SAIBARA_VISITS_ELLEN_EVENT_2_STATE:
        save->event_state.saibara_visits_ellen_event_2_state = value;
        break;
    case VAR_GRAY_AND_KAI_FRIENDSHIP_EVENT_STATE:
        save->event_state.gray_and_kai_friendship_event_state = value;
        break;
    case VAR_UNKNOWN_005:
        save->event_state.unknown_005 = value;
        break;
    case VAR_DUKE_GRAPE_HARVEST_INVITATION_EVENT_STATE:
        save->event_state.duke_grape_harvest_invitation_event_state = value;
        break;
    case VAR_TOLD_CLIFF_ABOUT_GRAPE_HARVEST_JOB:
        save->event_state.told_cliff_about_grape_harvest_job = value;
        break;
    case VAR_TOLD_GRAY_ABOUT_GRAPE_HARVEST_JOB:
        save->event_state.told_gray_about_grape_harvest_job = value;
        break;
    case VAR_TOLD_BASIL_ABOUT_GRAPE_HARVEST_JOB:
        save->event_state.told_basil_about_grape_harvest_job = value;
        break;
    case VAR_TOLD_JEFF_ABOUT_GRAPE_HARVEST_JOB:
        save->event_state.told_jeff_about_grape_harvest_job = value;
        break;
    case VAR_TOLD_CARTER_ABOUT_GRAPE_HARVEST_JOB:
        save->event_state.told_carter_about_grape_harvest_job = value;
        break;
    case VAR_CLIFF_PERMANENT_WINERY_JOB_EVENT_STATE:
        save->event_state.cliff_permanent_winery_job_event_state = value;
        break;
    case VAR_CLIFF_WINERY_EMPLOYMENT_STATUS:
        save->event_state.cliff_winery_employment_status = value;
        break;
    case VAR_DUKE_AND_MANNA_MISSING_JUICE_ARGUMENT_EVENT_STATE:
        save->event_state.duke_and_manna_missing_juice_argument_event_state = value;
        break;
    case VAR_MANNA_FLATTERS_JEFF_EVENT_STATE:
        save->event_state.manna_flatters_jeff_event_state = value;
        break;
    case VAR_BASIL_LETTER_ADVICE_EVENT_STATE:
        save->event_state.basil_letter_advice_event_state = value;
        break;
    case VAR_BASIL_LETTER_ADVICE_CHOICE:
        save->event_state.basil_letter_advice_choice = value;
        break;
    case VAR_BASIL_PUBLISHING_AWARD_EVENT_STATE:
        save->event_state.basil_publishing_award_event_state = value;
        break;
    case VAR_ANNA_COOKING_LESSONS_INVITATION_EVENT_STATE:
        save->event_state.anna_cooking_lessons_invitation_event_state = value;
        break;
    case VAR_ANNA_COOKING_LESSONS_ACCEPTED:
        save->event_state.anna_cooking_lessons_accepted = value;
        break;
    case VAR_ANNA_COOKING_LESSON_EVENT_STATE:
        save->event_state.anna_cooking_lesson_event_state = value;
        break;
    case VAR_ANNA_COOKING_LESSONS_COMPLETED_COUNT:
        save->event_state.anna_cooking_lessons_completed_count = value;
        break;
    case VAR_MARY_AND_GRAY_BOOK_AND_HEALTH_EVENT_STATE:
        save->event_state.mary_and_gray_book_and_health_event_state = value;
        break;
    case VAR_MARY_MARRIED_LIFE_AND_WRITING_EVENT_STATE:
        save->event_state.mary_married_life_and_writing_event_state = value;
        break;
    case VAR_FARM_INTRODUCTION_AND_SHIPPING_TUTORIAL_STATE:
        save->event_state.farm_introduction_and_shipping_tutorial_state = value;
        break;
    case VAR_THOMAS_RANDOM_ITEM_REQUEST_EVENT_STATE:
        save->event_state.thomas_random_item_request_event_state = value;
        break;
    case VAR_THOMAS_RANDOM_ITEM_REQUESTED_ITEM_INDEX:
        save->event_state.thomas_random_item_requested_item_index = value;
        break;
    case VAR_THOMAS_RANDOM_ITEM_REQUEST_CHOICE:
        save->event_state.thomas_random_item_request_choice = value;
        break;
    case VAR_THOMAS_RANDOM_ITEM_REQUEST_DELIVERY_STATE:
        save->event_state.thomas_random_item_request_delivery_state = value;
        break;
    case VAR_HARRIS_AJA_LETTER_ADVICE_EVENT_STATE:
        save->event_state.harris_aja_letter_advice_event_state = value;
        break;
    case VAR_HARRIS_AJA_LETTER_ADVICE_CHOICE:
        save->event_state.harris_aja_letter_advice_choice = value;
        break;
    case VAR_DAYS_SINCE_HARRIS_AJA_LETTER_ADVICE:
        save->event_state.days_since_harris_aja_letter_advice = value;
        break;
    case VAR_HARRIS_AJA_LETTER_REJECTION_FOLLOWUP_STATE:
        save->event_state.harris_aja_letter_rejection_followup_state = value;
        break;
    case VAR_ELLEN_WHITE_FLOWER_LEGEND_EVENT_STATE:
        save->event_state.ellen_white_flower_legend_event_state = value;
        break;
    case VAR_ELLEN_WHITE_FLOWER_DISCOVERY_EVENT_STATE:
        save->event_state.ellen_white_flower_discovery_event_state = value;
        break;
    case VAR_ELLEN_GRANDFATHERS_HIDDEN_LETTER_EVENT_STATE:
        save->event_state.ellen_grandfathers_hidden_letter_event_state = value;
        break;
    case VAR_ELLEN_KNITS_STOCKING_EVENT_STATE:
        save->event_state.ellen_knits_stocking_event_state = value;
        break;
    case VAR_ELLEN_STOCKING_YARN_SPECIAL_RESPONSE_BLOCKED:
        save->event_state.ellen_stocking_yarn_special_response_blocked = value;
        break;
    case VAR_UNKNOWN_006:
        save->event_state.unknown_006 = value;
        break;
    case VAR_ELLI_AND_STU_PLAY_TOGETHER_EVENT_STATE:
        save->event_state.elli_and_stu_play_together_event_state = value;
        break;
    case VAR_WON_OFFERS_TO_BUY_JEFFS_PAINTING_EVENT_STATE:
        save->event_state.won_offers_to_buy_jeffs_painting_event_state = value;
        break;
    case VAR_JEFF_AND_SASHA_STORE_CREDIT_LESSON_EVENT_STATE:
        save->event_state.jeff_and_sasha_store_credit_lesson_event_state = value;
        break;
    case VAR_MANNA_AJAS_DEPARTURE_ADVICE_FROM_FRIENDS_EVENT_STATE:
        save->event_state.manna_ajas_departure_advice_from_friends_event_state = value;
        break;
    case VAR_LILLIA_AND_SASHA_REMINISCE_ABOUT_JEFFS_MARRIAGE_EVENT_STATE:
        save->event_state.lillia_and_sasha_reminisce_about_jeffs_marriage_event_state = value;
        break;
    case VAR_KAREN_AND_DUKE_DRINKING_CONTEST_EVENT_STATE:
        save->event_state.karen_and_duke_drinking_contest_event_state = value;
        break;
    case VAR_WON_AND_KAREN_FIRST_MEETING_AT_ZACKS_HOUSE_EVENT_STATE:
        save->event_state.won_and_karen_first_meeting_at_zacks_house_event_state = value;
        break;
    case VAR_DOCTOR_REFLECTS_ON_PARENTS_AND_MEDICAL_CALLING_EVENT_STATE:
        save->event_state.doctor_reflects_on_parents_and_medical_calling_event_state = value;
        break;
    case VAR_JEFF_BLOOD_TYPE_CORRECTION_EVENT_STATE:
        save->event_state.jeff_blood_type_correction_event_state = value;
        break;
    case VAR_ELLI_STUDIES_MEDICINE_FOR_ELLENS_LEGS_EVENT_STATE:
        save->event_state.elli_studies_medicine_for_ellens_legs_event_state = value;
        break;
    case VAR_ELLI_TREATS_STUS_COLD_EVENT_STATE:
        save->event_state.elli_treats_stus_cold_event_state = value;
        break;
    case VAR_CARTER_CONFESSIONAL_DREAM_PREDICTS_GOOD_FORTUNE_EVENT_STATE:
        save->event_state.carter_confessional_dream_predicts_good_fortune_event_state = value;
        break;
    case VAR_CARTER_CHURCH_BACK_DOOR_MUSHROOM_SECRET_EVENT_STATE:
        save->event_state.carter_church_back_door_mushroom_secret_event_state = value;
        break;
    case VAR_PLAYER_SNEAKS_PAST_SLEEPING_CARTER_EVENT_STATE:
        save->event_state.player_sneaks_past_sleeping_carter_event_state = value;
        break;
    case VAR_CLIFF_COLLAPSES_IN_SNOW_EVENT_STATE:
        save->event_state.cliff_collapses_in_snow_event_state = value;
        break;
    case VAR_CLIFF_COLLAPSE_FOLLOWUP_EVENT_STATE:
        save->event_state.cliff_collapse_followup_event_state = value;
        break;
    case VAR_CLIFF_COLLAPSE_FOLLOWUP_DELAY_DAY_COUNTER:
        save->event_state.cliff_collapse_followup_delay_day_counter = value;
        break;
    case VAR_CLIFF_LEAVES_MINERAL_TOWN_EVENT_STATE:
        save->event_state.cliff_leaves_mineral_town_event_state = value;
        break;
    case VAR_ANN_MOTHERS_DEATH_ANNIVERSARY_EVENT_STATE:
        save->event_state.ann_mothers_death_anniversary_event_state = value;
        break;
    case VAR_DOUG_AND_DUKE_ARGUMENT_EVENT_STATE:
        save->event_state.doug_and_duke_argument_event_state = value;
        break;
    case VAR_DOUG_AND_DUKE_ARGUMENT_CHOICE:
        save->event_state.doug_and_duke_argument_choice = value;
        break;
    case VAR_ANN_GIVES_DOUG_BIRTHDAY_PRESENT_EVENT_STATE:
        save->event_state.ann_gives_doug_birthday_present_event_state = value;
        break;
    case VAR_ANN_AND_CLIFF_SIBLING_COMPARISON_ARGUMENT_EVENT_STATE:
        save->event_state.ann_and_cliff_sibling_comparison_argument_event_state = value;
        break;
    case VAR_POPURI_BRINGS_CUSTOMERS_TO_KAIS_BEACH_CAFE_EVENT_STATE:
        save->event_state.popuri_brings_customers_to_kais_beach_cafe_event_state = value;
        break;
    case VAR_KAI_RETURNS_FOR_SUMMER_EVENT_STATE:
        save->event_state.kai_returns_for_summer_event_state = value;
        break;
    case VAR_KAI_RETURN_GREETING_EVENT_STATE:
        save->event_state.kai_return_greeting_event_state = value;
        break;
    case VAR_KAI_LEAVES_AFTER_SUMMER_EVENT_STATE:
        save->event_state.kai_leaves_after_summer_event_state = value;
        break;
    case VAR_GOTZ_LOSES_MOTIVATION_EVENT_STATE:
        save->event_state.gotz_loses_motivation_event_state = value;
        break;
    case VAR_GOTZ_WORK_SUSPENDED:
        save->event_state.gotz_work_suspended = value;
        break;
    case VAR_GOTZ_REGAINS_MOTIVATION_EVENT_STATE:
        save->event_state.gotz_regains_motivation_event_state = value;
        break;
    case VAR_GOTZ_AND_HARRIS_PATROL_DISCUSSION_EVENT_STATE:
        save->event_state.gotz_and_harris_patrol_discussion_event_state = value;
        break;
    case VAR_ZACK_VISITS_SICK_LILLIA_EVENT_STATE:
        save->event_state.zack_visits_sick_lillia_event_state = value;
        break;
    case VAR_ZACK_GIVES_FISHING_ROD_EVENT_STATE:
        save->event_state.zack_gives_fishing_rod_event_state = value;
        break;
    case VAR_ZACK_CONGRATULATES_CATCHING_EVERY_FISH_EVENT_STATE:
        save->event_state.zack_congratulates_catching_every_fish_event_state = value;
        break;
    case VAR_WON_INTRODUCTION_EVENT_STATE:
        save->event_state.won_introduction_event_state = value;
        break;
    case VAR_WON_APPLE_CHALLENGE_EVENT_STATE:
        save->event_state.won_apple_challenge_event_state = value;
        break;
    case VAR_WON_VASE_PURCHASE_EVENT_STATE:
        save->event_state.won_vase_purchase_event_state = value;
        break;
    case VAR_UNKNOWN_007:
        save->event_state.unknown_007 = value;
        break;
    case VAR_VAN_INTRODUCTION_EVENT_STATE:
        save->event_state.van_introduction_event_state = value;
        break;
    case VAR_UNKNOWN_008:
        save->event_state.unknown_008 = value;
        break;
    case VAR_UNKNOWN_009:
        save->event_state.unknown_009 = value;
        break;
    case VAR_LOU_OR_RUBY_INTRODUCTION_EVENT_STATE:
        save->event_state.lou_or_ruby_introduction_event_state = value;
        break;
    case VAR_UNKNOWN_010:
        save->event_state.unknown_010 = value;
        break;
    case VAR_UNKNOWN_011:
        save->event_state.unknown_011 = value;
        break;
    case VAR_HARVEST_SPRITE_TEA_PARTY_EVENT_STATE:
        save->event_state.harvest_sprite_tea_party_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_FIRST_OFFERING_EVENT_STATE:
        save->event_state.harvest_goddess_first_offering_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_TEN_OFFERINGS_MATCHMAKING_EVENT_STATE:
        save->event_state.harvest_goddess_ten_offerings_matchmaking_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_CHOSEN_AS_FAVORITE_VALUE:
        save->event_state.harvest_goddess_chosen_as_favorite_value = value;
        break;
    case VAR_HARVEST_GODDESS_TEN_OFFERINGS_POWER_BERRY_STATE:
        save->event_state.harvest_goddess_ten_offerings_power_berry_state = value;
        break;
    case VAR_HARVEST_GODDESS_JEWEL_EXCHANGE_STATE:
        save->event_state.harvest_goddess_jewel_exchange_state = value;
        break;
    case VAR_UNKNOWN_012:
        save->event_state.unknown_012 = value;
        break;
    case VAR_KAPPA_FIRST_CUCUMBER_OFFERING_STATE:
        save->event_state.kappa_first_cucumber_offering_state = value;
        break;
    case VAR_COLLECT_POWER_BERRY_EVENT_STATE:
        save->event_state.collect_power_berry_event_state = value;
        break;
    case VAR_KAPPA_MYSTIC_BERRY_REWARD_STATE:
        save->event_state.kappa_mystic_berry_reward_state = value;
        break;
    case VAR_KAPPA_DAILY_APPEARANCE_EVENT_STATE:
        save->event_state.kappa_daily_appearance_event_state = value;
        break;
    case VAR_KAPPA_JEWEL_EXCHANGE_STATE:
        save->event_state.kappa_jewel_exchange_state = value;
        break;
    case VAR_UNKNOWN_013:
        save->event_state.unknown_013 = value;
        break;
    case VAR_UNKNOWN_SLOT_334:
        save->event_state.unknown_slot_334 = value;
        break;
    case VAR_UNKNOWN_014:
        save->event_state.unknown_014 = value;
        break;
    case VAR_UNKNOWN_015:
        save->event_state.unknown_015 = value;
        break;
    case VAR_GOLDEN_LUMBER_ANGER_DIALOGUE_VARIANT_STATE:
        save->event_state.golden_lumber_anger_dialogue_variant_state = value;
        break;
    case VAR_GOLDEN_LUMBER_ANGER_EVENT_TODAY_STATE:
        save->event_state.golden_lumber_anger_event_today_state = value;
        break;
    case VAR_JEWELS_OF_TRUTH_EXCHANGE_RETRY_STATE:
        save->event_state.jewels_of_truth_exchange_retry_state = value;
        break;
    case VAR_JEWELS_OF_TRUTH_FOUND_COUNT:
        save->event_state.jewels_of_truth_found_count = value;
        break;
    case VAR_JEWELS_OF_TRUTH_REWARD_STATE:
        save->event_state.jewels_of_truth_reward_state = value;
        break;
    case VAR_SHOOTING_STAR_WISH_EVENT_STATE:
        save->event_state.shooting_star_wish_event_state = value;
        break;
    case VAR_UNKNOWN_016:
        save->event_state.unknown_016 = value;
        break;
    case VAR_UNKNOWN_017:
        save->event_state.unknown_017 = value;
        break;
    case VAR_ACHIEVEMENT_WALKED_10000_STEPS_STATE:
        save->event_state.achievement_walked_10000_steps_state = value;
        break;
    case VAR_ACHIEVEMENT_WALKED_100000_STEPS_STATE:
        save->event_state.achievement_walked_100000_steps_state = value;
        break;
    case VAR_ACHIEVEMENT_WALKED_1000000_STEPS_STATE:
        save->event_state.achievement_walked_1000000_steps_state = value;
        break;
    case VAR_ACHIEVEMENT_WALKED_10000000_STEPS_STATE:
        save->event_state.achievement_walked_10000000_steps_state = value;
        break;
    case VAR_ACHIEVEMENT_WALKED_100000000_STEPS_STATE:
        save->event_state.achievement_walked_100000000_steps_state = value;
        break;
    case VAR_ACHIEVEMENT_WALKED_1000000000_STEPS_STATE:
        save->event_state.achievement_walked_1000000000_steps_state = value;
        break;
    case VAR_ACHIEVEMENT_SHIPPED_10000_ITEMS_STATE:
        save->event_state.achievement_shipped_10000_items_state = value;
        break;
    case VAR_ACHIEVEMENT_SHIPPED_100000_ITEMS_STATE:
        save->event_state.achievement_shipped_100000_items_state = value;
        break;
    case VAR_ACHIEVEMENT_SHIPPED_1000000_ITEMS_STATE:
        save->event_state.achievement_shipped_1000000_items_state = value;
        break;
    case VAR_ACHIEVEMENT_SHIPPED_10000000_ITEMS_STATE:
        save->event_state.achievement_shipped_10000000_items_state = value;
        break;
    case VAR_ACHIEVEMENT_SHIPPED_100000000_ITEMS_STATE:
        save->event_state.achievement_shipped_100000000_items_state = value;
        break;
    case VAR_ACHIEVEMENT_SHIPPED_1000000000_ITEMS_STATE:
        save->event_state.achievement_shipped_1000000000_items_state = value;
        break;
    case VAR_ACHIEVEMENT_SHIPPED_EVERY_ITEM_KIND_STATE:
        save->event_state.achievement_shipped_every_item_kind_state = value;
        break;
    case VAR_ACHIEVEMENT_CAUGHT_10000_FISH_STATE:
        save->event_state.achievement_caught_10000_fish_state = value;
        break;
    case VAR_ACHIEVEMENT_CAUGHT_100000_FISH_STATE:
        save->event_state.achievement_caught_100000_fish_state = value;
        break;
    case VAR_ACHIEVEMENT_CAUGHT_1000000_FISH_STATE:
        save->event_state.achievement_caught_1000000_fish_state = value;
        break;
    case VAR_ACHIEVEMENT_CAUGHT_10000000_FISH_STATE:
        save->event_state.achievement_caught_10000000_fish_state = value;
        break;
    case VAR_ACHIEVEMENT_CAUGHT_100000000_FISH_STATE:
        save->event_state.achievement_caught_100000000_fish_state = value;
        break;
    case VAR_ACHIEVEMENT_CAUGHT_1000000000_FISH_STATE:
        save->event_state.achievement_caught_1000000000_fish_state = value;
        break;
    case VAR_ACHIEVEMENT_CAUGHT_EVERY_FISH_SPECIES_STATE:
        save->event_state.achievement_caught_every_fish_species_state = value;
        break;
    case VAR_ACHIEVEMENT_REACHED_SPRING_MINE_B100_STATE:
        save->event_state.achievement_reached_spring_mine_b100_state = value;
        break;
    case VAR_ACHIEVEMENT_REACHED_SPRING_MINE_B200_STATE:
        save->event_state.achievement_reached_spring_mine_b200_state = value;
        break;
    case VAR_ACHIEVEMENT_REACHED_SPRING_MINE_BOTTOM_STATE:
        save->event_state.achievement_reached_spring_mine_bottom_state = value;
        break;
    case VAR_ACHIEVEMENT_COLLECTED_EVERY_SPRING_MINE_ITEM_STATE:
        save->event_state.achievement_collected_every_spring_mine_item_state = value;
        break;
    case VAR_ACHIEVEMENT_COLLECTED_EVERY_LAKE_MINE_ITEM_STATE:
        save->event_state.achievement_collected_every_lake_mine_item_state = value;
        break;
    case VAR_HARVEST_GODDESS_ANNIVERSARY_AND_BIRTHDAY_EVENT_STATE:
        save->event_state.harvest_goddess_anniversary_and_birthday_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_FIFTIETH_ANNIVERSARY_GIFT_EVENT_STATE:
        save->event_state.harvest_goddess_fiftieth_anniversary_gift_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_CHILD_BIRTHDAY_EVENT_STATE:
        save->event_state.harvest_goddess_child_birthday_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_FAMILY_EVENING_EVENT_STATE:
        save->event_state.harvest_goddess_family_evening_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_PLAYER_BIRTHDAY_EVENT_STATE:
        save->event_state.harvest_goddess_player_birthday_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_CHILDBIRTH_EVENT_STATE:
        save->event_state.harvest_goddess_childbirth_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_CHILD_FIRST_STEPS_EVENT_STATE:
        save->event_state.harvest_goddess_child_first_steps_event_state = value;
        break;
    case VAR_HARVEST_GODDESS_CHILD_INJURY_EVENT_STATE:
        save->event_state.harvest_goddess_child_injury_event_state = value;
        break;
    case VAR_UNKNOWN_018:
        save->event_state.unknown_018 = value;
        break;
    case VAR_UNKNOWN_019:
        save->event_state.unknown_019 = value;
        break;
    case VAR_UNKNOWN_020:
        save->event_state.unknown_020 = value;
        break;
    case VAR_NEW_YEAR_RICE_CAKE_FESTIVAL_EVENT_STATE:
        save->event_state.new_year_rice_cake_festival_event_state = value;
        break;
    case VAR_UNKNOWN_021:
        save->event_state.unknown_021 = value;
        break;
    case VAR_THANKSGIVING_GIFT_EXCHANGED_WITH_KAREN:
        save->event_state.thanksgiving_gift_exchanged_with_karen = value;
        break;
    case VAR_THANKSGIVING_GIFT_EXCHANGED_WITH_POPURI:
        save->event_state.thanksgiving_gift_exchanged_with_popuri = value;
        break;
    case VAR_THANKSGIVING_GIFT_EXCHANGED_WITH_MARY:
        save->event_state.thanksgiving_gift_exchanged_with_mary = value;
        break;
    case VAR_THANKSGIVING_GIFT_EXCHANGED_WITH_ELLI:
        save->event_state.thanksgiving_gift_exchanged_with_elli = value;
        break;
    case VAR_THANKSGIVING_GIFT_EXCHANGED_WITH_ANN:
        save->event_state.thanksgiving_gift_exchanged_with_ann = value;
        break;
    case VAR_FESTIVAL_HORSE_RACE_INVITATION_EVENT_STATE:
        save->event_state.festival_horse_race_invitation_event_state = value;
        break;
    case VAR_SPRING_FESTIVAL_HORSE_RACE_FESTIVAL_ACTIVE:
        save->event_state.spring_festival_horse_race_festival_active = value;
        break;
    case VAR_COOKING_FESTIVAL_INVITATION_EVENT_STATE:
        save->event_state.cooking_festival_invitation_event_state = value;
        break;
    case VAR_COOKING_FESTIVAL_ACTIVE:
        save->event_state.cooking_festival_active = value;
        break;
    case VAR_COOKING_FESTIVAL_DISH_CATEGORY:
        save->event_state.cooking_festival_dish_category = value;
        break;
    case VAR_COOKING_FESTIVAL_COMPLETED:
        save->event_state.cooking_festival_completed = value;
        break;
    case VAR_COOKING_FESTIVAL_PLAYER_ENTERED:
        save->event_state.cooking_festival_player_entered = value;
        break;
    case VAR_COOKING_FESTIVAL_PLAYER_DISH_RATING:
        save->event_state.cooking_festival_player_dish_rating = value;
        break;
    case VAR_FRISBEE_TOURNAMENT_INVITATION_EVENT_STATE:
        save->event_state.frisbee_tournament_invitation_event_state = value;
        break;
    case VAR_BEACH_DAY_FESTIVAL_ACTIVE:
        save->event_state.beach_day_festival_active = value;
        break;
    case VAR_CHICKEN_FESTIVAL_INVITATION_EVENT_STATE:
        save->event_state.chicken_festival_invitation_event_state = value;
        break;
    case VAR_CHICKEN_FESTIVAL_PLAYER_ENTRY_SELECTED:
        save->event_state.chicken_festival_player_entry_selected = value;
        break;
    case VAR_CHICKEN_FESTIVAL_ACTIVE:
        save->event_state.chicken_festival_active = value;
        break;
    case VAR_COW_FESTIVAL_INVITATION_EVENT_STATE:
        save->event_state.cow_festival_invitation_event_state = value;
        break;
    case VAR_COW_FESTIVAL_PLAYER_ENTRY_SELECTED:
        save->event_state.cow_festival_player_entry_selected = value;
        break;
    case VAR_COW_FESTIVAL_SESSION_STATE:
        save->event_state.cow_festival_session_state = value;
        break;
    case VAR_FIREWORKS_FESTIVAL_ACTIVE:
        save->event_state.fireworks_festival_active = value;
        break;
    case VAR_FIREWORKS_FESTIVAL_PARTNER:
        save->event_state.fireworks_festival_partner = value;
        break;
    case VAR_MUSIC_FESTIVAL_INVITATION_EVENT_STATE:
        save->event_state.music_festival_invitation_event_state = value;
        break;
    case VAR_MUSIC_FESTIVAL_PLAYER_PERFORMANCE_ACCEPTED:
        save->event_state.music_festival_player_performance_accepted = value;
        break;
    case VAR_MUSIC_FESTIVAL_ACTIVE:
        save->event_state.music_festival_active = value;
        break;
    case VAR_HARVEST_FESTIVAL_INVITATION_EVENT_STATE:
        save->event_state.harvest_festival_invitation_event_state = value;
        break;
    case VAR_HARVEST_FESTIVAL_ACTIVE:
        save->event_state.harvest_festival_active = static_cast<MaryFestivalActivityPhase>(value);
        break;
    case VAR_HARVEST_FESTIVAL_CONTRIBUTED_INGREDIENT_ACCEPTED:
        save->event_state.harvest_festival_contributed_ingredient_accepted = value;
        break;
    case VAR_HARVEST_FESTIVAL_SESSION_PHASE:
        save->event_state.harvest_festival_session_phase = value;
        break;
    case VAR_UNKNOWN_022:
        save->event_state.unknown_022 = value;
        break;
    case VAR_MOON_VIEWING_FESTIVAL_EVENT_STATE:
        save->event_state.moon_viewing_festival_event_state = value;
        break;
    case VAR_FESTIVAL_MOON_VIEWING_PARTNER_INDEX:
        save->event_state.festival_moon_viewing_partner_index = value;
        break;
    case VAR_FALL_FESTIVAL_HORSE_RACE_INVITATION_EVENT_STATE:
        save->event_state.fall_festival_horse_race_invitation_event_state = value;
        break;
    case VAR_FALL_FESTIVAL_HORSE_RACE_FESTIVAL_ACTIVE:
        save->event_state.fall_festival_horse_race_festival_active = value;
        break;
    case VAR_SHEEP_FESTIVAL_INVITATION_EVENT_STATE:
        save->event_state.sheep_festival_invitation_event_state = value;
        break;
    case VAR_SHEEP_FESTIVAL_PLAYER_ENTRY_SELECTED:
        save->event_state.sheep_festival_player_entry_selected = value;
        break;
    case VAR_SHEEP_FESTIVAL_ACTIVE:
        save->event_state.sheep_festival_active = value;
        break;
    case VAR_PUMPKIN_FESTIVAL_MAY_TREAT_VISIT_STATE:
        save->event_state.pumpkin_festival_may_treat_visit_state = value;
        break;
    case VAR_PUMPKIN_FESTIVAL_STU_TREAT_VISIT_STATE:
        save->event_state.pumpkin_festival_stu_treat_visit_state = value;
        break;
    case VAR_PUMPKIN_FESTIVAL_POPURI_TREAT_VISIT_STATE:
        save->event_state.pumpkin_festival_popuri_treat_visit_state = value;
        break;
    case VAR_PUMPKIN_FESTIVAL_FARMHOUSE_SPOUSE_EVENT_STATE:
        save->event_state.pumpkin_festival_farmhouse_spouse_event_state = value;
        break;
    case VAR_WINTER_THANKSGIVING_POPURI_VISIT_EVENT_STATE:
        save->event_state.winter_thanksgiving_popuri_visit_event_state = value;
        break;
    case VAR_WINTER_THANKSGIVING_GIFT_RECEIVED_FROM_POPURI:
        save->event_state.winter_thanksgiving_gift_received_from_popuri = value;
        break;
    case VAR_WINTER_THANKSGIVING_ANN_VISIT_EVENT_STATE:
        save->event_state.winter_thanksgiving_ann_visit_event_state = value;
        break;
    case VAR_WINTER_THANKSGIVING_GIFT_RECEIVED_FROM_ANN:
        save->event_state.winter_thanksgiving_gift_received_from_ann = value;
        break;
    case VAR_WINTER_THANKSGIVING_ELLI_VISIT_EVENT_STATE:
        save->event_state.winter_thanksgiving_elli_visit_event_state = value;
        break;
    case VAR_WINTER_THANKSGIVING_GIFT_RECEIVED_FROM_ELLI:
        save->event_state.winter_thanksgiving_gift_received_from_elli = value;
        break;
    case VAR_WINTER_THANKSGIVING_KAREN_VISIT_EVENT_STATE:
        save->event_state.winter_thanksgiving_karen_visit_event_state = value;
        break;
    case VAR_WINTER_THANKSGIVING_GIFT_RECEIVED_FROM_KAREN:
        save->event_state.winter_thanksgiving_gift_received_from_karen = value;
        break;
    case VAR_WINTER_THANKSGIVING_MARY_VISIT_EVENT_STATE:
        save->event_state.winter_thanksgiving_mary_visit_event_state = value;
        break;
    case VAR_WINTER_THANKSGIVING_GIFT_RECEIVED_FROM_MARY:
        save->event_state.winter_thanksgiving_gift_received_from_mary = value;
        break;
    case VAR_WINTER_THANKSGIVING_FARMHOUSE_SPOUSE_GIFT_EVENT_STATE:
        save->event_state.winter_thanksgiving_farmhouse_spouse_gift_event_state = value;
        break;
    case VAR_UNKNOWN_SLOT_449:
        save->event_state.unknown_slot_449 = value;
        break;
    case VAR_FESTIVAL_STARRY_NIGHT_HOST_INDEX:
        save->event_state.festival_starry_night_host_index = value;
        break;
    case VAR_STARRY_NIGHT_POPURI_INVITATION_HANDLED:
        save->event_state.starry_night_popuri_invitation_handled = value;
        break;
    case VAR_STARRY_NIGHT_ANN_INVITATION_HANDLED:
        save->event_state.starry_night_ann_invitation_handled = value;
        break;
    case VAR_STARRY_NIGHT_ELLI_INVITATION_HANDLED:
        save->event_state.starry_night_elli_invitation_handled = value;
        break;
    case VAR_STARRY_NIGHT_KAREN_INVITATION_HANDLED:
        save->event_state.starry_night_karen_invitation_handled = value;
        break;
    case VAR_STARRY_NIGHT_MARY_INVITATION_HANDLED:
        save->event_state.starry_night_mary_invitation_handled = value;
        break;
    case VAR_STARRY_NIGHT_POPURI_EVENT_STATE:
        save->event_state.starry_night_popuri_event_state = value;
        break;
    case VAR_STARRY_NIGHT_ANN_EVENT_STATE:
        save->event_state.starry_night_ann_event_state = value;
        break;
    case VAR_STARRY_NIGHT_ELLI_EVENT_STATE:
        save->event_state.starry_night_elli_event_state = value;
        break;
    case VAR_STARRY_NIGHT_KAREN_EVENT_STATE:
        save->event_state.starry_night_karen_event_state = value;
        break;
    case VAR_STARRY_NIGHT_MARY_EVENT_STATE:
        save->event_state.starry_night_mary_event_state = value;
        break;
    case VAR_STARRY_NIGHT_FARMHOUSE_SPOUSE_EVENT_STATE:
        save->event_state.starry_night_farmhouse_spouse_event_state = value;
        break;
    case VAR_THOMAS_STOCKING_DELIVERY_EVENT_STATE:
        save->event_state.thomas_stocking_delivery_event_state = value;
        break;
    case VAR_THOMAS_STOCKING_GIFT_SELECTION:
        save->event_state.thomas_stocking_gift_selection = value;
        break;
    case VAR_NEW_YEARS_EVE_NOODLE_FESTIVAL_EVENT_STATE:
        save->event_state.new_years_eve_noodle_festival_event_state = value;
        break;
    case VAR_NEW_YEAR_SUNRISE_EVENT_STATE:
        save->event_state.new_year_sunrise_event_state = value;
        break;
    case VAR_NEW_YEAR_SUNRISE_SCENE_WRITE_MARKER:
        save->event_state.new_year_sunrise_scene_write_marker = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_LILLIA:
        save->event_state.recipe_learned_from_lillia = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_BARLEY:
        save->event_state.recipe_learned_from_barley = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_SAIBARA:
        save->event_state.recipe_learned_from_saibara = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_MANNA:
        save->event_state.recipe_learned_from_manna = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_BASIL:
        save->event_state.recipe_learned_from_basil = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_HARRIS:
        save->event_state.recipe_learned_from_harris = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_ELLEN:
        save->event_state.recipe_learned_from_ellen = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_SASHA:
        save->event_state.recipe_learned_from_sasha = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_DOCTOR:
        save->event_state.recipe_learned_from_doctor = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_CARTER:
        save->event_state.recipe_learned_from_carter = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_DOUG:
        save->event_state.recipe_learned_from_doug = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_KAI:
        save->event_state.recipe_learned_from_kai = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_GOTZ:
        save->event_state.recipe_learned_from_gotz = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_ZACK:
        save->event_state.recipe_learned_from_zack = value;
        break;
    case VAR_RECIPE_LEARNED_FROM_CHEF:
        save->event_state.recipe_learned_from_chef = value;
        break;
    case VAR_TV_CARD_COLLECTOR_CHISATO_EPISODE_INDEX:
        save->event_state.tv_card_collector_chisato_episode_index = value;
        break;
    case VAR_TV_MY_DEAR_PRINCESS_EPISODE_INDEX:
        save->event_state.tv_my_dear_princess_episode_index = value;
        break;
    case VAR_TV_DUELING_CHEFS_EPISODE_INDEX:
        save->event_state.tv_dueling_chefs_episode_index = value;
        break;
    case VAR_TV_FAIRY_AND_ME_HIS_STORY_EPISODE_INDEX:
        save->event_state.tv_fairy_and_me_his_story_episode_index = value;
        break;
    case VAR_TV_FAIRY_AND_ME_HER_STORY_EPISODE_INDEX:
        save->event_state.tv_fairy_and_me_her_story_episode_index = value;
        break;
    case VAR_TV_AARON_CHANGES_EPISODE_INDEX:
        save->event_state.tv_aaron_changes_episode_index = value;
        break;
    case VAR_TV_MECHABOT_ULTROR_EPISODE_INDEX:
        save->event_state.tv_mechabot_ultror_episode_index = value;
        break;
    case VAR_TV_MECHABOT_ULTROR_ZERO_REMINDER_INDEX:
        save->event_state.tv_mechabot_ultror_zero_reminder_index = value;
        break;
    case VAR_TV_STAR_LILY_BANDIT_GIRL_EPISODE_INDEX:
        save->event_state.tv_star_lily_bandit_girl_episode_index = value;
        break;
    case VAR_TV_ST_EMERALD_ACADEMY_EPISODE_INDEX:
        save->event_state.tv_st_emerald_academy_episode_index = value;
        break;
    case VAR_TV_MINE_RESEARCH_GROUP_EPISODE_INDEX:
        save->event_state.tv_mine_research_group_episode_index = value;
        break;
    case VAR_TV_MINERAL_TOWN_FRIENDS_PROFILE_INDEX:
        save->event_state.tv_mineral_town_friends_profile_index = value;
        break;
    case VAR_TV_HARVEST_GODDESS_NUMBER_GAME_PROGRESS:
        save->event_state.tv_harvest_goddess_number_game_progress = value;
        break;
    case VAR_TV_FISHING_HOUR_SEGMENT_INDEX:
        save->event_state.tv_fishing_hour_segment_index = value;
        break;
    case VAR_GAMECUBE_LINK_VAN_DIALOGUE_PENDING:
        save->event_state.gamecube_link_van_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_LOU_OR_RUBY_DIALOGUE_PENDING:
        save->event_state.gamecube_link_lou_or_ruby_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_ELLEN_DIALOGUE_PENDING:
        save->event_state.gamecube_link_ellen_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_BARLEY_DIALOGUE_PENDING:
        save->event_state.gamecube_link_barley_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_RICK_DIALOGUE_PENDING:
        save->event_state.gamecube_link_rick_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_THOMAS_DIALOGUE_PENDING:
        save->event_state.gamecube_link_thomas_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_JEFF_DIALOGUE_PENDING:
        save->event_state.gamecube_link_jeff_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_CARTER_DIALOGUE_PENDING:
        save->event_state.gamecube_link_carter_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_GOTZ_DIALOGUE_PENDING:
        save->event_state.gamecube_link_gotz_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_HARVEST_SPRITES_DIALOGUE_PENDING:
        save->event_state.gamecube_link_harvest_sprites_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_VAN_ALBUM_UNLOCK_DIALOGUE_PENDING:
        save->event_state.gamecube_link_van_album_unlock_dialogue_pending = value;
        break;
    case VAR_GAMECUBE_LINK_UPDATE_IN_PROGRESS:
        save->event_state.gamecube_link_update_in_progress = value;
        break;
    case VAR_GAMECUBE_LINK_LOU_OR_RUBY_RECIPES_LEARNED:
        save->event_state.gamecube_link_lou_or_ruby_recipes_learned = value;
        break;
    case VAR_GAMECUBE_LINK_LOU_OR_RUBY_REWARD_DIALOGUES_PENDING:
        save->event_state.gamecube_link_lou_or_ruby_reward_dialogues_pending = value;
        break;
    case VAR_GAMECUBE_LINK_LOU_OR_RUBY_RECIPE_UNLOCKS_PENDING:
        save->event_state.gamecube_link_lou_or_ruby_recipe_unlocks_pending = value;
        break;
    case VAR_GAMECUBE_LINK_VAN_INTRODUCTION_AVAILABLE:
        save->event_state.gamecube_link_van_introduction_available = value;
        break;
    case VAR_GAMECUBE_LINK_LOU_OR_RUBY_INTRODUCTION_AVAILABLE:
        save->event_state.gamecube_link_lou_or_ruby_introduction_available = value;
        break;
    case VAR_GAMECUBE_LINK_VACATION_VILLA_MILESTONE_RECORDED:
        save->event_state.gamecube_link_vacation_villa_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_ALL_VILLAGERS_MAX_FRIENDSHIP_MILESTONE_RECORDED:
        save->event_state.gamecube_link_all_villagers_max_friendship_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_ALL_CROPS_SHIPPED_MILESTONE_RECORDED:
        save->event_state.gamecube_link_all_crops_shipped_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_ALL_FARM_ANIMALS_MAX_AFFECTION_MILESTONE_RECORDED:
        save->event_state.gamecube_link_all_farm_animals_max_affection_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_ALL_MINERALS_SHIPPED_MILESTONE_RECORDED:
        save->event_state.gamecube_link_all_minerals_shipped_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_ALL_FISH_SPECIES_CAUGHT_MILESTONE_RECORDED:
        save->event_state.gamecube_link_all_fish_species_caught_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_ONE_MILLION_STEPS_MILESTONE_RECORDED:
        save->event_state.gamecube_link_one_million_steps_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_FIFTY_YEARS_MILESTONE_RECORDED:
        save->event_state.gamecube_link_fifty_years_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_TEN_THOUSAND_FISH_CAUGHT_MILESTONE_RECORDED:
        save->event_state.gamecube_link_ten_thousand_fish_caught_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_GOLDEN_LUMBER_ON_FARM_MILESTONE_RECORDED:
        save->event_state.gamecube_link_golden_lumber_on_farm_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_MOUNTAIN_AND_SEASIDE_COTTAGES_MILESTONE_RECORDED:
        save->event_state.gamecube_link_mountain_and_seaside_cottages_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_MYTHIC_TOOL_MILESTONE_RECORDED:
        save->event_state.gamecube_link_mythic_tool_milestone_recorded = value;
        break;
    case VAR_GAMECUBE_LINK_LEVEL:
        save->event_state.gamecube_link_level = value;
        break;
    case VAR_JEWEL_OF_TRUTH_FROM_REFRIGERATOR_COLLECTED:
        save->event_state.jewel_of_truth_from_refrigerator_collected = value;
        break;
    case VAR_JEWEL_OF_TRUTH_FROM_FESTIVAL_HORSE_RACE_PRIZE_EXCHANGE_COLLECTED:
        save->event_state.jewel_of_truth_from_festival_horse_race_prize_exchange_collected = value;
        break;
    case VAR_JEWEL_OF_TRUTH_PURCHASED_FROM_WON:
        save->event_state.jewel_of_truth_purchased_from_won = value;
        break;
    case VAR_JEWEL_OF_TRUTH_FROM_CALENDAR_COLLECTED:
        save->event_state.jewel_of_truth_from_calendar_collected = value;
        break;
    case VAR_JEWEL_OF_TRUTH_FROM_BOOKSHELF_COLLECTED:
        save->event_state.jewel_of_truth_from_bookshelf_collected = value;
        break;
    case VAR_JEWEL_OF_TRUTH_FROM_HARVEST_GODDESS_MATH_QUIZ_COLLECTED:
        save->event_state.jewel_of_truth_from_harvest_goddess_math_quiz_collected = value;
        break;
    case VAR_JEWEL_OF_TRUTH_FROM_DOG_HOUSE_COLLECTED:
        save->event_state.jewel_of_truth_from_dog_house_collected = value;
        break;
    case VAR_JEWEL_OF_TRUTH_FROM_STREET_LAMP_COLLECTED:
        save->event_state.jewel_of_truth_from_street_lamp_collected = value;
        break;
    case VAR_JEWEL_OF_TRUTH_FROM_WATER_TANK_COLLECTED:
        save->event_state.jewel_of_truth_from_water_tank_collected = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_PLAYER_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_player_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_CHILD_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_child_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_TAKAKURA_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_takakura_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_ROMANA_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_romana_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_LUMINA_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_lumina_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_SEBASTIAN_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_sebastian_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_WALLY_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_wally_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_CHRIS_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_chris_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_HUGH_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_hugh_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_GRANT_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_grant_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_SAMANTHA_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_samantha_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_KATE_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_kate_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_GALEN_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_galen_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_NINA_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_nina_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_DARYL_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_daryl_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_GUSTAFA_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_gustafa_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_CODY_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_cody_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_KASSEY_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_kassey_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_PATRICK_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_patrick_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_MURREY_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_murrey_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_TIM_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_tim_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_LOU_OR_RUBY_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_lou_or_ruby_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_NAMI_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_nami_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_ROCK_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_rock_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_GRIFFIN_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_griffin_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_MUFFY_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_muffy_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_CARTER_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_carter_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_FLORA_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_flora_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_VESTA_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_vesta_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_MARLIN_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_marlin_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_CELIA_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_celia_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_HARDY_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_hardy_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_VAN_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_van_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_MOOKY_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_mooky_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_NAK_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_nak_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_NIC_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_nic_profile_level = value;
        break;
    case VAR_GAMECUBE_LINK_AWL_FLAK_PROFILE_LEVEL:
        save->event_state.gamecube_link_awl_flak_profile_level = value;
        break;
    case VAR_GOLDEN_LUMBER_WAS_ON_FARM_AT_DAY_START:
        save->event_state.golden_lumber_was_on_farm_at_day_start = value;
        break;
    case VAR_HARVEST_GODDESS_OFFERING_MADE_TODAY:
        save->event_state.harvest_goddess_offering_made_today = value;
        break;
    case VAR_HARVEST_GODDESS_OFFERING_REWARD_CYCLE:
        save->event_state.harvest_goddess_offering_reward_cycle = value;
        break;
    case VAR_KAPPA_CUCUMBER_OFFERING_MADE_TODAY:
        save->event_state.kappa_cucumber_offering_made_today = value;
        break;
    case VAR_KAPPA_CUCUMBER_OFFERING_REWARD_CYCLE:
        save->event_state.kappa_cucumber_offering_reward_cycle = value;
        break;
    case VAR_CHURCH_CONFESSION_USED_TODAY:
        save->event_state.church_confession_used_today = value;
        break;
    case VAR_ENTERED_FARMHOUSE_TODAY:
        save->event_state.entered_farmhouse_today = value;
        break;
    case VAR_HARVEST_GODDESS_MARRIAGE_BLESSING_RECEIVED:
        save->event_state.harvest_goddess_marriage_blessing_received = value;
        break;
    case VAR_SHARED_CALLED_SCRIPT_ARGUMENT:
        save->event_state.shared_called_script_argument = value;
        break;
    case VAR_RICK_AND_KAREN_RIVAL_WEDDING_ROUTING_STATE:
        save->event_state.rick_and_karen_rival_wedding_routing_state = value;
        break;
    case VAR_POPURI_AND_KAI_RIVAL_WEDDING_ROUTING_STATE:
        save->event_state.popuri_and_kai_rival_wedding_routing_state = value;
        break;
    case VAR_MARY_AND_GRAY_RIVAL_WEDDING_ROUTING_STATE:
        save->event_state.mary_and_gray_rival_wedding_routing_state = value;
        break;
    case VAR_ELLI_AND_DOCTOR_RIVAL_WEDDING_ROUTING_STATE:
        save->event_state.elli_and_doctor_rival_wedding_routing_state = value;
        break;
    case VAR_ANN_AND_CLIFF_RIVAL_WEDDING_ROUTING_STATE:
        save->event_state.ann_and_cliff_rival_wedding_routing_state = value;
        break;
    case VAR_WEDDING_ANNIVERSARIES_ELAPSED:
        save->event_state.wedding_anniversaries_elapsed = value;
        break;
    case VAR_FESTIVAL_HORSE_RACE_POWER_BERRY_OBTAINED:
        save->event_state.festival_horse_race_power_berry_obtained = value;
        break;
    case VAR_FRISBEE_TOURNAMENT_POWER_BERRY_OBTAINED:
        save->event_state.frisbee_tournament_power_berry_obtained = value;
        break;
    }

    int const stored = VarGet(variable_id);
    switch (variable_id) {
    case VAR_KAREN_BLACK_HEART_EVENT_STATE:
    case VAR_KAREN_PURPLE_HEART_EVENT_STATE:
    case VAR_KAREN_BLUE_HEART_EVENT_STATE:
    case VAR_KAREN_YELLOW_HEART_EVENT_STATE:
    case VAR_KAREN_PROPOSAL_EVENT_STATE:
    case VAR_KAREN_MARRIAGE_STATE:
    case VAR_KAREN_NICKNAME_EVENT_STATE:
    case VAR_POPURI_BLACK_HEART_EVENT_STATE:
    case VAR_POPURI_PURPLE_HEART_EVENT_STATE:
    case VAR_POPURI_BLUE_HEART_EVENT_STATE:
    case VAR_POPURI_YELLOW_HEART_EVENT_STATE:
    case VAR_POPURI_PROPOSAL_EVENT_STATE:
    case VAR_POPURI_MARRIAGE_STATE:
    case VAR_POPURI_NICKNAME_EVENT_STATE:
    case VAR_ANN_BLACK_HEART_EVENT_STATE:
    case VAR_ANN_PURPLE_HEART_EVENT_STATE:
    case VAR_ANN_BLUE_HEART_EVENT_STATE:
    case VAR_ANN_YELLOW_HEART_EVENT_STATE:
    case VAR_ANN_PROPOSAL_EVENT_STATE:
    case VAR_ANN_MARRIAGE_STATE:
    case VAR_ANN_NICKNAME_EVENT_STATE:
    case VAR_MARY_BLACK_HEART_EVENT_STATE:
    case VAR_MARY_PURPLE_HEART_EVENT_STATE:
    case VAR_MARY_BLUE_HEART_EVENT_STATE:
    case VAR_MARY_YELLOW_HEART_EVENT_STATE:
    case VAR_MARY_PROPOSAL_EVENT_STATE:
    case VAR_MARY_MARRIAGE_STATE:
    case VAR_MARY_NICKNAME_EVENT_STATE:
    case VAR_ELLI_BLACK_HEART_EVENT_STATE:
    case VAR_ELLI_PURPLE_HEART_EVENT_STATE:
    case VAR_ELLI_BLUE_HEART_EVENT_STATE:
    case VAR_ELLI_YELLOW_HEART_EVENT_STATE:
    case VAR_ELLI_PROPOSAL_EVENT_STATE:
    case VAR_ELLI_MARRIAGE_STATE:
    case VAR_ELLI_NICKNAME_EVENT_STATE:
    case VAR_RICK_KAREN_RIVAL_EVENT_1_STATE:
    case VAR_RICK_KAREN_RIVAL_EVENT_2_STATE:
    case VAR_RICK_KAREN_RIVAL_EVENT_3_STATE:
    case VAR_RICK_KAREN_RIVAL_EVENT_4_STATE:
    case VAR_RICK_KAREN_WEDDING_EVENT_STATE:
    case VAR_RICK_KAREN_WEDDING_POPURI_INTRO_EVENT_STATE:
    case VAR_RICK_KAREN_RIVAL_MARRIAGE_STATE:
    case VAR_POPURI_KAI_RIVAL_EVENT_1_STATE:
    case VAR_POPURI_KAI_RIVAL_EVENT_2_STATE:
    case VAR_POPURI_KAI_RIVAL_EVENT_3_STATE:
    case VAR_POPURI_KAI_RIVAL_EVENT_4_STATE:
    case VAR_POPURI_KAI_WEDDING_EVENT_STATE:
    case VAR_POPURI_KAI_RIVAL_MARRIAGE_STATE:
    case VAR_ANN_CLIFF_RIVAL_EVENT_1_STATE:
    case VAR_ANN_CLIFF_RIVAL_EVENT_2_STATE:
    case VAR_ANN_CLIFF_RIVAL_EVENT_3_STATE:
    case VAR_ANN_CLIFF_RIVAL_EVENT_4_STATE:
    case VAR_ANN_CLIFF_WEDDING_EVENT_STATE:
    case VAR_ANN_CLIFF_RIVAL_MARRIAGE_STATE:
    case VAR_MARY_GRAY_RIVAL_EVENT_1_STATE:
    case VAR_MARY_GRAY_RIVAL_EVENT_2_STATE:
    case VAR_MARY_GRAY_RIVAL_EVENT_3_STATE:
    case VAR_MARY_GRAY_RIVAL_EVENT_4_STATE:
    case VAR_MARY_GRAY_WEDDING_EVENT_STATE:
    case VAR_MARY_GRAY_RIVAL_MARRIAGE_STATE:
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_1_STATE:
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_2_STATE:
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_3_STATE:
    case VAR_ELLI_DOCTOR_RIVAL_EVENT_4_STATE:
    case VAR_ELLI_DOCTOR_WEDDING_EVENT_STATE:
    case VAR_ELLI_DOCTOR_RIVAL_MARRIAGE_STATE:
    case VAR_TV_SHOPPING_REFRIGERATOR_DELIVERY_STATE:
    case VAR_TV_SHOPPING_SHELF_DELIVERY_STATE:
    case VAR_TV_SHOPPING_KITCHEN_DELIVERY_STATE:
    case VAR_TV_SHOPPING_CARPET_DELIVERY_STATE:
    case VAR_TV_SHOPPING_LARGE_BED_DELIVERY_STATE:
    case VAR_TV_SHOPPING_KNIFE_DELIVERY_STATE:
    case VAR_TV_SHOPPING_FRYING_PAN_DELIVERY_STATE:
    case VAR_TV_SHOPPING_POT_DELIVERY_STATE:
    case VAR_TV_SHOPPING_MIXER_DELIVERY_STATE:
    case VAR_TV_SHOPPING_WHISK_DELIVERY_STATE:
    case VAR_TV_SHOPPING_ROLLING_PIN_DELIVERY_STATE:
    case VAR_TV_SHOPPING_OVEN_DELIVERY_STATE:
    case VAR_TV_SHOPPING_SEASONING_SET_DELIVERY_STATE:
    case VAR_TV_SHOPPING_POWER_BERRY_DELIVERY_STATE:
    case VAR_TV_SHOPPING_MIRROR_DELIVERY_STATE:
    case VAR_TV_SHOPPING_CLOCK_DELIVERY_STATE:
    case VAR_POPURI_ANNIVERSARY_EVENT_STATE:
    case VAR_POPURI_ANNIVERSARY_MORNING_REMINDER_STATE:
    case VAR_ANN_ANNIVERSARY_EVENT_STATE:
    case VAR_ANN_ANNIVERSARY_MORNING_REMINDER_STATE:
    case VAR_ELLI_ANNIVERSARY_EVENT_STATE:
    case VAR_ELLI_ANNIVERSARY_MORNING_REMINDER_STATE:
    case VAR_KAREN_ANNIVERSARY_EVENT_STATE:
    case VAR_KAREN_ANNIVERSARY_MORNING_REMINDER_STATE:
    case VAR_MARY_ANNIVERSARY_EVENT_STATE:
    case VAR_MARY_ANNIVERSARY_MORNING_REMINDER_STATE:
    case VAR_POPURI_CHILD_BIRTHDAY_EVENT_STATE:
    case VAR_ANN_CHILD_BIRTHDAY_EVENT_STATE:
    case VAR_ELLI_CHILD_BIRTHDAY_EVENT_STATE:
    case VAR_KAREN_CHILD_BIRTHDAY_EVENT_STATE:
    case VAR_MARY_CHILD_BIRTHDAY_EVENT_STATE:
    case VAR_POPURI_FAMILY_EVENT_CHILD_STAGE_1_STATE:
    case VAR_ANN_FAMILY_EVENT_CHILD_STAGE_1_STATE:
    case VAR_ELLI_FAMILY_EVENT_CHILD_STAGE_1_STATE:
    case VAR_KAREN_FAMILY_EVENT_CHILD_STAGE_1_STATE:
    case VAR_MARY_FAMILY_EVENT_CHILD_STAGE_1_STATE:
    case VAR_POPURI_FAMILY_EVENT_CHILD_STAGE_2_STATE:
    case VAR_ANN_FAMILY_EVENT_CHILD_STAGE_2_STATE:
    case VAR_ELLI_FAMILY_EVENT_CHILD_STAGE_2_STATE:
    case VAR_KAREN_FAMILY_EVENT_CHILD_STAGE_2_STATE:
    case VAR_MARY_FAMILY_EVENT_CHILD_STAGE_2_STATE:
    case VAR_POPURI_PREGNANCY_EVENT_STATE:
    case VAR_ANN_PREGNANCY_EVENT_STATE:
    case VAR_ELLI_PREGNANCY_EVENT_STATE:
    case VAR_KAREN_PREGNANCY_EVENT_STATE:
    case VAR_MARY_PREGNANCY_EVENT_STATE:
    case VAR_POPURI_CHILDBIRTH_EVENT_STATE:
    case VAR_ANN_CHILDBIRTH_EVENT_STATE:
    case VAR_ELLI_CHILDBIRTH_EVENT_STATE:
    case VAR_KAREN_CHILDBIRTH_EVENT_STATE:
    case VAR_MARY_CHILDBIRTH_EVENT_STATE:
    case VAR_POPURI_CHILD_FIRST_STEPS_EVENT_STATE:
    case VAR_ANN_CHILD_FIRST_STEPS_EVENT_STATE:
    case VAR_ELLI_CHILD_FIRST_STEPS_EVENT_STATE:
    case VAR_KAREN_CHILD_FIRST_STEPS_EVENT_STATE:
    case VAR_MARY_CHILD_FIRST_STEPS_EVENT_STATE:
    case VAR_POPURI_CHILD_INJURY_EVENT_STATE:
    case VAR_ANN_CHILD_INJURY_EVENT_STATE:
    case VAR_ELLI_CHILD_INJURY_EVENT_STATE:
    case VAR_KAREN_CHILD_INJURY_EVENT_STATE:
    case VAR_MARY_CHILD_INJURY_EVENT_STATE:
    case VAR_BARLEY_FOAL_OFFER_EVENT_STATE:
    case VAR_BARLEY_HORSE_YEAR_EVALUATION_EVENT_STATE:
    case VAR_BARLEY_REPLACEMENT_FOAL_EVENT_STATE:
    case VAR_UNKNOWN_001:
    case VAR_UNKNOWN_002:
    case VAR_FESTIVAL_DAY_ANNOUNCEMENT_EVENT_STATE:
    case VAR_PLAYER_COLLAPSE_RECOVERY_EVENT_STATE:
    case VAR_RICK_AND_POPURI_RUSH_TO_SICK_LILLIA_EVENT_STATE:
    case VAR_LILLIA_READS_RODS_LETTER_EVENT_STATE:
    case VAR_RICK_CONFRONTS_KAI_ABOUT_POPURI_EVENT_STATE:
    case VAR_KAREN_COMFORTS_LONELY_RICK_EVENT_STATE:
    case VAR_POPURI_ASKS_KAI_FOR_NECKLACE_EVENT_STATE:
    case VAR_POPURI_PLANS_LILLIA_BIRTHDAY_GIFT_EVENT_STATE:
    case VAR_BARLEY_AND_DOUG_DISCUSS_JOANNAS_PHONE_CALL_EVENT_STATE:
    case VAR_UNKNOWN_003:
    case VAR_UNKNOWN_004:
    case VAR_MAY_PHONE_CALL_WITH_JOANNA_EVENT_STATE:
    case VAR_SAIBARA_VISITS_ELLEN_EVENT_1_STATE:
    case VAR_SAIBARA_VISITS_ELLEN_EVENT_2_STATE:
    case VAR_GRAY_AND_KAI_FRIENDSHIP_EVENT_STATE:
    case VAR_UNKNOWN_005:
    case VAR_DUKE_GRAPE_HARVEST_INVITATION_EVENT_STATE:
    case VAR_CLIFF_PERMANENT_WINERY_JOB_EVENT_STATE:
    case VAR_CLIFF_WINERY_EMPLOYMENT_STATUS:
    case VAR_DUKE_AND_MANNA_MISSING_JUICE_ARGUMENT_EVENT_STATE:
    case VAR_MANNA_FLATTERS_JEFF_EVENT_STATE:
    case VAR_BASIL_LETTER_ADVICE_EVENT_STATE:
    case VAR_BASIL_PUBLISHING_AWARD_EVENT_STATE:
    case VAR_ANNA_COOKING_LESSONS_INVITATION_EVENT_STATE:
    case VAR_ANNA_COOKING_LESSON_EVENT_STATE:
    case VAR_MARY_AND_GRAY_BOOK_AND_HEALTH_EVENT_STATE:
    case VAR_MARY_MARRIED_LIFE_AND_WRITING_EVENT_STATE:
    case VAR_FARM_INTRODUCTION_AND_SHIPPING_TUTORIAL_STATE:
    case VAR_THOMAS_RANDOM_ITEM_REQUEST_EVENT_STATE:
    case VAR_THOMAS_RANDOM_ITEM_REQUEST_DELIVERY_STATE:
    case VAR_HARRIS_AJA_LETTER_ADVICE_EVENT_STATE:
    case VAR_HARRIS_AJA_LETTER_REJECTION_FOLLOWUP_STATE:
    case VAR_ELLEN_WHITE_FLOWER_LEGEND_EVENT_STATE:
    case VAR_ELLEN_WHITE_FLOWER_DISCOVERY_EVENT_STATE:
    case VAR_ELLEN_GRANDFATHERS_HIDDEN_LETTER_EVENT_STATE:
    case VAR_ELLEN_KNITS_STOCKING_EVENT_STATE:
    case VAR_UNKNOWN_006:
    case VAR_ELLI_AND_STU_PLAY_TOGETHER_EVENT_STATE:
    case VAR_WON_OFFERS_TO_BUY_JEFFS_PAINTING_EVENT_STATE:
    case VAR_JEFF_AND_SASHA_STORE_CREDIT_LESSON_EVENT_STATE:
    case VAR_MANNA_AJAS_DEPARTURE_ADVICE_FROM_FRIENDS_EVENT_STATE:
    case VAR_LILLIA_AND_SASHA_REMINISCE_ABOUT_JEFFS_MARRIAGE_EVENT_STATE:
    case VAR_KAREN_AND_DUKE_DRINKING_CONTEST_EVENT_STATE:
    case VAR_WON_AND_KAREN_FIRST_MEETING_AT_ZACKS_HOUSE_EVENT_STATE:
    case VAR_DOCTOR_REFLECTS_ON_PARENTS_AND_MEDICAL_CALLING_EVENT_STATE:
    case VAR_JEFF_BLOOD_TYPE_CORRECTION_EVENT_STATE:
    case VAR_ELLI_STUDIES_MEDICINE_FOR_ELLENS_LEGS_EVENT_STATE:
    case VAR_ELLI_TREATS_STUS_COLD_EVENT_STATE:
    case VAR_CARTER_CONFESSIONAL_DREAM_PREDICTS_GOOD_FORTUNE_EVENT_STATE:
    case VAR_CARTER_CHURCH_BACK_DOOR_MUSHROOM_SECRET_EVENT_STATE:
    case VAR_PLAYER_SNEAKS_PAST_SLEEPING_CARTER_EVENT_STATE:
    case VAR_CLIFF_COLLAPSES_IN_SNOW_EVENT_STATE:
    case VAR_CLIFF_LEAVES_MINERAL_TOWN_EVENT_STATE:
    case VAR_ANN_MOTHERS_DEATH_ANNIVERSARY_EVENT_STATE:
    case VAR_DOUG_AND_DUKE_ARGUMENT_EVENT_STATE:
    case VAR_ANN_GIVES_DOUG_BIRTHDAY_PRESENT_EVENT_STATE:
    case VAR_ANN_AND_CLIFF_SIBLING_COMPARISON_ARGUMENT_EVENT_STATE:
    case VAR_POPURI_BRINGS_CUSTOMERS_TO_KAIS_BEACH_CAFE_EVENT_STATE:
    case VAR_KAI_RETURNS_FOR_SUMMER_EVENT_STATE:
    case VAR_KAI_RETURN_GREETING_EVENT_STATE:
    case VAR_KAI_LEAVES_AFTER_SUMMER_EVENT_STATE:
    case VAR_GOTZ_LOSES_MOTIVATION_EVENT_STATE:
    case VAR_GOTZ_REGAINS_MOTIVATION_EVENT_STATE:
    case VAR_GOTZ_AND_HARRIS_PATROL_DISCUSSION_EVENT_STATE:
    case VAR_ZACK_VISITS_SICK_LILLIA_EVENT_STATE:
    case VAR_ZACK_GIVES_FISHING_ROD_EVENT_STATE:
    case VAR_ZACK_CONGRATULATES_CATCHING_EVERY_FISH_EVENT_STATE:
    case VAR_WON_INTRODUCTION_EVENT_STATE:
    case VAR_WON_APPLE_CHALLENGE_EVENT_STATE:
    case VAR_WON_VASE_PURCHASE_EVENT_STATE:
    case VAR_VAN_INTRODUCTION_EVENT_STATE:
    case VAR_UNKNOWN_008:
    case VAR_UNKNOWN_009:
    case VAR_LOU_OR_RUBY_INTRODUCTION_EVENT_STATE:
    case VAR_UNKNOWN_010:
    case VAR_UNKNOWN_011:
    case VAR_HARVEST_SPRITE_TEA_PARTY_EVENT_STATE:
    case VAR_HARVEST_GODDESS_FIRST_OFFERING_EVENT_STATE:
    case VAR_HARVEST_GODDESS_TEN_OFFERINGS_MATCHMAKING_EVENT_STATE:
    case VAR_HARVEST_GODDESS_TEN_OFFERINGS_POWER_BERRY_STATE:
    case VAR_HARVEST_GODDESS_JEWEL_EXCHANGE_STATE:
    case VAR_KAPPA_FIRST_CUCUMBER_OFFERING_STATE:
    case VAR_COLLECT_POWER_BERRY_EVENT_STATE:
    case VAR_KAPPA_MYSTIC_BERRY_REWARD_STATE:
    case VAR_KAPPA_DAILY_APPEARANCE_EVENT_STATE:
    case VAR_KAPPA_JEWEL_EXCHANGE_STATE:
    case VAR_UNKNOWN_SLOT_334:
    case VAR_UNKNOWN_014:
    case VAR_UNKNOWN_015:
    case VAR_GOLDEN_LUMBER_ANGER_DIALOGUE_VARIANT_STATE:
    case VAR_GOLDEN_LUMBER_ANGER_EVENT_TODAY_STATE:
    case VAR_JEWELS_OF_TRUTH_EXCHANGE_RETRY_STATE:
    case VAR_JEWELS_OF_TRUTH_REWARD_STATE:
    case VAR_SHOOTING_STAR_WISH_EVENT_STATE:
    case VAR_UNKNOWN_017:
    case VAR_ACHIEVEMENT_WALKED_10000_STEPS_STATE:
    case VAR_ACHIEVEMENT_WALKED_100000_STEPS_STATE:
    case VAR_ACHIEVEMENT_WALKED_1000000_STEPS_STATE:
    case VAR_ACHIEVEMENT_WALKED_10000000_STEPS_STATE:
    case VAR_ACHIEVEMENT_WALKED_100000000_STEPS_STATE:
    case VAR_ACHIEVEMENT_WALKED_1000000000_STEPS_STATE:
    case VAR_ACHIEVEMENT_SHIPPED_10000_ITEMS_STATE:
    case VAR_ACHIEVEMENT_SHIPPED_100000_ITEMS_STATE:
    case VAR_ACHIEVEMENT_SHIPPED_1000000_ITEMS_STATE:
    case VAR_ACHIEVEMENT_SHIPPED_10000000_ITEMS_STATE:
    case VAR_ACHIEVEMENT_SHIPPED_100000000_ITEMS_STATE:
    case VAR_ACHIEVEMENT_SHIPPED_1000000000_ITEMS_STATE:
    case VAR_ACHIEVEMENT_SHIPPED_EVERY_ITEM_KIND_STATE:
    case VAR_ACHIEVEMENT_CAUGHT_10000_FISH_STATE:
    case VAR_ACHIEVEMENT_CAUGHT_100000_FISH_STATE:
    case VAR_ACHIEVEMENT_CAUGHT_1000000_FISH_STATE:
    case VAR_ACHIEVEMENT_CAUGHT_10000000_FISH_STATE:
    case VAR_ACHIEVEMENT_CAUGHT_100000000_FISH_STATE:
    case VAR_ACHIEVEMENT_CAUGHT_1000000000_FISH_STATE:
    case VAR_ACHIEVEMENT_CAUGHT_EVERY_FISH_SPECIES_STATE:
    case VAR_ACHIEVEMENT_REACHED_SPRING_MINE_B100_STATE:
    case VAR_ACHIEVEMENT_REACHED_SPRING_MINE_B200_STATE:
    case VAR_ACHIEVEMENT_REACHED_SPRING_MINE_BOTTOM_STATE:
    case VAR_ACHIEVEMENT_COLLECTED_EVERY_SPRING_MINE_ITEM_STATE:
    case VAR_ACHIEVEMENT_COLLECTED_EVERY_LAKE_MINE_ITEM_STATE:
    case VAR_HARVEST_GODDESS_PROPOSAL_EVENT_STATE:
    case VAR_HARVEST_GODDESS_WEDDING_AND_NICKNAME_EVENT_STATE:
    case VAR_HARVEST_GODDESS_ANNIVERSARY_AND_BIRTHDAY_EVENT_STATE:
    case VAR_HARVEST_GODDESS_FIFTIETH_ANNIVERSARY_GIFT_EVENT_STATE:
    case VAR_HARVEST_GODDESS_CHILD_BIRTHDAY_EVENT_STATE:
    case VAR_HARVEST_GODDESS_FAMILY_EVENING_EVENT_STATE:
    case VAR_HARVEST_GODDESS_PLAYER_BIRTHDAY_EVENT_STATE:
    case VAR_HARVEST_GODDESS_PREGNANCY_EVENT_STATE:
    case VAR_HARVEST_GODDESS_CHILDBIRTH_EVENT_STATE:
    case VAR_HARVEST_GODDESS_CHILD_FIRST_STEPS_EVENT_STATE:
    case VAR_HARVEST_GODDESS_CHILD_INJURY_EVENT_STATE:
    case VAR_UNKNOWN_018:
    case VAR_UNKNOWN_019:
    case VAR_UNKNOWN_020:
    case VAR_NEW_YEAR_RICE_CAKE_FESTIVAL_EVENT_STATE:
    case VAR_UNKNOWN_021:
    case VAR_FESTIVAL_HORSE_RACE_INVITATION_EVENT_STATE:
    case VAR_SPRING_FESTIVAL_HORSE_RACE_FESTIVAL_ACTIVE:
    case VAR_COOKING_FESTIVAL_INVITATION_EVENT_STATE:
    case VAR_COOKING_FESTIVAL_ACTIVE:
    case VAR_COOKING_FESTIVAL_COMPLETED:
    case VAR_FRISBEE_TOURNAMENT_INVITATION_EVENT_STATE:
    case VAR_BEACH_DAY_FESTIVAL_ACTIVE:
    case VAR_CHICKEN_FESTIVAL_INVITATION_EVENT_STATE:
    case VAR_CHICKEN_FESTIVAL_ACTIVE:
    case VAR_COW_FESTIVAL_INVITATION_EVENT_STATE:
    case VAR_COW_FESTIVAL_SESSION_STATE:
    case VAR_FIREWORKS_FESTIVAL_ACTIVE:
    case VAR_MUSIC_FESTIVAL_INVITATION_EVENT_STATE:
    case VAR_MUSIC_FESTIVAL_ACTIVE:
    case VAR_HARVEST_FESTIVAL_INVITATION_EVENT_STATE:
    case VAR_HARVEST_FESTIVAL_ACTIVE:
    case VAR_MOON_VIEWING_FESTIVAL_EVENT_STATE:
    case VAR_FALL_FESTIVAL_HORSE_RACE_INVITATION_EVENT_STATE:
    case VAR_FALL_FESTIVAL_HORSE_RACE_FESTIVAL_ACTIVE:
    case VAR_SHEEP_FESTIVAL_INVITATION_EVENT_STATE:
    case VAR_SHEEP_FESTIVAL_ACTIVE:
    case VAR_PUMPKIN_FESTIVAL_MAY_TREAT_VISIT_STATE:
    case VAR_PUMPKIN_FESTIVAL_STU_TREAT_VISIT_STATE:
    case VAR_PUMPKIN_FESTIVAL_POPURI_TREAT_VISIT_STATE:
    case VAR_PUMPKIN_FESTIVAL_FARMHOUSE_SPOUSE_EVENT_STATE:
    case VAR_WINTER_THANKSGIVING_POPURI_VISIT_EVENT_STATE:
    case VAR_WINTER_THANKSGIVING_ANN_VISIT_EVENT_STATE:
    case VAR_WINTER_THANKSGIVING_ELLI_VISIT_EVENT_STATE:
    case VAR_WINTER_THANKSGIVING_KAREN_VISIT_EVENT_STATE:
    case VAR_WINTER_THANKSGIVING_MARY_VISIT_EVENT_STATE:
    case VAR_WINTER_THANKSGIVING_FARMHOUSE_SPOUSE_GIFT_EVENT_STATE:
    case VAR_UNKNOWN_SLOT_449:
    case VAR_STARRY_NIGHT_POPURI_EVENT_STATE:
    case VAR_STARRY_NIGHT_ANN_EVENT_STATE:
    case VAR_STARRY_NIGHT_ELLI_EVENT_STATE:
    case VAR_STARRY_NIGHT_KAREN_EVENT_STATE:
    case VAR_STARRY_NIGHT_MARY_EVENT_STATE:
    case VAR_STARRY_NIGHT_FARMHOUSE_SPOUSE_EVENT_STATE:
    case VAR_THOMAS_STOCKING_DELIVERY_EVENT_STATE:
    case VAR_NEW_YEARS_EVE_NOODLE_FESTIVAL_EVENT_STATE:
    case VAR_NEW_YEAR_SUNRISE_EVENT_STATE:
        if (stored != previous) {
            switch (stored) {
            case 1:
                if (scene != nullptr)
                    scene->TalkResetUi();
                save->event_state.RegisterEventVariable(variable_id);
                break;
            case 0:
            case 2:
                save->event_state.RemoveEventVariable(variable_id);
                break;
            }
        }
        break;
    }
}

#include "farm.hh"

extern "C" bool CanStoreScriptTool(ScriptEngine * engine, u32 tool_id);

bool CanStoreScriptTool(ScriptEngine * engine, u32 tool_id)
{
    ToolStack & stack =
        engine->save->farmer.held_tool;

    if (stack.IsEmpty())
        return true;

    if (stack.GetTool().GetId() == tool_id && stack.GetAmount() != 0x63)
        return true;

    if (engine->save->farmer.rucksack
            .GetAvailableSpaceForTool(tool_id) != 0)
        return true;

    if (engine->save->farm.farm_house
            .tool_chest.GetAvailableSpaceFor(tool_id) != 0)
        return true;

    return false;
}

EC bool CanStoreScriptFood(ScriptEngine * engine, u32 food_id)
{
    if (IsHeldItemEmpty(&engine->save->farmer.held_item))
        return true;
    if (engine->save->farmer.rucksack.GetEmptyItemSlotCount() != 0)
        return true;
    Fridge * fridge = engine->save->farm.farm_house.GetFridge();
    if (fridge != nullptr && fridge->GetAvailableSpaceFor(food_id) != 0)
        return true;
    return false;
}

EC bool CanStoreScriptArticle(ScriptEngine * engine, u32 article_id)
{
    if (IsHeldItemEmpty(&engine->save->farmer.held_item))
        return true;
    if (engine->save->farmer.rucksack.GetEmptyItemSlotCount() != 0)
        return true;
    Shelf * shelf = engine->save->farm.farm_house.GetShelf();
    if (shelf != nullptr && shelf->GetAvailableSpaceFor(article_id) != 0)
        return true;
    return false;
}

EC bool HasScriptArticle(ScriptEngine * engine, u32 article_id)
{
    HeldItem const & held = engine->save->farmer.held_item;
    if (!IsHeldItemEmpty(&held) && held.GetKind() == HeldItem::KIND_ARTICLE) {
        Article article = held.GetArticle();
        bool matches = article.GetId() == article_id;
        if (matches)
            return true;
    }
    u32 slot = engine->save->farmer.rucksack.GetFirstSlotWithArticle(article_id);
    if (slot != static_cast<u32>(-1))
        return true;
    Shelf * shelf = engine->save->farm.farm_house.GetShelf();
    if (shelf != nullptr && shelf->GetFirstSlotWith(article_id) != slot)
        return true;
    return false;
}

EC bool HasScriptFood(ScriptEngine * engine, u32 food_id)
{
    HeldItem const & held = engine->save->farmer.held_item;
    if (!IsHeldItemEmpty(&held) && held.GetKind() == HeldItem::KIND_FOOD) {
        Food food = GetHeldFood(&held);
        bool matches = food.GetId() == food_id;
        if (matches)
            return true;
    }
    u32 slot = engine->save->farmer.rucksack.GetFirstSlotWithFood(food_id);
    if (slot != static_cast<u32>(-1))
        return true;
    Fridge * fridge = engine->save->farm.farm_house.GetFridge();
    if (fridge != nullptr && fridge->GetFirstSlotWith(food_id) != slot)
        return true;
    return false;
}

EC bool HasScriptTool(ScriptEngine * engine, u32 tool_id)
{
    ToolStack const & stack = engine->save->farmer.held_tool;
    if (!stack.IsEmpty()) {
        Tool tool = stack.GetTool();
        bool matches = tool.GetId() == tool_id;
        if (matches)
            return true;
    }
    GameStateSaveImage * const & saved_state = engine->save;
    u32 slot = saved_state->farmer.rucksack.GetFirstSlotWithTool(tool_id);
    if (slot != static_cast<u32>(-1))
        return true;
    if (saved_state->farm.farm_house.tool_chest.GetFirstSlotWith(tool_id) != slot)
        return true;
    return false;
}

EC Animal * GetScriptAnimal(ScriptEngine * engine, MaryAnimalKind kind, i32 index)
{
    Animal * animal = nullptr;
    switch (kind) {
    case ANIMAL_KIND_HORSE:
        animal = engine->save->farm.GetHorse();
        break;
    case ANIMAL_KIND_COW:
        if (index < static_cast<i32>(engine->save->farm.barn.GetCapacity()))
            animal = engine->save->farm.barn.GetCow(index);
        break;
    case ANIMAL_KIND_SHEEP:
        if (index < static_cast<i32>(engine->save->farm.barn.GetCapacity()))
            animal = engine->save->farm.barn.GetSheep(index);
        break;
    case ANIMAL_KIND_CHICKEN:
        if (index < static_cast<i32>(engine->save->farm.coop.GetCapacity()))
            animal = engine->save->farm.coop.GetChicken(index);
        break;
    case ANIMAL_KIND_DOG:
        animal = &engine->save->dog;
        break;
    }
    return animal;
}



#include FOMT_TEXT_INCLUDE(script_engine.cc)
