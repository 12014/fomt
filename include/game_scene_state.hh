#ifndef GAME_SCENE_STATE_HH
#define GAME_SCENE_STATE_HH


#include "prelude.h"
#include <stdlib.h>
#include "allocation_failure.hh"
#include "scene.hh"
#include "entity_actor.hh"
#include "ui_state.hh"
#include "main_menu_widget.hh"
#include "hardware_display_state.hh"
#include "hardware_sprite_buffer.hh"
#include "script_engine.hh"
#include "fomt_constants.hh"
#include "utility/vec2.hh"
#include "resource_handle.hh"
#include "obj_palette_collection.hh"
#include "obj_tile_collection.hh"
#include "hardware_context.hh"
#include "hardware_blend.hh"
#include "hardware_sound.hh"
#include "time_of_day_types.hh"
#include "field_render_farm_house_data.hh"
#include "game_world.hh"
#include "player_actor.hh"
#include "animal_actor.hh"

#include "scene_text_variables.hh"
#include "scene_clock.hh"



#include "utility/container_algorithms.hh"
struct GameStateSaveImage;

// Shared load-status strings and the four direct help-menu UI labels.
extern char const gText_LoadError[];
extern char const gText_LoadErrorFallbackNone[];
extern char const gCppRuntimeError_LoadError[];

// These are passed as four direct pointers to the help-menu constructor.
extern char const gText_HelpMenu_Crops[];
extern char const gText_HelpMenu_Animals[];
extern char const gText_HelpMenu_UsefulTips[];
extern char const gText_HelpMenu_Exit[];

struct GameScene;

struct GameScenePauseMenuOwner {
    MainMenuWidget * value;

    GameScenePauseMenuOwner() : value(nullptr) {}
    explicit GameScenePauseMenuOwner(MainMenuWidget * input) : value(input) {}
    ~GameScenePauseMenuOwner() { delete value; }
    GameScenePauseMenuOwner & operator=(MainMenuWidget * next)
    {
        if (next != value)
            delete value;
        value = next;
        return *this;
    }
};


struct GameSceneBgmSettings {
    GameSceneBgmSettings()
        : tempo(0x100), volume(0x100), pitch(0), pan(0),
          modulation_depth(0), lfo_speed(0) {}

    u16 tempo;
    u16 volume;
    i16 pitch;
    i8 pan;
    u8 modulation_depth;
    u8 lfo_speed;
};

// Entries point to the scene's pointer slots, not directly to m4a players.
// The empty allocator occupies a word before the capacity pointer at +0x0C.
struct GameSceneSongPlayerPool {
    struct Allocator {
        Allocator() {}
        Allocator(Allocator const &) {}
    };
    struct Allocation {
        Allocator allocator;
        HardwareMusicPlayerSlot ** end;
        Allocation(Allocator const & input) : allocator(input), end(nullptr) {}
    };
    HardwareMusicPlayerSlot ** begin;
    HardwareMusicPlayerSlot ** end;
    Allocation allocation;

    ~GameSceneSongPlayerPool()
    {
        if (begin != nullptr)
            free(begin);
    }

    GameSceneSongPlayerPool(Allocator const & input = Allocator())
        : begin(nullptr), end(nullptr), allocation(input) {}

    static inline void * AllocateBytes(u32 bytes)
    {
        void * buffer = malloc(bytes);
        if (buffer == nullptr)
            buffer = RetryMemoryAllocation(bytes);
        return buffer;
    }

    static inline HardwareMusicPlayerSlot ** AllocateSlots(u32 count)
    {
        return count ? static_cast<HardwareMusicPlayerSlot **>(
            AllocateBytes(count * sizeof(HardwareMusicPlayerSlot *))) : nullptr;
    }

    template<bool SeparateCursor>
    inline HardwareMusicPlayerSlot ** CopySlots(HardwareMusicPlayerSlot ** first,
        HardwareMusicPlayerSlot ** last, HardwareMusicPlayerSlot ** result)
    {
        HardwareMusicPlayerSlot ** next;
        if (last != first) {
            u32 bytes = reinterpret_cast<u8 *>(last) - reinterpret_cast<u8 *>(first);
            // Advance by the copied byte span without rounding it through a slot count.
            next = reinterpret_cast<HardwareMusicPlayerSlot **>(
                static_cast<u8 *>(memmove(result, first, bytes)) + bytes);
            // The field loop consumes the copied span directly. The tutorial merges both paths.
            if (SeparateCursor)
                return next;
        } else {
            next = result;
        }
        return next;
    }

    template<bool SeparateCursor>
    void Grow(HardwareMusicPlayerSlot ** old_end,
        u32 count, HardwareMusicPlayerSlot * const & player)
    {
        u32 size = old_end - begin;
        u32 capacity = size + max_ref_inl(size, count);
        HardwareMusicPlayerSlot ** slots = AllocateSlots(capacity);
        HardwareMusicPlayerSlot ** next = CopySlots<SeparateCursor>(begin, old_end, slots);
        // The narrowed shift is zero. It keeps the insertion cursor distinct from the copy result.
        if (SeparateCursor)
            next += static_cast<u16>(reinterpret_cast<uptr>(next)) >> 16;
        for (u32 left = count; left != 0; --left)
            *next++ = player;
        if (begin)
            free(begin);

        // Add the byte extent first to keep the original Thumb operand order.
        HardwareMusicPlayerSlot ** limit = reinterpret_cast<HardwareMusicPlayerSlot **>(
            capacity * sizeof(*slots) + reinterpret_cast<uptr>(slots));
        begin = slots;
        end = next;
        allocation.end = limit;
    }

    template<bool SeparateCursor>
    void Append(HardwareMusicPlayerSlot * const & player)
    {
        if (end != allocation.end) {
            new (end) HardwareMusicPlayerSlot *(player);
            ++end;
        } else {
            Grow<SeparateCursor>(end, 1, player);
        }
    }

    void PushBack(HardwareMusicPlayerSlot * const & player)
    {
        Append<false>(player);
    }
};

static inline HardwareMusicPlayerSlot * FindActorSoundPlayer(GameSceneSongPlayerPool const & pool)
{
    HardwareMusicPlayerSlot ** current = pool.begin;
    HardwareMusicPlayerSlot ** end = pool.end;
    for (; current != end; ++current) {
        if (!(*current)->IsUnpaused())
            return *current;
    }
    // Native callers provide a nonempty pool; saturation reuses its last slot.
    return *(end - 1);
}

#include "game_scene.hh"

struct GameSceneBlendOwner {
    HardwareBlendController * value;
    explicit GameSceneBlendOwner(HardwareBlendController * input = nullptr) : value(input) {}
    ~GameSceneBlendOwner() { delete value; }
    GameSceneBlendOwner & operator=(HardwareBlendController * next)
    {
        if (next != value)
            delete value;
        value = next;
        return *this;
    }
};

struct GameSceneWorldOwner {
    GameObject * value;
    explicit GameSceneWorldOwner(GameObject * input = nullptr) : value(input) {}
    GameSceneWorldOwner(GameSceneWorldOwnerTransfer other) : value(other.release()) {}
    GameObject * operator->() const { return value; }
    ~GameSceneWorldOwner() { delete value; }
    GameSceneWorldOwner & operator=(GameObject * world)
    {
        if (world != value)
            delete value;
        value = world;
        return *this;
    }
    GameSceneWorldOwner & operator=(GameSceneWorldOwnerTransfer other)
    {
        GameObject * world = other.release();
        if (world != value)
            delete value;
        value = world;
        return *this;
    }
};


struct GameSceneTextVariablesOwner {
    GameSceneTextVariables * value;
    explicit GameSceneTextVariablesOwner(GameSceneTextVariables * input = nullptr) : value(input) {}
    ~GameSceneTextVariablesOwner() { delete value; }
};

// The native constructor allocates 0xF8 bytes and places its vptr at +0xF4.
// The display shadow at +0x10 is constructed as HardwareDisplayState.
// Other fields are typed only where native construction or use proves them.
#pragma interface "game_scene_state.hh"
struct GameSceneState {
    GameStateSaveImage * GetSave() const { return save; }
    inline GameSceneState(GameScene * owner, GameStateSaveImage * image,
        GameSceneResumeRequest const & request);
    HardwareDmaQueue dma_queue;
    HardwareDisplayState display;
    HardwareManagerOwner manager;
    HardwareLinkedList links;
    GameScene * scene;
    GameStateSaveImage * save;
    GameSceneResumeRequest resume_request;
    u32 script_state;
    GameSceneBlendOwner screen_blend;
    SceneTransitionOwner pending_transition;
    GameSceneWorldOwner game_object;
    GameSceneTalkWindowOwner talk_window;
    GameSceneTextVariablesOwner text_variables;
    GameSceneClockWindowOwner time_window;
    GameScenePauseMenuOwner pause_menu_selector;
    HardwareMusicPlayerSlot bgm_player;
    HardwareMusicPlayerSlot music_player_1;
    HardwareMusicPlayerSlot music_player_2;
    HardwareMusicPlayerSlot music_player_3;
    HardwareMusicPlayerSlot music_player_4;
    GameSceneSongPlayerPool song_players;
    u16 wait_frames;
    u16 unk_E2;
    AActorEntity * waiting_entity;
    u8 world_display_hidden;
    u8 fade_uses_black;
    u8 screen_flash_active;
    u16 screen_flash_color;
    u8 screen_flash_strength;
    u8 screen_flash_frame;
    FixedStr<899> * memorial_text;
    virtual ~GameSceneState();
};


inline GameSceneState::GameSceneState(GameScene * owner, GameStateSaveImage * image,
    GameSceneResumeRequest const & request)
    : scene(owner), save(image), resume_request(request), screen_blend(nullptr),
      game_object(nullptr), text_variables(nullptr), bgm_player(0), music_player_1(1),
      music_player_2(2), music_player_3(3), music_player_4(4)
{
    world_display_hidden = 0;
    screen_flash_active = 0;
    memorial_text = nullptr;
}



EXTERN_C

// Recovered state callbacks retain address names where semantics are unresolved.
void RefreshSceneNpcSchedules(GameSceneState * state);
// Pause the world while the controller runs its active event script.
void SuspendSceneWorldForScript(GameSceneState * state);

// Run the scene's frame loop and return the transition selected on exit.
SceneTransitionOwner RunGameSceneState(GameSceneState * state);

void HideSceneDialogueHeartIndicator(GameSceneState * state);
void ClearSceneDialoguePortrait(GameSceneState * state);
void ClearSceneDialogueNameplate(GameSceneState * state);

EXTERN_C_END

// The native state-level entry used by current-map position updates.
// Actor IDs through slot 73 also update facing; other IDs use AEntity location.
// Coordinates narrow to signed 16 bits and the stored map narrows to 10 bits.
void RelocateEntityToMap(GameSceneState * current, i32 entity_id, u32 map,
    i32 x, i32 y, u32 facing);

#endif // GAME_SCENE_STATE_HH
