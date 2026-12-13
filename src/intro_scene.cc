#include "hardware_blend_owner.hh"
#include "new.hh"
#include "intro_scene.hh"

// Define the startup table before the implementation dependencies below.
// Their library literals follow this table in the original ordinary rodata.
EXTERN_C

// BG0 through BG3 each use one 64-by-32 tilemap, stored as 64 entries
// per row. The native loader sends each row's left/right halves to
// the paired 32-by-32 screen blocks; table order is BG register order.
u8 const * const gIntroSceneStartupBgTilemaps[4] = {
    gIntroSceneStartupBg0Tilemap,
    gIntroSceneStartupBg1Tilemap,
    gIntroSceneStartupBg2Tilemap,
    gIntroSceneStartupBg3Tilemap,
};

EXTERN_C_END

#include "fomt_constants.hh"
#include "gbaio.h"
#include "compression.hh"
#include "random.hh"
#include "new_game_name_entry.hh"
#include "new_game_menu.hh"
#include "obj_palette_pool.hh"
#include "hardware_context.hh"
#include "hardware_dma_queue.hh"
#include "hardware_blend.hh"
#include "hardware_display_state.hh"
#include "hardware_sprite_buffer.hh"
#include "sram_image.hh"
#include "sram_access.hh"

#include <new>

#include FOMT_TEXT_INCLUDE(intro_scene.cc)

inline void IntroSceneUnpackedResources::Initialize(u8 const * source)
{
    Unpack(source, bytes);
}

static inline void InitializeIntroSceneResourceState(
    IntroSceneResourceState * state, IndexedResourceArchive * archive, u32 index)
{
    new (InPlace, &state->handle) IndexedResourceHandle(archive, index, 0x100);
    state->x = 0;
    state->y = 0;
}

static inline void InitializeIntroSceneHardwareStateHandle(
    IntroSceneHardwareStateHandle * owner, u32 group_index)
{
    new (InPlace, owner) IntroSceneHardwareStateHandle;
    owner->handle = AllocateObjTileHandle(owner, group_index);
}

static inline void InitializeIntroSceneHardwarePoolHandle(IntroSceneHardwarePoolHandle * owner)
{
    new (InPlace, owner) IntroSceneHardwarePoolHandle;
    owner->handle = AllocateObjPaletteHandle(owner);
}

static inline void InitializeIntroSceneHardwareStateReservation(
    ObjTilePoolOwner * owner, u32 first, u32 count)
{
    new (InPlace, owner) ObjTilePoolOwner();
    owner->Reserve(first, count);
}

// Private ABI reference used by the raw-storage initializer below.
// The class implementation owns and emits this table.
extern int (*__vt_14IntroSceneCore[])(...);

IntroSceneCore * ConstructIntroSceneCore(void * object)
{
    IntroSceneCore * core = static_cast<IntroSceneCore *>(object);
    new (InPlace, core) HardwareContext();
    InstallHardwareContextNativeVTable(core, __vt_14IntroSceneCore);
    new (InPlace, &core->music_players[0]) HardwareMusicPlayerSlot(0);
    new (InPlace, &core->music_players[1]) HardwareMusicPlayerSlot(1);
    core->unpacked_resources.Initialize(gIntroSceneIndexedArchiveCompressed);
    IndexedResourceArchive * intro = &core->intro_archive;
    new (InPlace, intro) IndexedResourceArchive(core->unpacked_resources.bytes);
    IndexedResourceArchive * small = &core->small_archive;
    new (InPlace, small) IndexedResourceArchive(gIntroSceneSmallIndexedArchive);
    IndexedResourceArchive * actors = &core->actor_archive;
    new (InPlace, actors) IndexedResourceArchive(gActorIndexedResourceArchive);
    InitializeIntroSceneResourceState(&core->resources[0], actors, 0x160);
    InitializeIntroSceneResourceState(&core->resources[1], actors, 0x342);
    InitializeIntroSceneResourceState(&core->resources[2], actors, 0x788);
    InitializeIntroSceneResourceState(&core->resources[3], actors, 0x2B2);
    InitializeIntroSceneResourceState(&core->resources[4], actors, 0x924);
    InitializeIntroSceneResourceState(&core->resources[5], actors, 0x730);
    InitializeIntroSceneResourceState(&core->resources[6], actors, 0x730);
    InitializeIntroSceneResourceState(&core->resources[7], actors, 0x91A);
    InitializeIntroSceneResourceState(&core->resources[8], intro, 0);
#if defined(REGION_JP)
    InitializeIntroSceneResourceState(&core->resources[9], intro, 1);
    InitializeIntroSceneResourceState(&core->resources[10], intro, 2);
    InitializeIntroSceneResourceState(&core->resources[11], intro, 5);
    InitializeIntroSceneResourceState(&core->resources[12], intro, 8);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    InitializeIntroSceneResourceState(&core->resources[9], intro, 0);
    InitializeIntroSceneResourceState(&core->resources[10], intro, 1);
    InitializeIntroSceneResourceState(&core->resources[11], intro, 4);
    InitializeIntroSceneResourceState(&core->resources[12], intro, 7);
#endif
    InitializeIntroSceneResourceState(&core->resources[13], small, 0);
    InitializeIntroSceneHardwareStateReservation(&core->state_reservation, 0, 0x300);
    new (InPlace, &core->pool_reservation) ObjPalettePoolOwner();
    core->pool_reservation.Reserve(9, 7);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6C78, 4);
    InitializeIntroSceneHardwarePoolHandle(&core->pool_handle_6C80);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6C88, 4);
    InitializeIntroSceneHardwarePoolHandle(&core->pool_handle_6C90);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6C98, 4);
    InitializeIntroSceneHardwarePoolHandle(&core->pool_handle_6CA0);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6CA8, 4);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6CB0, 2);
    InitializeIntroSceneHardwarePoolHandle(&core->pool_handle_6CB8);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6CC0, 2);
    InitializeIntroSceneHardwarePoolHandle(&core->pool_handle_6CC8);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6CD0, 1);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6CD8, 1);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6CE0, 3);
    InitializeIntroSceneHardwarePoolHandle(&core->pool_handle_6CE8);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6CF0, 5);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6CF8, 5);
    InitializeIntroSceneHardwarePoolHandle(&core->pool_handle_6D00);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6D08, 6);
    InitializeIntroSceneHardwarePoolHandle(&core->pool_handle_6D10);
    InitializeIntroSceneHardwareStateHandle(&core->state_handle_6D18, 2);
    InitializeIntroSceneHardwarePoolHandle(&core->pool_handle_6D20);
    core->run_state = 0;
    core->startup_hold_frames = 0;
    core->unk_6C6D = 0;
    core->continuation = 0;
    return core;
}

SceneTransitionOwner RunIntroSceneCore(IntroSceneCore * core)
{
    bool finished = false;
    do
    {
        switch (core->run_state)
        {
        case 0:
            StartIntroSceneCore(core);
            core->run_state = 1;
            break;
        case 1:
            if (RunIntroSceneSequence(core) == 1)
                goto choose_continuation;
            core->run_state = 0;
            break;
        }
    } while (!finished);

choose_continuation:
    if (core->continuation == 0)
        return SceneTransitionOwner(new IntroNameEntryTransition);
    else
        return SceneTransitionOwner(new IntroMenuTransition);
}

void StartIntroSceneCore(IntroSceneCore * core)
{
    EnableHardwareForcedBlank(core);
    InitializeIntroSceneBackground(core);
    GetHardwareDisplayState(&core->state)->SetBlendControl(BLDCNT_TGT1_ALL);

    HardwareBlendOwner owner(new HardwareBlendObject(
        GetHardwareDisplayState(&core->state)));
    BeginHardwareBlend(&owner.object->blend, 0x889, 1, 0);
    GetHardwareCommandList(&core->state)->Append(owner.object);
    core->startup_phase = 0;
    core->music_players[0].Start(AUDIO_UNUSED_SLOT_000);

    bool finished = false;
    do
    {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        switch (core->startup_phase)
        {
        case 0:
            if (!owner.IsQueued())
            {
                core->startup_hold_frames = 120;
                core->startup_phase = 1;
            }
            break;
        case 1:
            --core->startup_hold_frames;
            // START skips the hold, but both fades still run to completion.
            if (static_cast<u16>(GetHardwarePressedKeys(&core->state) & START_BUTTON))
                core->startup_hold_frames = 0;
            if (core->startup_hold_frames <= 0)
            {
                EndHardwareBlend(&owner.object->blend, 0x889, 1, 0);
                GetHardwareCommandList(&core->state)->Append(owner.object);
                core->startup_phase = 2;
            }
            break;
        case 2:
            if (!owner.IsQueued())
                finished = true;
            break;
        }
    } while (!finished);
}

extern "C" {
extern u8 const gSharedSceneBackgroundTiles[];
extern u16 const gSharedSceneBackgroundPalette[];
extern u8 const gSharedSceneBackgroundLayer1Tilemap[];
}

void InitializeIntroSceneBackground(IntroSceneCore * core)
{
    FillHardwareDma3(0, BG_VRAM_TILES[1023], TILE_SIZE_4BPP);
    FillHardwareDma3(~0u, BG_SCREEN_BLOCKS[31], BG_SCREEN_SIZE);
    Unpack(gSharedSceneBackgroundTiles, BG_CHAR_BLOCKS[0]);
    CopyHardwareDma3(gSharedSceneBackgroundPalette, BG_PLTT_BANKS[0], PLTT_SIZE_4BPP);
    Unpack(gSharedSceneBackgroundLayer1Tilemap, BG_SCREEN_BLOCKS[31]);

    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG3_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31));
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(3, 0);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(3, 0);
}

int RunIntroSceneSequence(IntroSceneCore * core)
{
    EnableHardwareForcedBlank(core);
    InitializeIntroSceneSequenceResources(core);
    GetHardwareDisplayState(&core->state)->SetBlendControl(BLDCNT_TGT1_ALL);
    HardwareBlendOwner owner(new HardwareBlendObject(
        GetHardwareDisplayState(&core->state)));
    BeginHardwareBlend(&owner.object->blend, 0x889, 1, 0);
    GetHardwareCommandList(&core->state)->Append(owner.object);
    core->music_players[0].Start(AUDIO_BGM_TITLE_SCREEN);
    core->sprite_matrix.pa = 0x400;
    core->sprite_matrix.pb = 0;
    core->sprite_matrix.pc = 0;
    core->sprite_matrix.pd = 0x400;
    core->startup_phase = 3;
    core->unk_6D30 = 224;
    core->unk_6C6D = 0;
    core->unk_6C6C = 0;

    i8 countdown = 0;
    i16 left_state = 0;
    i16 right_state = 0;
    i16 sound_state = 0;
    bool skipped = false, reset_pending = false, confirmed = false, finished = false;
    do
    {
        rand();
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        if (!skipped)
        {
            bool pressed = false;
            if (static_cast<u16>(GetHardwarePressedKeys(&core->state) & A_BUTTON)
                || static_cast<u16>(GetHardwarePressedKeys(&core->state) & B_BUTTON)
                || static_cast<u16>(GetHardwarePressedKeys(&core->state) & START_BUTTON))
                pressed = true;
            if (pressed)
                core->startup_phase = 11;
        }

        switch (core->startup_phase)
        {
        case 3:
            if (!owner.IsQueued())
                core->startup_phase = 4;
            break;
        case 4:
            if (static_cast<i16>(--core->unk_6D30) < 0)
                core->unk_6D30 = 0;
            core->resources[0].x -= 0xB000;
            if (core->resources[0].x <= 0x6FFFFF)
                core->resources[0].x = 0x700000;
            if (static_cast<i16>(core->unk_6D30) == 0 && core->resources[0].x == 0x700000)
            {
                ResolveIndexedResourceHandle(&core->resources[0].handle, 0x194);
                core->startup_hold_frames = 90;
                core->startup_phase = 5;
            }
            break;
        case 5:
            --core->startup_hold_frames;
            switch (core->startup_hold_frames)
            {
            case 60:
                ResolveIndexedResourceHandle(&core->resources[0].handle, 0x192);
                break;
            case 30:
                ResolveIndexedResourceHandle(&core->resources[0].handle, 0x195);
                break;
            }
            if (core->startup_hold_frames <= 0)
            {
                ResolveIndexedResourceHandle(&core->resources[0].handle, 0x1FD);
                core->music_players[1].Start(AUDIO_SEQUENCE_103);
                core->startup_phase = 6;
            }
            break;
        case 6:
            if (core->resources[0].flags.bits.wrapped < 0)
            {
                ResolveIndexedResourceHandle(&core->resources[0].handle, 0x195);
                right_state = left_state = 1;
                core->startup_phase = 7;
            }
            break;
        case 7:
            core->resources[1].x -= 0x14000;
            if (core->resources[1].x <= 0x800000)
            {
                core->startup_hold_frames = 60;
                ResolveIndexedResourceHandle(&core->resources[0].handle, 0x1C2);
                sound_state = 1;
                core->resources[1].x = 0x800000;
                core->startup_phase = 8;
            }
            break;
        case 8:
            if (--core->startup_hold_frames <= 0)
                core->startup_phase = 9;
            break;
        case 9:
            core->resources[8].y += 0x18000;
            if (core->resources[8].y >= 0)
            {
                core->resources[8].y = 0;
                core->unk_6C6C = 1;
                reset_pending = true;
                sound_state = 3;
                core->startup_phase = 10;
            }
            break;
        case 10:
            core->sprite_matrix.pa -= 16;
            core->sprite_matrix.pd -= 16;
            if (core->sprite_matrix.pa == 0x100)
            {
                skipped = true;
                core->startup_phase = 12;
            }
            break;
        case 11:
            core->unk_6D30 = 0;
            core->resources[0].x = 0x700000;
            ResolveIndexedResourceHandle(&core->resources[0].handle, 0x192);
            ResolveIndexedResourceHandle(&core->resources[1].handle, 0x338);
            core->resources[1].x = 0x800000;
            reset_pending = false;
            sound_state = 0;
            right_state = left_state = 2;
            core->unk_6C6C = 9;
            core->resources[8].y = 0;
            core->sprite_matrix.pa = 0x100;
            core->sprite_matrix.pd = 0x100;
            skipped = true;
            core->startup_phase = 12;
            break;
        case 12:
        {
            SramAccess access;
            if (GetSramSaveSlotMask(&access) == 0)
            {
                core->unk_6C6D = 1;
                core->continuation = 0;
                core->resources[10].x = 0x500000;
#if defined(REGION_JP)
                ResolveIndexedResourceHandle(&core->resources[10].handle, 3);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                ResolveIndexedResourceHandle(&core->resources[10].handle, 2);
#endif
                core->resources[13].x = 0x500000;
            }
            else
            {
                core->unk_6C6D = 2;
                core->continuation = 1;
                core->resources[10].x = 0x180000;
                core->resources[11].x = 0x880000;
#if defined(REGION_JP)
                ResolveIndexedResourceHandle(&core->resources[11].handle, 6);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                ResolveIndexedResourceHandle(&core->resources[11].handle, 5);
#endif
                core->resources[13].x = 0x880000;
            }
            core->startup_hold_frames = 0x924;
            core->startup_phase = 13;
            break;
        }
        case 13:
        {
            if (core->unk_6C6D == 2)
            {
                bool moved = false;
                if (static_cast<u16>(GetHardwarePressedKeys(&core->state) & DPAD_LEFT)
                    || static_cast<u16>(GetHardwarePressedKeys(&core->state) & DPAD_RIGHT))
                    moved = true;
                if (moved)
                {
                    core->continuation ^= 1;
                    if (core->continuation == 0)
                    {
#if defined(REGION_JP)
                        ResolveIndexedResourceHandle(&core->resources[10].handle, 3);
                        ResolveIndexedResourceHandle(&core->resources[11].handle, 5);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                        ResolveIndexedResourceHandle(&core->resources[10].handle, 2);
                        ResolveIndexedResourceHandle(&core->resources[11].handle, 4);
#endif
                        core->resources[13].x = 0x180000;
                    }
                    else
                    {
#if defined(REGION_JP)
                        ResolveIndexedResourceHandle(&core->resources[10].handle, 2);
                        ResolveIndexedResourceHandle(&core->resources[11].handle, 6);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                        ResolveIndexedResourceHandle(&core->resources[10].handle, 1);
                        ResolveIndexedResourceHandle(&core->resources[11].handle, 5);
#endif
                        core->resources[13].x = 0x880000;
                    }
                    core->startup_hold_frames = 0x708;
                    core->music_players[1].Start(AUDIO_SFX_MENU_CURSOR);
                }
            }

            bool pressed = false;
            if (static_cast<u16>(GetHardwarePressedKeys(&core->state) & A_BUTTON)
                || static_cast<u16>(GetHardwarePressedKeys(&core->state) & START_BUTTON))
                pressed = true;
            if (pressed)
            {
                if (core->continuation == 0)
                {
#if defined(REGION_JP)
                    ResolveIndexedResourceHandle(&core->resources[10].handle, 4);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                    ResolveIndexedResourceHandle(&core->resources[10].handle, 3);
#endif
                }
                else
                {
#if defined(REGION_JP)
                    ResolveIndexedResourceHandle(&core->resources[11].handle, 7);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                    ResolveIndexedResourceHandle(&core->resources[11].handle, 6);
#endif
                }
                core->startup_hold_frames = 60;
                core->music_players[1].Start(AUDIO_SFX_MENU_CONFIRM);
                core->startup_phase = 14;
            }
            else if (--core->startup_hold_frames <= 0)
                core->startup_phase = 15;
            break;
        }
        case 14:
            if (--core->startup_hold_frames <= 0)
            {
                confirmed = true;
                core->startup_phase = 15;
            }
            break;
        case 15:
        {
            HardwareBlendObject * object = owner.object;
            i16 step = 0x889;
            EndHardwareBlend(&object->blend, step, 1, 0);
            GetHardwareCommandList(&core->state)->Append(owner.object);
            core->startup_phase = 16;
            break;
        }
        case 16:
            if (!owner.IsQueued())
                finished = true;
            break;
        }

        if (reset_pending && core->resources[0].flags.bits.wrapped < 0)
        {
            ResolveIndexedResourceHandle(&core->resources[0].handle, 0x192);
            reset_pending = false;
        }

        switch (sound_state)
        {
        case 1:
            ResolveIndexedResourceHandle(&core->resources[1].handle, 0x370);
            core->music_players[1].Start(AUDIO_SFX_DOG_BARK);
            sound_state = 2;
            break;
        case 2:
            if (core->resources[1].flags.bits.wrapped < 0)
                core->music_players[1].StartIfChangedOrPaused(AUDIO_SFX_DOG_BARK);
            break;
        case 3:
            if (core->resources[1].flags.bits.wrapped < 0)
            {
                ResolveIndexedResourceHandle(&core->resources[1].handle, 0x338);
                sound_state = 0;
            }
            break;
        }

        switch (left_state)
        {
        case 1:
            if (core->resources[3].x > 0xBC0000)
            {
                core->resources[3].x -= 0x6000;
                break;
            }
            // Reaching the target enters the same finalization as state 2.
        case 2:
            ResolveIndexedResourceHandle(&core->resources[3].handle, 0x2B6);
            core->resources[3].x = 0xBC0000;
            left_state = 0;
            break;
        }

        switch (right_state)
        {
        case 1:
            if (core->resources[4].x <= 0x3FFFFF)
            {
                core->resources[4].x += 0x8000;
                break;
            }
            // Reaching the target enters the same finalization as state 2.
        case 2:
            ResolveIndexedResourceHandle(&core->resources[4].handle, 0x928);
            core->resources[4].x = 0x400000;
            right_state = 0;
            break;
        }

        switch (core->unk_6C6C)
        {
        case 1:
            core->resources[5].y += 0x10000;
            core->resources[6].y = core->resources[5].y;
            core->resources[5].x -= 0x10000;
            core->resources[6].x += 0x10000;
            if (core->resources[5].y > 0x5FFFFF)
                core->unk_6C6C = 2;
            break;
        case 2:
            core->resources[5].y += 0x10000;
            core->resources[6].y = core->resources[5].y;
            core->resources[5].x += 0x10000;
            core->resources[6].x -= 0x10000;
            if (core->resources[5].y <= 0x93FFFF)
                break;
            core->unk_6C6C = 3;
            // Start the hold immediately when this movement completes.
        case 3:
        case 9:
            core->resources[5].x = 0x1C0000;
            core->resources[6].x = 0xD40000;
            core->resources[6].y = core->resources[5].y = 0x940000;
            if (core->unk_6C6C == 3)
                countdown = 30;
            else
            {
                ResolveIndexedResourceHandle(&core->resources[5].handle, 0x71C);
                ResolveIndexedResourceHandle(&core->resources[6].handle, 0x71C);
                countdown = 0;
            }
            core->unk_6C6C = 4;
            // The first countdown tick belongs to the same frame.
        case 4:
            if (--countdown < 0)
            {
                ResolveIndexedResourceHandle(&core->resources[5].handle, 0x71C);
                ResolveIndexedResourceHandle(&core->resources[6].handle, 0x71C);
                core->unk_6C6C = 5;
            }
            break;
        }

        GetHardwareDisplayState(&core->state)->SetBackgroundX(0, core->unk_6D30);
        GetHardwareDisplayState(&core->state)->SetBackgroundX(1, core->unk_6D30);
        GetHardwareDisplayState(&core->state)->SetBackgroundX(2, core->unk_6D30);
        GetHardwareDisplayState(&core->state)->SetBackgroundX(3, core->unk_6D30);
        RenderIntroSceneFrame(core);
    } while (!finished);
    return confirmed;
}

static inline u32 GetIntroSceneTileIndex(IntroSceneHardwareStateHandle & state)
{
    return GetObjTileIndex(&state, state.handle);
}

static inline u32 GetIntroScenePaletteIndex(IntroSceneHardwarePoolHandle & state)
{
    return GetObjPaletteBank(&state, state.handle);
}
void InitializeIntroSceneSequenceResources(IntroSceneCore * core)
{
    FillHardwareDma3(0, reinterpret_cast<void *>(VRAM + 1023 * TILE_SIZE_4BPP), TILE_SIZE_4BPP);
    FillHardwareDma3(~0u, reinterpret_cast<void *>(VRAM + 24 * BG_SCREEN_SIZE), 2 * BG_SCREEN_SIZE);
    FillHardwareDma3(~0u, reinterpret_cast<void *>(VRAM + 26 * BG_SCREEN_SIZE), 2 * BG_SCREEN_SIZE);
    FillHardwareDma3(~0u, reinterpret_cast<void *>(VRAM + 28 * BG_SCREEN_SIZE), 2 * BG_SCREEN_SIZE);
    FillHardwareDma3(~0u, reinterpret_cast<void *>(VRAM + 30 * BG_SCREEN_SIZE), 2 * BG_SCREEN_SIZE);
    Unpack(gIntroSceneStartupTiles, reinterpret_cast<void *>(VRAM));
    CopyHardwareDma3(gIntroSceneStartupPaletteBanks, reinterpret_cast<void *>(BG_PLTT), BG_PLTT_SIZE);

    int remaining;
    {
        u16 tilemap[32 * 64];
        for (int layer = 0; layer < 4; ++layer) {
            Unpack(gIntroSceneStartupBgTilemaps[layer], tilemap);
            u32 const layer_offset = layer * 2 * BG_SCREEN_SIZE;
            int next_row;
            for (int row = 0; row < 32; row = next_row) {
                u16 const * left;
                u16 const * right;
                u32 screen_offset;
                {
                    screen_offset = row * 32 * sizeof(u16);
                    // The zero high half keeps the next-row update in the original address expression.
                    right = reinterpret_cast<u16 const *>((row << 7) + reinterpret_cast<uptr>(
                        tilemap + 32 + (static_cast<u32>(static_cast<u16>(next_row = row + 1)) >> 16)));
                    left = reinterpret_cast<u16 const *>((row << 7) + reinterpret_cast<uptr>(tilemap));
                    u32 const layer_start = layer_offset + 24 * BG_SCREEN_SIZE;
                    screen_offset += layer_start;
                }

                // The backward goto keeps agbcp from hoisting the two VRAM
                // bases out of the loop and lets both halfword stores stay in C++.
                remaining = 31;
            copy_screen_entry:
                *reinterpret_cast<u16 *>(VRAM + screen_offset) = *left;
                *reinterpret_cast<u16 *>(VRAM + BG_SCREEN_SIZE + screen_offset) = *right;
                ++right;
                ++left;
                screen_offset += sizeof(u16);
                if (--remaining >= 0)
                    goto copy_screen_entry;
            }
        }
    }

    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(0,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SIZE(1) | BGCNT_SCREENBASE(24));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SIZE(1) | BGCNT_SCREENBASE(26));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SIZE(1) | BGCNT_SCREENBASE(28));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(0) | BGCNT_MOSAIC | BGCNT_SIZE(1) | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(0, 0);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(0, 0);
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(1, 0);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(1, 0);
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(2, 0);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(2, 0);
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(3, 0);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(3, 0);

    IndexedResourceGroupResult group(0, 0, 0, 0, 0, 0, 0, 0);
    group = core->resources[8].handle.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData() + 9,
        reinterpret_cast<void *>(OBJ_PLTT + 9 * PLTT_SIZE_4BPP), 7 * PLTT_SIZE_4BPP);
    CopyHardwareDma3(group.tiles.GetData(),
        reinterpret_cast<void *>(OBJ_VRAM0), group.tiles.GetByteCount());
    core->resource9_tile_index = group.tiles.GetByteCount() / TILE_SIZE_4BPP;
    core->resources[8].x = 120 * 65536;
#if defined(REGION_JP)
    core->resources[8].y = -56 * 65536;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    core->resources[8].y = -96 * 65536;
#endif
    group = core->resources[9].handle.GetGroupData();
    CopyHardwareDma3(group.tiles.GetData(),
        reinterpret_cast<void *>(OBJ_VRAM0 + core->resource9_tile_index * TILE_SIZE_4BPP),
        group.tiles.GetByteCount());
    core->resources[9].x = 120 * 65536;
    core->resources[9].y = 88 * 65536;

    ResolveIndexedResourceHandle(&core->resources[0].handle, 0x160);
    group = core->resources[0].handle.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        reinterpret_cast<void *>(OBJ_PLTT + GetIntroScenePaletteIndex(core->pool_handle_6C80) * PLTT_SIZE_4BPP),
        group.palettes.GetByteCount());
    core->resources[0].x = 264 * 65536;
    core->resources[0].y = 148 * 65536;

    ResolveIndexedResourceHandle(&core->resources[1].handle, 0x342);
    group = core->resources[1].handle.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        reinterpret_cast<void *>(OBJ_PLTT + GetIntroScenePaletteIndex(core->pool_handle_6CB8) * PLTT_SIZE_4BPP),
        group.palettes.GetByteCount());
    core->resources[1].x = 264 * 65536;
    core->resources[1].y = 148 * 65536;

    group = core->resources[2].handle.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        reinterpret_cast<void *>(OBJ_PLTT + GetIntroScenePaletteIndex(core->pool_handle_6C90) * PLTT_SIZE_4BPP),
        group.palettes.GetByteCount());
    core->resources[2].x = 40 * 65536;
    core->resources[2].y = 84 * 65536;

    ResolveIndexedResourceHandle(&core->resources[3].handle, 0x2B2);
    group = core->resources[3].handle.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        reinterpret_cast<void *>(OBJ_PLTT + GetIntroScenePaletteIndex(core->pool_handle_6CA0) * PLTT_SIZE_4BPP),
        group.palettes.GetByteCount());
    core->resources[3].x = 272 * 65536;
    core->resources[3].y = 148 * 65536;

    ResolveIndexedResourceHandle(&core->resources[4].handle, 0x924);
    group = core->resources[4].handle.GetGroupData();
    core->resources[4].x = -16 * 65536;
    core->resources[4].y = 148 * 65536;

    ResolveIndexedResourceHandle(&core->resources[5].handle, 0x730);
    ResolveIndexedResourceHandle(&core->resources[6].handle, 0x730);
    group = core->resources[5].handle.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        reinterpret_cast<void *>(OBJ_PLTT + GetIntroScenePaletteIndex(core->pool_handle_6CC8) * PLTT_SIZE_4BPP),
        group.palettes.GetByteCount());
    core->resources[5].x = 40 * 65536;
    core->resources[5].y = 32 * 65536;
    core->resources[6].x = 200 * 65536;
    core->resources[6].y = 32 * 65536;

    ResolveIndexedResourceHandle(&core->resources[7].handle, 0x91A);
    group = core->resources[7].handle.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        reinterpret_cast<void *>(OBJ_PLTT + GetIntroScenePaletteIndex(core->pool_handle_6CE8) * PLTT_SIZE_4BPP),
        group.palettes.GetByteCount());
    CopyHardwareDma3(group.tiles.GetData(),
        reinterpret_cast<void *>(OBJ_VRAM0 + GetIntroSceneTileIndex(core->state_handle_6CD0) * TILE_SIZE_4BPP),
        group.tiles.GetByteCount());
    ResolveIndexedResourceHandle(&core->resources[7].handle, 0x91B);
    group = core->resources[7].handle.GetGroupData();
    CopyHardwareDma3(group.tiles.GetData(),
        reinterpret_cast<void *>(OBJ_VRAM0 + GetIntroSceneTileIndex(core->state_handle_6CD8) * TILE_SIZE_4BPP),
        group.tiles.GetByteCount());
    ResolveIndexedResourceHandle(&core->resources[7].handle, 0x91C);
    group = core->resources[7].handle.GetGroupData();
    CopyHardwareDma3(group.tiles.GetData(),
        reinterpret_cast<void *>(OBJ_VRAM0 + GetIntroSceneTileIndex(core->state_handle_6CE0) * TILE_SIZE_4BPP),
        group.tiles.GetByteCount());

#if defined(REGION_JP)
    ResolveIndexedResourceHandle(&core->resources[10].handle, 2);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ResolveIndexedResourceHandle(&core->resources[10].handle, 1);
#endif
    group = core->resources[10].handle.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        reinterpret_cast<void *>(OBJ_PLTT + GetIntroScenePaletteIndex(core->pool_handle_6D00) * PLTT_SIZE_4BPP),
        group.palettes.GetByteCount());
    CopyHardwareDma3(group.tiles.GetData(),
        reinterpret_cast<void *>(OBJ_VRAM0 + GetIntroSceneTileIndex(core->state_handle_6CF0) * TILE_SIZE_4BPP),
        group.tiles.GetByteCount());
    core->resources[10].y = 112 * 65536;
#if defined(REGION_JP)
    ResolveIndexedResourceHandle(&core->resources[11].handle, 5);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    ResolveIndexedResourceHandle(&core->resources[11].handle, 4);
#endif
    group = core->resources[11].handle.GetGroupData();
    CopyHardwareDma3(group.tiles.GetData(),
        reinterpret_cast<void *>(OBJ_VRAM0 + GetIntroSceneTileIndex(core->state_handle_6CF8) * TILE_SIZE_4BPP),
        group.tiles.GetByteCount());
    core->resources[11].y = 112 * 65536;

    group = core->resources[12].handle.GetGroupData();
    CopyHardwareDma3(group.palettes.GetData(),
        reinterpret_cast<void *>(OBJ_PLTT + GetIntroScenePaletteIndex(core->pool_handle_6D10) * PLTT_SIZE_4BPP),
        group.palettes.GetByteCount());
    CopyHardwareDma3(group.tiles.GetData(),
        reinterpret_cast<void *>(OBJ_VRAM0 + GetIntroSceneTileIndex(core->state_handle_6D08) * TILE_SIZE_4BPP),
        group.tiles.GetByteCount());
    core->resources[12].x = 120 * 65536;
    core->resources[12].y = 144 * 65536;

    group = core->small_archive.GetGroupData(0);
    CopyHardwareDma3(group.palettes.GetData(),
        reinterpret_cast<void *>(OBJ_PLTT + GetIntroScenePaletteIndex(core->pool_handle_6D20) * PLTT_SIZE_4BPP),
        group.palettes.GetByteCount());
    CopyHardwareDma3(group.tiles.GetData(),
        reinterpret_cast<void *>(OBJ_VRAM0 + GetIntroSceneTileIndex(core->state_handle_6D18) * TILE_SIZE_4BPP),
        group.tiles.GetByteCount());
    core->resources[13].y = 120 * 65536;

    // These dead updates preserve the old compiler's allocation of the tilemap loop.
    ++remaining, ++remaining, ++remaining, ++remaining;
    ++remaining, ++remaining, ++remaining, ++remaining;
    ++remaining, ++remaining, ++remaining, ++remaining;
    ++remaining, ++remaining;
}

static inline int GetIntroScenePixelX(IntroSceneResourceState const & resource)
{
    return resource.x >> 16;
}

static inline int GetIntroScenePixelY(IntroSceneResourceState const & resource)
{
    return resource.y >> 16;
}

static inline void SetIntroSceneSpriteMatrix(HardwareSpriteBufferState * buffer,
    IndexedResourceSpriteMatrix const & matrix)
{
    HardwareSpriteOamSlot * sprites = buffer->sprites;
    sprites[0].words.affine_coefficient = matrix.pa;
    sprites[1].words.affine_coefficient = matrix.pb;
    sprites[2].words.affine_coefficient = matrix.pc;
    sprites[3].words.affine_coefficient = matrix.pd;
}

void RenderIntroSceneFrame(IntroSceneCore * core)
{
    IndexedResourceSpriteParameters parameters;
    IndexedResourceGroupResult group(0, 0, 0, 0, 0, 0, 0, 0);
    core->resources[0].flags.raw = UpdateIndexedResourceHandle(&core->resources[0].handle).value;
    core->resources[1].flags.raw = UpdateIndexedResourceHandle(&core->resources[1].handle).value;
    core->resources[2].flags.raw = UpdateIndexedResourceHandle(&core->resources[2].handle).value;
    core->resources[3].flags.raw = UpdateIndexedResourceHandle(&core->resources[3].handle).value;
    core->resources[4].flags.raw = UpdateIndexedResourceHandle(&core->resources[4].handle).value;
    core->resources[5].flags.raw = UpdateIndexedResourceHandle(&core->resources[5].handle).value;

    if (core->unk_6C6D != 0)
    {
        group = core->resources[12].handle.GetGroupData();
        parameters.x = GetIntroScenePixelX(core->resources[12]);
        parameters.y = GetIntroScenePixelY(core->resources[12]);
        parameters.priority = 0;
        parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6D08);
        parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6D10);
        parameters.mosaic = 1;
        DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
            group.sprites.Data(), group.sprites.Count(), &parameters);

        core->resources[10].flags.raw = UpdateIndexedResourceHandle(&core->resources[10].handle).value;
        group = core->resources[10].handle.GetGroupData();
        parameters.x = GetIntroScenePixelX(core->resources[10]);
        parameters.y = GetIntroScenePixelY(core->resources[10]);
        parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6CF0);
        parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6D00);
        DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
            group.sprites.Data(), group.sprites.Count(), &parameters);

        if (core->unk_6C6D == 2)
        {
            core->resources[11].flags.raw = UpdateIndexedResourceHandle(&core->resources[11].handle).value;
            group = core->resources[11].handle.GetGroupData();
            parameters.x = GetIntroScenePixelX(core->resources[11]);
            parameters.y = GetIntroScenePixelY(core->resources[11]);
            parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6CF8);
            parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6D00);
            DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
                group.sprites.Data(), group.sprites.Count(), &parameters);
        }

        UpdateIndexedResourceHandle(&core->resources[13].handle);
        group = core->resources[13].handle.GetGroupData();
        parameters.x = GetIntroScenePixelX(core->resources[13]);
        parameters.y = GetIntroScenePixelY(core->resources[13]);
        parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6D18);
        parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6D20);
        DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
            group.sprites.Data(), group.sprites.Count(), &parameters);
    }

    group = core->resources[8].handle.GetGroupData();
    parameters.x = GetIntroScenePixelX(core->resources[8]);
    parameters.y = GetIntroScenePixelY(core->resources[8]);
    parameters.priority = 0;
    parameters.tile_offset = 0;
    parameters.palette_offset = 0;
    parameters.mosaic = 1;
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);

    if (core->startup_phase > 9)
    {
        SetIntroSceneSpriteMatrix(GetHardwareSpriteBuffer(&core->state),
            core->sprite_matrix);
        group = core->resources[9].handle.GetGroupData();
        parameters.x = GetIntroScenePixelX(core->resources[9]);
        parameters.y = GetIntroScenePixelY(core->resources[9]);
        parameters.priority = 0;
        parameters.tile_offset = core->resource9_tile_index;
        parameters.palette_offset = 0;
        parameters.affine_index = 0;
        if (core->sprite_matrix.pa == 0x100 && core->sprite_matrix.pd == 0x100)
            parameters.affine_mode = 0;
        else
            parameters.affine_mode = 1;
        parameters.mosaic = 1;
#if defined(REGION_JP)
        DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
            group.sprites.Data(), group.sprites.Count(), &parameters);
#endif
    }

    group = core->resources[0].handle.GetGroupData();
    parameters.x = (GetIntroScenePixelX(core->resources[0]));
    parameters.y = GetIntroScenePixelY(core->resources[0]);
    parameters.priority = 0;
    parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6C78);
    parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6C80);
    parameters.affine_mode = 0;
    parameters.mosaic = 1;
    if (core->resources[0].flags.bits.group_changed < 0)
    {
        QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
            group.tiles.GetData(), GetIntroSceneTileIndex(core->state_handle_6C78), 0,
            group.tiles.GetByteCount());
    }
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
    SubmitIntroSceneSprite(core, parameters.x, parameters.y, 1);

    group = core->resources[1].handle.GetGroupData();
    parameters.x = (GetIntroScenePixelX(core->resources[1]));
    parameters.y = GetIntroScenePixelY(core->resources[1]);
    parameters.priority = 0;
    parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6CB0);
    parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6CB8);
    parameters.mosaic = 1;
    if (core->resources[1].flags.bits.group_changed < 0)
    {
        QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
            group.tiles.GetData(), GetIntroSceneTileIndex(core->state_handle_6CB0), 0,
            group.tiles.GetByteCount());
    }
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
    SubmitIntroSceneSprite(core, parameters.x, parameters.y, 0);

    if (core->unk_6C6C != 0)
    {

        group = core->resources[5].handle.GetGroupData();
        parameters.x = (GetIntroScenePixelX(core->resources[5]));
        parameters.y = GetIntroScenePixelY(core->resources[5]);
        parameters.priority = 0;
        parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6CC0);
        parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6CC8);
        parameters.mosaic = 1;
        if (core->resources[5].flags.bits.group_changed < 0)
        {
            QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
                group.tiles.GetData(), GetIntroSceneTileIndex(core->state_handle_6CC0), 0,
                group.tiles.GetByteCount());
        }
        DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
            group.sprites.Data(), group.sprites.Count(), &parameters);
        if (parameters.y == 148)
            SubmitIntroSceneSprite(core, parameters.x, 148, 0);

        parameters.x = GetIntroScenePixelX(core->resources[6]);
        parameters.y = GetIntroScenePixelY(core->resources[6]);
        DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
            group.sprites.Data(), group.sprites.Count(), &parameters);
        if (parameters.y == 148)
            SubmitIntroSceneSprite(core, parameters.x, 148, 0);
    }

    group = core->resources[2].handle.GetGroupData();
    parameters.x = (GetIntroScenePixelX(core->resources[2])) - core->unk_6D30;
    parameters.y = GetIntroScenePixelY(core->resources[2]);
    parameters.priority = 0;
    parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6C88);
    parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6C90);
    parameters.mosaic = 1;
    if (core->resources[2].flags.bits.group_changed < 0)
    {
        QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
            group.tiles.GetData(), GetIntroSceneTileIndex(core->state_handle_6C88), 0,
            group.tiles.GetByteCount());
    }
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
    SubmitIntroSceneSprite(core, parameters.x, parameters.y, 2);

    group = core->resources[3].handle.GetGroupData();
    parameters.x = (GetIntroScenePixelX(core->resources[3]));
    parameters.y = GetIntroScenePixelY(core->resources[3]);
    parameters.priority = 0;
    parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6C98);
    parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6CA0);
    parameters.mosaic = 1;
    if (core->resources[3].flags.bits.group_changed < 0)
    {
        QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
            group.tiles.GetData(), GetIntroSceneTileIndex(core->state_handle_6C98), 0,
            group.tiles.GetByteCount());
    }
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
    SubmitIntroSceneSprite(core, parameters.x, parameters.y, 2);

    group = core->resources[4].handle.GetGroupData();
    parameters.x = (GetIntroScenePixelX(core->resources[4]));
    parameters.y = GetIntroScenePixelY(core->resources[4]);
    parameters.priority = 0;
    parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6CA8);
    parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6CC8);
    parameters.mosaic = 1;
    if (core->resources[4].flags.bits.group_changed < 0)
    {
        QueueObjTileTransfer(GetHardwareDmaQueue(&core->state),
            group.tiles.GetData(), GetIntroSceneTileIndex(core->state_handle_6CA8), 0,
            group.tiles.GetByteCount());
    }
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
    SubmitIntroSceneSprite(core, parameters.x, parameters.y, 2);
}

void SubmitIntroSceneSprite(IntroSceneCore * core, int x, int y, int type)
{
    IntroSceneSpriteParameters parameters;
    switch (type)
    {
    case 0:
        ResolveIndexedResourceHandle(&core->resources[7].handle, 0x91A);
        parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6CD0);
        break;
    case 1:
        ResolveIndexedResourceHandle(&core->resources[7].handle, 0x91B);
        parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6CD8);
        break;
    case 2:
        ResolveIndexedResourceHandle(&core->resources[7].handle, 0x91C);
        parameters.tile_offset = GetIntroSceneTileIndex(core->state_handle_6CE0);
        break;
    }

    IndexedResourceGroupResult & group = parameters.group;
    IndexedResourceHandle const & handle = core->resources[7].handle;
    group = handle.GetGroupData();
    parameters.x = x;
    parameters.y = y;
    parameters.priority = 0;
    parameters.palette_offset = GetIntroScenePaletteIndex(core->pool_handle_6CE8);
    parameters.mosaic = 1;
    DrawIndexedResourceSprites(GetHardwareSpriteBuffer(&core->state),
        group.sprites.Data(), group.sprites.Count(), &parameters);
}

GameIntroScene::GameIntroScene()
{
    core = ConstructIntroSceneCore(::operator new(sizeof(IntroSceneCore)));
}

GameIntroScene::~GameIntroScene()
{
    delete core;
}

SceneTransitionOwner GameIntroScene::Run()
{
    return RunIntroSceneCore(core);
}
