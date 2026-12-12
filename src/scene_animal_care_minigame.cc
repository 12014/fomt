#include "prelude.h"
#include "hardware_input.hh"
struct HarvestSpriteAnimalCareCore;
extern "C" void DrawAnimalCareMinigameFrame(HarvestSpriteAnimalCareCore *);
extern "C" void UpdateAnimalCareChickenStates(HarvestSpriteAnimalCareCore *);
extern "C" void AdvanceAnimalCareSlotCounters(HarvestSpriteAnimalCareCore *);
#include "scene_minigames.hh"
#include "obj_palette_collection.hh"
#include "prelude.h"
#include "fomt_constants.hh"
#include "scene_animal_care_minigame.hh"
// The UI scene allocates its concrete minigame core.
#include <new>
#include "hardware_display_state.hh"
#include "gbaio.h"
#include "compression.hh"
#include "decimal_text.hh"
#include "hardware_dma_queue.hh"
#include "hardware_dma.hh"
#include "hardware_display_state.hh"

extern "C" void DrawAnimalCareMinigameFrame(HarvestSpriteAnimalCareCore *);

// Native implementations in physical ROM order. The owning class layout is
// partially recovered; the individual methods still retain their instructions.
extern u8 const gMinigameStartBannerArchive[];
extern u8 const gMinigamePauseBannerArchive[];
extern u8 const gMinigameGoldenSwirlArchive[];
extern u8 const gActorIndexedResourceArchive[];
extern u8 const gAnimalCareFeedSpriteArchive[];
extern u8 const gCharacterEmotionBubbleArchive[];
extern u8 const gMinigameClearBannerArchive[];
extern u8 const gMinigameMissBannerArchive[];
extern HarvestSpriteInstructionPortraitOrder const gAnimalCareInstructionPortraitOrder;

asm_unified(
    ".text\n"
    ".include \"asm/macro.inc\"\n"
    ".include \"asm/gba.inc\"\n"
);

HarvestSpriteAnimalCareCore::HarvestSpriteAnimalCareCore(HarvestSpriteAnimalCareSetup const & setup)
    : HardwareContext(),
      ui_state(new UiStateOwner(0, 24, 0, 0, ObjTileCollection(), ObjPaletteCollection())),
      start_banner_archive(new IndexedResourceArchive(gMinigameStartBannerArchive)),
      pause_banner_archive(new IndexedResourceArchive(gMinigamePauseBannerArchive)),
      golden_swirl_archive(new IndexedResourceArchive(gMinigameGoldenSwirlArchive)),
      actor_archive(new IndexedResourceArchive(gActorIndexedResourceArchive)),
      feed_archive(new IndexedResourceArchive(gAnimalCareFeedSpriteArchive)),
      emotion_bubble_archive(new IndexedResourceArchive(gCharacterEmotionBubbleArchive)),
      clear_banner_archive(new IndexedResourceArchive(gMinigameClearBannerArchive)),
      miss_banner_archive(new IndexedResourceArchive(gMinigameMissBannerArchive)),
      blend(new HardwareBlendObject(GetHardwareDisplayState(&this->state))),
      sprite_460_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_488_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_4B0_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_4D8_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_500_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_528_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_7BC_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      sprite_7E4_group(nullptr, 0, nullptr, 0, nullptr, 0, nullptr, 0),
      music_player_0(0),
      music_player_1(1),
      music_player_2(2),
      music_player_3(3),
      music_player_4(4),
      score(0),
      sprite_variant(setup.sprite_variant),
      experience(setup.experience)
{
}


bool HarvestSpriteAnimalCareCore::Succeeded()
{
    return succeeded;
}

extern "C" void LoadAnimalCareMinigameGraphics(HarvestSpriteAnimalCareCore * core);
extern "C" void InitializeAnimalCareMinigameDisplay(HarvestSpriteAnimalCareCore * core);
extern "C" void ShowAnimalCareMinigameTargetScore(HarvestSpriteAnimalCareCore * core);
extern "C" void RunAnimalCareMinigameRound(HarvestSpriteAnimalCareCore * core);
extern "C" void ShowAnimalCareMinigameResults(HarvestSpriteAnimalCareCore * core);
extern "C" void func_080AE6C0(HardwareContext * context);

SceneTransitionOwner HarvestSpriteAnimalCareCore::Run()
{
    func_080AE6C0(this);
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareDisplayRegisterValue control(BLDCNT_TGT1_ALL);
    display->SetBlendControl(control);
    blend.object->Begin(0x889, 1, 1);
    GetHardwareCommandList(&this->state)->Append(blend.object);
    ConfigureDifficulty();
    ResetState();
    LoadAnimalCareMinigameGraphics(this);
    InitializeAnimalCareMinigameDisplay(this);
    music_player_0.Start(AUDIO_BGM_HARVEST_SPRITE_MINIGAME);
    while (phase != 5) {
        UpdateHardwareFrame(this);
        switch (phase) {
        case 0:
            RunInstructions();
            break;
        case 1:
            ShowAnimalCareMinigameTargetScore(this);
            break;
        case 2:
            WaitForStart();
            break;
        case 3:
            RunAnimalCareMinigameRound(this);
            break;
        case 4:
            ShowAnimalCareMinigameResults(this);
            break;
        }
    }
    if (!blend.object->IsLinked()) {
        {
            HardwareBlendObject & fade = *blend.object;
            i16 step = 0x889;
            fade.blend.End(step, 1, 1);
        }
        GetHardwareCommandList(&this->state)->Append(blend.object);
    }
    while (blend.IsQueued()) {
        GameSceneTalkWindowOwner const & window_owner = ui_state;
        HardwareMusicPlayerSlot & music = music_player_1;
        UpdateHardwareFrame(this);
        UiStateOwner * window = window_owner.Get();
        HardwareInputState * input = &GetHardwareCoreState(&this->state)->input;
        HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&this->state);
        HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
        HardwareLinkedList * commands = GetHardwareCommandList(&this->state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&this->state);
        window->Update(input, sprites, display, commands, interrupts, &music);
        DrawAnimalCareMinigameFrame(this);
    }
    return SceneTransitionOwner();
}

extern "C" void func_080AE6C0(struct HardwareContext * context)
{
    EnableHardwareForcedBlank(context);
}

EC void ResetAnimalCareMinigameTiles(HarvestSpriteAnimalCareCore * core)
{
    core->tiles.timer.Reset(3);
    core->tiles.unk_08.Reset(6);
    core->tiles.unk_18.Reset(5);
    core->tiles.unk_20.Reset(2);
    core->tiles.unk_28.Reset(4);
    core->tiles.unk_30.Reset(5);
    core->tiles.unk_38.Reset(5);
    core->tiles.unk_40.Reset(5);
    core->tiles.unk_48.Reset(6);
    core->tiles.unk_50.Reset(6);
}


extern "C" void LoadAnimalCareMinigameGraphics(HarvestSpriteAnimalCareCore * core)
{
    FillHardwareDma3(0, &BG_CHAR_BLOCKS[1][BG_CHAR_SIZE - TILE_SIZE_4BPP], TILE_SIZE_4BPP);
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[30], BG_SCREEN_SIZE);
    FillHardwareDma3(0xFFFFFFFF, BG_SCREEN_BLOCKS[31], BG_SCREEN_SIZE);
    Unpack(gUiResourcePageMap0, BG_SCREEN_BLOCKS[31]);
    Unpack(gUiResourcePageMap1, BG_SCREEN_BLOCKS[30]);
    Unpack(gUiResourcePageTiles, BG_CHAR_BLOCKS[0]);
    CopyHardwareDma3(gUiResourcePagePalette, BG_PLTT_BANKS[0], BG_PLTT_SIZE);
    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31));
}

asm_unified(
    "thumb_func_start InitializeAnimalCareMinigameDisplay\n"
    "InitializeAnimalCareMinigameDisplay:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, sb\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
#if defined(REGION_JP)
    "sub sp, #0xe0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "sub sp, #0xdc\n"
#endif
    "mov sb, r0\n"
    "ldr r0, .Lanimal_care_06_0124\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lanimal_care_06_0128\n"
    "movs r2, #0x20\n"
    "bl CopyHardwareDma3\n"
    "mov r0, sb\n"
    "bl ResetAnimalCareMinigameTiles\n"
    "ldr r1, .Lanimal_care_06_012c\n"
    "ldr r0, .Lanimal_care_06_0130\n"
    "ldrh r0, [r0]\n"
    "strh r0, [r1]\n"
    "adds r1, #2\n"
    "ldr r0, .Lanimal_care_06_0134\n"
    "ldrh r0, [r0]\n"
    "strh r0, [r1]\n"
    "adds r1, #2\n"
    "movs r0, #0x1f\n"
    "strh r0, [r1]\n"
    "adds r1, #2\n"
    "ldr r2, .Lanimal_care_06_0138\n"
    "adds r0, r2, #0\n"
    "strh r0, [r1]\n"
    "movs r1, #0x88\n"
    "lsls r1, r1, #3\n"
    "add r1, sb\n"
    "movs r0, #0\n"
    "movs r2, #8\n"
    "bl FillHardwareDma3\n"
    "ldr r0, .Lanimal_care_06_013c\n"
    "add r0, sb\n"
    "ldrb r0, [r0]\n"
    "add r1, sp, #0x10\n"
    "movs r2, #0\n"
#if defined(REGION_JP)
    "bl FormatFullWidthDecimal\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bl FormatSignedDecimal\n"
#endif
    "ldr r1, .Lanimal_care_06_0140\n"
    "movs r3, #0xf8\n"
    "lsls r3, r3, #2\n"
    "adds r0, r3, #0\n"
    "strh r0, [r1]\n"
    "adds r1, #2\n"
    "ldr r4, .Lanimal_care_06_0144\n"
    "adds r0, r4, #0\n"
    "strh r0, [r1]\n"
    "adds r1, #2\n"
    "ldr r5, .Lanimal_care_06_0148\n"
    "adds r0, r5, #0\n"
    "strh r0, [r1]\n"
    "adds r1, #2\n"
    "ldr r6, .Lanimal_care_06_014c\n"
    "adds r0, r6, #0\n"
    "strh r0, [r1]\n"
    "adds r1, #2\n"
    "ldr r7, .Lanimal_care_06_0150\n"
    "adds r0, r7, #0\n"
    "strh r0, [r1]\n"
#if defined(REGION_JP)
    "add r0, sp, #0x70\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x6c\n"
#endif
    "movs r5, #4\n"
    "movs r6, #2\n"
    "movs r1, #0\n"
    "mov r8, r1\n"
    "strh r5, [r0]\n"
    "strh r6, [r0, #2]\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x70]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0x6c]\n"
#endif
    "mov r4, sb\n"
    "adds r4, #0xc\n"
    "adds r1, r4, #0\n"
    "movs r2, #0\n"
    "bl Clear2DGfxBuffer\n"
    "movs r2, #1\n"
    "mov sl, r2\n"
#if defined(REGION_JP)
    "add r0, sp, #0x74\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x70\n"
#endif
    "strh r5, [r0]\n"
    "strh r6, [r0, #2]\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x74]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0x70]\n"
#endif
    "add r3, sp, #0x10\n"
    "str r3, [sp]\n"
    "mov r5, r8\n"
    "str r5, [sp, #4]\n"
    "str r2, [sp, #8]\n"
    "adds r1, r4, #0\n"
    "movs r2, #0\n"
    "movs r3, #0\n"
    "bl DrawStringTo2DGfxBufferExt\n"
    "mov r0, sb\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "ldr r0, .Lanimal_care_06_0154\n"
    "add r0, sb\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "lsls r2, r2, #5\n"
    "ldr r6, .Lanimal_care_06_0158\n"
    "adds r2, r2, r6\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "adds r1, r4, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r7, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r7, sp, #0x14\n"
#endif
    "mov r8, r7\n"
    "ldr r1, [r5, #4]\n"
    "ldr r0, [r5, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_06_015c\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_06_0102\n"
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x14\n"
#endif
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0102:\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r5, #4]\n"
    "mov r5, sp\n"
#if defined(REGION_JP)
    "adds r5, #0x80\n"
    "str r5, [sp, #0xc4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r5, #0x7c\n"
    "str r5, [sp, #0xc0]\n"
#endif
    "mov r6, sp\n"
#if defined(REGION_JP)
    "adds r6, #0x28\n"
    "str r6, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r6, #0x24\n"
    "str r6, [sp, #0xb4]\n"
#endif
    "mov r7, sp\n"
#if defined(REGION_JP)
    "adds r7, #0x48\n"
    "str r7, [sp, #0xbc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r7, #0x44\n"
    "str r7, [sp, #0xb8]\n"
#endif
    "mov r0, sp\n"
#if defined(REGION_JP)
    "adds r0, #0x4c\n"
    "str r0, [sp, #0xc0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r0, #0x48\n"
    "str r0, [sp, #0xbc]\n"
#endif
    "b .Lanimal_care_06_023a\n"
    ".align 2, 0\n"
    ".Lanimal_care_06_0124: .word gUiSharedPalette\n"
    ".Lanimal_care_06_0128: .word OBJ_PLTT + 14 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_06_012c: .word OBJ_PLTT + 2 * PLTT_SIZE_4BPP + 5 * 2\n"
    ".Lanimal_care_06_0130: .word OBJ_PLTT + 14 * PLTT_SIZE_4BPP + 2\n"
    ".Lanimal_care_06_0134: .word OBJ_PLTT + 14 * PLTT_SIZE_4BPP + 2 * 2\n"
    ".Lanimal_care_06_0138: .word 0x675e\n"
    ".Lanimal_care_06_013c: .word 0x90b\n"
    ".Lanimal_care_06_0140: .word OBJ_PLTT + 2 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_06_0144: .word 0x303\n"
    ".Lanimal_care_06_0148: .word 0x4f15\n"
    ".Lanimal_care_06_014c: .word 0x7fff\n"
    ".Lanimal_care_06_0150: .word 0x52f8\n"
    ".Lanimal_care_06_0154: .word 0x888\n"
    ".Lanimal_care_06_0158: .word OBJ_VRAM0\n"
    ".Lanimal_care_06_015c:\n"
#if defined(REGION_JP)
    "str r1, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r1, [sp, #0xd4]\n"
#endif
    "mov r1, sl\n"
#if defined(REGION_JP)
    "str r1, [sp, #0x7c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r1, [sp, #0x78]\n"
#endif
    "ldr r0, [r5]\n"
#if defined(REGION_JP)
    "ldr r2, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r2, [sp, #0xd4]\n"
#endif
    "subs r0, r2, r0\n"
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "str r4, [sp, #0x78]\n"
    "add r1, sp, #0x7c\n"
    "add r0, sp, #0x78\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r4, [sp, #0x74]\n"
    "add r1, sp, #0x78\n"
    "add r0, sp, #0x74\n"
#endif
    "cmp r4, #1\n"
    "bhs .Lanimal_care_06_0176\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_06_0176:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_0194\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sl, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_06_0198\n"
    "mov r0, sl\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_06_0198\n"
    ".Lanimal_care_06_0194:\n"
    "movs r0, #0\n"
    "mov sl, r0\n"
    ".Lanimal_care_06_0198:\n"
    "adds r6, r0, #0\n"
#if defined(REGION_JP)
    "str r6, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r6, [sp, #0xd8]\n"
#endif
    "ldr r2, [r5]\n"
    "adds r3, r6, #0\n"
    "mov r4, sp\n"
#if defined(REGION_JP)
    "adds r4, #0x80\n"
    "str r4, [sp, #0xc4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r4, #0x7c\n"
    "str r4, [sp, #0xc0]\n"
#endif
    "mov r6, sp\n"
#if defined(REGION_JP)
    "adds r6, #0x28\n"
    "str r6, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r6, #0x24\n"
    "str r6, [sp, #0xb4]\n"
#endif
    "mov r7, sp\n"
#if defined(REGION_JP)
    "adds r7, #0x48\n"
    "str r7, [sp, #0xbc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r7, #0x44\n"
    "str r7, [sp, #0xb8]\n"
#endif
    "mov r0, sp\n"
#if defined(REGION_JP)
    "adds r0, #0x4c\n"
    "str r0, [sp, #0xc0]\n"
    "ldr r1, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r0, #0x48\n"
    "str r0, [sp, #0xbc]\n"
    "ldr r1, [sp, #0xd4]\n"
#endif
    "cmp r2, r1\n"
    "beq .Lanimal_care_06_01d8\n"
    ".Lanimal_care_06_01be:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_01ce\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r6, r7}\n"
    "stm r0!, {r4, r6, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_01ce:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd4]\n"
#endif
    "cmp r2, r0\n"
    "bne .Lanimal_care_06_01be\n"
    ".Lanimal_care_06_01d8:\n"
    "adds r6, r3, #0\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x7c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0x78]\n"
#endif
    "cmp r0, #1\n"
    "bne .Lanimal_care_06_01f4\n"
    "cmp r6, #0\n"
    "beq .Lanimal_care_06_01f0\n"
    "adds r0, r6, #0\n"
    "mov r1, r8\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_01f0:\n"
    "adds r6, #0x10\n"
    "b .Lanimal_care_06_0216\n"
    ".Lanimal_care_06_01f4:\n"
    "adds r3, r0, #0\n"
    "adds r2, r6, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_0214\n"
    ".Lanimal_care_06_01fc:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_06_020c\n"
    "adds r0, r2, #0\n"
    "mov r1, r8\n"
    "ldm r1!, {r4, r6, r7}\n"
    "stm r0!, {r4, r6, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_020c:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_06_01fc\n"
    ".Lanimal_care_06_0214:\n"
    "adds r6, r2, #0\n"
    ".Lanimal_care_06_0216:\n"
    "ldr r2, [r5, #4]\n"
    "ldr r0, [r5]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_06_0226\n"
    ".Lanimal_care_06_0220:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_06_0220\n"
    ".Lanimal_care_06_0226:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_022e\n"
    "bl free\n"
    ".Lanimal_care_06_022e:\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd8]\n"
#endif
    "add r0, sl\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd8]\n"
#endif
    "str r7, [r5]\n"
    "str r6, [r5, #4]\n"
    "str r0, [r5, #0xc]\n"
    ".Lanimal_care_06_023a:\n"
    "movs r4, #0x88\n"
    "lsls r4, r4, #3\n"
    "add r4, sb\n"
    "ldr r0, .Lanimal_care_06_037c\n"
    "add r0, sb\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "adds r3, r0, #0\n"
    "movs r0, #2\n"
    "str r0, [sp]\n"
    "movs r5, #0\n"
    "str r5, [sp, #4]\n"
    "str r0, [sp, #8]\n"
    "movs r0, #1\n"
    "mov r8, r0\n"
    "str r0, [sp, #0xc]\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xc4]\n"
    "movs r1, #0xc8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xc0]\n"
    "movs r1, #0xd0\n"
#endif
    "movs r2, #8\n"
    "bl InitializeMosaicSpriteOam\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x80]\n"
    "ldr r1, [sp, #0x84]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0x7c]\n"
    "ldr r1, [sp, #0x80]\n"
#endif
    "str r0, [r4]\n"
    "str r1, [r4, #4]\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r1, .Lanimal_care_06_0380\n"
    "add r1, sb\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "movs r7, #0x96\n"
    "lsls r7, r7, #3\n"
    "add r7, sb\n"
    "ldr r0, [r7]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_0296\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_0296:\n"
    "str r4, [r7]\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r0, #0\n"
    "strh r5, [r4]\n"
    "strh r5, [r4, #2]\n"
    "strh r5, [r4, #4]\n"
    "strh r5, [r4, #6]\n"
    "strh r5, [r4, #8]\n"
    "str r5, [r4, #0xc]\n"
    "strb r0, [r4, #0x10]\n"
    "strb r0, [r4, #0x11]\n"
    "str r5, [r4, #0x14]\n"
    "strb r0, [r4, #0x18]\n"
    "ldr r6, .Lanimal_care_06_0384\n"
    "add r6, sb\n"
    "ldr r0, [r6]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_02c4\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_02c4:\n"
    "str r4, [r6]\n"
    "ldr r0, [r7]\n"
    "movs r1, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r0, [r6]\n"
    "movs r1, #0x40\n"
    "strh r1, [r0]\n"
    "ldr r0, [r6]\n"
    "strh r1, [r0, #2]\n"
    "ldr r4, [r6]\n"
    "movs r5, #0x89\n"
    "lsls r5, r5, #4\n"
    "add r5, sb\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "strh r0, [r4, #6]\n"
    "ldr r1, [r6]\n"
    "movs r0, #3\n"
    "strh r0, [r1, #4]\n"
    "movs r4, #0x97\n"
    "lsls r4, r4, #3\n"
    "add r4, sb\n"
    "ldr r0, [r7]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
#if defined(REGION_JP)
    "add r0, sp, #0x28\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x24\n"
#endif
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xb4]\n"
#endif
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xb8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xb4]\n"
#endif
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r1, r6, r7}\n"
    "stm r4!, {r1, r6, r7}\n"
    "ldm r0!, {r2, r3}\n"
    "stm r4!, {r2, r3}\n"
    "mov r0, sb\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "movs r4, #0x98\n"
    "lsls r4, r4, #3\n"
    "add r4, sb\n"
    "ldr r7, [r4]\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "ldr r0, [r4]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_034a\n"
    "ldrh r3, [r4, #4]\n"
    ".Lanimal_care_06_034a:\n"
    "lsls r2, r2, #5\n"
    "ldr r4, .Lanimal_care_06_0388\n"
    "adds r2, r2, r4\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r5, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r5, sp, #0x14\n"
#endif
    "mov sl, r5\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_06_038c\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_06_0374\n"
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x14\n"
#endif
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0374:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_06_0452\n"
    ".align 2, 0\n"
    ".Lanimal_care_06_037c: .word 0x888\n"
    ".Lanimal_care_06_0380: .word 0x41c\n"
    ".Lanimal_care_06_0384: .word 0x4b4\n"
    ".Lanimal_care_06_0388: .word OBJ_VRAM0\n"
    ".Lanimal_care_06_038c:\n"
#if defined(REGION_JP)
    "str r1, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r1, [sp, #0xd4]\n"
#endif
    "mov r4, r8\n"
#if defined(REGION_JP)
    "str r4, [sp, #0x8c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r4, [sp, #0x88]\n"
#endif
    "ldr r0, [r6]\n"
    "adds r5, r1, #0\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "str r4, [sp, #0x88]\n"
    "add r1, sp, #0x8c\n"
    "add r0, sp, #0x88\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r4, [sp, #0x84]\n"
    "add r1, sp, #0x88\n"
    "add r0, sp, #0x84\n"
#endif
    "cmp r4, #1\n"
    "bhs .Lanimal_care_06_03a6\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_06_03a6:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_03c4\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_06_03c8\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_06_03c8\n"
    ".Lanimal_care_06_03c4:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_06_03c8:\n"
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xd8]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd4]\n"
#endif
    "cmp r2, r7\n"
    "beq .Lanimal_care_06_03f0\n"
    ".Lanimal_care_06_03d6:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_03e6\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_03e6:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd4]\n"
#endif
    "cmp r2, r0\n"
    "bne .Lanimal_care_06_03d6\n"
    ".Lanimal_care_06_03f0:\n"
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0x8c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0x88]\n"
#endif
    "cmp r0, #1\n"
    "bne .Lanimal_care_06_040c\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_06_0408\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0408:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_06_042e\n"
    ".Lanimal_care_06_040c:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_042c\n"
    ".Lanimal_care_06_0414:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_06_0424\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0424:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_06_0414\n"
    ".Lanimal_care_06_042c:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_06_042e:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_06_043e\n"
    ".Lanimal_care_06_0438:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_06_0438\n"
    ".Lanimal_care_06_043e:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_0446\n"
    "bl free\n"
    ".Lanimal_care_06_0446:\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd8]\n"
#endif
    "add r0, r8\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd8]\n"
#endif
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_06_0452:\n"
    "mov r0, sb\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "movs r2, #0x99\n"
    "lsls r2, r2, #3\n"
    "add r2, sb\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_06_046c\n"
    "ldrh r3, [r2, #4]\n"
    ".Lanimal_care_06_046c:\n"
    "adds r6, r4, #0\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "ldr r2, .Lanimal_care_06_049c\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "mov sl, r0\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_06_04a0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_06_0492\n"
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x14\n"
#endif
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0492:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_06_0568\n"
    ".align 2, 0\n"
    ".Lanimal_care_06_049c: .word OBJ_PLTT + 3 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_06_04a0:\n"
#if defined(REGION_JP)
    "str r1, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r1, [sp, #0xd4]\n"
#endif
    "movs r0, #1\n"
#if defined(REGION_JP)
    "add r1, sp, #0x94\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x90\n"
#endif
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
#if defined(REGION_JP)
    "ldr r5, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r5, [sp, #0xd4]\n"
#endif
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "add r0, sp, #0x90\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r4, [sp, #0x8c]\n"
    "ldr r0, [r1]\n"
    "add r2, sp, #0x8c\n"
    "cmp r4, r0\n"
#endif
    "bhs .Lanimal_care_06_04bc\n"
#if defined(REGION_JP)
    "adds r0, r1, #0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r2, r1, #0\n"
#endif
    ".Lanimal_care_06_04bc:\n"
#if defined(REGION_JP)
    "ldr r0, [r0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [r2]\n"
#endif
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_04da\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_06_04de\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_06_04de\n"
    ".Lanimal_care_06_04da:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_06_04de:\n"
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xd8]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd4]\n"
#endif
    "cmp r2, r7\n"
    "beq .Lanimal_care_06_0506\n"
    ".Lanimal_care_06_04ec:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_04fc\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_04fc:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd4]\n"
#endif
    "cmp r2, r0\n"
    "bne .Lanimal_care_06_04ec\n"
    ".Lanimal_care_06_0506:\n"
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0x94]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0x90]\n"
#endif
    "cmp r1, #1\n"
    "bne .Lanimal_care_06_0522\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_06_051e\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_051e:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_06_0544\n"
    ".Lanimal_care_06_0522:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_0542\n"
    ".Lanimal_care_06_052a:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_06_053a\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_053a:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_06_052a\n"
    ".Lanimal_care_06_0542:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_06_0544:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_06_0554\n"
    ".Lanimal_care_06_054e:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_06_054e\n"
    ".Lanimal_care_06_0554:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_055c\n"
    "bl free\n"
    ".Lanimal_care_06_055c:\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd8]\n"
#endif
    "add r0, r8\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd8]\n"
#endif
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_06_0568:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r1, .Lanimal_care_06_0688\n"
    "add r1, sb\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "movs r7, #0x9b\n"
    "lsls r7, r7, #3\n"
    "add r7, sb\n"
    "ldr r0, [r7]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_0590\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_0590:\n"
    "str r4, [r7]\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r0, #0\n"
    "movs r5, #0\n"
    "strh r5, [r4]\n"
    "strh r5, [r4, #2]\n"
    "strh r5, [r4, #4]\n"
    "strh r5, [r4, #6]\n"
    "strh r5, [r4, #8]\n"
    "str r5, [r4, #0xc]\n"
    "strb r0, [r4, #0x10]\n"
    "strb r0, [r4, #0x11]\n"
    "str r5, [r4, #0x14]\n"
    "strb r0, [r4, #0x18]\n"
    "ldr r6, .Lanimal_care_06_068c\n"
    "add r6, sb\n"
    "ldr r0, [r6]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_05c0\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_05c0:\n"
    "str r4, [r6]\n"
    "ldr r0, [r7]\n"
    "movs r1, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r1, [r6]\n"
    "movs r0, #0xc0\n"
    "strh r0, [r1]\n"
    "ldr r0, [r6]\n"
    "strh r5, [r0, #2]\n"
    "ldr r4, [r6]\n"
    "movs r5, #0x8a\n"
    "lsls r5, r5, #4\n"
    "add r5, sb\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "strh r0, [r4, #6]\n"
    "ldr r1, [r6]\n"
    "movs r0, #4\n"
    "strh r0, [r1, #4]\n"
    "ldr r0, [r6]\n"
    "movs r1, #1\n"
    "movs r2, #1\n"
    "mov r8, r2\n"
    "mov r3, r8\n"
    "strh r3, [r0, #8]\n"
    "ldr r0, [r6]\n"
    "strb r1, [r0, #0x18]\n"
    "movs r4, #0x9c\n"
    "lsls r4, r4, #3\n"
    "add r4, sb\n"
    "ldr r0, [r7]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "ldm r0!, {r1, r6, r7}\n"
    "stm r4!, {r1, r6, r7}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r4!, {r2, r3, r6}\n"
    "ldm r0!, {r1, r7}\n"
    "stm r4!, {r1, r7}\n"
    "mov r0, sb\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "movs r4, #0x9d\n"
    "lsls r4, r4, #3\n"
    "add r4, sb\n"
    "ldr r7, [r4]\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "ldr r0, [r4]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_0656\n"
    "ldrh r3, [r4, #4]\n"
    ".Lanimal_care_06_0656:\n"
    "lsls r2, r2, #5\n"
    "ldr r4, .Lanimal_care_06_0690\n"
    "adds r2, r2, r4\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r5, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r5, sp, #0x14\n"
#endif
    "mov sl, r5\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_06_0694\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_06_0680\n"
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x14\n"
#endif
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0680:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_06_075c\n"
    ".align 2, 0\n"
    ".Lanimal_care_06_0688: .word 0x424\n"
    ".Lanimal_care_06_068c: .word 0x4dc\n"
    ".Lanimal_care_06_0690: .word OBJ_VRAM0\n"
    ".Lanimal_care_06_0694:\n"
#if defined(REGION_JP)
    "str r1, [sp, #0xd8]\n"
    "add r1, sp, #0x9c\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r1, [sp, #0xd4]\n"
    "add r1, sp, #0x98\n"
#endif
    "mov r4, r8\n"
    "str r4, [r1]\n"
    "ldr r0, [r6]\n"
#if defined(REGION_JP)
    "ldr r5, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r5, [sp, #0xd4]\n"
#endif
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "add r0, sp, #0x98\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x94\n"
#endif
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_06_06b0\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_06_06b0:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_06ce\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_06_06d2\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_06_06d2\n"
    ".Lanimal_care_06_06ce:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_06_06d2:\n"
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xd8]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd4]\n"
#endif
    "cmp r2, r7\n"
    "beq .Lanimal_care_06_06fa\n"
    ".Lanimal_care_06_06e0:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_06f0\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_06f0:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd4]\n"
#endif
    "cmp r2, r0\n"
    "bne .Lanimal_care_06_06e0\n"
    ".Lanimal_care_06_06fa:\n"
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0x9c]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0x98]\n"
#endif
    "cmp r1, #1\n"
    "bne .Lanimal_care_06_0716\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_06_0712\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0712:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_06_0738\n"
    ".Lanimal_care_06_0716:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_0736\n"
    ".Lanimal_care_06_071e:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_06_072e\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_072e:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_06_071e\n"
    ".Lanimal_care_06_0736:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_06_0738:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_06_0748\n"
    ".Lanimal_care_06_0742:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_06_0742\n"
    ".Lanimal_care_06_0748:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_0750\n"
    "bl free\n"
    ".Lanimal_care_06_0750:\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd8]\n"
#endif
    "add r0, r8\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd8]\n"
#endif
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_06_075c:\n"
    "mov r0, sb\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "movs r2, #0x9e\n"
    "lsls r2, r2, #3\n"
    "add r2, sb\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_06_0776\n"
    "ldrh r3, [r2, #4]\n"
    ".Lanimal_care_06_0776:\n"
    "adds r6, r4, #0\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "ldr r2, .Lanimal_care_06_07a4\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "mov sl, r0\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_06_07a8\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_06_079c\n"
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x14\n"
#endif
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_079c:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_06_0870\n"
    ".align 2, 0\n"
    ".Lanimal_care_06_07a4: .word OBJ_PLTT + 4 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_06_07a8:\n"
#if defined(REGION_JP)
    "str r1, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r1, [sp, #0xd4]\n"
#endif
    "movs r0, #1\n"
#if defined(REGION_JP)
    "add r1, sp, #0xa4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0xa0\n"
#endif
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
#if defined(REGION_JP)
    "ldr r5, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r5, [sp, #0xd4]\n"
#endif
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "add r0, sp, #0xa0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x9c\n"
#endif
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_06_07c4\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_06_07c4:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_07e2\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_06_07e6\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_06_07e6\n"
    ".Lanimal_care_06_07e2:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_06_07e6:\n"
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xd8]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd4]\n"
#endif
    "cmp r2, r7\n"
    "beq .Lanimal_care_06_080e\n"
    ".Lanimal_care_06_07f4:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_0804\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0804:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd4]\n"
#endif
    "cmp r2, r0\n"
    "bne .Lanimal_care_06_07f4\n"
    ".Lanimal_care_06_080e:\n"
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xa4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0xa0]\n"
#endif
    "cmp r1, #1\n"
    "bne .Lanimal_care_06_082a\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_06_0826\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0826:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_06_084c\n"
    ".Lanimal_care_06_082a:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_084a\n"
    ".Lanimal_care_06_0832:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_06_0842\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0842:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_06_0832\n"
    ".Lanimal_care_06_084a:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_06_084c:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_06_085c\n"
    ".Lanimal_care_06_0856:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_06_0856\n"
    ".Lanimal_care_06_085c:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_0864\n"
    "bl free\n"
    ".Lanimal_care_06_0864:\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd8]\n"
#endif
    "add r0, r8\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd8]\n"
#endif
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_06_0870:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "movs r1, #0x85\n"
    "lsls r1, r1, #3\n"
    "add r1, sb\n"
    "mov r8, r1\n"
    "ldr r1, [r1]\n"
    "movs r7, #0x80\n"
    "lsls r7, r7, #1\n"
    "movs r2, #0\n"
    "adds r3, r7, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "movs r6, #0xa0\n"
    "lsls r6, r6, #3\n"
    "add r6, sb\n"
    "ldr r0, [r6]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_089e\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_089e:\n"
    "str r4, [r6]\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r1, #0\n"
    "movs r0, #0\n"
    "strh r0, [r4]\n"
    "strh r0, [r4, #2]\n"
    "strh r0, [r4, #4]\n"
    "strh r0, [r4, #6]\n"
    "strh r0, [r4, #8]\n"
    "str r0, [r4, #0xc]\n"
    "strb r1, [r4, #0x10]\n"
    "strb r1, [r4, #0x11]\n"
    "str r0, [r4, #0x14]\n"
    "strb r1, [r4, #0x18]\n"
    "ldr r5, .Lanimal_care_06_09c4\n"
    "add r5, sb\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_08ce\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_08ce:\n"
    "str r4, [r5]\n"
    "ldr r0, [r6]\n"
    "strh r7, [r0, #0x10]\n"
    "ldr r1, [r5]\n"
    "movs r0, #0x8e\n"
    "lsls r0, r0, #4\n"
    "add r0, sb\n"
    "ldrb r0, [r0]\n"
    "strh r0, [r1]\n"
    "ldr r1, [r5]\n"
    "movs r0, #0x40\n"
    "strh r0, [r1, #2]\n"
    "ldr r4, [r5]\n"
    "movs r0, #0x8b\n"
    "lsls r0, r0, #4\n"
    "add r0, sb\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "strh r0, [r4, #6]\n"
    "ldr r1, [r5]\n"
    "movs r0, #5\n"
    "strh r0, [r1, #4]\n"
    "ldr r0, [r5]\n"
    "movs r1, #1\n"
    "strh r1, [r0, #8]\n"
    "ldr r0, [r5]\n"
    "strb r1, [r0, #0x18]\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "mov r2, r8\n"
    "ldr r1, [r2]\n"
    "movs r2, #0\n"
    "adds r3, r7, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "movs r5, #0xa5\n"
    "lsls r5, r5, #3\n"
    "add r5, sb\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_092a\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_092a:\n"
    "str r4, [r5]\n"
    "ldr r1, .Lanimal_care_06_09c8\n"
    "adds r0, r4, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "movs r4, #0xa6\n"
    "lsls r4, r4, #3\n"
    "add r4, sb\n"
    "ldr r0, [r5]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "ldm r0!, {r3, r5, r6}\n"
    "stm r4!, {r3, r5, r6}\n"
    "ldm r0!, {r1, r2, r7}\n"
    "stm r4!, {r1, r2, r7}\n"
    "ldm r0!, {r3, r5}\n"
    "stm r4!, {r3, r5}\n"
    "mov r0, sb\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "movs r4, #0xa7\n"
    "lsls r4, r4, #3\n"
    "add r4, sb\n"
    "ldr r7, [r4]\n"
    "ldr r0, .Lanimal_care_06_09cc\n"
    "add r0, sb\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "ldr r0, [r4]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_0990\n"
    "ldrh r3, [r4, #4]\n"
    ".Lanimal_care_06_0990:\n"
    "adds r6, r5, #0\n"
    "lsls r2, r2, #5\n"
    "ldr r0, .Lanimal_care_06_09d0\n"
    "adds r2, r2, r0\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r1, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x14\n"
#endif
    "mov sl, r1\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_06_09d4\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_06_09bc\n"
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x14\n"
#endif
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_09bc:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_06_0a98\n"
    ".align 2, 0\n"
    ".Lanimal_care_06_09c4: .word 0x504\n"
    ".Lanimal_care_06_09c8: .word 0x91a\n"
    ".Lanimal_care_06_09cc: .word 0x8a8\n"
    ".Lanimal_care_06_09d0: .word OBJ_VRAM0\n"
    ".Lanimal_care_06_09d4:\n"
#if defined(REGION_JP)
    "str r1, [sp, #0xd8]\n"
    "add r1, sp, #0xac\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r1, [sp, #0xd4]\n"
    "add r1, sp, #0xa8\n"
#endif
    "movs r5, #1\n"
    "str r5, [r1]\n"
    "ldr r0, [r6]\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd4]\n"
#endif
    "subs r0, r7, r0\n"
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "add r0, sp, #0xa8\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0xa4\n"
#endif
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_06_09f0\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_06_09f0:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_0a0e\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_06_0a12\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_06_0a12\n"
    ".Lanimal_care_06_0a0e:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_06_0a12:\n"
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xd8]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "b .Lanimal_care_06_0a30\n"
    ".Lanimal_care_06_0a1c:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_0a2c\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0a2c:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    ".Lanimal_care_06_0a30:\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd4]\n"
#endif
    "cmp r2, r0\n"
    "bne .Lanimal_care_06_0a1c\n"
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xac]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0xa8]\n"
#endif
    "cmp r1, #1\n"
    "bne .Lanimal_care_06_0a52\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_06_0a4e\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0a4e:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_06_0a74\n"
    ".Lanimal_care_06_0a52:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_0a72\n"
    ".Lanimal_care_06_0a5a:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_06_0a6a\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0a6a:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_06_0a5a\n"
    ".Lanimal_care_06_0a72:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_06_0a74:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_06_0a84\n"
    ".Lanimal_care_06_0a7e:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_06_0a7e\n"
    ".Lanimal_care_06_0a84:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_0a8c\n"
    "bl free\n"
    ".Lanimal_care_06_0a8c:\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd8]\n"
#endif
    "add r0, r8\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd8]\n"
#endif
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_06_0a98:\n"
    "mov r0, sb\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "movs r2, #0xa8\n"
    "lsls r2, r2, #3\n"
    "add r2, sb\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_06_0ab2\n"
    "ldrh r3, [r2, #4]\n"
    ".Lanimal_care_06_0ab2:\n"
    "adds r6, r4, #0\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "ldr r2, .Lanimal_care_06_0ae0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
#if defined(REGION_JP)
    "add r0, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0x14\n"
#endif
    "mov sl, r0\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_06_0ae4\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_06_0ad8\n"
    "adds r0, r1, #0\n"
#if defined(REGION_JP)
    "add r1, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x14\n"
#endif
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0ad8:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_06_0bac\n"
    ".align 2, 0\n"
    ".Lanimal_care_06_0ae0: .word OBJ_PLTT + 13 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_06_0ae4:\n"
#if defined(REGION_JP)
    "str r1, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r1, [sp, #0xd4]\n"
#endif
    "movs r0, #1\n"
#if defined(REGION_JP)
    "add r1, sp, #0xb4\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0xb0\n"
#endif
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
#if defined(REGION_JP)
    "ldr r5, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r5, [sp, #0xd4]\n"
#endif
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
#if defined(REGION_JP)
    "add r0, sp, #0xb0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r0, sp, #0xac\n"
#endif
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_06_0b00\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_06_0b00:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_0b1e\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_06_0b22\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_06_0b22\n"
    ".Lanimal_care_06_0b1e:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_06_0b22:\n"
    "adds r5, r0, #0\n"
#if defined(REGION_JP)
    "str r5, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r5, [sp, #0xd8]\n"
#endif
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd4]\n"
#endif
    "cmp r2, r7\n"
    "beq .Lanimal_care_06_0b4a\n"
    ".Lanimal_care_06_0b30:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_0b40\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0b40:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xd8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd4]\n"
#endif
    "cmp r2, r0\n"
    "bne .Lanimal_care_06_0b30\n"
    ".Lanimal_care_06_0b4a:\n"
    "adds r5, r3, #0\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xb4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0xb0]\n"
#endif
    "cmp r1, #1\n"
    "bne .Lanimal_care_06_0b66\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_06_0b62\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0b62:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_06_0b88\n"
    ".Lanimal_care_06_0b66:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_06_0b86\n"
    ".Lanimal_care_06_0b6e:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_06_0b7e\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_06_0b7e:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_06_0b6e\n"
    ".Lanimal_care_06_0b86:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_06_0b88:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_06_0b98\n"
    ".Lanimal_care_06_0b92:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_06_0b92\n"
    ".Lanimal_care_06_0b98:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_06_0ba0\n"
    "bl free\n"
    ".Lanimal_care_06_0ba0:\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xd8]\n"
#endif
    "add r0, r8\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xdc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xd8]\n"
#endif
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_06_0bac:\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r1, #0\n"
    "movs r0, #0\n"
    "strh r0, [r4]\n"
    "strh r0, [r4, #2]\n"
    "strh r0, [r4, #4]\n"
    "strh r0, [r4, #6]\n"
    "strh r0, [r4, #8]\n"
    "str r0, [r4, #0xc]\n"
    "strb r1, [r4, #0x10]\n"
    "strb r1, [r4, #0x11]\n"
    "str r0, [r4, #0x14]\n"
    "strb r1, [r4, #0x18]\n"
    "ldr r5, .Lanimal_care_06_0f54\n"
    "add r5, sb\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_0bda\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_0bda:\n"
    "str r4, [r5]\n"
    "ldr r0, .Lanimal_care_06_0f58\n"
    "add r0, sb\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "strh r0, [r4, #6]\n"
    "ldr r1, [r5]\n"
    "movs r0, #0xd\n"
    "strh r0, [r1, #4]\n"
    "ldr r1, [r5]\n"
    "movs r2, #1\n"
    "movs r0, #1\n"
    "strh r0, [r1, #8]\n"
    "ldr r0, [r5]\n"
    "strb r2, [r0, #0x18]\n"
    "ldr r1, [r5]\n"
    "movs r0, #0x40\n"
    "strh r0, [r1, #2]\n"
#if defined(REGION_JP)
    "add r1, sp, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add r1, sp, #0x14\n"
#endif
    "ldr r0, .Lanimal_care_06_0f5c\n"
    "ldm r0!, {r2, r3, r4}\n"
    "stm r1!, {r2, r3, r4}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "movs r7, #0\n"
    "mov sl, r7\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    "movs r6, #0\n"
    "movs r5, #0xdc\n"
    "lsls r5, r5, #3\n"
    "add r5, sb\n"
    "ldr r7, .Lanimal_care_06_0f58\n"
    "add r7, sb\n"
    "mov r1, sp\n"
#if defined(REGION_JP)
    "adds r1, #0x18\n"
    "str r1, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r1, #0x14\n"
    "str r1, [sp, #0xd0]\n"
#endif
    ".Lanimal_care_06_0c26:\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "strh r6, [r4]\n"
    "strh r6, [r4, #2]\n"
    "strh r6, [r4, #4]\n"
    "strh r6, [r4, #6]\n"
    "strh r6, [r4, #8]\n"
    "str r6, [r4, #0xc]\n"
    "mov r2, r8\n"
    "strb r2, [r4, #0x10]\n"
    "strb r2, [r4, #0x11]\n"
    "str r6, [r4, #0x14]\n"
    "strb r2, [r4, #0x18]\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_0c4e\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_0c4e:\n"
    "str r4, [r5]\n"
    "ldr r1, [r7, #4]\n"
    "adds r0, r7, #0\n"
    "bl GetObjTileIndex\n"
    "strh r0, [r4, #6]\n"
    "ldr r1, [r5]\n"
    "movs r0, #0xd\n"
    "strh r0, [r1, #4]\n"
    "ldr r1, [r5]\n"
    "movs r0, #1\n"
    "strh r0, [r1, #8]\n"
    "ldr r0, [r5]\n"
    "movs r3, #1\n"
    "strb r3, [r0, #0x18]\n"
    "ldm r5!, {r1}\n"
#if defined(REGION_JP)
    "ldr r4, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r4, [sp, #0xd0]\n"
#endif
    "ldm r4!, {r0}\n"
#if defined(REGION_JP)
    "str r4, [sp, #0xd4]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r4, [sp, #0xd0]\n"
#endif
    "strh r0, [r1]\n"
    "movs r0, #1\n"
    "add sl, r0\n"
    "mov r1, sl\n"
    "cmp r1, #4\n"
    "ble .Lanimal_care_06_0c26\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xbc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xb8]\n"
#endif
    "ldr r1, .Lanimal_care_06_0f60\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldm r1!, {r5, r6, r7}\n"
    "stm r0!, {r5, r6, r7}\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    "movs r5, #0\n"
    "mov sl, r5\n"
    "mov r6, sb\n"
#if defined(REGION_JP)
    "str r6, [sp, #0xd0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r6, [sp, #0xcc]\n"
#endif
    "movs r7, #0xaa\n"
    "lsls r7, r7, #3\n"
    "add r7, sb\n"
    "mov r8, r7\n"
    ".Lanimal_care_06_0ca4:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r1, .Lanimal_care_06_0f64\n"
    "add r1, sb\n"
    "ldr r1, [r1]\n"
    "movs r2, #0\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "mov r0, sl\n"
    "lsls r6, r0, #2\n"
    "mov r1, r8\n"
    "ldr r0, [r1]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_0ccc\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_0ccc:\n"
    "mov r2, r8\n"
    "str r4, [r2]\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r3, #0\n"
    "strh r3, [r4]\n"
    "strh r3, [r4, #2]\n"
    "strh r3, [r4, #4]\n"
    "strh r3, [r4, #6]\n"
    "strh r3, [r4, #8]\n"
    "movs r5, #0\n"
    "str r5, [r4, #0xc]\n"
    "movs r7, #0\n"
    "strb r7, [r4, #0x10]\n"
    "movs r0, #0\n"
    "strb r0, [r4, #0x11]\n"
    "str r5, [r4, #0x14]\n"
    "strb r0, [r4, #0x18]\n"
    "mov r1, sb\n"
    "adds r5, r6, r1\n"
    "ldr r7, .Lanimal_care_06_0f68\n"
    "adds r5, r5, r7\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_0d06\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_0d06:\n"
    "str r4, [r5]\n"
#if defined(REGION_JP)
    "ldr r2, [sp, #0xd0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r2, [sp, #0xcc]\n"
#endif
    "adds r0, r2, r7\n"
    "ldr r2, [r0]\n"
    "mov r3, sl\n"
    "lsls r1, r3, #3\n"
#if defined(REGION_JP)
    "ldr r4, [sp, #0xbc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r4, [sp, #0xb8]\n"
#endif
    "adds r0, r4, r1\n"
    "ldr r0, [r0]\n"
    "strh r0, [r2]\n"
    "mov r5, sb\n"
    "adds r0, r6, r5\n"
    "adds r0, r0, r7\n"
    "ldr r2, [r0]\n"
#if defined(REGION_JP)
    "ldr r0, [sp, #0xc0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r0, [sp, #0xbc]\n"
#endif
    "adds r1, r0, r1\n"
    "ldr r0, [r1]\n"
    "strh r0, [r2, #2]\n"
    "adds r0, r6, r5\n"
    "adds r0, r0, r7\n"
    "ldr r4, [r0]\n"
    "ldr r0, .Lanimal_care_06_0f6c\n"
    "add r0, sb\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "adds r0, r0, r6\n"
    "strh r0, [r4, #6]\n"
    "adds r0, r6, r5\n"
    "adds r0, r0, r7\n"
    "ldr r1, [r0]\n"
    "movs r0, #9\n"
    "strh r0, [r1, #4]\n"
    "adds r0, r6, r5\n"
    "adds r0, r0, r7\n"
    "ldr r1, [r0]\n"
    "movs r0, #1\n"
    "strh r0, [r1, #8]\n"
    "adds r0, r6, r5\n"
    "adds r0, r0, r7\n"
    "ldr r0, [r0]\n"
    "movs r1, #1\n"
    "strb r1, [r0, #0x18]\n"
#if defined(REGION_JP)
    "ldr r2, [sp, #0xd0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r2, [sp, #0xcc]\n"
#endif
    "adds r2, #4\n"
#if defined(REGION_JP)
    "str r2, [sp, #0xd0]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r2, [sp, #0xcc]\n"
#endif
    "movs r3, #4\n"
    "add r8, r3\n"
    "movs r4, #1\n"
    "add sl, r4\n"
    "mov r5, sl\n"
    "cmp r5, #4\n"
    "ble .Lanimal_care_06_0ca4\n"
    "movs r6, #0\n"
    "mov sl, r6\n"
    "mov r7, sb\n"
#if defined(REGION_JP)
    "str r7, [sp, #0xcc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r7, [sp, #0xc8]\n"
#endif
    "movs r0, #0xc3\n"
    "lsls r0, r0, #3\n"
    "add r0, sb\n"
    "mov r8, r0\n"
    ".Lanimal_care_06_0d80:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "movs r1, #0x85\n"
    "lsls r1, r1, #3\n"
    "add r1, sb\n"
    "ldr r1, [r1]\n"
    "movs r2, #0\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "mov r1, sl\n"
    "lsls r6, r1, #2\n"
    "mov r2, r8\n"
    "ldr r0, [r2]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_0daa\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_0daa:\n"
    "mov r3, r8\n"
    "str r4, [r3]\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r0, #0\n"
    "strh r0, [r4]\n"
    "strh r0, [r4, #2]\n"
    "strh r0, [r4, #4]\n"
    "strh r0, [r4, #6]\n"
    "strh r0, [r4, #8]\n"
    "str r0, [r4, #0xc]\n"
    "movs r5, #0\n"
    "strb r5, [r4, #0x10]\n"
    "strb r5, [r4, #0x11]\n"
    "str r0, [r4, #0x14]\n"
    "strb r5, [r4, #0x18]\n"
    "mov r7, sb\n"
    "adds r5, r6, r7\n"
    "ldr r7, .Lanimal_care_06_0f70\n"
    "adds r5, r5, r7\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_0de0\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_0de0:\n"
    "str r4, [r5]\n"
#if defined(REGION_JP)
    "ldr r1, [sp, #0xcc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r1, [sp, #0xc8]\n"
#endif
    "movs r2, #0xc3\n"
    "lsls r2, r2, #3\n"
    "adds r0, r1, r2\n"
    "ldr r0, [r0]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "strh r3, [r0, #0x10]\n"
    "mov r4, sb\n"
    "adds r0, r6, r4\n"
    "adds r0, r0, r7\n"
    "ldr r1, [r0]\n"
    "mov r0, sp\n"
    "adds r0, r0, r6\n"
#if defined(REGION_JP)
    "adds r0, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r0, #0x14\n"
#endif
    "ldr r0, [r0]\n"
    "strh r0, [r1]\n"
    "adds r0, r6, r4\n"
    "adds r0, r0, r7\n"
    "ldr r1, [r0]\n"
    "ldr r0, .Lanimal_care_06_0f74\n"
    "add r0, sb\n"
    "add r0, sl\n"
    "ldrb r0, [r0]\n"
    "strh r0, [r1, #2]\n"
    "adds r0, r6, r4\n"
    "adds r0, r0, r7\n"
    "ldr r4, [r0]\n"
    "movs r0, #0x8c\n"
    "lsls r0, r0, #4\n"
    "add r0, sb\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "adds r0, r0, r6\n"
    "strh r0, [r4, #6]\n"
    "mov r5, sb\n"
    "adds r0, r6, r5\n"
    "adds r0, r0, r7\n"
    "ldr r1, [r0]\n"
    "movs r0, #0xa\n"
    "strh r0, [r1, #4]\n"
    "adds r0, r6, r5\n"
    "adds r0, r0, r7\n"
    "ldr r1, [r0]\n"
    "movs r0, #1\n"
    "strh r0, [r1, #8]\n"
    "adds r0, r6, r5\n"
    "adds r0, r0, r7\n"
    "ldr r0, [r0]\n"
    "movs r6, #1\n"
    "strb r6, [r0, #0x18]\n"
#if defined(REGION_JP)
    "ldr r7, [sp, #0xcc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r7, [sp, #0xc8]\n"
#endif
    "adds r7, #4\n"
#if defined(REGION_JP)
    "str r7, [sp, #0xcc]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r7, [sp, #0xc8]\n"
#endif
    "movs r0, #4\n"
    "add r8, r0\n"
    "movs r1, #1\n"
    "add sl, r1\n"
    "mov r2, sl\n"
    "cmp r2, #4\n"
    "ble .Lanimal_care_06_0d80\n"
    "movs r3, #0\n"
    "mov sl, r3\n"
    "mov r4, sb\n"
#if defined(REGION_JP)
    "str r4, [sp, #0xc8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r4, [sp, #0xc4]\n"
#endif
    "ldr r5, .Lanimal_care_06_0f78\n"
    "add r5, sb\n"
    "mov r8, r5\n"
    ".Lanimal_care_06_0e6c:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "movs r1, #0x86\n"
    "lsls r1, r1, #3\n"
    "add r1, sb\n"
    "ldr r1, [r1]\n"
    "movs r2, #0\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "mov r7, sl\n"
    "lsls r6, r7, #2\n"
    "mov r1, r8\n"
    "ldr r0, [r1]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_0e96\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_0e96:\n"
    "mov r2, r8\n"
    "str r4, [r2]\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r3, #0\n"
    "strh r3, [r4]\n"
    "strh r3, [r4, #2]\n"
    "strh r3, [r4, #4]\n"
    "strh r3, [r4, #6]\n"
    "strh r3, [r4, #8]\n"
    "movs r5, #0\n"
    "str r5, [r4, #0xc]\n"
    "movs r7, #0\n"
    "strb r7, [r4, #0x10]\n"
    "movs r0, #0\n"
    "strb r0, [r4, #0x11]\n"
    "str r5, [r4, #0x14]\n"
    "strb r0, [r4, #0x18]\n"
    "mov r1, sb\n"
    "adds r5, r6, r1\n"
    "movs r7, #0xe1\n"
    "lsls r7, r7, #3\n"
    "adds r5, r5, r7\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_06_0ed2\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_06_0ed2:\n"
    "str r4, [r5]\n"
#if defined(REGION_JP)
    "ldr r2, [sp, #0xc8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r2, [sp, #0xc4]\n"
#endif
    "adds r0, r2, r7\n"
    "ldr r1, [r0]\n"
    "mov r0, sp\n"
    "adds r0, r0, r6\n"
#if defined(REGION_JP)
    "adds r0, #0x18\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "adds r0, #0x14\n"
#endif
    "ldr r0, [r0]\n"
    "subs r0, #0x11\n"
    "strh r0, [r1]\n"
    "mov r3, sb\n"
    "adds r0, r6, r3\n"
    "adds r0, r0, r7\n"
    "ldr r1, [r0]\n"
    "ldr r0, .Lanimal_care_06_0f74\n"
    "add r0, sb\n"
    "add r0, sl\n"
    "ldrb r0, [r0]\n"
    "subs r0, #0x18\n"
    "strh r0, [r1, #2]\n"
    "adds r0, r6, r3\n"
    "adds r0, r0, r7\n"
    "ldr r4, [r0]\n"
    "ldr r0, .Lanimal_care_06_0f7c\n"
    "add r0, sb\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "adds r0, r0, r6\n"
    "strh r0, [r4, #6]\n"
    "mov r4, sb\n"
    "adds r0, r6, r4\n"
    "adds r0, r0, r7\n"
    "ldr r1, [r0]\n"
    "movs r0, #0xb\n"
    "strh r0, [r1, #4]\n"
    "adds r0, r6, r4\n"
    "adds r0, r0, r7\n"
    "ldr r1, [r0]\n"
    "movs r0, #1\n"
    "strh r0, [r1, #8]\n"
    "adds r0, r6, r4\n"
    "adds r0, r0, r7\n"
    "ldr r0, [r0]\n"
    "movs r5, #1\n"
    "strb r5, [r0, #0x18]\n"
#if defined(REGION_JP)
    "ldr r6, [sp, #0xc8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "ldr r6, [sp, #0xc4]\n"
#endif
    "adds r6, #4\n"
#if defined(REGION_JP)
    "str r6, [sp, #0xc8]\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "str r6, [sp, #0xc4]\n"
#endif
    "movs r7, #4\n"
    "add r8, r7\n"
    "movs r0, #1\n"
    "add sl, r0\n"
    "mov r1, sl\n"
    "cmp r1, #4\n"
    "ble .Lanimal_care_06_0e6c\n"
#if defined(REGION_JP)
    "add sp, #0xe0\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "add sp, #0xdc\n"
#endif
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov sb, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r0}\n"
    "bx r0\n"
    ".align 2, 0\n"
    ".Lanimal_care_06_0f54: .word 0x52c\n"
    ".Lanimal_care_06_0f58: .word 0x8a8\n"
    ".Lanimal_care_06_0f5c: .word gAnimalCareInitialSpriteXPositions\n"
    ".Lanimal_care_06_0f60: .word gAnimalCareInitialFeedPositions\n"
    ".Lanimal_care_06_0f64: .word 0x42c\n"
    ".Lanimal_care_06_0f68: .word 0x564\n"
    ".Lanimal_care_06_0f6c: .word 0x8b8\n"
    ".Lanimal_care_06_0f70: .word 0x62c\n"
    ".Lanimal_care_06_0f74: .word 0x8e1\n"
    ".Lanimal_care_06_0f78: .word 0x6f4\n"
    ".Lanimal_care_06_0f7c: .word 0x8c8\n"
    "\n"
    "thumb_func_start DrawAnimalCareMinigameFrame\n"
    "DrawAnimalCareMinigameFrame:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, sb\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
    "sub sp, #0x98\n"
    "adds r7, r0, #0\n"
    "ldr r1, .Lanimal_care_07_0214\n"
    "adds r0, r7, r1\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0096\n"
    "movs r2, #0x89\n"
    "lsls r2, r2, #3\n"
    "adds r4, r7, r2\n"
    "movs r3, #2\n"
    "str r3, [sp, #0x60]\n"
    ".Lanimal_care_07_0022:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r3, r0, #0\n"
    "ldrb r2, [r3]\n"
    "cmp r2, #0x7f\n"
    "bhi .Lanimal_care_07_0042\n"
    "lsls r1, r2, #3\n"
    "adds r1, #4\n"
    "adds r1, r3, r1\n"
    "ldr r0, [r4]\n"
    "str r0, [r1]\n"
    "ldrh r0, [r4, #4]\n"
    "strh r0, [r1, #4]\n"
    "adds r0, r2, #1\n"
    "strb r0, [r3]\n"
    ".Lanimal_care_07_0042:\n"
    "adds r4, #8\n"
    "ldr r5, [sp, #0x60]\n"
    "subs r5, #1\n"
    "str r5, [sp, #0x60]\n"
    "cmp r5, #0\n"
    "bge .Lanimal_care_07_0022\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "movs r6, #0x8d\n"
    "lsls r6, r6, #3\n"
    "adds r0, r7, r6\n"
    "ldr r1, [r0]\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0066\n"
    "ldrh r2, [r0, #4]\n"
    ".Lanimal_care_07_0066:\n"
    "ldr r3, .Lanimal_care_07_0218\n"
    "adds r0, r7, r3\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "movs r5, #0x92\n"
    "lsls r5, r5, #3\n"
    "adds r0, r7, r5\n"
    "ldr r1, [r0]\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_008a\n"
    "ldrh r2, [r0, #4]\n"
    ".Lanimal_care_07_008a:\n"
    "ldr r6, .Lanimal_care_07_021c\n"
    "adds r0, r7, r6\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lanimal_care_07_0096:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r3, r0, #0\n"
    "movs r0, #0x88\n"
    "lsls r0, r0, #3\n"
    "adds r1, r7, r0\n"
    "ldrb r2, [r3]\n"
    "cmp r2, #0x7f\n"
    "bhi .Lanimal_care_07_00c0\n"
    "lsls r0, r2, #3\n"
    "adds r0, #4\n"
    "adds r0, r3, r0\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    "ldr r4, .Lanimal_care_07_0220\n"
    "adds r1, r7, r4\n"
    "ldrh r1, [r1]\n"
    "strh r1, [r0, #4]\n"
    "adds r0, r2, #1\n"
    "strb r0, [r3]\n"
    ".Lanimal_care_07_00c0:\n"
    "ldr r5, .Lanimal_care_07_0224\n"
    "adds r0, r7, r5\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "beq .Lanimal_care_07_00d4\n"
    "ldr r6, .Lanimal_care_07_0228\n"
    "adds r0, r7, r6\n"
    "ldr r0, [r0]\n"
    "cmp r0, #2\n"
    "bne .Lanimal_care_07_00f8\n"
    ".Lanimal_care_07_00d4:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "movs r1, #0x97\n"
    "lsls r1, r1, #3\n"
    "adds r0, r7, r1\n"
    "ldr r1, [r0]\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_00ec\n"
    "ldrh r2, [r0, #4]\n"
    ".Lanimal_care_07_00ec:\n"
    "ldr r3, .Lanimal_care_07_022c\n"
    "adds r0, r7, r3\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lanimal_care_07_00f8:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "movs r5, #0x9c\n"
    "lsls r5, r5, #3\n"
    "adds r3, r7, r5\n"
    "ldr r0, [r3]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0112\n"
    "ldrh r2, [r3, #4]\n"
    ".Lanimal_care_07_0112:\n"
    "ldr r6, .Lanimal_care_07_0230\n"
    "adds r0, r7, r6\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "ldr r1, .Lanimal_care_07_0234\n"
    "adds r0, r7, r1\n"
    "ldr r1, [r0]\n"
    "movs r2, #0x8e\n"
    "lsls r2, r2, #4\n"
    "adds r0, r7, r2\n"
    "ldrb r0, [r0]\n"
    "strh r0, [r1]\n"
    "ldr r3, .Lanimal_care_07_0228\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0]\n"
    "cmp r0, #3\n"
    "bne .Lanimal_care_07_0142\n"
    "ldr r4, .Lanimal_care_07_0224\n"
    "adds r0, r7, r4\n"
    "ldr r0, [r0]\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_016a\n"
    ".Lanimal_care_07_0142:\n"
    "ldr r6, .Lanimal_care_07_0238\n"
    "adds r5, r7, r6\n"
    "ldrb r0, [r5]\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_016a\n"
    "movs r1, #0xa0\n"
    "lsls r1, r1, #3\n"
    "adds r0, r7, r1\n"
    "ldr r4, [r0]\n"
    "adds r0, r7, #0\n"
    "bl GetAnimalCareSpriteResourceIndex\n"
    "adds r1, r0, #0\n"
    "lsls r1, r1, #0x10\n"
    "lsrs r1, r1, #0x10\n"
    "adds r0, r4, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "movs r0, #0\n"
    "strb r0, [r5]\n"
    ".Lanimal_care_07_016a:\n"
    "movs r2, #0xa0\n"
    "lsls r2, r2, #3\n"
    "adds r5, r7, r2\n"
    "ldr r0, [r5]\n"
    "bl UpdateIndexedResourceHandle\n"
    "lsls r0, r0, #0x1e\n"
    "cmp r0, #0\n"
    "blt .Lanimal_care_07_017e\n"
    "b .Lanimal_care_07_042a\n"
    ".Lanimal_care_07_017e:\n"
    "movs r3, #0xa1\n"
    "lsls r3, r3, #3\n"
    "adds r4, r7, r3\n"
    "ldr r0, [r5]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "mov r0, sp\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "mov r0, sp\n"
    "mov r1, sp\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "mov r0, sp\n"
    "ldm r0!, {r1, r5, r6}\n"
    "stm r4!, {r1, r5, r6}\n"
    "ldm r0!, {r2, r3, r5}\n"
    "stm r4!, {r2, r3, r5}\n"
    "ldm r0!, {r1, r6}\n"
    "stm r4!, {r1, r6}\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "movs r2, #0xa2\n"
    "lsls r2, r2, #3\n"
    "adds r4, r7, r2\n"
    "ldr r3, [r4]\n"
    "mov r8, r3\n"
    "movs r6, #0x8b\n"
    "lsls r6, r6, #4\n"
    "adds r0, r7, r6\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "ldr r0, [r4]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_01de\n"
    "ldrh r3, [r4, #4]\n"
    ".Lanimal_care_07_01de:\n"
    "str r5, [sp, #0x90]\n"
    "lsls r2, r2, #5\n"
    "ldr r0, .Lanimal_care_07_023c\n"
    "adds r2, r2, r0\n"
    "mov r0, sp\n"
    "mov r1, r8\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sl, sp\n"
    "ldr r1, [r5, #4]\n"
    "ldr r0, [r5, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_07_0240\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0208\n"
    "adds r0, r1, #0\n"
    "mov r1, sp\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0208:\n"
    "ldr r5, [sp, #0x90]\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r5, #4]\n"
    "b .Lanimal_care_07_030e\n"
    ".align 2, 0\n"
    ".Lanimal_care_07_0214: .word 0x92a\n"
    ".Lanimal_care_07_0218: .word 0x464\n"
    ".Lanimal_care_07_021c: .word 0x48c\n"
    ".Lanimal_care_07_0220: .word 0x444\n"
    ".Lanimal_care_07_0224: .word 0x83c\n"
    ".Lanimal_care_07_0228: .word 0x838\n"
    ".Lanimal_care_07_022c: .word 0x4b4\n"
    ".Lanimal_care_07_0230: .word 0x4dc\n"
    ".Lanimal_care_07_0234: .word 0x504\n"
    ".Lanimal_care_07_0238: .word 0x929\n"
    ".Lanimal_care_07_023c: .word OBJ_VRAM0\n"
    ".Lanimal_care_07_0240:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x24]\n"
    "ldr r6, [sp, #0x90]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x20]\n"
    "add r1, sp, #0x24\n"
    "add r0, sp, #0x20\n"
    "cmp r4, #1\n"
    "bhs .Lanimal_care_07_025a\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_07_025a:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0278\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_027c\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_07_027c\n"
    ".Lanimal_care_07_0278:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lanimal_care_07_027c:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x94]\n"
    "ldr r0, [sp, #0x90]\n"
    "ldr r2, [r0]\n"
    "adds r3, r5, #0\n"
    "cmp r2, r8\n"
    "beq .Lanimal_care_07_02a2\n"
    ".Lanimal_care_07_028a:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_07_029a\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_029a:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, r8\n"
    "bne .Lanimal_care_07_028a\n"
    ".Lanimal_care_07_02a2:\n"
    "adds r5, r3, #0\n"
    "ldr r0, [sp, #0x24]\n"
    "cmp r0, #1\n"
    "bne .Lanimal_care_07_02be\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_07_02ba\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_02ba:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_07_02e6\n"
    ".Lanimal_care_07_02be:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_02e4\n"
    ".Lanimal_care_07_02c6:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_07_02d6\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r5, r6}\n"
    "stm r0!, {r3, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_02d6:\n"
    "movs r4, #1\n"
    "rsbs r4, r4, #0\n"
    "add r8, r4\n"
    "adds r2, #0x10\n"
    "mov r5, r8\n"
    "cmp r5, #0\n"
    "bne .Lanimal_care_07_02c6\n"
    ".Lanimal_care_07_02e4:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_07_02e6:\n"
    "ldr r6, [sp, #0x90]\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_07_02f8\n"
    ".Lanimal_care_07_02f2:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_07_02f2\n"
    ".Lanimal_care_07_02f8:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0300\n"
    "bl free\n"
    ".Lanimal_care_07_0300:\n"
    "ldr r0, [sp, #0x94]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0x94]\n"
    "ldr r2, [sp, #0x90]\n"
    "str r1, [r2]\n"
    "str r5, [r2, #4]\n"
    "str r0, [r2, #0xc]\n"
    ".Lanimal_care_07_030e:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "movs r3, #0xa3\n"
    "lsls r3, r3, #3\n"
    "adds r2, r7, r3\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0328\n"
    "ldrh r3, [r2, #4]\n"
    ".Lanimal_care_07_0328:\n"
    "str r4, [sp, #0x90]\n"
    "mov r0, sp\n"
    "ldr r2, .Lanimal_care_07_0358\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sl, sp\n"
    "ldr r1, [r4, #4]\n"
    "ldr r0, [r4, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_07_035c\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_034c\n"
    "adds r0, r1, #0\n"
    "mov r1, sp\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_034c:\n"
    "ldr r1, [sp, #0x90]\n"
    "ldr r0, [r1, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r1, #4]\n"
    "b .Lanimal_care_07_042a\n"
    ".align 2, 0\n"
    ".Lanimal_care_07_0358: .word OBJ_PLTT + 5 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_07_035c:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x2c]\n"
    "ldr r2, [sp, #0x90]\n"
    "ldr r0, [r2]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x28]\n"
    "add r1, sp, #0x2c\n"
    "add r0, sp, #0x28\n"
    "cmp r4, #1\n"
    "bhs .Lanimal_care_07_0376\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_07_0376:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0394\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_0398\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_07_0398\n"
    ".Lanimal_care_07_0394:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lanimal_care_07_0398:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x94]\n"
    "ldr r3, [sp, #0x90]\n"
    "ldr r2, [r3]\n"
    "adds r3, r5, #0\n"
    "cmp r2, r8\n"
    "beq .Lanimal_care_07_03be\n"
    ".Lanimal_care_07_03a6:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_07_03b6\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_03b6:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, r8\n"
    "bne .Lanimal_care_07_03a6\n"
    ".Lanimal_care_07_03be:\n"
    "adds r5, r3, #0\n"
    "ldr r0, [sp, #0x2c]\n"
    "cmp r0, #1\n"
    "bne .Lanimal_care_07_03da\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_07_03d6\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_03d6:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_07_0402\n"
    ".Lanimal_care_07_03da:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0400\n"
    ".Lanimal_care_07_03e2:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_07_03f2\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r5, r6}\n"
    "stm r0!, {r3, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_03f2:\n"
    "movs r4, #1\n"
    "rsbs r4, r4, #0\n"
    "add r8, r4\n"
    "adds r2, #0x10\n"
    "mov r5, r8\n"
    "cmp r5, #0\n"
    "bne .Lanimal_care_07_03e2\n"
    ".Lanimal_care_07_0400:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_07_0402:\n"
    "ldr r6, [sp, #0x90]\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_07_0414\n"
    ".Lanimal_care_07_040e:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_07_040e\n"
    ".Lanimal_care_07_0414:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_041c\n"
    "bl free\n"
    ".Lanimal_care_07_041c:\n"
    "ldr r0, [sp, #0x94]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0x94]\n"
    "ldr r2, [sp, #0x90]\n"
    "str r1, [r2]\n"
    "str r5, [r2, #4]\n"
    "str r0, [r2, #0xc]\n"
    ".Lanimal_care_07_042a:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "movs r5, #0xa1\n"
    "lsls r5, r5, #3\n"
    "adds r3, r7, r5\n"
    "ldr r0, [r3]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0444\n"
    "ldrh r2, [r3, #4]\n"
    ".Lanimal_care_07_0444:\n"
    "ldr r6, .Lanimal_care_07_0554\n"
    "adds r0, r7, r6\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "movs r0, #0\n"
    "str r0, [sp, #0x60]\n"
    "movs r1, #0xe1\n"
    "lsls r1, r1, #3\n"
    "adds r1, r7, r1\n"
    "str r1, [sp, #0x80]\n"
    "movs r2, #0\n"
    "str r2, [sp, #0x84]\n"
    "movs r3, #0\n"
    "str r3, [sp, #0x88]\n"
    "ldr r4, .Lanimal_care_07_0558\n"
    "adds r4, r7, r4\n"
    "str r4, [sp, #0x8c]\n"
    ".Lanimal_care_07_046a:\n"
    "ldr r5, [sp, #0x80]\n"
    "ldr r1, [r5]\n"
    "ldr r6, .Lanimal_care_07_055c\n"
    "adds r0, r7, r6\n"
    "ldr r2, [sp, #0x60]\n"
    "adds r0, r0, r2\n"
    "ldrb r0, [r0]\n"
    "subs r0, #0x18\n"
    "strh r0, [r1, #2]\n"
    "ldr r3, .Lanimal_care_07_0560\n"
    "adds r0, r7, r3\n"
    "ldr r4, [sp, #0x84]\n"
    "adds r0, r0, r4\n"
    "ldr r0, [r0]\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_048c\n"
    "b .Lanimal_care_07_0788\n"
    ".Lanimal_care_07_048c:\n"
    "ldr r5, .Lanimal_care_07_0564\n"
    "adds r0, r7, r5\n"
    "adds r6, r0, r2\n"
    "ldrb r0, [r6]\n"
    "adds r5, r4, r7\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_04b8\n"
    "ldr r1, .Lanimal_care_07_0568\n"
    "adds r0, r5, r1\n"
    "ldr r4, [r0]\n"
    "adds r0, r7, #0\n"
    "ldr r1, [sp, #0x60]\n"
    "bl GetAnimalCareTimerResourceIndex\n"
    "adds r1, r0, #0\n"
    "lsls r1, r1, #0x10\n"
    "lsrs r1, r1, #0x10\n"
    "adds r0, r4, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "movs r2, #0\n"
    "strb r2, [r6]\n"
    ".Lanimal_care_07_04b8:\n"
    "ldr r3, .Lanimal_care_07_0568\n"
    "adds r4, r5, r3\n"
    "ldr r0, [r4]\n"
    "bl UpdateIndexedResourceHandle\n"
    "lsls r0, r0, #0x1e\n"
    "cmp r0, #0\n"
    "blt .Lanimal_care_07_04ca\n"
    "b .Lanimal_care_07_075c\n"
    ".Lanimal_care_07_04ca:\n"
    "ldr r0, [r4]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "mov r0, sp\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "mov r0, sp\n"
    "mov r1, sp\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r1, [sp, #0x8c]\n"
    "mov r0, sp\n"
    "ldm r0!, {r4, r5, r6}\n"
    "stm r1!, {r4, r5, r6}\n"
    "ldm r0!, {r2, r3, r4}\n"
    "stm r1!, {r2, r3, r4}\n"
    "ldm r0!, {r5, r6}\n"
    "stm r1!, {r5, r6}\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "ldr r0, [sp, #0x8c]\n"
    "ldr r5, [r0, #8]\n"
    "ldr r1, .Lanimal_care_07_056c\n"
    "adds r0, r7, r1\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "ldr r3, [sp, #0x84]\n"
    "adds r2, r3, r0\n"
    "ldr r6, [sp, #0x8c]\n"
    "ldr r0, [r6, #8]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0522\n"
    "ldrh r3, [r6, #0xc]\n"
    ".Lanimal_care_07_0522:\n"
    "adds r6, r4, #0\n"
    "lsls r2, r2, #5\n"
    "ldr r0, .Lanimal_care_07_0570\n"
    "adds r2, r2, r0\n"
    "mov r0, sp\n"
    "adds r1, r5, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sl, sp\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_07_0574\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_054c\n"
    "adds r0, r1, #0\n"
    "mov r1, sp\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_054c:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_07_063e\n"
    ".align 2, 0\n"
    ".Lanimal_care_07_0554: .word 0x504\n"
    ".Lanimal_care_07_0558: .word 0x71c\n"
    ".Lanimal_care_07_055c: .word 0x8e1\n"
    ".Lanimal_care_07_0560: .word 0x85c\n"
    ".Lanimal_care_07_0564: .word 0x91f\n"
    ".Lanimal_care_07_0568: .word 0x6f4\n"
    ".Lanimal_care_07_056c: .word 0x8c8\n"
    ".Lanimal_care_07_0570: .word OBJ_VRAM0\n"
    ".Lanimal_care_07_0574:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x34]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x30]\n"
    "add r1, sp, #0x34\n"
    "add r0, sp, #0x30\n"
    "cmp r4, #1\n"
    "bhs .Lanimal_care_07_058c\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_07_058c:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_05aa\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_05ae\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_07_05ae\n"
    ".Lanimal_care_07_05aa:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lanimal_care_07_05ae:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x94]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "cmp r2, r8\n"
    "beq .Lanimal_care_07_05d6\n"
    ".Lanimal_care_07_05ba:\n"
    "mov r5, ip\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_07_05cc\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_05cc:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lanimal_care_07_05ba\n"
    ".Lanimal_care_07_05d6:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x34]\n"
    "cmp r0, #1\n"
    "bne .Lanimal_care_07_05f2\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_07_05ee\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_05ee:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_07_061a\n"
    ".Lanimal_care_07_05f2:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0618\n"
    ".Lanimal_care_07_05fa:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_07_060a\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_060a:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_05fa\n"
    ".Lanimal_care_07_0618:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_07_061a:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_07_062a\n"
    ".Lanimal_care_07_0624:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_07_0624\n"
    ".Lanimal_care_07_062a:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0632\n"
    "bl free\n"
    ".Lanimal_care_07_0632:\n"
    "ldr r0, [sp, #0x94]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0x94]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_07_063e:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "ldr r2, [sp, #0x88]\n"
    "adds r0, r2, r7\n"
    "ldr r1, .Lanimal_care_07_068c\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "adds r2, r2, r7\n"
    "adds r2, r2, r1\n"
    "ldr r0, [r2]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_065e\n"
    "ldrh r3, [r2, #4]\n"
    ".Lanimal_care_07_065e:\n"
    "adds r6, r5, #0\n"
    "mov r0, sp\n"
    "adds r1, r4, #0\n"
    "ldr r2, .Lanimal_care_07_0690\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sl, sp\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_07_0694\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0684\n"
    "adds r0, r1, #0\n"
    "mov r1, sp\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0684:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_07_075c\n"
    ".align 2, 0\n"
    ".Lanimal_care_07_068c: .word 0x72c\n"
    ".Lanimal_care_07_0690: .word OBJ_PLTT + 11 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_07_0694:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x3c]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x38]\n"
    "add r1, sp, #0x3c\n"
    "add r0, sp, #0x38\n"
    "cmp r4, #1\n"
    "bhs .Lanimal_care_07_06ac\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_07_06ac:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_06ca\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_06ce\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_07_06ce\n"
    ".Lanimal_care_07_06ca:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lanimal_care_07_06ce:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x94]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "cmp r2, r8\n"
    "beq .Lanimal_care_07_06f4\n"
    ".Lanimal_care_07_06da:\n"
    "mov r0, ip\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_06ea\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_06ea:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lanimal_care_07_06da\n"
    ".Lanimal_care_07_06f4:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x3c]\n"
    "cmp r0, #1\n"
    "bne .Lanimal_care_07_0710\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_07_070c\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_070c:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_07_0738\n"
    ".Lanimal_care_07_0710:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0736\n"
    ".Lanimal_care_07_0718:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_07_0728\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0728:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_0718\n"
    ".Lanimal_care_07_0736:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_07_0738:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_07_0748\n"
    ".Lanimal_care_07_0742:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_07_0742\n"
    ".Lanimal_care_07_0748:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0750\n"
    "bl free\n"
    ".Lanimal_care_07_0750:\n"
    "ldr r0, [sp, #0x94]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0x94]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_07_075c:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r5, r0, #0\n"
    "ldr r2, [sp, #0x88]\n"
    "adds r0, r2, r7\n"
    "ldr r1, .Lanimal_care_07_08b4\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "adds r3, r2, r7\n"
    "adds r3, r3, r1\n"
    "ldr r0, [r3]\n"
    "movs r2, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_077c\n"
    "ldrh r2, [r3, #4]\n"
    ".Lanimal_care_07_077c:\n"
    "ldr r6, [sp, #0x80]\n"
    "ldr r3, [r6]\n"
    "adds r0, r5, #0\n"
    "adds r1, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lanimal_care_07_0788:\n"
    "ldr r0, [sp, #0x80]\n"
    "adds r0, #4\n"
    "str r0, [sp, #0x80]\n"
    "ldr r1, [sp, #0x84]\n"
    "adds r1, #4\n"
    "str r1, [sp, #0x84]\n"
    "ldr r2, [sp, #0x88]\n"
    "adds r2, #0x20\n"
    "str r2, [sp, #0x88]\n"
    "ldr r3, [sp, #0x8c]\n"
    "adds r3, #0x20\n"
    "str r3, [sp, #0x8c]\n"
    "ldr r4, [sp, #0x60]\n"
    "adds r4, #1\n"
    "str r4, [sp, #0x60]\n"
    "cmp r4, #4\n"
    "bgt .Lanimal_care_07_07ac\n"
    "b .Lanimal_care_07_046a\n"
    ".Lanimal_care_07_07ac:\n"
    "movs r5, #0\n"
    "str r5, [sp, #0x60]\n"
    "ldr r6, .Lanimal_care_07_08b8\n"
    "adds r6, r7, r6\n"
    "str r6, [sp, #0x70]\n"
    "movs r0, #0\n"
    "str r0, [sp, #0x74]\n"
    "movs r1, #0\n"
    "str r1, [sp, #0x78]\n"
    "movs r2, #0xc8\n"
    "lsls r2, r2, #3\n"
    "adds r2, r7, r2\n"
    "str r2, [sp, #0x7c]\n"
    ".Lanimal_care_07_07c6:\n"
    "ldr r3, [sp, #0x70]\n"
    "ldr r1, [r3]\n"
    "ldr r4, .Lanimal_care_07_08bc\n"
    "adds r0, r7, r4\n"
    "ldr r5, [sp, #0x60]\n"
    "adds r0, r0, r5\n"
    "ldrb r0, [r0]\n"
    "strh r0, [r1, #2]\n"
    "ldr r6, .Lanimal_care_07_08c0\n"
    "adds r0, r7, r6\n"
    "ldr r1, [sp, #0x74]\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0]\n"
    "subs r0, #5\n"
    "cmp r0, #1\n"
    "bhi .Lanimal_care_07_07e8\n"
    "b .Lanimal_care_07_0ae2\n"
    ".Lanimal_care_07_07e8:\n"
    "ldr r2, .Lanimal_care_07_08c4\n"
    "adds r0, r7, r2\n"
    "adds r6, r0, r5\n"
    "ldrb r0, [r6]\n"
    "adds r5, r1, r7\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0816\n"
    "movs r3, #0xc3\n"
    "lsls r3, r3, #3\n"
    "adds r0, r5, r3\n"
    "ldr r4, [r0]\n"
    "adds r0, r7, #0\n"
    "ldr r1, [sp, #0x60]\n"
    "bl GetAnimalCareChickenResourceIndex\n"
    "adds r1, r0, #0\n"
    "lsls r1, r1, #0x10\n"
    "lsrs r1, r1, #0x10\n"
    "adds r0, r4, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "movs r4, #0\n"
    "strb r4, [r6]\n"
    ".Lanimal_care_07_0816:\n"
    "movs r6, #0xc3\n"
    "lsls r6, r6, #3\n"
    "adds r4, r5, r6\n"
    "ldr r0, [r4]\n"
    "bl UpdateIndexedResourceHandle\n"
    "lsls r0, r0, #0x1e\n"
    "cmp r0, #0\n"
    "blt .Lanimal_care_07_082a\n"
    "b .Lanimal_care_07_0ab4\n"
    ".Lanimal_care_07_082a:\n"
    "ldr r0, [r4]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "mov r0, sp\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "mov r0, sp\n"
    "mov r1, sp\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r1, [sp, #0x7c]\n"
    "mov r0, sp\n"
    "ldm r0!, {r2, r3, r4}\n"
    "stm r1!, {r2, r3, r4}\n"
    "ldm r0!, {r2, r5, r6}\n"
    "stm r1!, {r2, r5, r6}\n"
    "ldm r0!, {r3, r4}\n"
    "stm r1!, {r3, r4}\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "ldr r6, [sp, #0x7c]\n"
    "ldr r5, [r6, #8]\n"
    "movs r1, #0x8c\n"
    "lsls r1, r1, #4\n"
    "adds r0, r7, r1\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "ldr r3, [sp, #0x74]\n"
    "adds r2, r3, r0\n"
    "ldr r0, [r6, #8]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0882\n"
    "ldrh r3, [r6, #0xc]\n"
    ".Lanimal_care_07_0882:\n"
    "adds r6, r4, #0\n"
    "lsls r2, r2, #5\n"
    "ldr r4, .Lanimal_care_07_08c8\n"
    "adds r2, r2, r4\n"
    "mov r0, sp\n"
    "adds r1, r5, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sl, sp\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_07_08cc\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_08ac\n"
    "adds r0, r1, #0\n"
    "mov r1, sp\n"
    "ldm r1!, {r2, r3, r5}\n"
    "stm r0!, {r2, r3, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_08ac:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_07_0996\n"
    ".align 2, 0\n"
    ".Lanimal_care_07_08b4: .word 0x71c\n"
    ".Lanimal_care_07_08b8: .word 0x62c\n"
    ".Lanimal_care_07_08bc: .word 0x8e1\n"
    ".Lanimal_care_07_08c0: .word 0x848\n"
    ".Lanimal_care_07_08c4: .word 0x91a\n"
    ".Lanimal_care_07_08c8: .word OBJ_VRAM0\n"
    ".Lanimal_care_07_08cc:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x44]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x40]\n"
    "add r1, sp, #0x44\n"
    "add r0, sp, #0x40\n"
    "cmp r4, #1\n"
    "bhs .Lanimal_care_07_08e4\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_07_08e4:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0902\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_0906\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_07_0906\n"
    ".Lanimal_care_07_0902:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lanimal_care_07_0906:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x94]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "cmp r2, r8\n"
    "beq .Lanimal_care_07_092e\n"
    ".Lanimal_care_07_0912:\n"
    "mov r4, ip\n"
    "cmp r4, #0\n"
    "beq .Lanimal_care_07_0924\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0924:\n"
    "adds r2, #0x10\n"
    "movs r5, #0x10\n"
    "add ip, r5\n"
    "cmp r2, r8\n"
    "bne .Lanimal_care_07_0912\n"
    ".Lanimal_care_07_092e:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x44]\n"
    "cmp r0, #1\n"
    "bne .Lanimal_care_07_094a\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_07_0946\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0946:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_07_0972\n"
    ".Lanimal_care_07_094a:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0970\n"
    ".Lanimal_care_07_0952:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_07_0962\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0962:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_0952\n"
    ".Lanimal_care_07_0970:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_07_0972:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_07_0982\n"
    ".Lanimal_care_07_097c:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_07_097c\n"
    ".Lanimal_care_07_0982:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_098a\n"
    "bl free\n"
    ".Lanimal_care_07_098a:\n"
    "ldr r0, [sp, #0x94]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0x94]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_07_0996:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "ldr r2, [sp, #0x78]\n"
    "adds r0, r2, r7\n"
    "movs r1, #0xca\n"
    "lsls r1, r1, #3\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "adds r2, r2, r7\n"
    "adds r2, r2, r1\n"
    "ldr r0, [r2]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_09b8\n"
    "ldrh r3, [r2, #4]\n"
    ".Lanimal_care_07_09b8:\n"
    "adds r6, r5, #0\n"
    "mov r0, sp\n"
    "adds r1, r4, #0\n"
    "ldr r2, .Lanimal_care_07_09e8\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sl, sp\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_07_09ec\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_09de\n"
    "adds r0, r1, #0\n"
    "mov r1, sp\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_09de:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_07_0ab4\n"
    ".align 2, 0\n"
    ".Lanimal_care_07_09e8: .word OBJ_PLTT + 10 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_07_09ec:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x4c]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x48]\n"
    "add r1, sp, #0x4c\n"
    "add r0, sp, #0x48\n"
    "cmp r4, #1\n"
    "bhs .Lanimal_care_07_0a04\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_07_0a04:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0a22\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_0a26\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_07_0a26\n"
    ".Lanimal_care_07_0a22:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lanimal_care_07_0a26:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x94]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "cmp r2, r8\n"
    "beq .Lanimal_care_07_0a4c\n"
    ".Lanimal_care_07_0a32:\n"
    "mov r0, ip\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0a42\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0a42:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lanimal_care_07_0a32\n"
    ".Lanimal_care_07_0a4c:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x4c]\n"
    "cmp r0, #1\n"
    "bne .Lanimal_care_07_0a68\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_07_0a64\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0a64:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_07_0a90\n"
    ".Lanimal_care_07_0a68:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0a8e\n"
    ".Lanimal_care_07_0a70:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_07_0a80\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0a80:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_0a70\n"
    ".Lanimal_care_07_0a8e:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_07_0a90:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_07_0aa0\n"
    ".Lanimal_care_07_0a9a:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_07_0a9a\n"
    ".Lanimal_care_07_0aa0:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0aa8\n"
    "bl free\n"
    ".Lanimal_care_07_0aa8:\n"
    "ldr r0, [sp, #0x94]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0x94]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_07_0ab4:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r5, r0, #0\n"
    "ldr r2, [sp, #0x78]\n"
    "adds r0, r2, r7\n"
    "movs r1, #0xc8\n"
    "lsls r1, r1, #3\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "adds r3, r2, r7\n"
    "adds r3, r3, r1\n"
    "ldr r0, [r3]\n"
    "movs r2, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0ad6\n"
    "ldrh r2, [r3, #4]\n"
    ".Lanimal_care_07_0ad6:\n"
    "ldr r6, [sp, #0x70]\n"
    "ldr r3, [r6]\n"
    "adds r0, r5, #0\n"
    "adds r1, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lanimal_care_07_0ae2:\n"
    "ldr r0, [sp, #0x70]\n"
    "adds r0, #4\n"
    "str r0, [sp, #0x70]\n"
    "ldr r1, [sp, #0x74]\n"
    "adds r1, #4\n"
    "str r1, [sp, #0x74]\n"
    "ldr r2, [sp, #0x78]\n"
    "adds r2, #0x20\n"
    "str r2, [sp, #0x78]\n"
    "ldr r3, [sp, #0x7c]\n"
    "adds r3, #0x20\n"
    "str r3, [sp, #0x7c]\n"
    "ldr r4, [sp, #0x60]\n"
    "adds r4, #1\n"
    "str r4, [sp, #0x60]\n"
    "cmp r4, #4\n"
    "bgt .Lanimal_care_07_0b06\n"
    "b .Lanimal_care_07_07c6\n"
    ".Lanimal_care_07_0b06:\n"
    "ldr r6, .Lanimal_care_07_0c6c\n"
    "adds r5, r7, r6\n"
    "ldr r1, [r5]\n"
    "movs r2, #0x8e\n"
    "lsls r2, r2, #4\n"
    "adds r0, r7, r2\n"
    "ldrb r0, [r0]\n"
    "strh r0, [r1]\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "adds r6, #4\n"
    "adds r3, r7, r6\n"
    "ldr r0, [r3]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0b2e\n"
    "ldrh r2, [r3, #4]\n"
    ".Lanimal_care_07_0b2e:\n"
    "ldr r3, [r5]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "movs r0, #0\n"
    "str r0, [sp, #0x60]\n"
    "movs r1, #0xa6\n"
    "lsls r1, r1, #3\n"
    "adds r6, r7, r1\n"
    "movs r2, #0xdc\n"
    "lsls r2, r2, #3\n"
    "adds r5, r7, r2\n"
    ".Lanimal_care_07_0b46:\n"
    "ldr r1, [r5]\n"
    "ldr r3, .Lanimal_care_07_0c70\n"
    "adds r0, r7, r3\n"
    "ldr r4, [sp, #0x60]\n"
    "adds r0, r0, r4\n"
    "ldrb r0, [r0]\n"
    "strh r0, [r1, #2]\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0b68\n"
    "ldrh r2, [r6, #4]\n"
    ".Lanimal_care_07_0b68:\n"
    "ldm r5!, {r3}\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "ldr r0, [sp, #0x60]\n"
    "adds r0, #1\n"
    "str r0, [sp, #0x60]\n"
    "cmp r0, #4\n"
    "ble .Lanimal_care_07_0b46\n"
    "movs r1, #0\n"
    "str r1, [sp, #0x60]\n"
    ".Lanimal_care_07_0b7e:\n"
    "ldr r2, [sp, #0x60]\n"
    "lsls r0, r2, #2\n"
    "movs r3, #0x87\n"
    "lsls r3, r3, #4\n"
    "adds r1, r7, r3\n"
    "adds r1, r1, r0\n"
    "ldr r1, [r1]\n"
    "adds r2, #1\n"
    "str r2, [sp, #0x64]\n"
    "str r0, [sp, #0x68]\n"
    "cmp r1, #2\n"
    "bne .Lanimal_care_07_0b98\n"
    "b .Lanimal_care_07_0e9c\n"
    ".Lanimal_care_07_0b98:\n"
    "adds r0, r0, r7\n"
    "movs r5, #0xaa\n"
    "lsls r5, r5, #3\n"
    "adds r0, r0, r5\n"
    "ldr r4, [r0]\n"
    "adds r0, r7, #0\n"
    "ldr r1, [sp, #0x60]\n"
    "bl GetAnimalCareFeedResourceIndex\n"
    "adds r1, r0, #0\n"
    "lsls r1, r1, #0x10\n"
    "lsrs r1, r1, #0x10\n"
    "adds r0, r4, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r4, [sp, #0x68]\n"
    "adds r0, r4, r7\n"
    "adds r0, r0, r5\n"
    "ldr r0, [r0]\n"
    "bl UpdateIndexedResourceHandle\n"
    "lsls r0, r0, #0x1e\n"
    "ldr r5, [sp, #0x60]\n"
    "lsls r5, r5, #5\n"
    "str r5, [sp, #0x6c]\n"
    "adds r1, r4, r7\n"
    "cmp r0, #0\n"
    "blt .Lanimal_care_07_0bd2\n"
    "b .Lanimal_care_07_0e68\n"
    ".Lanimal_care_07_0bd2:\n"
    "adds r5, r5, r7\n"
    "movs r6, #0xaf\n"
    "lsls r6, r6, #3\n"
    "adds r4, r5, r6\n"
    "movs r2, #0xaa\n"
    "lsls r2, r2, #3\n"
    "adds r0, r1, r2\n"
    "ldr r0, [r0]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "mov r0, sp\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "mov r0, sp\n"
    "mov r1, sp\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "mov r0, sp\n"
    "ldm r0!, {r1, r3, r6}\n"
    "stm r4!, {r1, r3, r6}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r4!, {r2, r3, r6}\n"
    "ldm r0!, {r1, r2}\n"
    "stm r4!, {r1, r2}\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "movs r3, #0xb0\n"
    "lsls r3, r3, #3\n"
    "adds r5, r5, r3\n"
    "ldr r6, [r5]\n"
    "mov r8, r6\n"
    "ldr r1, .Lanimal_care_07_0c74\n"
    "adds r0, r7, r1\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "ldr r3, [sp, #0x68]\n"
    "adds r2, r3, r0\n"
    "ldr r0, [r5]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0c3a\n"
    "ldrh r3, [r5, #4]\n"
    ".Lanimal_care_07_0c3a:\n"
    "adds r6, r4, #0\n"
    "lsls r2, r2, #5\n"
    "ldr r4, .Lanimal_care_07_0c78\n"
    "adds r2, r2, r4\n"
    "mov r0, sp\n"
    "mov r1, r8\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sl, sp\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_07_0c7c\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0c64\n"
    "adds r0, r1, #0\n"
    "mov r1, sp\n"
    "ldm r1!, {r2, r3, r5}\n"
    "stm r0!, {r2, r3, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0c64:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_07_0d4c\n"
    ".align 2, 0\n"
    ".Lanimal_care_07_0c6c: .word 0x52c\n"
    ".Lanimal_care_07_0c70: .word 0x8e1\n"
    ".Lanimal_care_07_0c74: .word 0x8b8\n"
    ".Lanimal_care_07_0c78: .word OBJ_VRAM0\n"
    ".Lanimal_care_07_0c7c:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x54]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x50]\n"
    "add r1, sp, #0x54\n"
    "add r0, sp, #0x50\n"
    "cmp r4, #1\n"
    "bhs .Lanimal_care_07_0c94\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_07_0c94:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0cb2\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_0cb6\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_07_0cb6\n"
    ".Lanimal_care_07_0cb2:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lanimal_care_07_0cb6:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x94]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "ldr r4, [sp, #0x60]\n"
    "adds r4, #1\n"
    "str r4, [sp, #0x64]\n"
    "cmp r2, r8\n"
    "beq .Lanimal_care_07_0ce4\n"
    ".Lanimal_care_07_0cc8:\n"
    "mov r5, ip\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_07_0cda\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0cda:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lanimal_care_07_0cc8\n"
    ".Lanimal_care_07_0ce4:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x54]\n"
    "cmp r0, #1\n"
    "bne .Lanimal_care_07_0d00\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_07_0cfc\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0cfc:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_07_0d28\n"
    ".Lanimal_care_07_0d00:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0d26\n"
    ".Lanimal_care_07_0d08:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_07_0d18\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0d18:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_0d08\n"
    ".Lanimal_care_07_0d26:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_07_0d28:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_07_0d38\n"
    ".Lanimal_care_07_0d32:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_07_0d32\n"
    ".Lanimal_care_07_0d38:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0d40\n"
    "bl free\n"
    ".Lanimal_care_07_0d40:\n"
    "ldr r0, [sp, #0x94]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0x94]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_07_0d4c:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "ldr r2, [sp, #0x6c]\n"
    "adds r0, r2, r7\n"
    "movs r1, #0xb1\n"
    "lsls r1, r1, #3\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "adds r2, r2, r7\n"
    "adds r2, r2, r1\n"
    "ldr r0, [r2]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0d6e\n"
    "ldrh r3, [r2, #4]\n"
    ".Lanimal_care_07_0d6e:\n"
    "adds r6, r5, #0\n"
    "mov r0, sp\n"
    "adds r1, r4, #0\n"
    "ldr r2, .Lanimal_care_07_0d9c\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov sl, sp\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_07_0da0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0d94\n"
    "adds r0, r1, #0\n"
    "mov r1, sp\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0d94:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_07_0e68\n"
    ".align 2, 0\n"
    ".Lanimal_care_07_0d9c: .word OBJ_PLTT + 9 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_07_0da0:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x5c]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x58]\n"
    "add r1, sp, #0x5c\n"
    "add r0, sp, #0x58\n"
    "cmp r4, #1\n"
    "bhs .Lanimal_care_07_0db8\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_07_0db8:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0dd6\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_0dda\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_07_0dda\n"
    ".Lanimal_care_07_0dd6:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lanimal_care_07_0dda:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x94]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "cmp r2, r8\n"
    "beq .Lanimal_care_07_0e00\n"
    ".Lanimal_care_07_0de6:\n"
    "mov r0, ip\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0df6\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0df6:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lanimal_care_07_0de6\n"
    ".Lanimal_care_07_0e00:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x5c]\n"
    "cmp r0, #1\n"
    "bne .Lanimal_care_07_0e1c\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_07_0e18\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0e18:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_07_0e44\n"
    ".Lanimal_care_07_0e1c:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0e42\n"
    ".Lanimal_care_07_0e24:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_07_0e34\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_07_0e34:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_07_0e24\n"
    ".Lanimal_care_07_0e42:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_07_0e44:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_07_0e54\n"
    ".Lanimal_care_07_0e4e:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_07_0e4e\n"
    ".Lanimal_care_07_0e54:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0e5c\n"
    "bl free\n"
    ".Lanimal_care_07_0e5c:\n"
    "ldr r0, [sp, #0x94]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0x94]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_07_0e68:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r6, r0, #0\n"
    "ldr r2, [sp, #0x6c]\n"
    "adds r0, r2, r7\n"
    "movs r1, #0xaf\n"
    "lsls r1, r1, #3\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "adds r5, r2, r7\n"
    "adds r5, r5, r1\n"
    "ldr r0, [r5]\n"
    "movs r2, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0e8a\n"
    "ldrh r2, [r5, #4]\n"
    ".Lanimal_care_07_0e8a:\n"
    "ldr r3, [sp, #0x68]\n"
    "adds r0, r3, r7\n"
    "ldr r5, .Lanimal_care_07_0ee8\n"
    "adds r0, r0, r5\n"
    "ldr r3, [r0]\n"
    "adds r0, r6, #0\n"
    "adds r1, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lanimal_care_07_0e9c:\n"
    "ldr r6, [sp, #0x64]\n"
    "str r6, [sp, #0x60]\n"
    "cmp r6, #4\n"
    "bgt .Lanimal_care_07_0ea6\n"
    "b .Lanimal_care_07_0b7e\n"
    ".Lanimal_care_07_0ea6:\n"
    "ldr r1, .Lanimal_care_07_0eec\n"
    "adds r0, r7, r1\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_07_0ed6\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r2, .Lanimal_care_07_0ef0\n"
    "adds r3, r7, r2\n"
    "ldr r0, [r3]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_07_0ec8\n"
    "ldrh r2, [r3, #4]\n"
    ".Lanimal_care_07_0ec8:\n"
    "movs r3, #0xfd\n"
    "lsls r3, r3, #3\n"
    "adds r0, r7, r3\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lanimal_care_07_0ed6:\n"
    "add sp, #0x98\n"
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov sb, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r0}\n"
    "bx r0\n"
    ".align 2, 0\n"
    ".Lanimal_care_07_0ee8: .word 0x564\n"
    ".Lanimal_care_07_0eec: .word 0x92b\n"
    ".Lanimal_care_07_0ef0: .word 0x7ec\n"
    "\n"
);

u32 const gAnimalCareInitialSpriteXPositions[5] = {
    72, 96, 120, 144, 168,
};
AnimalCareSpritePosition const gAnimalCareInitialFeedPositions[5] = {
    {  72, 94 },
    {  96, 94 },
    { 120, 94 },
    { 144, 94 },
    { 168, 94 },
};




extern "C" void UpdateAnimalCareCountdown(HarvestSpriteAnimalCareCore * core, i32 frame)
{
    if (frame == 60) {
        --core->seconds_remaining;
        if (core->seconds_remaining == 9)
            core->music_player_0.SetTempo(384);
#if defined(REGION_JP)
        char text[7]; // Three full-width digits and a terminator cover every u8 value.
        FormatFullWidthDecimal(core->seconds_remaining, text, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        char text[4];
        FormatSignedDecimal(core->seconds_remaining, text, 0);
#endif
        if (core->seconds_remaining <= 9) {
#if defined(REGION_JP)
            char const zero[] = "０";
            text[2] = text[0];
            text[3] = text[1];
            text[0] = zero[0];
            text[1] = zero[1];
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
            char const zero[] = "0";
            text[1] = text[0];
            text[0] = zero[0];
#endif
        }
        core->timer_tiles.Clear();
        if (core->seconds_remaining > 9) {
            core->timer_tiles.DrawStringExt(0, 0, text, 0, 1);
        } else {
            core->timer_tiles.DrawStringExt(0, 0, text, 0, 3);
        }
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
            core->timer_tiles.tiles, OBJ_VRAM_TILES[core->tiles.timer.GetTileIndex()],
            core->timer_tiles.TileBytes());
        if (core->seconds_remaining == 0) {
            core->phase = 4;
            core->music_player_0.SetTempo(256);
            core->music_player_2.Start(AUDIO_SFX_MINIGAME_TIME_UP);
        }
    }
}

extern "C" void PauseAnimalCareAnimations(HarvestSpriteAnimalCareCore * core)
{
    core->sprite_500_handle.value->SetScrollDelta(0);
    for (i32 i = 0; i < 5; ++i) {
        core->handles_618[i].Get()->SetScrollDelta(0);
        core->handles_6F4[i].Get()->SetScrollDelta(0);
    }
}

extern "C" void ResumeAnimalCareAnimations(HarvestSpriteAnimalCareCore * core)
{
    core->sprite_500_handle.value->SetScrollDelta(0x100);
    for (i32 i = 0; i < 5; ++i) {
        core->handles_618[i].Get()->SetScrollDelta(0x100);
        core->handles_6F4[i].Get()->SetScrollDelta(0x100);
    }
}

void HarvestSpriteAnimalCareCore::ConfigureDifficulty()
{
    HarvestSpriteInstructionPortraitOrder order = gAnimalCareInstructionPortraitOrder;
    instruction_portrait_index = order.by_sprite_variant[sprite_variant];
    if (experience <= 2)
        target_score = 10;
    else if (experience >= 3 && experience <= 5)
        target_score = 15;
    else if (experience >= 6 && experience <= 8)
        target_score = 20;
    else if (experience >= 9 && experience <= 10)
        target_score = 30;
    else if (experience >= 11 && experience <= 13)
        target_score = 35;
    else if (experience >= 14 && experience <= 16)
        target_score = 45;
    else if (experience >= 17 && experience <= 19)
        target_score = 55;
    else
        target_score = 60;
}


void HarvestSpriteAnimalCareCore::ResetState()
{
    selection_index = 0;
    for (i32 i = 0; i < 5; ++i) {
        chicken_phases[i] = ANIMAL_CARE_CHICKEN_IDLE;
        feed_states[i] = ANIMAL_CARE_FEED_IDLE;
        timers[i] = 0;
        chicken_y[i] = 112;
        chicken_phase_frames[i] = 0;
        needs_wait_interval[i] = true;
        chicken_reentry_frames[i] = 0;
        counters[i] = 0;
        chicken_graphics_dirty[i] = 1;
        phase_flags[i] = 1;
        feed_count_pending[i] = 1;
    }
    feed_cursor_x = 120;
    seconds_remaining = 60;
    feed_action_frames = 0;
    feeds_counted = 0;
    feeding_mistakes = 0;
    feed_slot_index = 2;
    phase = 0;
    animations_paused = 0;
    result_phase = 0;
    feed_action_ready = 1;
    animation_dirty = 1;
    show_score_summary = 0;
    show_result_sprite = 0;
    succeeded = 0;
}

extern "C" u16 GetAnimalCareInstructionPortrait(HarvestSpriteAnimalCareCore const *);
extern "C" void UpdateAnimalCareFeedSlotIndex(HarvestSpriteAnimalCareCore *);

// Preserve the zero register used for the idle state across the slot lookup.
static inline u32 MoveTutorialFeedCursor(u8 * cursor, u32 next)
{
    u32 zero = (reinterpret_cast<uptr>(cursor) >> 16) >> 16;
    *cursor = next;
    return zero;
}

void HarvestSpriteAnimalCareCore::RunInstructions()
{
    enum Lesson {
        OfferExplanation,
        OpenIntroduction,
        Introduction,
        FeedingExample,
        MissedFeeds,
        TimedFeeds,
        AskToRepeat,
        OpenStartMessage,
        StartMessage,
    };

    i32 lesson = OfferExplanation;
    i32 message_pauses = 0;
    i32 frame = 0;
    i32 wait_frames[5];
    i32 counters[5];
    u8 fed[5];
    i32 hunger_delays[5];
    i32 feeding_order[5];
    i32 slot;

    for (slot = 0; slot < 5; ++slot) {
        counters[slot] = 0;
        fed[slot] = 0;
    }

    i32 all_outside = 0;
    i32 feeding_pause = 0;
    memcpy(hunger_delays, gUnk_080B0BB8FirstValues, sizeof(hunger_delays));
    memcpy(feeding_order, gUnk_080B0BB8SecondValues, sizeof(feeding_order));
    i32 order_index = 0;
    i32 feeding_shown = 0;
    i32 show_missed_feeds = 0;
    i32 show_timed_feeds = 0;
    i32 first_finished = 0;
    i32 second_finished = 0;

    {
        // Stage DISPCNT through a halfword before publishing it to the display shadow.
        u16 * control = &GetHardwareDisplayState(&state)->registers.control.dispcnt;
        u16 display_flags;
        u16 * flags = &display_flags;
        *control = *flags =
            DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON;
    }
    {
        UiStateOwner * window = ui_state.Get();
        HardwareInputState * input = &GetHardwareCoreState(&state)->input;
        HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&state);
        HardwareDisplayState * display = GetHardwareDisplayState(&state);
        HardwareLinkedList * commands = GetHardwareCommandList(&state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&state);
        HardwareMusicPlayerSlot * music = &music_player_1;
        window->Update(input, sprites, display, commands, interrupts, music);
    }
    UiStateOwner * portrait_window = ui_state.Get();
    u16 portrait = GetAnimalCareInstructionPortrait(this);
    portrait_window->ShowPortrait(portrait);

    while (phase == 0) {
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&state);
        i32 previous_state = ui_state.Get()->GetState();
        u32 window_state;
        {
            UiStateOwner * window = ui_state.Get();
            HardwareInputState * input = &GetHardwareCoreState(&state)->input;
            HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&state);
            HardwareDisplayState * display = GetHardwareDisplayState(&state);
            HardwareLinkedList * commands = GetHardwareCommandList(&state);
            HardwareInterruptList * interrupts = GetHardwareInterruptList(&state);
            HardwareMusicPlayerSlot * music = &music_player_1;
            window_state = window->Update(input, sprites, display, commands, interrupts, music);
        }

        switch (window_state) {
        case 0:
            if (lesson == StartMessage)
                phase = 1;
            else if (lesson == MissedFeeds) {
                show_missed_feeds = 1;
                if (first_finished) {
                    OpenUiWindow(ui_state.Get());
                    lesson = TimedFeeds;
                    frame = 0;
                    for (slot = 0; slot < 5; ++slot) {
                        chicken_phases[slot] = ANIMAL_CARE_CHICKEN_WAITING;
                        chicken_graphics_dirty[slot] = 1;
                    }
                }
            } else if (lesson == TimedFeeds) {
                show_timed_feeds = 1;
                if (second_finished) {
                    ResetState();
                    OpenUiWindow(ui_state.Get());
                    lesson = AskToRepeat;
                    frame = 0;
                    HardwareBlendObject * fade = blend.object;
                    if (!blend.IsQueued()) {
                        {
                            u32 step = 0x889;
                            HardwareBlendController * controller = &fade->blend;
                            controller->End(step, 1, true);
                        }
                        GetHardwareCommandList(&state)->Append(blend.object);
                    }
                    while (blend.IsQueued()) {
                        UpdateHardwareFrame(this);
                        DrawAnimalCareMinigameFrame(this);
                    }
                    {
                        HardwareBlendObject * fade = blend.object;
                        u32 step = 0x889;
                        fade->blend.Begin(step, 1, true);
                    }
                    GetHardwareCommandList(&state)->Append(blend.object);
                }
            } else {
                OpenUiWindow(ui_state.Get());
                if (lesson != OfferExplanation && lesson != AskToRepeat) {
                    ++lesson;
                    frame = 0;
                    if (lesson != Introduction && lesson != StartMessage) {
                        for (slot = 0; slot < 5; ++slot) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_WAITING;
                            chicken_graphics_dirty[slot] = 1;
                        }
                    }
                }
                if (lesson == MissedFeeds) {
                    {
                        u32 variation = 60;
                        i32 * delay = wait_frames;
                        for (slot = 4; slot >= 0; --slot)
                            *delay++ = ((variation * static_cast<u16>(rand())) >> 16) + 120;
                    }
                    {
                        AnimalCareFeedState idle = ANIMAL_CARE_FEED_IDLE;
                        for (slot = 4; slot >= 0; --slot)
                            feed_states[slot] = idle;
                    }
                    slot = 5;
                    selection_index = 0;
                    animation_dirty = 1;
                    chicken_y[2] = 0x70;
                    timers[2] = 0;
                    feed_states[2] = ANIMAL_CARE_FEED_IDLE;
                }
            }
            break;
        case 3:
            switch (previous_state) {
            default:
                CloseUiWindow(ui_state.Get());
                break;
            case 1:
                switch (lesson) {
                case OfferExplanation:
                    SetUiWindowPromptChoices(
                        ui_state.Get(), gText_HarvestSpriteMiniGame_AnimalHusbandry_ExplanationQuestion,
                        gText_HarvestSpriteMiniGame_AnimalHusbandry_Yes,
                        gText_HarvestSpriteMiniGame_AnimalHusbandry_No, 0, 0, 0);
                    break;
                case Introduction:
                    SetUiWindowText(ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_AnimalHusbandry_Introduction);
                    break;
                case FeedingExample:
                    SetUiWindowText(ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_AnimalHusbandry_FeedingInstructions);
                    break;
                case MissedFeeds:
                    SetUiWindowText(
                        ui_state.Get(),
                        gText_HarvestSpriteMiniGame_AnimalHusbandry_ChickenBehaviorInstructions);
                    break;
                case TimedFeeds:
                    SetUiWindowText(ui_state.Get(),
                                    gText_HarvestSpriteMiniGame_AnimalHusbandry_WatchInstructions);
                    break;
                case AskToRepeat:
                    SetUiWindowPromptChoices(
                        ui_state.Get(), gText_HarvestSpriteMiniGame_AnimalHusbandry_UnderstandQuestion,
                        gText_HarvestSpriteMiniGame_AnimalHusbandry_UnderstandYes,
                        gText_HarvestSpriteMiniGame_AnimalHusbandry_UnderstandAgain, 0, 0, 0);
                    break;
                case StartMessage:
                    SetUiWindowText(ui_state.Get(), gText_HarvestSpriteMiniGame_AnimalHusbandry_Start);
                    break;
                }
                break;
            case 6:
                switch (ui_state.Get()->GetChoiceResult()) {
                case 1:
                    if (lesson == OfferExplanation)
                        lesson = OpenIntroduction;
                    else if (lesson == AskToRepeat)
                        lesson = OpenStartMessage;
                    break;
                case 2:
                    if (lesson == OfferExplanation)
                        lesson = OpenStartMessage;
                    else if (lesson == AskToRepeat) {
                        lesson = OpenIntroduction;
                        message_pauses = 0;
                        frame = 0;
                        for (slot = 0; slot < 5; ++slot) {
                            counters[slot] = 0;
                            fed[slot] = 0;
                        }
                        all_outside = 0;
                        feeding_pause = 0;
                        order_index = 0;
                        show_missed_feeds = 0;
                        show_timed_feeds = 0;
                        first_finished = 0;
                        second_finished = 0;
                        feeding_shown = 0;
                    }
                    break;
                }
                break;
            case 4:
            case 5:
                break;
            }
            break;
        case 4:
            if (lesson == FeedingExample && previous_state == 5) {
                ++message_pauses;
                if (!feeding_shown && message_pauses == 2)
                    ui_state.Get()->DisableResume();
            }
            break;
        case 5:
        case 6:
            break;
        }


        // Advance the example in lockstep with the instruction window.
        switch (lesson) {
        case OfferExplanation:
            break;
        case FeedingExample: {
            // The completed scan leaves slot at five. The indexed byte then belongs to phase_flags[0].
            if (frame == 0) {
                selection_index = 3;
                animation_dirty = 1;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_WAITING;
                chicken_graphics_dirty[2] = 1;
                music_player_2.Start(AUDIO_SFX_THROW_ITEM);
            } else if (frame == 30) {
                timers[2] = 1;
                phase_flags[2] = 1;
                music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
            }

            else if (frame == 60) {
                timers[2] = 0;
                selection_index = 0;
                animation_dirty = 1;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_WAITING;
                {
                    u8 * flags = reinterpret_cast<u8 *>(this)
                                 + offsetof(HarvestSpriteAnimalCareCore, chicken_graphics_dirty);
                    flags[slot] = 1;
                }
            } else if (frame == 90) {
                feed_states[2] = ANIMAL_CARE_FEED_REQUESTED;
                selection_index = 3;
                animation_dirty = 1;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_HUNGRY;
                {
                    u8 * flags = reinterpret_cast<u8 *>(this)
                                 + offsetof(HarvestSpriteAnimalCareCore, chicken_graphics_dirty);
                    flags[slot] = 1;
                }
                music_player_2.Start(AUDIO_SFX_THROW_ITEM);
            } else if (frame == 120) {
                feed_states[2] = ANIMAL_CARE_FEED_IDLE;
                timers[2] = 2;
                phase_flags[2] = 1;
                selection_index = 0;
                animation_dirty = 1;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_WAITING;
                {
                    u8 * flags = reinterpret_cast<u8 *>(this)
                                 + offsetof(HarvestSpriteAnimalCareCore, chicken_graphics_dirty);
                    flags[slot] = 1;
                }
                music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
            } else if (frame == 150) {
                timers[2] = 0;
            } else if (frame == 180) {
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_HUNGRY;
                {
                    u8 * flags = reinterpret_cast<u8 *>(this)
                                 + offsetof(HarvestSpriteAnimalCareCore, chicken_graphics_dirty);
                    flags += slot;
                    AnimalCareFeedState request = ANIMAL_CARE_FEED_REQUESTED;
                    *flags = request;
                    feed_states[2] = request;
                }
            } else if (frame == 210) {
                feed_states[2] = ANIMAL_CARE_FEED_HIDDEN;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_LEAVING;
                chicken_graphics_dirty[2] = 1;
                music_player_2.Start(AUDIO_SEQUENCE_166);
            } else if (frame == 240) {
                selection_index = 3;
                {
                    u8 * next = &animation_dirty;
                    AnimalCareFeedState cleared = ANIMAL_CARE_FEED_IDLE;
                    u32 value = 1;
                    *next = value;
                    feed_states[2] = cleared;
                }
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_ENTERING;
                chicken_graphics_dirty[2] = 1;
                music_player_2.Start(AUDIO_SFX_THROW_ITEM);
            } else if (frame == 270) {
                selection_index = 0;
                animation_dirty = 1;
                chicken_phases[2] = ANIMAL_CARE_CHICKEN_WAITING;
                chicken_graphics_dirty[2] = 1;
                timers[2] = 2;
                phase_flags[2] = 1;
                music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
            } else if (frame == 300) {
                timers[2] = 0;
                ui_state.Get()->EnableResume();
                frame = -1;
                feeding_shown = 1;
            }
            // Keep the original word-sized comparisons for the chicken phases.
            if (static_cast<i32>(chicken_phases[2]) == ANIMAL_CARE_CHICKEN_LEAVING)
                ++chicken_y[2];
            else if (static_cast<i32>(chicken_phases[2]) == ANIMAL_CARE_CHICKEN_ENTERING)
                --chicken_y[2];
            ++frame;
        } break;

        // In the first example, wait for all five chickens before moving the cursor.
        case MissedFeeds:
            if (show_missed_feeds) {
                for (slot = 0; slot < 5; ++slot) {
                    switch (chicken_phases[slot]) {
                    case ANIMAL_CARE_CHICKEN_WAITING:
                        if (++counters[slot] == (wait_frames[slot] >> 1)) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_HUNGRY;
                            chicken_graphics_dirty[slot] = 1;
                            counters[slot] = 0;
                            feed_states[slot] = ANIMAL_CARE_FEED_REQUESTED;
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_HUNGRY:
                        if (++counters[slot] == (wait_frames[slot] >> 1)) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_LEAVING;
                            chicken_graphics_dirty[slot] = 1;
                            counters[slot] = 0;
                            feed_states[slot] = ANIMAL_CARE_FEED_HIDDEN;
                            music_player_2.Start(AUDIO_SEQUENCE_166);
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_OUTSIDE:
                        if (fed[slot] && ++counters[slot] == 120) {
                            counters[slot] = 0;
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_ENTERING;
                            chicken_graphics_dirty[slot] = 1;
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_ENTERING:
                        if (--chicken_y[slot] == 0x70) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_IDLE;
                            chicken_graphics_dirty[slot] = 1;
                            timers[slot] = 2;
                            phase_flags[slot] = 1;
                            music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_LEAVING:
                        if (++chicken_y[slot] == 0xA8) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_OUTSIDE;
                            chicken_graphics_dirty[slot] = 1;
                            timers[slot] = 1;
                            phase_flags[slot] = 1;
                            music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                        }
                        break;
                    }
                }
                if (!all_outside) {
                    for (slot = 0;
                         slot < 5
                         && static_cast<i32>(chicken_phases[slot]) == ANIMAL_CARE_CHICKEN_OUTSIDE;
                         ++slot) {
                    }
                    if (slot == 5) {
                        all_outside = 1;
                        selection_index = 1;
                        animation_dirty = 1;
                    }
                } else {
                    i32 action = selection_index;
                    switch (action) {
                    case 0:
                        break;
                    case 1: {
                        u32 idle = MoveTutorialFeedCursor(&feed_cursor_x, feed_cursor_x - 2);
                        UpdateAnimalCareFeedSlotIndex(this);
                        if (feed_slot_index == 0) {
                            selection_index = 3;
                            animation_dirty = action;
                            feed_states[0] = static_cast<AnimalCareFeedState>(idle);
                            fed[0] = action;
                            music_player_2.Start(AUDIO_SFX_THROW_ITEM);
                        } else if (feed_slot_index == 2) {
                            selection_index = idle;
                            animation_dirty = action;
                        }
                        break;
                    }
                    case 2: {
                        u32 idle = MoveTutorialFeedCursor(&feed_cursor_x, feed_cursor_x + 2);
                        UpdateAnimalCareFeedSlotIndex(this);
                        if (feed_slot_index != 0 && feed_slot_index != 5) {
                            selection_index = 3;
                            animation_dirty = 1;
                            i32 target = feed_slot_index;
                            feed_states[target] = static_cast<AnimalCareFeedState>(idle);
                            fed[target] = 1;
                            music_player_2.Start(AUDIO_SFX_THROW_ITEM);
                        }
                        break;
                    }
                    case 3:
                        if (++feeding_pause > 30) {
                            if (feed_slot_index != 4)
                                selection_index = 2;
                            else
                                selection_index = 1;
                            animation_dirty = 1;
                            feeding_pause = 0;
                        }
                        break;
                    }
                }
                first_finished = 1;
                for (slot = 0; slot < 5; ++slot) {
                    if (static_cast<i32>(chicken_phases[slot]) != ANIMAL_CARE_CHICKEN_IDLE) {
                        first_finished = 0;
                        break;
                    }
                }
            }
            break;

        // In the second example, feed each chicken in the scheduled order.
        case TimedFeeds:
            if (show_timed_feeds) {
                if (frame == 0) {
                    frame = 1;
                    wait_frames[0] = 120;
                    wait_frames[1] = 210;
                    wait_frames[2] = 180;
                    wait_frames[3] = 210;
                    wait_frames[4] = 60;
                    feed_slot_index = 4;
                    {
                        u8 * next = &feed_cursor_x;
                        i32 idle = 0;
                        u8 x = 0xA8;
                        *next = x;
                        selection_index = idle;
                    }
                    animation_dirty = 1;
                    feeding_pause = 0;
                    {
                        // The signed comparison includes the first byte. The folded zero keeps
                        // the end address separate from the loop cursor in Thumb code.
                        i32 start = reinterpret_cast<i32>(fed);
                        i32 address = start + 4 + ((reinterpret_cast<uptr>(this) >> 16) >> 16);
                        do
                            *reinterpret_cast<u8 *>(address) = 0;
                        while (--address >= start);
                    }
                }
                for (slot = 0; slot < 5; ++slot) {
                    switch (chicken_phases[slot]) {
                    case ANIMAL_CARE_CHICKEN_WAITING:
                        if (++counters[slot] == wait_frames[slot]) {
                            counters[slot] = 0;
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_HUNGRY;
                            chicken_graphics_dirty[slot] = 1;
                            feed_states[slot] = ANIMAL_CARE_FEED_REQUESTED;
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_HUNGRY:
                        if (++counters[slot] == hunger_delays[slot]) {
                            counters[slot] = 0;
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_LEAVING;
                            chicken_graphics_dirty[slot] = 1;
                            feed_states[slot] = ANIMAL_CARE_FEED_HIDDEN;
                            music_player_2.Start(AUDIO_SEQUENCE_166);
                        }
                        if (fed[slot]) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_IDLE;
                            chicken_graphics_dirty[slot] = 1;
                            timers[slot] = 2;
                            phase_flags[slot] = 1;
                            music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_LEAVING:
                        if (++chicken_y[slot] == 0xA8) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_OUTSIDE;
                            chicken_graphics_dirty[slot] = 1;
                            timers[slot] = 1;
                            phase_flags[slot] = 1;
                            music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
                        }
                        if (fed[slot]) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_ENTERING;
                            chicken_graphics_dirty[slot] = 1;
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_ENTERING:
                        if (--chicken_y[slot] == 0x70) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_IDLE;
                            chicken_graphics_dirty[slot] = 1;
                            timers[slot] = 2;
                            phase_flags[slot] = 1;
                            music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
                        }
                        break;
                    case ANIMAL_CARE_CHICKEN_OUTSIDE:
                        if (fed[slot]) {
                            chicken_phases[slot] = ANIMAL_CARE_CHICKEN_ENTERING;
                            chicken_graphics_dirty[slot] = 1;
                        }
                        break;
                    }
                }

                // Keep the action field in memory until the second demonstration starts its move.
                asm("" : : "m"(selection_index));
                i32 action = selection_index;
                switch (action) {
                case 0: {
                    i32 target = feeding_order[order_index];
                    if (static_cast<i32>(chicken_phases[target]) > ANIMAL_CARE_CHICKEN_WAITING) {
                        selection_index = 3;
                        animation_dirty = 1;
                        fed[target] = 1;
                        feed_states[feeding_order[order_index]] = ANIMAL_CARE_FEED_IDLE;
                        music_player_2.Start(AUDIO_SFX_THROW_ITEM);
                    }
                    break;
                }
                case 1: {
                    u32 idle = MoveTutorialFeedCursor(&feed_cursor_x, feed_cursor_x - 2);
                    UpdateAnimalCareFeedSlotIndex(this);
                    if (feed_slot_index == feeding_order[order_index]) {
                        selection_index = idle;
                        animation_dirty = action;
                    }
                    break;
                }
                case 2: {
                    u32 idle = MoveTutorialFeedCursor(&feed_cursor_x, feed_cursor_x + 2);
                    UpdateAnimalCareFeedSlotIndex(this);
                    if (feed_slot_index == feeding_order[order_index]) {
                        selection_index = idle;
                        animation_dirty = 1;
                    }
                    break;
                }
                case 3:
                    if (++feeding_pause == 30) {
                        feeding_pause = 0;
                        if (order_index == 0 || order_index == 2)
                            selection_index = 1;
                        else if (order_index == 1 || order_index == 3)
                            selection_index = 2;
                        animation_dirty = 1;
                        ++order_index;
                    }
                    break;
                }
                second_finished = 1;
                for (slot = 0; slot < 5; ++slot) {
                    if (static_cast<i32>(chicken_phases[slot]) != ANIMAL_CARE_CHICKEN_IDLE) {
                        second_finished = 0;
                        break;
                    }
                }
            }
            break;
        }
        AdvanceAnimalCareSlotCounters(this);
        DrawAnimalCareMinigameFrame(this);
    }
}

extern "C" void ShowAnimalCareMinigameTargetScore(HarvestSpriteAnimalCareCore * core)
{
#if defined(REGION_JP)
    enum {
        DigitCapacity = 8,
        PrefixBytes = 10, PrefixCapacity = 12,
        SuffixBytes = 18, SuffixCapacity = 20,
    };
#elif defined(REGION_US) || defined(REGION_EU)
    enum {
        DigitCapacity = 4,
        PrefixBytes = 6, PrefixCapacity = 8,
        LeadBytes = 14, LeadCapacity = 16,
        SuffixBytes = 10, SuffixCapacity = 12,
    };
#elif defined(REGION_DE)
    enum {
        DigitCapacity = 4,
        PrefixBytes = 6, PrefixCapacity = 8,
        LeadBytes = 14, LeadCapacity = 16,
        SuffixBytes = 11, SuffixCapacity = 12,
    };
#endif
    struct ScorePrompt {
        char digits[DigitCapacity];
        char prefix_copy[PrefixCapacity];
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
        char lead_copy[LeadCapacity];
#endif
        char suffix_copy[SuffixCapacity];
        char message[36];
        u16 display_flags;
        i32 score_pending;
        i32 elapsed_frames;
    } prompt;

#if defined(REGION_JP)
    FormatFullWidthDecimal(core->target_score, prompt.digits, 0);
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    FormatSignedDecimal(core->target_score, prompt.digits, 0);
#endif

    // Form each stack-buffer argument before loading its source symbol.
    register char * prefix_copy_buffer asm("r0") = prompt.prefix_copy;
    asm("" : "+l"(prefix_copy_buffer));
    register char const * prefix asm("r4") = gText_HarvestSpriteMiniGame_AnimalHusbandry_ScorePrefix;
    memcpy(prefix_copy_buffer, prefix, PrefixBytes);
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    register char * lead_copy_buffer asm("r0") = prompt.lead_copy;
    asm("" : "+l"(lead_copy_buffer));
    register char const * lead asm("r6") = gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreResultPrefix;
    memcpy(lead_copy_buffer, lead, LeadBytes);
#endif
    register char * suffix_copy_buffer asm("r0") = prompt.suffix_copy;
    asm("" : "+l"(suffix_copy_buffer));
#if defined(REGION_JP)
    register char const * suffix asm("r6") = gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreResultSuffix;
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    register char const * suffix asm("r8") = gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreResultSuffix;
#endif
    memcpy(suffix_copy_buffer, suffix, SuffixBytes);

    // Keep the concatenation pointer separate from the later window argument.
    char * message = prompt.message;
    asm("" : "+l"(message));
#if defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    typedef u16 PrefixTail;
    // Preserve both prefix writes with the original word and tail widths.
    u32 const control = *reinterpret_cast<u32 const *>(prefix);
    *reinterpret_cast<volatile u32 *>(prompt.message) = control;
    PrefixTail const tail = *reinterpret_cast<PrefixTail const *>(prefix + sizeof(control));
    *reinterpret_cast<volatile PrefixTail *>(message + sizeof(control)) = tail;
    *reinterpret_cast<volatile u32 *>(prompt.message) = control;
    *reinterpret_cast<volatile PrefixTail *>(message + sizeof(control)) = tail;
    strcat(message, lead);
#elif defined(REGION_JP)
    // Copy the Japanese control prefix twice, using two words and a halfword each time.
    asm volatile("add r1, %1, #0\n"
        "add r0, %0, #0\n"
        "ldmia r0!, {r2, r3}\n"
        "stmia r1!, {r2, r3}\n"
        "ldrh r0, [r0]\n"
        "strh r0, [r1]\n"
        "add r0, %1, #0\n"
        "ldmia %0!, {r1, r2}\n"
        "stmia r0!, {r1, r2}\n"
        "ldrh r1, [%0]\n"
        "strh r1, [r0]\n"
        : "+l"(prefix)
        : "l"(message)
        : "r0", "r1", "r2", "r3", "cc", "memory");
#endif
    strcat(message, prompt.digits);
    strcat(message, suffix);

    // Keep the two counter initializations in the original scratch registers.
    register i32 pending_value asm("r3") = 1;
    asm("" : "+l"(pending_value));
    prompt.score_pending = pending_value;
    register i32 first_frame asm("r0") = 0;
    asm("" : "+l"(first_frame));
    prompt.elapsed_frames = first_frame;
    {
        u16 * shadow = &GetHardwareDisplayState(&core->state)->registers.control.dispcnt;
        enum {
            DisplayFlags = DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON
                         | DISPCNT_BG2_ON | DISPCNT_OBJ_ON,
        };
        // Form the local halfword address before expanding the display mask.
        register u16 * flags asm("r2") = &prompt.display_flags;
        asm("" : "+l"(flags));
        register u16 value asm("r1");
        asm("mov r3, %1\n\tlsl r3, r3, #5\n\tadd %0, r3, #0"
            : "=l"(value) : "I"(DisplayFlags >> 5) : "r3", "cc");
        *flags = value;
        *shadow = value;
    }

    {
        // Retain the window owner across the portrait and first window update.
        register u32 owner_offset asm("r0") = offsetof(HarvestSpriteAnimalCareCore, ui_state);
        register GameSceneTalkWindowOwner * owner asm("r4");
        asm("add %0, %1, %2" : "=l"(owner) : "l"(core), "l"(owner_offset));
        HideUiWindowPortrait(owner->Get());
        // Preserve the callee-saved registers for the first frame arguments.
        register UiStateOwner * window asm("sl") = owner->Get();
        asm("" : "+r"(window));
        register HardwareCoreState * hardware asm("sb") = GetHardwareCoreState(&core->state);
        asm("" : "+r"(hardware));
        register HardwareSpriteBufferState * sprites asm("r8") = GetHardwareSpriteBuffer(&core->state);
        asm("" : "+r"(sprites));
        register HardwareDisplayState * display asm("r6") = GetHardwareDisplayState(&core->state);
        asm("" : "+l"(display));
        HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
        HardwareMusicPlayerSlot * music = &core->music_player_1;
        window->Update(&hardware->input, sprites, display, commands, interrupts, music);
    }

    // Start with the same draw and phase check used after each update.
    u32 phase;
    goto draw_frame;
    do {
        {
            UpdateHardwareFrame(core);
            UpdateHardwareInput(&core->state);
            // Keep the owner slot across GetState and the window update.
            register u32 owner_offset asm("r0") = offsetof(HarvestSpriteAnimalCareCore, ui_state);
            register GameSceneTalkWindowOwner * owner asm("r4");
            asm("add %0, %1, %2" : "=l"(owner) : "l"(core), "l"(owner_offset));
            i32 previous_state = owner->Get()->GetState();
            UiStateOwner * window = owner->Get();
            HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
            HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
            HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
            HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
            HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
            HardwareMusicPlayerSlot * music = &core->music_player_1;
            u32 next_state = window->Update(&hardware->input, sprites, display, commands, interrupts, music);
            switch (next_state) {
            case 0: {
                // Preserve the distinct load used for the close-or-open decision.
                register i32 pending asm("r3") = prompt.score_pending;
                asm("" : "+l"(pending));
                if (pending == 0)
                    core->phase = 2;
                else
                    OpenUiWindow(core->ui_state.Get());
                break;
            }
            case 3:
                if (previous_state == 1) {
                    // Keep the same slot for the text and resume calls.
                    register u32 owner_offset asm("r3") = offsetof(HarvestSpriteAnimalCareCore, ui_state);
                    register GameSceneTalkWindowOwner * owner asm("r4");
                    asm("add %0, %1, %2" : "=l"(owner) : "l"(core), "l"(owner_offset));
                    SetUiWindowText(owner->Get(), prompt.message);
                    owner->Get()->DisableResume();
                    // Store the cleared pending flag from the return register.
                    register i32 shown asm("r0") = 0;
                    asm("" : "+l"(shown));
                    prompt.score_pending = shown;
                }
                // Fall through to the timeout while the window is active.
            case 1:
            case 2:
            case 4:
            case 5:
            case 6: {
                // Use the original stack load, increment, and store for the frame counter.
                register i32 frame asm("r1");
                asm("ldr %0, %1\n\tadd %0, #1\n\tstr %0, %1"
                    : "=&l"(frame), "+m"(prompt.elapsed_frames) : : "cc");
                if (frame > 120) {
                    // Reload the owner slot for both timeout calls.
                    register u32 owner_offset asm("r2") = offsetof(HarvestSpriteAnimalCareCore, ui_state);
                    register GameSceneTalkWindowOwner * owner asm("r4");
                    asm("add %0, %1, %2" : "=l"(owner) : "l"(core), "l"(owner_offset));
                    owner->Get()->EnableResume();
                    CloseUiWindow(owner->Get());
                }
                break;
            }
            }
        }
draw_frame:
        DrawAnimalCareMinigameFrame(core);
        {
            register u32 phase_offset asm("r3") = offsetof(HarvestSpriteAnimalCareCore, phase);
            register u32 current_phase asm("r0");
            asm("add %0, %1, %2\n\tldr %0, [%0]"
                : "=l"(current_phase) : "l"(core), "l"(phase_offset) : "memory", "cc");
            phase = current_phase;
        }
    } while (phase == 1);
}


void HarvestSpriteAnimalCareCore::WaitForStart()
{
    i32 frames = 0;
    GetHardwareDisplayState(&this->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
    DrawAnimalCareMinigameFrame(this);
    music_player_2.Start(AUDIO_SFX_MINIGAME_TIME_UP);
    while (phase == 2) {
        UpdateHardwareFrame(this);
        DrawAnimalCareMinigameFrame(this);
        if (++frames > 120)
            phase = 3;
    }
}

asm_unified(
);

extern "C" void RunAnimalCareMinigameRound(HarvestSpriteAnimalCareCore * core)
{
    enum {
        Playing = 3,
        Running = 0,
        Paused = 1,
        FramesPerSecond = 60,
        RoundIndicatorPalette = 3,
        PlaybackDelta = 256,
    };
    i32 frame = 0;
    for (i32 i = 0; i < static_cast<i32>(ARRAY_COUNT(core->chicken_phases)); ++i) {
        core->chicken_phases[i] = ANIMAL_CARE_CHICKEN_WAITING;
        core->chicken_graphics_dirty[i] = 1;
    }
    IndexedResourceHandle * handle = new IndexedResourceHandle(
        core->pause_banner_archive.value, 0, PlaybackDelta);
    if (handle != core->sprite_4B0_handle.value)
        delete core->sprite_4B0_handle.value;
    core->sprite_4B0_handle.value = handle;
    ResolveIndexedResourceHandle(handle, 0);
    core->sprite_4B0_group = core->sprite_4B0_handle.value->GetGroupData();
    DmaTransferDescriptor transfer;
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourceTileRange const & range = core->sprite_4B0_group.tiles;
        IndexedResourceTileUnit const * data = range.GetData();
        u32 tile = core->tiles.unk_08.GetTileIndex();
        u32 length = range.GetByteCount();
        HardwareDmaQueue & destination = *queue;
        transfer.SetCopy(data, OBJ_VRAM_TILES[tile], length);
        destination.PushBack(transfer);
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        IndexedResourcePaletteRange const & range = core->sprite_4B0_group.palettes;
        IndexedResourcePaletteBank const * data = range.GetData();
        u32 length = range.GetByteCount();
        HardwareDmaQueue & destination = *queue;
        DmaTransferDescriptor * command = &transfer;
        void * palette = OBJ_PLTT_BANKS[RoundIndicatorPalette];
        // Keep the Thumb argument order without emitting instructions.
        asm ("" : "+l"(command), "+l"(palette));
        command->SetCopy(data, palette, length);
        destination.PushBack(transfer);
    }

    DrawAnimalCareMinigameFrame(core);

    while (core->phase == Playing) {
        UpdateHardwareFrame(core);
        UpdateHardwareInput(&core->state);
        switch (core->animations_paused) {
        case Running:
            UpdateAnimalCareInput(core);
            UpdateAnimalCareChickenStates(core);
            AdvanceAnimalCareSlotCounters(core);
            ++frame;
            UpdateAnimalCareCountdown(core, frame);
            if (frame == FramesPerSecond)
                frame = 0;
            break;
        case Paused:
            if (GetHardwarePressedKeys(&core->state) & START_BUTTON)
                ToggleAnimalCareAnimationPause(core);
            break;
        }
        DrawAnimalCareMinigameFrame(core);
    }
}

asm_unified(
    ".text\n"
    ".align 2, 0\n"
    "thumb_func_start ShowAnimalCareMinigameResults\n"
    "ShowAnimalCareMinigameResults:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, sb\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
    "sub sp, #0x13c\n"
    "mov sl, r0\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    "ldr r0, .Lanimal_care_18_0224\n"
    "add r0, sl\n"
    "mov r1, sb\n"
    "str r1, [r0]\n"
    "ldr r1, .Lanimal_care_18_0228\n"
    "add r1, sl\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "add r2, sp, #0x1c\n"
    "mov r8, r2\n"
    "mov r3, sp\n"
    "adds r3, #0x28\n"
    "str r3, [sp, #0x110]\n"
    "add r6, sp, #0x2c\n"
    "mov r4, sp\n"
    "adds r4, #0x64\n"
    "str r4, [sp, #0x128]\n"
    "mov r5, sp\n"
    "adds r5, #0x34\n"
    "str r5, [sp, #0x11c]\n"
    "mov r7, sp\n"
    "adds r7, #0x44\n"
    "str r7, [sp, #0x124]\n"
    "mov r0, sp\n"
    "adds r0, #0x30\n"
    "str r0, [sp, #0x118]\n"
    "movs r3, #0\n"
    "ldr r5, .Lanimal_care_18_022c\n"
    "add r5, sl\n"
    "movs r2, #1\n"
    "ldr r1, .Lanimal_care_18_0230\n"
    "add r1, sl\n"
    "ldr r4, .Lanimal_care_18_0234\n"
    "add r4, sl\n"
    ".Lanimal_care_18_0056:\n"
    "ldr r0, [r1]\n"
    "cmp r0, #5\n"
    "beq .Lanimal_care_18_0064\n"
    "str r3, [r1]\n"
    "mov r7, sb\n"
    "adds r0, r5, r7\n"
    "strb r2, [r0]\n"
    ".Lanimal_care_18_0064:\n"
    "str r3, [r1, #0x14]\n"
    "mov r7, sb\n"
    "adds r0, r4, r7\n"
    "strb r2, [r0]\n"
    "adds r1, #4\n"
    "movs r0, #1\n"
    "add sb, r0\n"
    "mov r7, sb\n"
    "cmp r7, #4\n"
    "ble .Lanimal_care_18_0056\n"
    "ldr r2, .Lanimal_care_results_feeds_counted\n"
    "add r2, sl\n"
    "ldrb r0, [r2]\n"
    "subs r0, #5\n"
    "strb r0, [r2]\n"
    "movs r3, #0x91\n"
    "lsls r3, r3, #4\n"
    "add r3, sl\n"
    "ldrb r0, [r2]\n"
    "ldr r4, .Lanimal_care_results_feeding_mistakes\n"
    "add r4, sl\n"
    "ldrb r1, [r4]\n"
    "subs r0, r0, r1\n"
    "str r0, [r3]\n"
    "cmp r0, #0\n"
    "bge .Lanimal_care_18_009c\n"
    "movs r0, #0\n"
    "str r0, [r3]\n"
    ".Lanimal_care_18_009c:\n"
    "ldrb r0, [r2]\n"
    "cmp r0, #0x63\n"
    "bls .Lanimal_care_18_00a6\n"
    "movs r0, #0x63\n"
    "strb r0, [r2]\n"
    ".Lanimal_care_18_00a6:\n"
    "ldrb r0, [r4]\n"
    "cmp r0, #0x63\n"
    "bls .Lanimal_care_18_00b0\n"
    "movs r0, #0x63\n"
    "strb r0, [r4]\n"
    ".Lanimal_care_18_00b0:\n"
    "ldr r0, [r3]\n"
    "cmp r0, #0x63\n"
    "ble .Lanimal_care_18_00ba\n"
    "movs r0, #0x63\n"
    "str r0, [r3]\n"
    ".Lanimal_care_18_00ba:\n"
    "ldrb r0, [r2]\n"
    "str r0, [sp, #0x28]\n"
    "ldrb r0, [r4]\n"
    "str r0, [sp, #0x2c]\n"
    "ldr r0, [r3]\n"
    "str r0, [sp, #0x30]\n"
    "mov r0, r8\n"
    "ldr r1, [sp, #0x110]\n"
    "movs r2, #0xc\n"
    "bl memcpy\n"
    "add r0, sp, #0x10\n"
    "mov r1, r8\n"
    "movs r2, #0xc\n"
    "bl memcpy\n"
    "movs r0, #0\n"
    "str r0, [sp, #0xe0]\n"
    "mov r0, sl\n"
    "bl GetHardwareDisplayState\n"
    "movs r2, #0xba\n"
    "lsls r2, r2, #5\n"
    "adds r1, r2, #0\n"
    "ldr r3, [sp, #0x110]\n"
    "strh r1, [r3]\n"
    "strh r1, [r0]\n"
    "movs r4, #0x83\n"
    "lsls r4, r4, #3\n"
    "add r4, sl\n"
    "ldr r0, [r4]\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0106\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0106\n"
    "movs r1, #3\n"
    "bl _._12UiStateOwner\n"
    ".Lanimal_care_18_0106:\n"
    "movs r0, #0\n"
    "str r0, [r4]\n"
    "movs r0, #4\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "ldr r0, [sp, #0x110]\n"
    "bl __17ObjTileCollection\n"
    "adds r0, r6, #0\n"
    "bl __20ObjPaletteCollection\n"
    "movs r0, #0\n"
    "str r0, [sp]\n"
    "ldr r5, [sp, #0x110]\n"
    "str r5, [sp, #4]\n"
    "str r6, [sp, #8]\n"
    "adds r0, r4, #0\n"
    "movs r1, #0\n"
    "movs r2, #0x18\n"
    "movs r3, #0\n"
    "bl __12UiStateOwnerUiUiUiUiRC17ObjTileCollectionRC20ObjPaletteCollection\n"
    "movs r5, #0x83\n"
    "lsls r5, r5, #3\n"
    "add r5, sl\n"
    "adds r4, r0, #0\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_18_014c\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_014c\n"
    "movs r1, #3\n"
    "bl _._12UiStateOwner\n"
    ".Lanimal_care_18_014c:\n"
    "str r4, [r5]\n"
    "adds r0, r6, #0\n"
    "movs r1, #2\n"
    "bl _._20ObjPaletteCollection\n"
    "ldr r0, [sp, #0x110]\n"
    "movs r1, #2\n"
    "bl _._17ObjTileCollection\n"
    "movs r0, #0x83\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "ldr r0, [r0]\n"
    "mov sb, r0\n"
    "mov r0, sl\n"
    "bl GetHardwareCoreState\n"
    "mov r8, r0\n"
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r6, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareDisplayState\n"
    "adds r5, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareCommandList\n"
    "adds r4, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareInterruptList\n"
    "movs r1, #0x81\n"
    "lsls r1, r1, #4\n"
    "add r1, sl\n"
    "str r4, [sp]\n"
    "str r0, [sp, #4]\n"
    "str r1, [sp, #8]\n"
    "mov r0, sb\n"
    "mov r1, r8\n"
    "adds r2, r6, #0\n"
    "adds r3, r5, #0\n"
    "bl Update__C12UiStateOwnerP18HardwareInputStateP25HardwareSpriteBufferStateP20HardwareDisplayStateP18HardwareLinkedListP21HardwareInterruptListP23HardwareMusicPlayerSlot\n"
    "movs r0, #0\n"
    "ldr r1, [sp, #0x110]\n"
    "movs r2, #0\n"
#if defined(REGION_JP)
    "bl FormatFullWidthDecimal\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bl FormatSignedDecimal\n"
#endif
    "movs r6, #0\n"
    "mov sb, r6\n"
    "ldr r7, [sp, #0x110]\n"
    "str r7, [sp, #0xe4]\n"
    "movs r0, #0x8d\n"
    "lsls r0, r0, #4\n"
    "add r0, sl\n"
    "str r0, [sp, #0xe8]\n"
    ".Lanimal_care_18_01c0:\n"
    "mov r1, sb\n"
    "lsls r4, r1, #6\n"
    "adds r0, r4, r1\n"
    "lsls r5, r0, #2\n"
    "mov r2, sl\n"
    "adds r1, r5, r2\n"
    "add r0, sp, #0x64\n"
    "movs r3, #4\n"
    "strh r3, [r0]\n"
    "movs r7, #2\n"
    "ldr r6, [sp, #0x128]\n"
    "strh r7, [r6, #2]\n"
    "ldr r0, [sp, #0x64]\n"
    "movs r2, #0x88\n"
    "lsls r2, r2, #1\n"
    "adds r1, r1, r2\n"
    "movs r2, #0\n"
    "bl Clear2DGfxBuffer\n"
    "mov r3, sb\n"
    "cmp r3, #1\n"
    "beq .Lanimal_care_18_0240\n"
    "ldr r0, [sp, #0xe4]\n"
    "bl strlen\n"
    "lsls r0, r0, #3\n"
    "movs r2, #0x20\n"
    "subs r2, r2, r0\n"
    "mov r6, sl\n"
    "adds r1, r5, r6\n"
    "movs r3, #5\n"
    "add r0, sp, #0x68\n"
    "movs r7, #4\n"
    "strh r7, [r0]\n"
    "movs r5, #2\n"
    "strh r5, [r0, #2]\n"
    "ldr r0, [sp, #0x68]\n"
    "movs r6, #0x88\n"
    "lsls r6, r6, #1\n"
    "adds r1, r1, r6\n"
    "ldr r7, [sp, #0xe4]\n"
    "str r7, [sp]\n"
    "movs r5, #0\n"
    "str r5, [sp, #4]\n"
    "str r3, [sp, #8]\n"
    "movs r3, #0\n"
    "bl DrawStringTo2DGfxBufferExt\n"
    "b .Lanimal_care_18_0270\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0224: .word 0x844\n"
    ".Lanimal_care_18_0228: .word 0x929\n"
    ".Lanimal_care_18_022c: .word 0x91a\n"
    ".Lanimal_care_18_0230: .word 0x848\n"
    ".Lanimal_care_18_0234: .word 0x91f\n"
    ".Lanimal_care_results_feeds_counted: .word 0x90c\n"
    ".Lanimal_care_results_feeding_mistakes: .word 0x90d\n"
    ".Lanimal_care_18_0240:\n"
    "ldr r0, [sp, #0xe4]\n"
    "bl strlen\n"
    "lsls r0, r0, #3\n"
    "movs r2, #0x20\n"
    "subs r2, r2, r0\n"
    "movs r1, #7\n"
    "add r0, sp, #0x6c\n"
    "movs r6, #4\n"
    "strh r6, [r0]\n"
    "movs r7, #2\n"
    "strh r7, [r0, #2]\n"
    "ldr r0, [sp, #0x6c]\n"
    "ldr r3, [sp, #0xe4]\n"
    "str r3, [sp]\n"
    "movs r5, #0\n"
    "str r5, [sp, #4]\n"
    "str r1, [sp, #8]\n"
    "movs r1, #0x85\n"
    "lsls r1, r1, #2\n"
    "add r1, sl\n"
    "movs r3, #0\n"
    "bl DrawStringTo2DGfxBufferExt\n"
    ".Lanimal_care_18_0270:\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "add r4, sb\n"
    "lsls r4, r4, #2\n"
    "add r4, sl\n"
    "movs r7, #0x88\n"
    "lsls r7, r7, #1\n"
    "adds r4, r4, r7\n"
    "ldr r0, [sp, #0xe8]\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "mov r1, sb\n"
    "lsls r5, r1, #3\n"
    "adds r2, r5, r2\n"
    "lsls r2, r2, #5\n"
    "ldr r3, .Lanimal_care_18_02d4\n"
    "adds r2, r2, r3\n"
    "add r0, sp, #0x34\n"
    "adds r1, r4, #0\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r4, [sp, #0x11c]\n"
    "str r4, [sp, #0xec]\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "str r5, [sp, #0x114]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_18_02d8\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_02c4\n"
    "adds r0, r1, #0\n"
    "adds r1, r4, #0\n"
    "ldm r1!, {r2, r5, r7}\n"
    "stm r0!, {r2, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_02c4:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "mov r3, sb\n"
    "adds r3, #1\n"
    "str r3, [sp, #0x10c]\n"
    "b .Lanimal_care_18_03a4\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_02d4: .word OBJ_VRAM0\n"
    ".Lanimal_care_18_02d8:\n"
    "str r1, [sp, #0x130]\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x74]\n"
    "ldr r0, [r6]\n"
    "adds r4, r1, #0\n"
    "subs r0, r4, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x70]\n"
    "add r1, sp, #0x74\n"
    "add r0, sp, #0x70\n"
    "cmp r4, #1\n"
    "bhs .Lanimal_care_18_02f2\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_18_02f2:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0310\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_0314\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_18_0314\n"
    ".Lanimal_care_18_0310:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_18_0314:\n"
    "adds r4, r0, #0\n"
    "str r4, [sp, #0x134]\n"
    "ldr r2, [r6]\n"
    "adds r3, r4, #0\n"
    "mov r5, sb\n"
    "adds r5, #1\n"
    "str r5, [sp, #0x10c]\n"
    "ldr r7, [sp, #0x130]\n"
    "cmp r2, r7\n"
    "beq .Lanimal_care_18_0342\n"
    ".Lanimal_care_18_0328:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_0338\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0338:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x130]\n"
    "cmp r2, r0\n"
    "bne .Lanimal_care_18_0328\n"
    ".Lanimal_care_18_0342:\n"
    "adds r4, r3, #0\n"
    "ldr r0, [sp, #0x74]\n"
    "cmp r0, #1\n"
    "bne .Lanimal_care_18_035e\n"
    "cmp r4, #0\n"
    "beq .Lanimal_care_18_035a\n"
    "adds r0, r4, #0\n"
    "ldr r1, [sp, #0xec]\n"
    "ldm r1!, {r2, r3, r5}\n"
    "stm r0!, {r2, r3, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_035a:\n"
    "adds r4, #0x10\n"
    "b .Lanimal_care_18_0380\n"
    ".Lanimal_care_18_035e:\n"
    "adds r3, r0, #0\n"
    "adds r2, r4, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_037e\n"
    ".Lanimal_care_18_0366:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_18_0376\n"
    "adds r0, r2, #0\n"
    "ldr r1, [sp, #0xec]\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0376:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_18_0366\n"
    ".Lanimal_care_18_037e:\n"
    "adds r4, r2, #0\n"
    ".Lanimal_care_18_0380:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_18_0390\n"
    ".Lanimal_care_18_038a:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_18_038a\n"
    ".Lanimal_care_18_0390:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0398\n"
    "bl free\n"
    ".Lanimal_care_18_0398:\n"
    "ldr r0, [sp, #0x134]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x134]\n"
    "str r7, [r6]\n"
    "str r4, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_18_03a4:\n"
    "ldr r0, [sp, #0x114]\n"
    "movs r2, #0x89\n"
    "lsls r2, r2, #3\n"
    "adds r1, r0, r2\n"
    "add r1, sl\n"
    "movs r0, #0\n"
    "movs r2, #8\n"
    "bl FillHardwareDma3\n"
    "mov r3, sb\n"
    "cmp r3, #2\n"
    "beq .Lanimal_care_18_03f8\n"
    "ldr r4, [sp, #0x114]\n"
    "add r4, sl\n"
    "movs r5, #0x89\n"
    "lsls r5, r5, #3\n"
    "adds r4, r4, r5\n"
    "ldr r6, [sp, #0xe8]\n"
    "ldr r1, [r6, #4]\n"
    "adds r0, r6, #0\n"
    "bl GetObjTileIndex\n"
    "adds r3, r0, #0\n"
    "ldr r7, [sp, #0x114]\n"
    "adds r3, r3, r7\n"
    "mov r0, sb\n"
    "lsls r2, r0, #4\n"
    "adds r2, #0x6d\n"
    "movs r1, #2\n"
    "str r1, [sp]\n"
    "movs r5, #0\n"
    "str r5, [sp, #4]\n"
    "str r1, [sp, #8]\n"
    "movs r0, #1\n"
    "str r0, [sp, #0xc]\n"
    "add r0, sp, #0x78\n"
    "movs r1, #0x78\n"
    "bl InitializeMosaicSpriteOam\n"
    "ldr r0, [sp, #0x78]\n"
    "ldr r1, [sp, #0x7c]\n"
    "b .Lanimal_care_18_0428\n"
    ".Lanimal_care_18_03f8:\n"
    "movs r4, #0x8b\n"
    "lsls r4, r4, #3\n"
    "add r4, sl\n"
    "ldr r6, [sp, #0xe8]\n"
    "ldr r1, [r6, #4]\n"
    "adds r0, r6, #0\n"
    "bl GetObjTileIndex\n"
    "adds r3, r0, #0\n"
    "adds r3, #0x10\n"
    "mov r7, sb\n"
    "str r7, [sp]\n"
    "movs r0, #0\n"
    "str r0, [sp, #4]\n"
    "str r7, [sp, #8]\n"
    "movs r0, #1\n"
    "str r0, [sp, #0xc]\n"
    "add r0, sp, #0x80\n"
    "movs r1, #0xb8\n"
    "movs r2, #0x8d\n"
    "bl InitializeMosaicSpriteOam\n"
    "ldr r0, [sp, #0x80]\n"
    "ldr r1, [sp, #0x84]\n"
    ".Lanimal_care_18_0428:\n"
    "str r0, [r4]\n"
    "str r1, [r4, #4]\n"
    "ldr r1, [sp, #0x10c]\n"
    "mov sb, r1\n"
    "cmp r1, #2\n"
    "bgt .Lanimal_care_18_0436\n"
    "b .Lanimal_care_18_01c0\n"
    ".Lanimal_care_18_0436:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r1, .Lanimal_care_18_0554\n"
    "add r1, sl\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "movs r7, #0x8c\n"
    "lsls r7, r7, #3\n"
    "add r7, sl\n"
    "ldr r0, [r7]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_18_045e\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_18_045e:\n"
    "str r4, [r7]\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r1, #0\n"
    "movs r0, #0\n"
    "strh r0, [r4]\n"
    "strh r0, [r4, #2]\n"
    "strh r0, [r4, #4]\n"
    "strh r0, [r4, #6]\n"
    "strh r0, [r4, #8]\n"
    "str r0, [r4, #0xc]\n"
    "strb r1, [r4, #0x10]\n"
    "strb r1, [r4, #0x11]\n"
    "str r0, [r4, #0x14]\n"
    "strb r1, [r4, #0x18]\n"
    "ldr r6, .Lanimal_care_18_0558\n"
    "add r6, sl\n"
    "ldr r0, [r6]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_18_048e\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_18_048e:\n"
    "str r4, [r6]\n"
    "ldr r0, [r7]\n"
    "movs r1, #1\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r1, [r6]\n"
    "movs r0, #0x70\n"
    "strh r0, [r1]\n"
    "ldr r1, [r6]\n"
    "movs r0, #0x75\n"
    "strh r0, [r1, #2]\n"
    "ldr r4, [r6]\n"
    "movs r5, #0x8d\n"
    "lsls r5, r5, #4\n"
    "add r5, sl\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "adds r0, #0x24\n"
    "strh r0, [r4, #6]\n"
    "ldr r1, [r6]\n"
    "movs r0, #9\n"
    "strh r0, [r1, #4]\n"
    "ldr r0, [r6]\n"
    "movs r2, #1\n"
    "mov r8, r2\n"
    "mov r3, r8\n"
    "strb r3, [r0, #0x18]\n"
    "movs r4, #0x8d\n"
    "lsls r4, r4, #3\n"
    "add r4, sl\n"
    "ldr r0, [r7]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x44\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x124]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r0, [sp, #0x124]\n"
    "ldm r0!, {r1, r6, r7}\n"
    "stm r4!, {r1, r6, r7}\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r4!, {r2, r3, r6}\n"
    "ldm r0!, {r1, r7}\n"
    "stm r4!, {r1, r7}\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "movs r4, #0x8e\n"
    "lsls r4, r4, #3\n"
    "add r4, sl\n"
    "ldr r7, [r4]\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "ldr r0, [r4]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0522\n"
    "ldrh r3, [r4, #4]\n"
    ".Lanimal_care_18_0522:\n"
    "lsls r2, r2, #5\n"
    "ldr r4, .Lanimal_care_18_055c\n"
    "adds r2, r2, r4\n"
    "add r0, sp, #0x30\n"
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r5, [sp, #0x118]\n"
    "mov sb, r5\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_18_0560\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_054c\n"
    "adds r0, r1, #0\n"
    "adds r1, r5, #0\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_054c:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_18_0626\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0554: .word 0x42c\n"
    ".Lanimal_care_18_0558: .word 0x464\n"
    ".Lanimal_care_18_055c: .word 0x6010480\n"
    ".Lanimal_care_18_0560:\n"
    "str r1, [sp, #0x134]\n"
    "mov r4, r8\n"
    "str r4, [sp, #0x8c]\n"
    "ldr r0, [r6]\n"
    "adds r5, r1, #0\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x88]\n"
    "add r1, sp, #0x8c\n"
    "add r0, sp, #0x88\n"
    "cmp r4, #1\n"
    "bhs .Lanimal_care_18_057a\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_18_057a:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0598\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_059c\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_18_059c\n"
    ".Lanimal_care_18_0598:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_18_059c:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x138]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x134]\n"
    "cmp r2, r7\n"
    "beq .Lanimal_care_18_05c4\n"
    ".Lanimal_care_18_05aa:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_05ba\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_05ba:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x134]\n"
    "cmp r2, r0\n"
    "bne .Lanimal_care_18_05aa\n"
    ".Lanimal_care_18_05c4:\n"
    "adds r5, r3, #0\n"
    "ldr r0, [sp, #0x8c]\n"
    "cmp r0, #1\n"
    "bne .Lanimal_care_18_05e0\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_18_05dc\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_05dc:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_18_0602\n"
    ".Lanimal_care_18_05e0:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_0600\n"
    ".Lanimal_care_18_05e8:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_18_05f8\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_05f8:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_18_05e8\n"
    ".Lanimal_care_18_0600:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_18_0602:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_18_0612\n"
    ".Lanimal_care_18_060c:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_18_060c\n"
    ".Lanimal_care_18_0612:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_061a\n"
    "bl free\n"
    ".Lanimal_care_18_061a:\n"
    "ldr r0, [sp, #0x138]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x138]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_18_0626:\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "movs r2, #0x8f\n"
    "lsls r2, r2, #3\n"
    "add r2, sl\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_0640\n"
    "ldrh r3, [r2, #4]\n"
    ".Lanimal_care_18_0640:\n"
    "adds r6, r4, #0\n"
    "add r0, sp, #0x30\n"
    "ldr r2, .Lanimal_care_18_0670\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r0, [sp, #0x118]\n"
    "mov sb, r0\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_18_0674\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_0666\n"
    "adds r0, r1, #0\n"
    "ldr r1, [sp, #0x118]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0666:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_18_073c\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0670: .word OBJ_PLTT + 9 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_18_0674:\n"
    "str r1, [sp, #0x134]\n"
    "movs r0, #1\n"
    "add r1, sp, #0x94\n"
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x134]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x90\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_18_0690\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_18_0690:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_06ae\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_06b2\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_18_06b2\n"
    ".Lanimal_care_18_06ae:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_18_06b2:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x138]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x134]\n"
    "cmp r2, r7\n"
    "beq .Lanimal_care_18_06da\n"
    ".Lanimal_care_18_06c0:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_06d0\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_06d0:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x134]\n"
    "cmp r2, r0\n"
    "bne .Lanimal_care_18_06c0\n"
    ".Lanimal_care_18_06da:\n"
    "adds r5, r3, #0\n"
    "ldr r1, [sp, #0x94]\n"
    "cmp r1, #1\n"
    "bne .Lanimal_care_18_06f6\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_18_06f2\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_06f2:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_18_0718\n"
    ".Lanimal_care_18_06f6:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_0716\n"
    ".Lanimal_care_18_06fe:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_18_070e\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_070e:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_18_06fe\n"
    ".Lanimal_care_18_0716:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_18_0718:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_18_0728\n"
    ".Lanimal_care_18_0722:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_18_0722\n"
    ".Lanimal_care_18_0728:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0730\n"
    "bl free\n"
    ".Lanimal_care_18_0730:\n"
    "ldr r0, [sp, #0x138]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x138]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_18_073c:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "movs r1, #0x86\n"
    "lsls r1, r1, #3\n"
    "add r1, sl\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "movs r7, #0x91\n"
    "lsls r7, r7, #3\n"
    "add r7, sl\n"
    "ldr r0, [r7]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_18_0766\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_18_0766:\n"
    "str r4, [r7]\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r1, #0\n"
    "movs r0, #0\n"
    "strh r0, [r4]\n"
    "strh r0, [r4, #2]\n"
    "strh r0, [r4, #4]\n"
    "strh r0, [r4, #6]\n"
    "strh r0, [r4, #8]\n"
    "str r0, [r4, #0xc]\n"
    "strb r1, [r4, #0x10]\n"
    "strb r1, [r4, #0x11]\n"
    "str r0, [r4, #0x14]\n"
    "strb r1, [r4, #0x18]\n"
    "ldr r6, .Lanimal_care_18_085c\n"
    "add r6, sl\n"
    "ldr r0, [r6]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_18_0796\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_18_0796:\n"
    "str r4, [r6]\n"
    "ldr r0, [r7]\n"
    "movs r1, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r1, [r6]\n"
    "movs r0, #0x68\n"
    "strh r0, [r1]\n"
    "ldr r1, [r6]\n"
    "movs r0, #0x7d\n"
    "strh r0, [r1, #2]\n"
    "ldr r4, [r6]\n"
    "movs r5, #0x8d\n"
    "lsls r5, r5, #4\n"
    "add r5, sl\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "adds r0, #0x28\n"
    "strh r0, [r4, #6]\n"
    "ldr r1, [r6]\n"
    "movs r0, #0xb\n"
    "strh r0, [r1, #4]\n"
    "ldr r0, [r6]\n"
    "movs r1, #1\n"
    "mov r8, r1\n"
    "mov r2, r8\n"
    "strb r2, [r0, #0x18]\n"
    "movs r4, #0x92\n"
    "lsls r4, r4, #3\n"
    "add r4, sl\n"
    "ldr r0, [r7]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x30\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x118]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r0, [sp, #0x118]\n"
    "ldm r0!, {r3, r6, r7}\n"
    "stm r4!, {r3, r6, r7}\n"
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r6, r7}\n"
    "stm r4!, {r6, r7}\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "movs r4, #0x93\n"
    "lsls r4, r4, #3\n"
    "add r4, sl\n"
    "ldr r7, [r4]\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "ldr r0, [r4]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_082a\n"
    "ldrh r3, [r4, #4]\n"
    ".Lanimal_care_18_082a:\n"
    "lsls r2, r2, #5\n"
    "ldr r0, .Lanimal_care_18_0860\n"
    "adds r2, r2, r0\n"
    "ldr r0, [sp, #0x118]\n"
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r1, [sp, #0x118]\n"
    "mov sb, r1\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_18_0864\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_0854\n"
    "adds r0, r1, #0\n"
    "ldr r1, [sp, #0x118]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0854:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_18_0928\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_085c: .word 0x48c\n"
    ".Lanimal_care_18_0860: .word 0x6010500\n"
    ".Lanimal_care_18_0864:\n"
    "str r1, [sp, #0x134]\n"
    "add r1, sp, #0x9c\n"
    "mov r5, r8\n"
    "str r5, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r7, [sp, #0x134]\n"
    "subs r0, r7, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x98\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_18_0880\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_18_0880:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_089e\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_08a2\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_18_08a2\n"
    ".Lanimal_care_18_089e:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_18_08a2:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x138]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "b .Lanimal_care_18_08c0\n"
    ".Lanimal_care_18_08ac:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_08bc\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_08bc:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    ".Lanimal_care_18_08c0:\n"
    "ldr r0, [sp, #0x134]\n"
    "cmp r2, r0\n"
    "bne .Lanimal_care_18_08ac\n"
    "adds r5, r3, #0\n"
    "ldr r1, [sp, #0x9c]\n"
    "cmp r1, #1\n"
    "bne .Lanimal_care_18_08e2\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_18_08de\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_08de:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_18_0904\n"
    ".Lanimal_care_18_08e2:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_0902\n"
    ".Lanimal_care_18_08ea:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_18_08fa\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_08fa:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_18_08ea\n"
    ".Lanimal_care_18_0902:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_18_0904:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_18_0914\n"
    ".Lanimal_care_18_090e:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_18_090e\n"
    ".Lanimal_care_18_0914:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_091c\n"
    "bl free\n"
    ".Lanimal_care_18_091c:\n"
    "ldr r0, [sp, #0x138]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x138]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_18_0928:\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "movs r2, #0x94\n"
    "lsls r2, r2, #3\n"
    "add r2, sl\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_0942\n"
    "ldrh r3, [r2, #4]\n"
    ".Lanimal_care_18_0942:\n"
    "adds r6, r4, #0\n"
    "add r0, sp, #0x30\n"
    "ldr r2, .Lanimal_care_18_0970\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r0, [sp, #0x118]\n"
    "mov sb, r0\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_18_0974\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_0968\n"
    "adds r0, r1, #0\n"
    "ldr r1, [sp, #0x118]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0968:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_18_0a3c\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0970: .word OBJ_PLTT + 11 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_18_0974:\n"
    "str r1, [sp, #0x134]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xa4\n"
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x134]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xa0\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_18_0990\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_18_0990:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_09ae\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_09b2\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_18_09b2\n"
    ".Lanimal_care_18_09ae:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_18_09b2:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x138]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x134]\n"
    "cmp r2, r7\n"
    "beq .Lanimal_care_18_09da\n"
    ".Lanimal_care_18_09c0:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_09d0\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_09d0:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x134]\n"
    "cmp r2, r0\n"
    "bne .Lanimal_care_18_09c0\n"
    ".Lanimal_care_18_09da:\n"
    "adds r5, r3, #0\n"
    "ldr r1, [sp, #0xa4]\n"
    "cmp r1, #1\n"
    "bne .Lanimal_care_18_09f6\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_18_09f2\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_09f2:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_18_0a18\n"
    ".Lanimal_care_18_09f6:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_0a16\n"
    ".Lanimal_care_18_09fe:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_18_0a0e\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0a0e:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_18_09fe\n"
    ".Lanimal_care_18_0a16:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_18_0a18:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_18_0a28\n"
    ".Lanimal_care_18_0a22:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_18_0a22\n"
    ".Lanimal_care_18_0a28:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0a30\n"
    "bl free\n"
    ".Lanimal_care_18_0a30:\n"
    "ldr r0, [sp, #0x138]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x138]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_18_0a3c:\n"
    "movs r0, #0x91\n"
    "lsls r0, r0, #4\n"
    "add r0, sl\n"
    "ldr r1, .Lanimal_care_18_0a7c\n"
    "add r1, sl\n"
    "ldr r0, [r0]\n"
    "ldrb r1, [r1]\n"
    "cmp r0, r1\n"
    "bge .Lanimal_care_18_0a84\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "movs r1, #0x87\n"
    "lsls r1, r1, #3\n"
    "add r1, sl\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r5, r0, #0\n"
    "ldr r4, .Lanimal_care_18_0a80\n"
    "add r4, sl\n"
    "ldr r0, [r4]\n"
    "cmp r5, r0\n"
    "beq .Lanimal_care_18_0a76\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_18_0a76:\n"
    "str r5, [r4]\n"
    "b .Lanimal_care_18_0ab4\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0a7c: .word 0x90e\n"
    ".Lanimal_care_18_0a80: .word 0x7e4\n"
    ".Lanimal_care_18_0a84:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r1, .Lanimal_care_18_0ba4\n"
    "add r1, sl\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r5, r0, #0\n"
    "ldr r4, .Lanimal_care_18_0ba8\n"
    "add r4, sl\n"
    "ldr r0, [r4]\n"
    "cmp r5, r0\n"
    "beq .Lanimal_care_18_0aaa\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_18_0aaa:\n"
    "str r5, [r4]\n"
    "ldr r1, .Lanimal_care_18_0bac\n"
    "add r1, sl\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    ".Lanimal_care_18_0ab4:\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r1, #0\n"
    "movs r0, #0\n"
    "strh r0, [r4]\n"
    "strh r0, [r4, #2]\n"
    "strh r0, [r4, #4]\n"
    "strh r0, [r4, #6]\n"
    "strh r0, [r4, #8]\n"
    "str r0, [r4, #0xc]\n"
    "strb r1, [r4, #0x10]\n"
    "strb r1, [r4, #0x11]\n"
    "str r0, [r4, #0x14]\n"
    "strb r1, [r4, #0x18]\n"
    "movs r7, #0xfd\n"
    "lsls r7, r7, #3\n"
    "add r7, sl\n"
    "ldr r0, [r7]\n"
    "cmp r4, r0\n"
    "beq .Lanimal_care_18_0ae4\n"
    "bl __builtin_delete\n"
    ".Lanimal_care_18_0ae4:\n"
    "str r4, [r7]\n"
    "ldr r6, .Lanimal_care_18_0ba8\n"
    "add r6, sl\n"
    "ldr r0, [r6]\n"
    "movs r1, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r0, [r7]\n"
    "movs r1, #0x40\n"
    "strh r1, [r0]\n"
    "ldr r0, [r7]\n"
    "strh r1, [r0, #2]\n"
    "ldr r4, [r7]\n"
    "ldr r5, .Lanimal_care_18_0bb0\n"
    "add r5, sl\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "strh r0, [r4, #6]\n"
    "ldr r1, [r7]\n"
    "movs r0, #0xc\n"
    "strh r0, [r1, #4]\n"
    "ldr r0, [r7]\n"
    "movs r1, #1\n"
    "mov r8, r1\n"
    "mov r2, r8\n"
    "strb r2, [r0, #0x18]\n"
    "ldr r4, .Lanimal_care_18_0bb4\n"
    "add r4, sl\n"
    "ldr r0, [r6]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x30\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x118]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r0, [sp, #0x118]\n"
    "ldm r0!, {r3, r6, r7}\n"
    "stm r4!, {r3, r6, r7}\n"
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r6, r7}\n"
    "stm r4!, {r6, r7}\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "ldr r4, .Lanimal_care_18_0bb8\n"
    "add r4, sl\n"
    "ldr r7, [r4]\n"
    "ldr r1, [r5, #4]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "ldr r0, [r4]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0b72\n"
    "ldrh r3, [r4, #4]\n"
    ".Lanimal_care_18_0b72:\n"
    "lsls r2, r2, #5\n"
    "ldr r0, .Lanimal_care_18_0bbc\n"
    "adds r2, r2, r0\n"
    "ldr r0, [sp, #0x118]\n"
    "adds r1, r7, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r1, [sp, #0x118]\n"
    "mov sb, r1\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_18_0bc0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_0b9c\n"
    "adds r0, r1, #0\n"
    "ldr r1, [sp, #0x118]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0b9c:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_18_0c84\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0ba4: .word 0x434\n"
    ".Lanimal_care_18_0ba8: .word 0x7e4\n"
    ".Lanimal_care_18_0bac: .word 0x92c\n"
    ".Lanimal_care_18_0bb0: .word 0x8d8\n"
    ".Lanimal_care_18_0bb4: .word 0x7ec\n"
    ".Lanimal_care_18_0bb8: .word 0x7f4\n"
    ".Lanimal_care_18_0bbc: .word OBJ_VRAM0\n"
    ".Lanimal_care_18_0bc0:\n"
    "str r1, [sp, #0x134]\n"
    "add r1, sp, #0xac\n"
    "mov r5, r8\n"
    "str r5, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r7, [sp, #0x134]\n"
    "subs r0, r7, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xa8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_18_0bdc\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_18_0bdc:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0bfa\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_0bfe\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_18_0bfe\n"
    ".Lanimal_care_18_0bfa:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_18_0bfe:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x138]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "b .Lanimal_care_18_0c1c\n"
    ".Lanimal_care_18_0c08:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_0c18\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0c18:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    ".Lanimal_care_18_0c1c:\n"
    "ldr r0, [sp, #0x134]\n"
    "cmp r2, r0\n"
    "bne .Lanimal_care_18_0c08\n"
    "adds r5, r3, #0\n"
    "ldr r1, [sp, #0xac]\n"
    "cmp r1, #1\n"
    "bne .Lanimal_care_18_0c3e\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_18_0c3a\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0c3a:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_18_0c60\n"
    ".Lanimal_care_18_0c3e:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_0c5e\n"
    ".Lanimal_care_18_0c46:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_18_0c56\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0c56:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_18_0c46\n"
    ".Lanimal_care_18_0c5e:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_18_0c60:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_18_0c70\n"
    ".Lanimal_care_18_0c6a:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_18_0c6a\n"
    ".Lanimal_care_18_0c70:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0c78\n"
    "bl free\n"
    ".Lanimal_care_18_0c78:\n"
    "ldr r0, [sp, #0x138]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x138]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_18_0c84:\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "ldr r2, .Lanimal_care_18_0ccc\n"
    "add r2, sl\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_0c9c\n"
    "ldrh r3, [r2, #4]\n"
    ".Lanimal_care_18_0c9c:\n"
    "adds r6, r4, #0\n"
    "add r0, sp, #0x30\n"
    "ldr r2, .Lanimal_care_18_0cd0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r0, [sp, #0x118]\n"
    "mov sb, r0\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_18_0cd4\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_0cc2\n"
    "adds r0, r1, #0\n"
    "ldr r1, [sp, #0x118]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0cc2:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lanimal_care_18_0d9c\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0ccc: .word 0x7fc\n"
    ".Lanimal_care_18_0cd0: .word OBJ_PLTT + 12 * PLTT_SIZE_4BPP\n"
    ".Lanimal_care_18_0cd4:\n"
    "str r1, [sp, #0x134]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xb4\n"
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x134]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xb0\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_18_0cf0\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_18_0cf0:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0d0e\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_0d12\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_18_0d12\n"
    ".Lanimal_care_18_0d0e:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_18_0d12:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x138]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x134]\n"
    "cmp r2, r7\n"
    "beq .Lanimal_care_18_0d3a\n"
    ".Lanimal_care_18_0d20:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_0d30\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0d30:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x134]\n"
    "cmp r2, r0\n"
    "bne .Lanimal_care_18_0d20\n"
    ".Lanimal_care_18_0d3a:\n"
    "adds r5, r3, #0\n"
    "ldr r1, [sp, #0xb4]\n"
    "cmp r1, #1\n"
    "bne .Lanimal_care_18_0d56\n"
    "cmp r5, #0\n"
    "beq .Lanimal_care_18_0d52\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0d52:\n"
    "adds r5, #0x10\n"
    "b .Lanimal_care_18_0d78\n"
    ".Lanimal_care_18_0d56:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_0d76\n"
    ".Lanimal_care_18_0d5e:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_18_0d6e\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_0d6e:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_18_0d5e\n"
    ".Lanimal_care_18_0d76:\n"
    "adds r5, r2, #0\n"
    ".Lanimal_care_18_0d78:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_18_0d88\n"
    ".Lanimal_care_18_0d82:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_18_0d82\n"
    ".Lanimal_care_18_0d88:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_0d90\n"
    "bl free\n"
    ".Lanimal_care_18_0d90:\n"
    "ldr r0, [sp, #0x138]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x138]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lanimal_care_18_0d9c:\n"
    "mov r0, sl\n"
    "bl PauseAnimalCareAnimations\n"
    "ldr r0, .Lanimal_care_18_0dd4\n"
    "add r0, sl\n"
    "ldr r2, .Lanimal_care_18_0dd8\n"
    "movs r1, #0xcd\n"
    "bl SetVolume__23HardwareMusicPlayerSlotUsUs\n"
    "mov r0, sl\n"
    "bl DrawAnimalCareMinigameFrame\n"
    "movs r0, #0\n"
    "str r0, [sp, #0xf0]\n"
    "movs r1, #0\n"
    "str r1, [sp, #0xf4]\n"
    "ldr r1, [sp, #0x118]\n"
    "movs r2, #0\n"
    "adds r0, r1, #0\n"
    "adds r0, #8\n"
    ".Lanimal_care_18_0dc4:\n"
    "str r2, [r0]\n"
    "subs r0, #4\n"
    "cmp r0, r1\n"
    "bge .Lanimal_care_18_0dc4\n"
    "movs r2, #0\n"
    "str r2, [sp, #0xf8]\n"
    "b .Lanimal_care_18_13a6\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0dd4: .word 0x80c\n"
    ".Lanimal_care_18_0dd8: .word 0xffff\n"
    ".Lanimal_care_18_0ddc:\n"
    "mov r0, sl\n"
    "bl UpdateHardwareFrame\n"
    "mov r0, sl\n"
    "bl UpdateHardwareInput\n"
    "movs r1, #0x84\n"
    "lsls r1, r1, #4\n"
    "add r1, sl\n"
    "ldr r0, [r1]\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_0e08\n"
    "ldr r3, [sp, #0xf0]\n"
    "adds r3, #1\n"
    "str r3, [sp, #0xf0]\n"
    "cmp r3, #0x78\n"
    "beq .Lanimal_care_18_0e00\n"
    "b .Lanimal_care_18_13a0\n"
    ".Lanimal_care_18_0e00:\n"
    "movs r4, #0\n"
    "str r4, [sp, #0xf0]\n"
    "movs r0, #1\n"
    "b .Lanimal_care_18_139e\n"
    ".Lanimal_care_18_0e08:\n"
    "mov r0, sl\n"
    "bl GetHardwareRepeatedKeys\n"
    "str r0, [sp, #0xfc]\n"
    "movs r4, #0x83\n"
    "lsls r4, r4, #3\n"
    "add r4, sl\n"
    "ldr r0, [r4]\n"
    "bl GetState__C12UiStateOwner\n"
    "adds r7, r0, #0\n"
    "ldr r4, [r4]\n"
    "mov sb, r4\n"
    "mov r0, sl\n"
    "bl GetHardwareCoreState\n"
    "mov r8, r0\n"
    "mov r0, sl\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r6, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareDisplayState\n"
    "adds r5, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareCommandList\n"
    "adds r4, r0, #0\n"
    "mov r0, sl\n"
    "bl GetHardwareInterruptList\n"
    "movs r1, #0x81\n"
    "lsls r1, r1, #4\n"
    "add r1, sl\n"
    "str r4, [sp]\n"
    "str r0, [sp, #4]\n"
    "str r1, [sp, #8]\n"
    "mov r0, sb\n"
    "mov r1, r8\n"
    "adds r2, r6, #0\n"
    "adds r3, r5, #0\n"
    "bl Update__C12UiStateOwnerP18HardwareInputStateP25HardwareSpriteBufferStateP20HardwareDisplayStateP18HardwareLinkedListP21HardwareInterruptListP23HardwareMusicPlayerSlot\n"
    "cmp r0, #6\n"
    "bhi .Lanimal_care_18_0ebc\n"
    "lsls r0, r0, #2\n"
    "ldr r1, .Lanimal_care_18_0e70\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0]\n"
    "mov pc, r0\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0e70: .word .Lanimal_care_18_0e74\n"
    ".Lanimal_care_18_0e74:\n"
    ".word .Lanimal_care_18_0e90\n"
    ".word .Lanimal_care_18_0ebc\n"
    ".word .Lanimal_care_18_0ebc\n"
    ".word .Lanimal_care_18_0e9e\n"
    ".word .Lanimal_care_18_0ebc\n"
    ".word .Lanimal_care_18_0ebc\n"
    ".word .Lanimal_care_18_0ebc\n"
    ".Lanimal_care_18_0e90:\n"
    "movs r0, #0x83\n"
    "lsls r0, r0, #3\n"
    "add r0, sl\n"
    "ldr r0, [r0]\n"
    "bl OpenUiWindow\n"
    "b .Lanimal_care_18_0ebc\n"
    ".Lanimal_care_18_0e9e:\n"
    "cmp r7, #1\n"
    "bne .Lanimal_care_18_0ebc\n"
    "movs r4, #0x83\n"
    "lsls r4, r4, #3\n"
    "add r4, sl\n"
    "ldr r0, [r4]\n"
    "ldr r1, .Lanimal_care_18_0ed4\n"
    "bl SetUiWindowText\n"
    "ldr r0, [r4]\n"
    "bl DisableResume__C12UiStateOwner\n"
    "ldr r0, .Lanimal_care_18_0ed8\n"
    "add r0, sl\n"
    "strb r7, [r0]\n"
    ".Lanimal_care_18_0ebc:\n"
    "movs r0, #0x84\n"
    "lsls r0, r0, #4\n"
    "add r0, sl\n"
    "ldr r0, [r0]\n"
    "cmp r0, #2\n"
    "bne .Lanimal_care_18_0eca\n"
    "b .Lanimal_care_18_1328\n"
    ".Lanimal_care_18_0eca:\n"
    "cmp r0, #2\n"
    "bgt .Lanimal_care_18_0edc\n"
    "cmp r0, #1\n"
    "beq .Lanimal_care_18_0ee4\n"
    "b .Lanimal_care_18_13a0\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0ed4: .word gText_HarvestSpriteMiniGame_AnimalHusbandry_ScoreSummary\n"
    ".Lanimal_care_18_0ed8: .word 0x92a\n"
    ".Lanimal_care_18_0edc:\n"
    "cmp r0, #3\n"
    "bne .Lanimal_care_18_0ee2\n"
    "b .Lanimal_care_18_1380\n"
    ".Lanimal_care_18_0ee2:\n"
    "b .Lanimal_care_18_13a0\n"
    ".Lanimal_care_18_0ee4:\n"
    "ldr r0, .Lanimal_care_18_0f80\n"
    "add r0, sl\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_0ef0\n"
    "b .Lanimal_care_18_13a0\n"
    ".Lanimal_care_18_0ef0:\n"
    "ldr r5, [sp, #0xe0]\n"
    "adds r5, #1\n"
    "str r5, [sp, #0xe0]\n"
    "ldr r6, [sp, #0xf8]\n"
    "lsls r6, r6, #2\n"
    "str r6, [sp, #0x108]\n"
    "cmp r5, #0x14\n"
    "beq .Lanimal_care_18_0f02\n"
    "b .Lanimal_care_18_10e0\n"
    ".Lanimal_care_18_0f02:\n"
    "movs r7, #0\n"
    "str r7, [sp, #0xe0]\n"
    "ldr r0, [sp, #0x118]\n"
    "adds r4, r0, r6\n"
    "ldr r0, [r4]\n"
    "adds r0, #1\n"
    "str r0, [r4]\n"
    "ldr r0, .Lanimal_care_18_0f84\n"
    "add r0, sl\n"
    "movs r1, #0xa6\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "ldr r0, [r4]\n"
    "ldr r1, [sp, #0x110]\n"
    "movs r2, #0\n"
#if defined(REGION_JP)
    "bl FormatFullWidthDecimal\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bl FormatSignedDecimal\n"
#endif
    "ldr r1, [sp, #0xf8]\n"
    "lsls r4, r1, #6\n"
    "adds r0, r4, r1\n"
    "lsls r5, r0, #2\n"
    "mov r2, sl\n"
    "adds r1, r5, r2\n"
    "add r0, sp, #0xb8\n"
    "movs r6, #4\n"
    "movs r7, #2\n"
    "strh r6, [r0]\n"
    "strh r7, [r0, #2]\n"
    "ldr r0, [r0]\n"
    "movs r3, #0x88\n"
    "lsls r3, r3, #1\n"
    "adds r1, r1, r3\n"
    "movs r2, #0\n"
    "bl Clear2DGfxBuffer\n"
    "ldr r0, [sp, #0xf8]\n"
    "cmp r0, #1\n"
    "beq .Lanimal_care_18_0f88\n"
    "ldr r0, [sp, #0x110]\n"
    "bl strlen\n"
    "lsls r0, r0, #3\n"
    "movs r2, #0x20\n"
    "subs r2, r2, r0\n"
    "mov r3, sl\n"
    "adds r1, r5, r3\n"
    "movs r3, #5\n"
    "add r0, sp, #0xbc\n"
    "strh r6, [r0]\n"
    "strh r7, [r0, #2]\n"
    "ldr r0, [r0]\n"
    "movs r5, #0x88\n"
    "lsls r5, r5, #1\n"
    "adds r1, r1, r5\n"
    "ldr r6, [sp, #0x110]\n"
    "str r6, [sp]\n"
    "ldr r7, [sp, #0xe0]\n"
    "str r7, [sp, #4]\n"
    "str r3, [sp, #8]\n"
    "movs r3, #0\n"
    "bl DrawStringTo2DGfxBufferExt\n"
    "b .Lanimal_care_18_0fb4\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_0f80: .word 0x92a\n"
    ".Lanimal_care_18_0f84: .word 0x814\n"
    ".Lanimal_care_18_0f88:\n"
    "ldr r0, [sp, #0x110]\n"
    "bl strlen\n"
    "lsls r0, r0, #3\n"
    "movs r2, #0x20\n"
    "subs r2, r2, r0\n"
    "movs r3, #7\n"
    "add r0, sp, #0xc0\n"
    "strh r6, [r0]\n"
    "strh r7, [r0, #2]\n"
    "ldr r0, [r0]\n"
    "movs r1, #0x85\n"
    "lsls r1, r1, #2\n"
    "add r1, sl\n"
    "ldr r5, [sp, #0x110]\n"
    "str r5, [sp]\n"
    "ldr r6, [sp, #0xe0]\n"
    "str r6, [sp, #4]\n"
    "str r3, [sp, #8]\n"
    "movs r3, #0\n"
    "bl DrawStringTo2DGfxBufferExt\n"
    ".Lanimal_care_18_0fb4:\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "ldr r7, [sp, #0xf8]\n"
    "adds r4, r4, r7\n"
    "lsls r4, r4, #2\n"
    "add r4, sl\n"
    "movs r0, #0x88\n"
    "lsls r0, r0, #1\n"
    "adds r4, r4, r0\n"
    "movs r0, #0x8d\n"
    "lsls r0, r0, #4\n"
    "add r0, sl\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "lsls r2, r7, #3\n"
    "adds r2, r2, r0\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "lsls r2, r2, #5\n"
    "ldr r1, .Lanimal_care_18_1014\n"
    "adds r2, r2, r1\n"
    "add r0, sp, #0x3c\n"
    "adds r1, r4, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r2, sp, #0x3c\n"
    "mov sb, r2\n"
    "ldr r1, [r5, #4]\n"
    "ldr r0, [r5, #0xc]\n"
    "mov r3, sb\n"
    "str r3, [sp, #0x120]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_18_1018\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_100c\n"
    "adds r0, r1, #0\n"
    "adds r1, r3, #0\n"
    "ldm r1!, {r4, r6, r7}\n"
    "stm r0!, {r4, r6, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_100c:\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r5, #4]\n"
    "b .Lanimal_care_18_10e0\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_1014: .word OBJ_VRAM0\n"
    ".Lanimal_care_18_1018:\n"
    "str r1, [sp, #0x134]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xc8\n"
    "str r0, [r1]\n"
    "ldr r0, [r5]\n"
    "ldr r2, [sp, #0x134]\n"
    "subs r0, r2, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xc4\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_18_1034\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_18_1034:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_1052\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_1056\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_18_1056\n"
    ".Lanimal_care_18_1052:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_18_1056:\n"
    "adds r6, r0, #0\n"
    "str r6, [sp, #0x138]\n"
    "ldr r2, [r5]\n"
    "adds r3, r6, #0\n"
    "ldr r4, [sp, #0x134]\n"
    "cmp r2, r4\n"
    "beq .Lanimal_care_18_107e\n"
    ".Lanimal_care_18_1064:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_1074\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r6, r7}\n"
    "stm r0!, {r4, r6, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_1074:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r6, [sp, #0x134]\n"
    "cmp r2, r6\n"
    "bne .Lanimal_care_18_1064\n"
    ".Lanimal_care_18_107e:\n"
    "adds r6, r3, #0\n"
    "ldr r1, [sp, #0xc8]\n"
    "cmp r1, #1\n"
    "bne .Lanimal_care_18_109a\n"
    "cmp r6, #0\n"
    "beq .Lanimal_care_18_1096\n"
    "adds r0, r6, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_1096:\n"
    "adds r6, #0x10\n"
    "b .Lanimal_care_18_10bc\n"
    ".Lanimal_care_18_109a:\n"
    "adds r3, r1, #0\n"
    "adds r2, r6, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_10ba\n"
    ".Lanimal_care_18_10a2:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_18_10b2\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r6, r7}\n"
    "stm r0!, {r4, r6, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_10b2:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_18_10a2\n"
    ".Lanimal_care_18_10ba:\n"
    "adds r6, r2, #0\n"
    ".Lanimal_care_18_10bc:\n"
    "ldr r2, [r5, #4]\n"
    "ldr r0, [r5]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_18_10cc\n"
    ".Lanimal_care_18_10c6:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_18_10c6\n"
    ".Lanimal_care_18_10cc:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_10d4\n"
    "bl free\n"
    ".Lanimal_care_18_10d4:\n"
    "ldr r0, [sp, #0x138]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x138]\n"
    "str r1, [r5]\n"
    "str r6, [r5, #4]\n"
    "str r0, [r5, #0xc]\n"
    ".Lanimal_care_18_10e0:\n"
    "ldr r2, [sp, #0x118]\n"
    "ldr r3, [sp, #0x108]\n"
    "adds r0, r2, r3\n"
    "adds r1, r3, #0\n"
    "add r1, sp\n"
    "adds r1, #0x10\n"
    "ldr r2, [r0]\n"
    "ldr r0, [r1]\n"
    "cmp r2, r0\n"
    "bne .Lanimal_care_18_10fa\n"
    "ldr r4, [sp, #0xf8]\n"
    "adds r4, #1\n"
    "str r4, [sp, #0xf8]\n"
    ".Lanimal_care_18_10fa:\n"
    "movs r0, #9\n"
    "ldr r5, [sp, #0xfc]\n"
    "ands r0, r5\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_1106\n"
    "b .Lanimal_care_18_1304\n"
    ".Lanimal_care_18_1106:\n"
    "movs r6, #0\n"
    "mov sb, r6\n"
    "mov r7, sp\n"
    "adds r7, #0x3c\n"
    "str r7, [sp, #0x120]\n"
    "mov r0, sp\n"
    "adds r0, #0xcc\n"
    "str r0, [sp, #0x12c]\n"
    "mov r1, sp\n"
    "adds r1, #0xd0\n"
    "str r1, [sp, #0x100]\n"
    ".Lanimal_care_18_111c:\n"
    "mov r2, sb\n"
    "lsls r0, r2, #2\n"
    "ldr r3, [sp, #0x118]\n"
    "adds r1, r3, r0\n"
    "add r0, sp\n"
    "adds r0, #0x10\n"
    "ldr r0, [r0]\n"
    "str r0, [r1]\n"
    "ldr r1, [sp, #0x110]\n"
    "movs r2, #0\n"
#if defined(REGION_JP)
    "bl FormatFullWidthDecimal\n"
#elif defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
    "bl FormatSignedDecimal\n"
#endif
    "mov r5, sb\n"
    "lsls r4, r5, #6\n"
    "adds r0, r4, r5\n"
    "lsls r5, r0, #2\n"
    "mov r6, sl\n"
    "adds r1, r5, r6\n"
    "add r0, sp, #0xcc\n"
    "movs r7, #4\n"
    "strh r7, [r0]\n"
    "movs r3, #2\n"
    "ldr r2, [sp, #0x12c]\n"
    "strh r3, [r2, #2]\n"
    "ldr r0, [r0]\n"
    "movs r6, #0x88\n"
    "lsls r6, r6, #1\n"
    "adds r1, r1, r6\n"
    "movs r2, #0\n"
    "bl Clear2DGfxBuffer\n"
    "mov r7, sb\n"
    "cmp r7, #1\n"
    "beq .Lanimal_care_18_1196\n"
    "ldr r0, [sp, #0x110]\n"
    "bl strlen\n"
    "lsls r0, r0, #3\n"
    "movs r2, #0x20\n"
    "subs r2, r2, r0\n"
    "mov r0, sl\n"
    "adds r1, r5, r0\n"
    "movs r3, #5\n"
    "movs r6, #4\n"
    "ldr r5, [sp, #0x100]\n"
    "strh r6, [r5]\n"
    "movs r7, #2\n"
    "strh r7, [r5, #2]\n"
    "ldr r0, [r5]\n"
    "movs r5, #0x88\n"
    "lsls r5, r5, #1\n"
    "adds r1, r1, r5\n"
    "ldr r6, [sp, #0x110]\n"
    "str r6, [sp]\n"
    "movs r7, #0\n"
    "str r7, [sp, #4]\n"
    "str r3, [sp, #8]\n"
    "movs r3, #0\n"
    "bl DrawStringTo2DGfxBufferExt\n"
    "b .Lanimal_care_18_11c6\n"
    ".Lanimal_care_18_1196:\n"
    "ldr r0, [sp, #0x110]\n"
    "bl strlen\n"
    "lsls r0, r0, #3\n"
    "movs r2, #0x20\n"
    "subs r2, r2, r0\n"
    "movs r1, #7\n"
    "add r0, sp, #0xd4\n"
    "movs r3, #4\n"
    "strh r3, [r0]\n"
    "movs r5, #2\n"
    "strh r5, [r0, #2]\n"
    "ldr r0, [r0]\n"
    "ldr r6, [sp, #0x110]\n"
    "str r6, [sp]\n"
    "movs r7, #0\n"
    "str r7, [sp, #4]\n"
    "str r1, [sp, #8]\n"
    "movs r1, #0x85\n"
    "lsls r1, r1, #2\n"
    "add r1, sl\n"
    "movs r3, #0\n"
    "bl DrawStringTo2DGfxBufferExt\n"
    ".Lanimal_care_18_11c6:\n"
    "mov r0, sl\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "add r4, sb\n"
    "lsls r4, r4, #2\n"
    "add r4, sl\n"
    "movs r0, #0x88\n"
    "lsls r0, r0, #1\n"
    "adds r4, r4, r0\n"
    "movs r0, #0x8d\n"
    "lsls r0, r0, #4\n"
    "add r0, sl\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjTileIndex\n"
    "mov r1, sb\n"
    "lsls r2, r1, #3\n"
    "adds r2, r2, r0\n"
    "lsls r2, r2, #5\n"
    "ldr r3, .Lanimal_care_18_1228\n"
    "adds r2, r2, r3\n"
    "add r0, sp, #0x3c\n"
    "adds r1, r4, #0\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r4, [sp, #0x120]\n"
    "str r4, [sp, #0x104]\n"
    "ldr r1, [r5, #4]\n"
    "ldr r0, [r5, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lanimal_care_18_122c\n"
    "cmp r1, #0\n"
    "beq .Lanimal_care_18_121a\n"
    "adds r0, r1, #0\n"
    "adds r1, r4, #0\n"
    "ldm r1!, {r2, r6, r7}\n"
    "stm r0!, {r2, r6, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_121a:\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r5, #4]\n"
    "mov r3, sb\n"
    "adds r3, #1\n"
    "str r3, [sp, #0x10c]\n"
    "b .Lanimal_care_18_12fa\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_1228: .word OBJ_VRAM0\n"
    ".Lanimal_care_18_122c:\n"
    "str r1, [sp, #0x134]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xdc\n"
    "str r0, [r1]\n"
    "ldr r0, [r5]\n"
    "ldr r4, [sp, #0x134]\n"
    "subs r0, r4, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xd8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lanimal_care_18_1248\n"
    "adds r0, r1, #0\n"
    ".Lanimal_care_18_1248:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_1266\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_126a\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lanimal_care_18_126a\n"
    ".Lanimal_care_18_1266:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lanimal_care_18_126a:\n"
    "adds r6, r0, #0\n"
    "str r6, [sp, #0x138]\n"
    "ldr r2, [r5]\n"
    "adds r3, r6, #0\n"
    "mov r6, sb\n"
    "adds r6, #1\n"
    "str r6, [sp, #0x10c]\n"
    "ldr r7, [sp, #0x134]\n"
    "cmp r2, r7\n"
    "beq .Lanimal_care_18_1298\n"
    ".Lanimal_care_18_127e:\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_128e\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r6, r7}\n"
    "stm r0!, {r4, r6, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_128e:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x134]\n"
    "cmp r2, r0\n"
    "bne .Lanimal_care_18_127e\n"
    ".Lanimal_care_18_1298:\n"
    "adds r6, r3, #0\n"
    "ldr r1, [sp, #0xdc]\n"
    "cmp r1, #1\n"
    "bne .Lanimal_care_18_12b4\n"
    "cmp r6, #0\n"
    "beq .Lanimal_care_18_12b0\n"
    "adds r0, r6, #0\n"
    "ldr r1, [sp, #0x104]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_12b0:\n"
    "adds r6, #0x10\n"
    "b .Lanimal_care_18_12d6\n"
    ".Lanimal_care_18_12b4:\n"
    "adds r3, r1, #0\n"
    "adds r2, r6, #0\n"
    "cmp r3, #0\n"
    "beq .Lanimal_care_18_12d4\n"
    ".Lanimal_care_18_12bc:\n"
    "cmp r2, #0\n"
    "beq .Lanimal_care_18_12cc\n"
    "adds r0, r2, #0\n"
    "ldr r1, [sp, #0x104]\n"
    "ldm r1!, {r4, r6, r7}\n"
    "stm r0!, {r4, r6, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lanimal_care_18_12cc:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lanimal_care_18_12bc\n"
    ".Lanimal_care_18_12d4:\n"
    "adds r6, r2, #0\n"
    ".Lanimal_care_18_12d6:\n"
    "ldr r2, [r5, #4]\n"
    "ldr r0, [r5]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lanimal_care_18_12e6\n"
    ".Lanimal_care_18_12e0:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lanimal_care_18_12e0\n"
    ".Lanimal_care_18_12e6:\n"
    "cmp r0, #0\n"
    "beq .Lanimal_care_18_12ee\n"
    "bl free\n"
    ".Lanimal_care_18_12ee:\n"
    "ldr r0, [sp, #0x138]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x138]\n"
    "str r7, [r5]\n"
    "str r6, [r5, #4]\n"
    "str r0, [r5, #0xc]\n"
    ".Lanimal_care_18_12fa:\n"
    "ldr r0, [sp, #0x10c]\n"
    "mov sb, r0\n"
    "cmp r0, #2\n"
    "bgt .Lanimal_care_18_1304\n"
    "b .Lanimal_care_18_111c\n"
    ".Lanimal_care_18_1304:\n"
    "ldr r1, [sp, #0x30]\n"
    "ldr r0, [sp, #0x10]\n"
    "cmp r1, r0\n"
    "bne .Lanimal_care_18_13a0\n"
    "ldr r2, [sp, #0x118]\n"
    "ldr r1, [r2, #4]\n"
    "ldr r0, [sp, #0x14]\n"
    "cmp r1, r0\n"
    "bne .Lanimal_care_18_13a0\n"
    "ldr r1, [r2, #8]\n"
    "ldr r0, [sp, #0x18]\n"
    "cmp r1, r0\n"
    "bne .Lanimal_care_18_13a0\n"
    "movs r1, #0x84\n"
    "lsls r1, r1, #4\n"
    "add r1, sl\n"
    "movs r0, #2\n"
    "b .Lanimal_care_18_139e\n"
    ".Lanimal_care_18_1328:\n"
    "ldr r3, [sp, #0xf4]\n"
    "adds r3, #1\n"
    "str r3, [sp, #0xf4]\n"
    "cmp r3, #0x3c\n"
    "bne .Lanimal_care_18_1366\n"
    "ldr r1, .Lanimal_care_18_1350\n"
    "add r1, sl\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "ldr r0, .Lanimal_care_18_1354\n"
    "add r0, sl\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_135c\n"
    "ldr r0, .Lanimal_care_18_1358\n"
    "add r0, sl\n"
    "movs r1, #0xb7\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    "b .Lanimal_care_18_1366\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_1350: .word 0x92b\n"
    ".Lanimal_care_18_1354: .word 0x92c\n"
    ".Lanimal_care_18_1358: .word 0x814\n"
    ".Lanimal_care_18_135c:\n"
    "ldr r0, .Lanimal_care_18_137c\n"
    "add r0, sl\n"
    "movs r1, #0xb6\n"
    "bl Start__23HardwareMusicPlayerSlotUs\n"
    ".Lanimal_care_18_1366:\n"
    "ldr r4, [sp, #0xf4]\n"
    "cmp r4, #0xf0\n"
    "bne .Lanimal_care_18_13a0\n"
    "movs r5, #0\n"
    "str r5, [sp, #0xf4]\n"
    "movs r1, #0x84\n"
    "lsls r1, r1, #4\n"
    "add r1, sl\n"
    "movs r0, #3\n"
    "b .Lanimal_care_18_139e\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_137c: .word 0x814\n"
    ".Lanimal_care_18_1380:\n"
    "ldr r6, [sp, #0xf4]\n"
    "adds r6, #1\n"
    "str r6, [sp, #0xf4]\n"
    "movs r0, #9\n"
    "ldr r7, [sp, #0xfc]\n"
    "ands r0, r7\n"
    "cmp r0, #0\n"
    "bne .Lanimal_care_18_1398\n"
    "movs r0, #0x96\n"
    "lsls r0, r0, #2\n"
    "cmp r6, r0\n"
    "bne .Lanimal_care_18_13a0\n"
    ".Lanimal_care_18_1398:\n"
    "ldr r1, .Lanimal_care_18_13c4\n"
    "add r1, sl\n"
    "movs r0, #5\n"
    ".Lanimal_care_18_139e:\n"
    "str r0, [r1]\n"
    ".Lanimal_care_18_13a0:\n"
    "mov r0, sl\n"
    "bl DrawAnimalCareMinigameFrame\n"
    ".Lanimal_care_18_13a6:\n"
    "ldr r0, .Lanimal_care_18_13c4\n"
    "add r0, sl\n"
    "ldr r0, [r0]\n"
    "cmp r0, #4\n"
    "bne .Lanimal_care_18_13b2\n"
    "b .Lanimal_care_18_0ddc\n"
    ".Lanimal_care_18_13b2:\n"
    "add sp, #0x13c\n"
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov sb, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r0}\n"
    "bx r0\n"
    ".align 2, 0\n"
    ".Lanimal_care_18_13c4: .word 0x838\n"
    "\n"
);

extern "C" void UpdateAnimalCareFeedSlotIndex(HarvestSpriteAnimalCareCore * self)
{
    for (i32 i = 0; i <= 4; i++)
    {
        if (self->feed_cursor_x
            == gAnimalCareFeedSlotXPositions[i])
        {
            self->feed_slot_index = i;
            return;
        }
    }

    self->feed_slot_index = 5;
}

extern "C" void UpdateAnimalCareInput(HarvestSpriteAnimalCareCore * core)
{
    GetHardwareRepeatedKeys(&core->state);
    u32 held = GetHardwareHeldKeys(&core->state);
    u32 pressed = GetHardwarePressedKeys(&core->state);
    switch (core->selection_index) {
    case 1:
    case 2:
        {
            u32 horizontal = held & (DPAD_LEFT | DPAD_RIGHT);
            if (horizontal == 0) {
                UpdateAnimalCareFeedSlotIndex(core);
                if (core->feed_slot_index != 5) {
                    core->selection_index = 0;
                    core->animation_dirty = 1;
                }
            } else if ((held & DPAD_LEFT) && core->selection_index != 1) {
                core->selection_index = 1;
                core->animation_dirty = 1;
            } else if ((held & DPAD_RIGHT) && core->selection_index != 2) {
                core->selection_index = 2;
                core->animation_dirty = 1;
            }
        }
        break;
    case 0:
        if ((held & A_BUTTON) && core->feed_action_ready)
            ApplyAnimalCareFeedAction(core);
        if (core->selection_index == 0) {
            if (held & DPAD_LEFT) {
                core->selection_index = 1;
                core->animation_dirty = 1;
            } else if (held & DPAD_RIGHT) {
                core->selection_index = 2;
                core->animation_dirty = 1;
            }
        }
        break;
    case 3:
        if (++core->feed_action_frames > 30) {
            core->selection_index = 0;
            core->animation_dirty = 1;
            core->feed_action_frames = 0;
            if (held & A_BUTTON)
                core->feed_action_ready = 0;
        }
        break;
    }
    if (core->feed_action_ready == 0 && (held & A_BUTTON) == 0)
        core->feed_action_ready = 1;
    if (core->selection_index == 1 && core->feed_cursor_x > 73)
        core->feed_cursor_x -= 2;
    else if (core->selection_index == 2 && core->feed_cursor_x <= 166)
        core->feed_cursor_x += 2;
    if (pressed & START_BUTTON)
        ToggleAnimalCareAnimationPause(core);
}

extern "C" void UpdateAnimalCareChickenStates(HarvestSpriteAnimalCareCore * core)
{
    for (i32 index = 0; index < static_cast<i32>(ARRAY_COUNT(core->wait_intervals)); ++index) {
        if (core->needs_wait_interval[index]) {
            i32 const minimum_wait = 180;
            i32 interval_range = 180;
            u16 sample = rand();
            i32 scaled_wait = (sample * interval_range) >> 16;
            i32 const byte_offset = index * sizeof(core->wait_intervals[0]);
            u8 * timer_address = reinterpret_cast<u8 *>(&core->wait_intervals);
            timer_address += byte_offset;
            u16 & timer = *reinterpret_cast<u16 *>(timer_address);
            bool request_pending = false;
            timer = scaled_wait + minimum_wait;
            core->needs_wait_interval[index] = request_pending;
        }
        switch (core->chicken_phases[index]) {
        case ANIMAL_CARE_CHICKEN_ENTERING:
            if (core->chicken_y[index] > 112)
                --core->chicken_y[index];
            if (core->chicken_y[index] == 112) {
                core->chicken_phases[index] = ANIMAL_CARE_CHICKEN_WAITING;
                core->timers[index] = 2;
                core->needs_wait_interval[index] = true;
                core->chicken_phase_frames[index] = 0;
                core->chicken_graphics_dirty[index] = 1;
                core->phase_flags[index] = 1;
            }
            break;
        case ANIMAL_CARE_CHICKEN_LEAVING:
            ++core->chicken_y[index];
            if (core->chicken_y[index] == 168) {
                core->chicken_phases[index] = ANIMAL_CARE_CHICKEN_OUTSIDE;
                core->timers[index] = 1;
                ++core->feeding_mistakes;
                core->chicken_graphics_dirty[index] = 1;
                core->phase_flags[index] = 1;
                core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
            }
            break;
        case ANIMAL_CARE_CHICKEN_REENTRY_DELAY:
            ++core->chicken_reentry_frames[index];
            if (core->chicken_reentry_frames[index] == 300) {
                core->chicken_reentry_frames[index] = 0;
                core->chicken_phases[index] = ANIMAL_CARE_CHICKEN_ENTERING;
                core->chicken_graphics_dirty[index] = 1;
            }
            break;
        case ANIMAL_CARE_CHICKEN_WAITING:
            ++core->chicken_phase_frames[index];
            if (core->chicken_phase_frames[index] == (core->wait_intervals[index] >> 1)) {
                core->chicken_phase_frames[index] = 0;
                core->chicken_phases[index] = ANIMAL_CARE_CHICKEN_HUNGRY;
                core->feed_states[index] = ANIMAL_CARE_FEED_REQUESTED;
                core->chicken_graphics_dirty[index] = 1;
            }
            if (core->feed_count_pending[index]) {
                ++core->feeds_counted;
                core->feed_count_pending[index] = 0;
                if (core->feeds_counted > 5)
                    core->music_player_4.Start(AUDIO_SFX_STAR_SPARKLE);
            }
            break;
        case ANIMAL_CARE_CHICKEN_HUNGRY:
            ++core->chicken_phase_frames[index];
            if (core->chicken_phase_frames[index] == (core->wait_intervals[index] >> 1)) {
                core->chicken_phase_frames[index] = 0;
                core->chicken_phases[index] = ANIMAL_CARE_CHICKEN_LEAVING;
                core->feed_states[index] = ANIMAL_CARE_FEED_HIDDEN;
                core->chicken_graphics_dirty[index] = 1;
                core->music_player_2.Start(AUDIO_SEQUENCE_166);
            }
            break;
        }
    }
}

extern "C" void AdvanceAnimalCareSlotCounters(HarvestSpriteAnimalCareCore * core)
{
    for (i32 index = 0; index < static_cast<i32>(ARRAY_COUNT(core->timers)); ++index)
    {
        switch (core->timers[index])
        {
        case 1:
        case 2:
            ++core->counters[index];
            if (core->counters[index] == 60)
            {
                core->counters[index] = 0;
                core->timers[index] = 0;
                core->phase_flags[index] = 1;
            }
            break;
        }
    }
}

u16 GetAnimalCareSpriteResourceIndex(HarvestSpriteAnimalCareCore * self)
{
    return gAnimalCareSpriteSelectionResourceIndices[
               self->selection_index] +
        self->sprite_variant * 0x54;
}

extern "C" u16 GetAnimalCareFeedResourceIndex(HarvestSpriteAnimalCareCore * core, u32 index)
{
    u16 const * table = gAnimalCareFeedResourceIndices;
    return table[core->feed_states[index]];
}

extern "C" u16 GetAnimalCareChickenResourceIndex(HarvestSpriteAnimalCareCore * core, u32 index)
{
    u16 const * table = gAnimalCareChickenResourceIndices;
    return table[core->chicken_phases[index]];
}

extern "C" u16 GetAnimalCareTimerResourceIndex(HarvestSpriteAnimalCareCore * core, u32 index)
{
    u16 const * table = gAnimalCareTimerResourceIndices;
    return table[core->timers[index]];
}

extern "C" u16 GetAnimalCareInstructionPortrait(HarvestSpriteAnimalCareCore const * core)
{
    u16 const * table = gAnimalCareInstructionPortraits;
    return table[core->instruction_portrait_index];
}

extern "C" void ApplyAnimalCareFeedAction(HarvestSpriteAnimalCareCore * core)
{
    UpdateAnimalCareFeedSlotIndex(core);
    core->selection_index = 3;
    core->animation_dirty = 1;
    if (core->feed_states[core->feed_slot_index] == ANIMAL_CARE_FEED_IDLE) {
        if (core->chicken_phases[core->feed_slot_index] == ANIMAL_CARE_CHICKEN_WAITING) {
            core->chicken_phase_frames[core->feed_slot_index] = 0;
            core->timers[core->feed_slot_index] = 1;
            ++core->feeding_mistakes;
            core->phase_flags[core->feed_slot_index] = 1;
            core->counters[core->feed_slot_index] = 0;
            core->music_player_2.Start(AUDIO_SFX_INCORRECT_ANSWER);
        }
    } else if (core->feed_states[core->feed_slot_index] == ANIMAL_CARE_FEED_REQUESTED) {
        u32 feed_slot = core->feed_slot_index;
        core->feed_states[feed_slot] = ANIMAL_CARE_FEED_IDLE;
        core->chicken_phase_frames[feed_slot] = 0;
        core->needs_wait_interval[core->feed_slot_index] = true;
        u32 animation_slot = core->feed_slot_index;
        core->chicken_phases[animation_slot] = ANIMAL_CARE_CHICKEN_WAITING;
        core->timers[animation_slot] = 2;
        core->chicken_graphics_dirty[animation_slot] = 1;
        core->feed_count_pending[core->feed_slot_index] = 1;
        core->phase_flags[core->feed_slot_index] = 1;
        core->music_player_2.Start(AUDIO_SFX_THROW_ITEM);
    } else {
        core->music_player_2.Start(AUDIO_SFX_THROW_ITEM);
        u32 feed_slot = core->feed_slot_index;
        core->feed_states[feed_slot] = ANIMAL_CARE_FEED_IDLE;
        core->feed_count_pending[feed_slot] = 1;
        u32 animation_slot = core->feed_slot_index;
        if (core->chicken_phases[animation_slot] == ANIMAL_CARE_CHICKEN_LEAVING) {
            core->chicken_phases[animation_slot] = ANIMAL_CARE_CHICKEN_ENTERING;
            core->chicken_graphics_dirty[animation_slot] = 1;
        } else if (core->chicken_phases[animation_slot] == ANIMAL_CARE_CHICKEN_OUTSIDE) {
            core->chicken_phases[animation_slot] = ANIMAL_CARE_CHICKEN_REENTRY_DELAY;
            core->chicken_graphics_dirty[animation_slot] = 1;
        }
    }
}

extern "C" void ToggleAnimalCareAnimationPause(HarvestSpriteAnimalCareCore * core)
{
    core->music_player_3.Start(AUDIO_SFX_ATTENTION_CHIME);
    if (core->animations_paused == 0)
    {
        core->animations_paused = 1;
        PauseAnimalCareAnimations(core);
    }
    else
    {
        core->animations_paused = 0;
        ResumeAnimalCareAnimations(core);
    }
}

HarvestSpriteAnimalCareUiScene::HarvestSpriteAnimalCareUiScene(HarvestSpriteAnimalCareSetup const & setup)
{
    core = new HarvestSpriteAnimalCareCore(setup);
}

HarvestSpriteAnimalCareUiScene::~HarvestSpriteAnimalCareUiScene()
{
    delete core;
}

SceneTransitionOwner HarvestSpriteAnimalCareUiScene::Run()
{
    return core->Run();
}

bool HarvestSpriteAnimalCareUiScene::Succeeded()
{
    return core->Succeeded();
}

u32 HarvestSpriteAnimalCareUiScene::GetScore()
{
    return core->score;
}

// These value groups are copied directly by still-native callers.  Their
// high-level gameplay roles remain unknown, so the names identify only the
// consuming function and their fixed layout.
HarvestSpriteInstructionPortraitOrder const gAnimalCareInstructionPortraitOrder = {
    { 4, 0, 1, 6, 3, 2, 5 },
};

u32 const gUnk_080B0BB8FirstValues[5] = {
    0x3C, 0x1E, 0x3C, 0x1E, 0x3C,
};
u32 const gUnk_080B0BB8SecondValues[5] = {
    4, 0, 2, 1, 3,
};

#include FOMT_TEXT_INCLUDE(scene_animal_care_minigame_2.cc)

// Horizontal positions of the five feeding slots.
u8 const gAnimalCareFeedSlotXPositions[5] = {
    72, 96, 120, 144, 168,
};

u16 const gAnimalCareSpriteSelectionResourceIndices[4] = {
    0x0424, 0x0422, 0x0423, 0x0428,
};
u16 const gAnimalCareFeedResourceIndices[3] = {
    1, 0, 0,
};
// The draw loop skips the outside and reentry-delay phases.
u16 const gAnimalCareChickenResourceIndices[5] = {
    0x071D, 0x0725, 0x0731, 0x0721, 0x0720,
};
u16 const gAnimalCareTimerResourceIndices[3] = {
    0, 0, 5,
};
u16 const gAnimalCareInstructionPortraits[7] = {
    TALK_PORTRAIT_STAID_NORMAL,
    TALK_PORTRAIT_TIMID_NORMAL,
    TALK_PORTRAIT_NAPPY_NORMAL,
    TALK_PORTRAIT_BOLD_NORMAL,
    TALK_PORTRAIT_CHEF_NORMAL,
    TALK_PORTRAIT_AQUA_NORMAL,
    TALK_PORTRAIT_HOGGY_NORMAL,
};
