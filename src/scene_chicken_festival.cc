#include "obj_palette_collection.hh"
#include "game_scene.hh"
#include <new>
#include "hardware_context.hh"
#include "hardware_display_state.hh"
#include "scene_chicken_festival.hh"
#include "random.hh"
#include "thumb_register_scope.h"
#include "compression.hh"
#include "hardware_dma.hh"
#include "hardware_dma_queue.hh"
#include "gbaio.h"

extern "C" {
void InitializeChickenFestivalRoundOverlaySprites(ChickenFestivalMinigameCore *, ObjPaletteCollectionEntry);
void DrawChickenFestivalParticipant(ChickenFestivalMinigameCore *, u8, u32);
void LoadChickenFestivalArenaSprites(ChickenFestivalMinigameCore * core, u32 first_tile);
void DrawChickenFestivalArenaSprites(ChickenFestivalMinigameCore *, u32);
void func_080BA1F4(void *);
void func_080BA1F8(void *);
void func_080BA1FC(void *);
void func_080BA200(void *);
}


ChickenFestivalEntrant::ChickenFestivalEntrant()
    : name(gText_ChickenFestival_EmptyEntrantName), year(0), affection(0)
{
}

extern "C" {
void LoadChickenFestivalGraphics(ChickenFestivalMinigameCore * core);
void ResetChickenFestivalParticipants(ChickenFestivalMinigameCore * core);
extern u8 const gFarmOutdoorTilesLz[];
extern u8 const gUiLayeredSceneAuxMap0[];
extern u8 const gUiLayeredSceneAuxMap1[];
extern u8 const gUiLayeredSceneAuxTiles[];
extern u8 const gFarmOutdoorBaseTilemapLz[];
extern u8 const gFarmOutdoorPaletteLz[];
extern u16 const gChickenFestivalArenaPaletteBank7[];
}

asm_unified(
    ".text\n"
    ".include \"asm/macro.inc\"\n"
    ".include \"asm/gba.inc\"\n"
    "thumb_func_start __27ChickenFestivalMinigameCoreRC22ChickenFestivalEntrant\n"
    "__27ChickenFestivalMinigameCoreRC22ChickenFestivalEntrant:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, sb\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
    "sub sp, #0x70\n"
    "adds r6, r0, #0\n"
    "mov sb, r1\n"
    "bl __15HardwareContext\n"
    "ldr r0, .Lchicken_festival_0400\n"
    "str r0, [r6, #4]\n"
    "movs r0, #0\n"
    "strb r0, [r6, #8]\n"
    "movs r0, #5\n"
    "add r7, sp, #0x10\n"
    "movs r1, #1\n"
    "rsbs r1, r1, #0\n"
    ".Lchicken_festival_005c:\n"
    "subs r0, #1\n"
    "cmp r0, r1\n"
    "bne .Lchicken_festival_005c\n"
    "ldr r1, .Lchicken_festival_0404\n"
    "adds r0, r6, r1\n"
    "movs r1, #0\n"
    "bl __23HardwareMusicPlayerSlotUc\n"
    "movs r2, #0xe1\n"
    "lsls r2, r2, #3\n"
    "adds r0, r6, r2\n"
    "movs r1, #1\n"
    "bl __23HardwareMusicPlayerSlotUc\n"
    "ldr r3, .Lchicken_festival_0408\n"
    "adds r0, r6, r3\n"
    "movs r1, #2\n"
    "bl __23HardwareMusicPlayerSlotUc\n"
    "movs r4, #0xe2\n"
    "lsls r4, r4, #3\n"
    "adds r0, r6, r4\n"
    "movs r1, #3\n"
    "bl __23HardwareMusicPlayerSlotUc\n"
    "ldr r1, .Lchicken_festival_040c\n"
    "adds r0, r6, r1\n"
    "movs r1, #4\n"
    "bl __23HardwareMusicPlayerSlotUc\n"
    "movs r0, #4\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "add r0, sp, #0xc\n"
    "bl __17ObjTileCollection\n"
    "adds r0, r7, #0\n"
    "bl __20ObjPaletteCollection\n"
    "movs r5, #0\n"
    "str r5, [sp]\n"
    "add r2, sp, #0xc\n"
    "str r2, [sp, #4]\n"
    "str r7, [sp, #8]\n"
    "adds r0, r4, #0\n"
    "movs r1, #0\n"
    "movs r2, #0xf\n"
    "movs r3, #0\n"
    "bl __12UiStateOwnerUiUiUiUiRC17ObjTileCollectionRC20ObjPaletteCollection\n"
    "movs r3, #0xe3\n"
    "lsls r3, r3, #3\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "adds r0, r7, #0\n"
    "movs r1, #2\n"
    "bl _._20ObjPaletteCollection\n"
    "add r0, sp, #0xc\n"
    "movs r1, #2\n"
    "bl _._17ObjTileCollection\n"
    "ldr r0, .Lchicken_festival_0410\n"
    "adds r4, r6, r0\n"
    "adds r0, r4, #0\n"
    "bl ConstructObjPalettePoolOwner\n"
    "str r5, [r4, #4]\n"
    "ldr r1, .Lchicken_festival_0414\n"
    "adds r4, r6, r1\n"
    "adds r0, r4, #0\n"
    "bl ConstructObjPalettePoolOwner\n"
    "str r5, [r4, #4]\n"
    "ldr r2, .Lchicken_festival_0418\n"
    "adds r4, r6, r2\n"
    "movs r5, #1\n"
    "ldr r3, .Lchicken_festival_041c\n"
    "adds r3, r3, r6\n"
    "mov sl, r3\n"
    "ldr r0, .Lchicken_festival_0420\n"
    "adds r0, r6, r0\n"
    "str r0, [sp, #0x14]\n"
    "ldr r1, .Lchicken_festival_0424\n"
    "adds r1, r6, r1\n"
    "str r1, [sp, #0x18]\n"
    "ldr r2, .Lchicken_festival_0428\n"
    "adds r2, r6, r2\n"
    "str r2, [sp, #0x1c]\n"
    "ldr r3, .Lchicken_festival_042c\n"
    "adds r3, r6, r3\n"
    "str r3, [sp, #0x24]\n"
    "ldr r0, .Lchicken_festival_0430\n"
    "adds r0, r6, r0\n"
    "str r0, [sp, #0x2c]\n"
    "ldr r1, .Lchicken_festival_0434\n"
    "adds r1, r6, r1\n"
    "str r1, [sp, #0x4c]\n"
    "ldr r2, .Lchicken_festival_0438\n"
    "adds r2, r6, r2\n"
    "str r2, [sp, #0x50]\n"
    "ldr r3, .Lchicken_festival_043c\n"
    "adds r3, r6, r3\n"
    "str r3, [sp, #0x54]\n"
    "ldr r0, .Lchicken_festival_0440\n"
    "adds r0, r6, r0\n"
    "str r0, [sp, #0x58]\n"
    "ldr r1, .Lchicken_festival_0444\n"
    "adds r1, r6, r1\n"
    "str r1, [sp, #0x5c]\n"
    "ldr r2, .Lchicken_festival_0448\n"
    "adds r2, r6, r2\n"
    "str r2, [sp, #0x60]\n"
    "ldr r3, .Lchicken_festival_044c\n"
    "adds r3, r6, r3\n"
    "str r3, [sp, #0x64]\n"
    "ldr r0, .Lchicken_festival_0450\n"
    "adds r0, r6, r0\n"
    "str r0, [sp, #0x68]\n"
    "ldr r1, .Lchicken_festival_0454\n"
    "adds r1, r6, r1\n"
    "str r1, [sp, #0x6c]\n"
    "ldr r2, .Lchicken_festival_0458\n"
    "adds r2, r6, r2\n"
    "str r2, [sp, #0x20]\n"
    "ldr r3, .Lchicken_festival_045c\n"
    "adds r3, r6, r3\n"
    "str r3, [sp, #0x28]\n"
    "ldr r0, .Lchicken_festival_0460\n"
    "adds r0, r6, r0\n"
    "str r0, [sp, #0x30]\n"
    "movs r1, #0xab\n"
    "lsls r1, r1, #4\n"
    "adds r1, r6, r1\n"
    "str r1, [sp, #0x34]\n"
    "ldr r2, .Lchicken_festival_0464\n"
    "adds r2, r6, r2\n"
    "str r2, [sp, #0x38]\n"
    "movs r3, #0xac\n"
    "lsls r3, r3, #4\n"
    "adds r3, r6, r3\n"
    "str r3, [sp, #0x3c]\n"
    "ldr r0, .Lchicken_festival_0468\n"
    "adds r0, r6, r0\n"
    "str r0, [sp, #0x40]\n"
    "ldr r1, .Lchicken_festival_046c\n"
    "adds r1, r6, r1\n"
    "str r1, [sp, #0x44]\n"
    "ldr r2, .Lchicken_festival_0470\n"
    "adds r2, r6, r2\n"
    "str r2, [sp, #0x48]\n"
    "movs r3, #0\n"
    "mov r8, r3\n"
    "movs r7, #1\n"
    "rsbs r7, r7, #0\n"
    ".Lchicken_festival_0194:\n"
    "adds r0, r4, #0\n"
    "bl ConstructObjPalettePoolOwner\n"
    "mov r0, r8\n"
    "str r0, [r4, #4]\n"
    "adds r4, #8\n"
    "subs r5, #1\n"
    "cmp r5, r7\n"
    "bne .Lchicken_festival_0194\n"
    "ldr r1, .Lchicken_festival_0474\n"
    "adds r4, r6, r1\n"
    "movs r5, #7\n"
    "movs r2, #0\n"
    "mov r8, r2\n"
    "movs r7, #1\n"
    "rsbs r7, r7, #0\n"
    ".Lchicken_festival_01b4:\n"
    "adds r0, r4, #0\n"
    "bl ConstructObjPalettePoolOwner\n"
    "mov r3, r8\n"
    "str r3, [r4, #4]\n"
    "adds r4, #8\n"
    "subs r5, #1\n"
    "cmp r5, r7\n"
    "bne .Lchicken_festival_01b4\n"
    "movs r0, #0x30\n"
    "bl __builtin_new\n"
    "ldr r1, .Lchicken_festival_0478\n"
    "bl __22IndexedResourceArchivePCUc\n"
    "ldr r4, .Lchicken_festival_047c\n"
    "adds r1, r6, r4\n"
    "str r0, [r1]\n"
    "movs r0, #0x30\n"
    "bl __builtin_new\n"
    "ldr r1, .Lchicken_festival_0480\n"
    "bl __22IndexedResourceArchivePCUc\n"
    "movs r2, #0xf0\n"
    "lsls r2, r2, #3\n"
    "adds r1, r6, r2\n"
    "str r0, [r1]\n"
    "movs r0, #0x30\n"
    "bl __builtin_new\n"
    "ldr r1, .Lchicken_festival_0484\n"
    "bl __22IndexedResourceArchivePCUc\n"
    "ldr r3, .Lchicken_festival_0488\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "movs r0, #0x30\n"
    "bl __builtin_new\n"
    "ldr r1, .Lchicken_festival_048c\n"
    "bl __22IndexedResourceArchivePCUc\n"
    "adds r4, #0xc\n"
    "adds r1, r6, r4\n"
    "str r0, [r1]\n"
    "movs r0, #0x30\n"
    "bl __builtin_new\n"
    "ldr r1, .Lchicken_festival_0490\n"
    "bl __22IndexedResourceArchivePCUc\n"
    "ldr r2, .Lchicken_festival_0494\n"
    "adds r1, r6, r2\n"
    "str r0, [r1]\n"
    "movs r0, #0x30\n"
    "bl __builtin_new\n"
    "ldr r1, .Lchicken_festival_0498\n"
    "bl __22IndexedResourceArchivePCUc\n"
    "movs r3, #0xf2\n"
    "lsls r3, r3, #3\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "movs r0, #0x30\n"
    "bl __builtin_new\n"
    "ldr r1, .Lchicken_festival_049c\n"
    "bl __22IndexedResourceArchivePCUc\n"
    "adds r4, #0xc\n"
    "adds r1, r6, r4\n"
    "str r0, [r1]\n"
    "movs r0, #0x30\n"
    "bl __builtin_new\n"
    "ldr r1, .Lchicken_festival_04a0\n"
    "bl __22IndexedResourceArchivePCUc\n"
    "movs r2, #0xf3\n"
    "lsls r2, r2, #3\n"
    "adds r1, r6, r2\n"
    "str r0, [r1]\n"
    "movs r0, #0x30\n"
    "bl __builtin_new\n"
    "ldr r1, .Lchicken_festival_04a4\n"
    "bl __22IndexedResourceArchivePCUc\n"
    "ldr r3, .Lchicken_festival_04a8\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "movs r0, #0x10\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "adds r0, r6, #0\n"
    "bl GetHardwareDisplayState\n"
    "adds r1, r0, #0\n"
    "movs r0, #0\n"
    "str r0, [r4]\n"
    "str r0, [r4, #4]\n"
    "ldr r0, .Lchicken_festival_04ac\n"
    "str r0, [r4, #8]\n"
    "adds r0, r4, #0\n"
    "adds r0, #0xc\n"
    "bl __23HardwareBlendControllerP20HardwareDisplayState\n"
    "movs r1, #0xf4\n"
    "lsls r1, r1, #3\n"
    "adds r0, r6, r1\n"
    "str r4, [r0]\n"
    "ldr r2, .Lchicken_festival_04b0\n"
    "adds r1, r6, r2\n"
    "movs r0, #1\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_02a4:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_02a4\n"
    "ldr r3, .Lchicken_festival_04b4\n"
    "adds r1, r6, r3\n"
    "movs r0, #1\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_02b8:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_02b8\n"
    "ldr r4, .Lchicken_festival_04b8\n"
    "adds r1, r6, r4\n"
    "movs r0, #4\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_02cc:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_02cc\n"
    "movs r0, #0xf9\n"
    "lsls r0, r0, #3\n"
    "adds r1, r6, r0\n"
    "movs r0, #4\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_02e2:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_02e2\n"
    "movs r2, #4\n"
    "movs r1, #0\n"
    "movs r3, #1\n"
    "rsbs r3, r3, #0\n"
    "ldr r4, .Lchicken_festival_04bc\n"
    "adds r0, r6, r4\n"
    ".Lchicken_festival_02f6:\n"
    "str r1, [r0]\n"
    "strh r1, [r0, #4]\n"
    "str r1, [r0, #8]\n"
    "strh r1, [r0, #0xc]\n"
    "str r1, [r0, #0x10]\n"
    "strh r1, [r0, #0x14]\n"
    "str r1, [r0, #0x18]\n"
    "strh r1, [r0, #0x1c]\n"
    "adds r0, #0x20\n"
    "subs r2, #1\n"
    "cmp r2, r3\n"
    "bne .Lchicken_festival_02f6\n"
    "ldr r0, .Lchicken_festival_04c0\n"
    "adds r1, r6, r0\n"
    "movs r0, #1\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_031a:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_031a\n"
    "ldr r2, .Lchicken_festival_04c4\n"
    "adds r1, r6, r2\n"
    "movs r0, #1\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_032e:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_032e\n"
    "movs r2, #1\n"
    "movs r1, #0\n"
    "movs r3, #1\n"
    "rsbs r3, r3, #0\n"
    "ldr r4, .Lchicken_festival_04c8\n"
    "adds r0, r6, r4\n"
    ".Lchicken_festival_0342:\n"
    "str r1, [r0]\n"
    "strh r1, [r0, #4]\n"
    "str r1, [r0, #8]\n"
    "strh r1, [r0, #0xc]\n"
    "str r1, [r0, #0x10]\n"
    "strh r1, [r0, #0x14]\n"
    "str r1, [r0, #0x18]\n"
    "strh r1, [r0, #0x1c]\n"
    "adds r0, #0x20\n"
    "subs r2, #1\n"
    "cmp r2, r3\n"
    "bne .Lchicken_festival_0342\n"
    "ldr r0, .Lchicken_festival_04cc\n"
    "adds r1, r6, r0\n"
    "movs r0, #0\n"
    "str r0, [r1]\n"
    "movs r2, #0x8d\n"
    "lsls r2, r2, #4\n"
    "adds r1, r6, r2\n"
    "str r0, [r1]\n"
    "ldr r3, .Lchicken_festival_04d0\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "mov r4, sl\n"
    "str r0, [r4]\n"
    "strh r0, [r4, #4]\n"
    "ldr r1, [sp, #0x14]\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r2, [sp, #0x18]\n"
    "str r0, [r2]\n"
    "strh r0, [r2, #4]\n"
    "adds r3, #0x20\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "ldr r4, .Lchicken_festival_04d4\n"
    "adds r1, r6, r4\n"
    "str r0, [r1]\n"
    "ldr r2, .Lchicken_festival_04d8\n"
    "adds r1, r6, r2\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r3, [sp, #0x1c]\n"
    "str r0, [r3]\n"
    "strh r0, [r3, #4]\n"
    "ldr r4, [sp, #0x24]\n"
    "str r0, [r4]\n"
    "strh r0, [r4, #4]\n"
    "ldr r1, [sp, #0x2c]\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "adds r2, #0x20\n"
    "adds r1, r6, r2\n"
    "movs r0, #1\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_03b6:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_03b6\n"
    "ldr r3, .Lchicken_festival_04dc\n"
    "adds r1, r6, r3\n"
    "movs r0, #1\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_03ca:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_03ca\n"
    "movs r2, #1\n"
    "movs r1, #0\n"
    "movs r3, #1\n"
    "rsbs r3, r3, #0\n"
    "ldr r4, .Lchicken_festival_04e0\n"
    "adds r0, r6, r4\n"
    ".Lchicken_festival_03de:\n"
    "str r1, [r0]\n"
    "strh r1, [r0, #4]\n"
    "str r1, [r0, #8]\n"
    "strh r1, [r0, #0xc]\n"
    "str r1, [r0, #0x10]\n"
    "strh r1, [r0, #0x14]\n"
    "str r1, [r0, #0x18]\n"
    "strh r1, [r0, #0x1c]\n"
    "adds r0, #0x20\n"
    "subs r2, #1\n"
    "cmp r2, r3\n"
    "bne .Lchicken_festival_03de\n"
    "ldr r0, .Lchicken_festival_04e4\n"
    "adds r1, r6, r0\n"
    "movs r0, #0\n"
    "b .Lchicken_festival_04e8\n"
    ".align 2, 0\n"
    ".Lchicken_festival_0400: .word __vt_27ChickenFestivalMinigameCore\n"
    ".Lchicken_festival_0404: .word 0x704\n"
    ".Lchicken_festival_0408: .word 0x70c\n"
    ".Lchicken_festival_040c: .word 0x714\n"
    ".Lchicken_festival_0410: .word 0x71c\n"
    ".Lchicken_festival_0414: .word 0x724\n"
    ".Lchicken_festival_0418: .word 0x72c\n"
    ".Lchicken_festival_041c: .word 0x8dc\n"
    ".Lchicken_festival_0420: .word 0x8e4\n"
    ".Lchicken_festival_0424: .word 0x8ec\n"
    ".Lchicken_festival_0428: .word 0x904\n"
    ".Lchicken_festival_042c: .word 0x90c\n"
    ".Lchicken_festival_0430: .word 0x914\n"
    ".Lchicken_festival_0434: .word 0x97c\n"
    ".Lchicken_festival_0438: .word 0x984\n"
    ".Lchicken_festival_043c: .word 0x98c\n"
    ".Lchicken_festival_0440: .word 0x9a4\n"
    ".Lchicken_festival_0444: .word 0x9ac\n"
    ".Lchicken_festival_0448: .word 0x9b4\n"
    ".Lchicken_festival_044c: .word 0x9cc\n"
    ".Lchicken_festival_0450: .word 0x9d4\n"
    ".Lchicken_festival_0454: .word 0x9dc\n"
    ".Lchicken_festival_0458: .word 0xa8c\n"
    ".Lchicken_festival_045c: .word 0xa94\n"
    ".Lchicken_festival_0460: .word 0xa9c\n"
    ".Lchicken_festival_0464: .word 0xab8\n"
    ".Lchicken_festival_0468: .word 0xad4\n"
    ".Lchicken_festival_046c: .word 0xadc\n"
    ".Lchicken_festival_0470: .word 0xae4\n"
    ".Lchicken_festival_0474: .word 0x73c\n"
    ".Lchicken_festival_0478: .word gActorIndexedResourceArchive\n"
    ".Lchicken_festival_047c: .word 0x77c\n"
    ".Lchicken_festival_0480: .word gMinigamePauseBannerArchive\n"
    ".Lchicken_festival_0484: .word gCharacterEmotionBubbleArchive\n"
    ".Lchicken_festival_0488: .word 0x784\n"
    ".Lchicken_festival_048c: .word gChickenFestivalRoundLabelArchive\n"
    ".Lchicken_festival_0490: .word gChickenFestivalRightFacingPortraitArchive\n"
    ".Lchicken_festival_0494: .word 0x78c\n"
    ".Lchicken_festival_0498: .word gChickenFestivalLeftFacingPortraitsArchive\n"
    ".Lchicken_festival_049c: .word gChickenFestivalChickenIconArchive\n"
    ".Lchicken_festival_04a0: .word gChickenFestivalMatchBackdropArchive\n"
    ".Lchicken_festival_04a4: .word gChickenFestivalVersusBadgeArchive\n"
    ".Lchicken_festival_04a8: .word 0x79c\n"
    ".Lchicken_festival_04ac: .word __vt_19HardwareBlendObject\n"
    ".Lchicken_festival_04b0: .word 0x7a4\n"
    ".Lchicken_festival_04b4: .word 0x7ac\n"
    ".Lchicken_festival_04b8: .word 0x7b4\n"
    ".Lchicken_festival_04bc: .word 0x7dc\n"
    ".Lchicken_festival_04c0: .word 0x87c\n"
    ".Lchicken_festival_04c4: .word 0x884\n"
    ".Lchicken_festival_04c8: .word 0x88c\n"
    ".Lchicken_festival_04cc: .word 0x8cc\n"
    ".Lchicken_festival_04d0: .word 0x8d4\n"
    ".Lchicken_festival_04d4: .word 0x8f8\n"
    ".Lchicken_festival_04d8: .word 0x8fc\n"
    ".Lchicken_festival_04dc: .word 0x924\n"
    ".Lchicken_festival_04e0: .word 0x92c\n"
    ".Lchicken_festival_04e4: .word 0x96c\n"
    ".Lchicken_festival_04e8:\n"
    "str r0, [r1]\n"
    "movs r2, #0x97\n"
    "lsls r2, r2, #4\n"
    "adds r1, r6, r2\n"
    "str r0, [r1]\n"
    "ldr r3, .Lchicken_festival_07e0\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r4, [sp, #0x4c]\n"
    "str r0, [r4]\n"
    "strh r0, [r4, #4]\n"
    "ldr r1, [sp, #0x50]\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r2, [sp, #0x54]\n"
    "str r0, [r2]\n"
    "strh r0, [r2, #4]\n"
    "adds r3, #0x20\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "ldr r4, .Lchicken_festival_07e4\n"
    "adds r1, r6, r4\n"
    "str r0, [r1]\n"
    "ldr r2, .Lchicken_festival_07e8\n"
    "adds r1, r6, r2\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r3, [sp, #0x58]\n"
    "str r0, [r3]\n"
    "strh r0, [r3, #4]\n"
    "ldr r4, [sp, #0x5c]\n"
    "str r0, [r4]\n"
    "strh r0, [r4, #4]\n"
    "ldr r1, [sp, #0x60]\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "adds r2, #0x20\n"
    "adds r1, r6, r2\n"
    "str r0, [r1]\n"
    "movs r3, #0x9c\n"
    "lsls r3, r3, #4\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "ldr r4, .Lchicken_festival_07ec\n"
    "adds r1, r6, r4\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r1, [sp, #0x64]\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r2, [sp, #0x68]\n"
    "str r0, [r2]\n"
    "strh r0, [r2, #4]\n"
    "ldr r3, [sp, #0x6c]\n"
    "str r0, [r3]\n"
    "strh r0, [r3, #4]\n"
    "adds r4, #0x20\n"
    "adds r1, r6, r4\n"
    "str r0, [r1]\n"
    "ldr r0, .Lchicken_festival_07f0\n"
    "adds r1, r6, r0\n"
    "movs r0, #1\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_056c:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_056c\n"
    "movs r2, #1\n"
    "movs r1, #0\n"
    "movs r3, #1\n"
    "rsbs r3, r3, #0\n"
    "movs r4, #0x9f\n"
    "lsls r4, r4, #4\n"
    "adds r0, r6, r4\n"
    ".Lchicken_festival_0582:\n"
    "str r1, [r0]\n"
    "strh r1, [r0, #4]\n"
    "str r1, [r0, #8]\n"
    "strh r1, [r0, #0xc]\n"
    "str r1, [r0, #0x10]\n"
    "strh r1, [r0, #0x14]\n"
    "str r1, [r0, #0x18]\n"
    "strh r1, [r0, #0x1c]\n"
    "adds r0, #0x20\n"
    "subs r2, #1\n"
    "cmp r2, r3\n"
    "bne .Lchicken_festival_0582\n"
    "movs r0, #0xa3\n"
    "lsls r0, r0, #4\n"
    "adds r1, r6, r0\n"
    "movs r0, #0\n"
    "str r0, [r1]\n"
    "ldr r2, .Lchicken_festival_07f4\n"
    "adds r1, r6, r2\n"
    "movs r0, #1\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_05b0:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_05b0\n"
    "movs r2, #1\n"
    "movs r1, #0\n"
    "movs r3, #1\n"
    "rsbs r3, r3, #0\n"
    "ldr r4, .Lchicken_festival_07f8\n"
    "adds r0, r6, r4\n"
    ".Lchicken_festival_05c4:\n"
    "str r1, [r0]\n"
    "strh r1, [r0, #4]\n"
    "str r1, [r0, #8]\n"
    "strh r1, [r0, #0xc]\n"
    "str r1, [r0, #0x10]\n"
    "strh r1, [r0, #0x14]\n"
    "str r1, [r0, #0x18]\n"
    "strh r1, [r0, #0x1c]\n"
    "adds r0, #0x20\n"
    "subs r2, #1\n"
    "cmp r2, r3\n"
    "bne .Lchicken_festival_05c4\n"
    "ldr r0, .Lchicken_festival_07fc\n"
    "adds r1, r6, r0\n"
    "movs r0, #0\n"
    "str r0, [r1]\n"
    "movs r2, #0xa8\n"
    "lsls r2, r2, #4\n"
    "adds r1, r6, r2\n"
    "str r0, [r1]\n"
    "ldr r3, .Lchicken_festival_0800\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r4, [sp, #0x20]\n"
    "str r0, [r4]\n"
    "strh r0, [r4, #4]\n"
    "ldr r1, [sp, #0x28]\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r2, [sp, #0x30]\n"
    "str r0, [r2]\n"
    "strh r0, [r2, #4]\n"
    "adds r3, #0x20\n"
    "adds r1, r6, r3\n"
    "str r0, [r1]\n"
    "ldr r4, .Lchicken_festival_0804\n"
    "adds r1, r6, r4\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r1, [sp, #0x34]\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r2, [sp, #0x38]\n"
    "str r0, [r2]\n"
    "strh r0, [r2, #4]\n"
    "ldr r3, [sp, #0x3c]\n"
    "str r0, [r3]\n"
    "strh r0, [r3, #4]\n"
    "adds r4, #0x20\n"
    "adds r1, r6, r4\n"
    "str r0, [r1]\n"
    "ldr r2, .Lchicken_festival_0808\n"
    "adds r1, r6, r2\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "ldr r3, [sp, #0x40]\n"
    "str r0, [r3]\n"
    "strh r0, [r3, #4]\n"
    "ldr r4, [sp, #0x44]\n"
    "str r0, [r4]\n"
    "strh r0, [r4, #4]\n"
    "ldr r1, [sp, #0x48]\n"
    "str r0, [r1]\n"
    "strh r0, [r1, #4]\n"
    "adds r2, #0x20\n"
    "adds r1, r6, r2\n"
    "movs r0, #9\n"
    "movs r3, #0\n"
    "movs r2, #1\n"
    "rsbs r2, r2, #0\n"
    ".Lchicken_festival_0652:\n"
    "stm r1!, {r3}\n"
    "subs r0, #1\n"
    "cmp r0, r2\n"
    "bne .Lchicken_festival_0652\n"
    "ldr r3, .Lchicken_festival_080c\n"
    "adds r5, r6, r3\n"
    "adds r0, r5, #0\n"
    "bl __22ChickenFestivalEntrant\n"
    "movs r4, #0xb3\n"
    "lsls r4, r4, #4\n"
    "adds r0, r6, r4\n"
    "movs r1, #0\n"
    "strb r1, [r0]\n"
    "ldr r2, .Lchicken_festival_0810\n"
    "adds r0, r6, r2\n"
    "strb r1, [r0]\n"
    "ldr r3, .Lchicken_festival_0814\n"
    "adds r1, r6, r3\n"
    "movs r0, #0x5a\n"
    "strb r0, [r1]\n"
    "adds r4, #0x2a\n"
    "adds r0, r6, r4\n"
    "movs r2, #0x19\n"
    "strb r2, [r0]\n"
    "ldr r1, .Lchicken_festival_0818\n"
    "adds r0, r6, r1\n"
    "strb r2, [r0]\n"
    "adds r3, #3\n"
    "adds r1, r6, r3\n"
    "movs r0, #2\n"
    "strb r0, [r1]\n"
    "adds r4, #3\n"
    "adds r1, r6, r4\n"
    "movs r0, #0x10\n"
    "strb r0, [r1]\n"
    "ldr r1, .Lchicken_festival_081c\n"
    "adds r0, r6, r1\n"
    "strb r2, [r0]\n"
    "adds r3, #4\n"
    "adds r0, r6, r3\n"
    "strh r2, [r0]\n"
    "adds r4, #5\n"
    "adds r0, r6, r4\n"
    "strh r2, [r0]\n"
    "ldr r0, .Lchicken_festival_0820\n"
    "adds r1, r6, r0\n"
    "movs r0, #0x22\n"
    "strh r0, [r1]\n"
    "ldr r1, .Lchicken_festival_0824\n"
    "adds r0, r6, r1\n"
    "strh r2, [r0]\n"
    "ldr r2, .Lchicken_festival_0828\n"
    "adds r1, r6, r2\n"
    "movs r0, #0x24\n"
    "strh r0, [r1]\n"
    "adds r3, #0xa\n"
    "adds r1, r6, r3\n"
    "movs r0, #0x46\n"
    "strb r0, [r1]\n"
    "adds r4, #9\n"
    "adds r1, r6, r4\n"
    "movs r0, #0x14\n"
    "strb r0, [r1]\n"
    "ldr r1, .Lchicken_festival_082c\n"
    "adds r0, r6, r1\n"
    "movs r2, #0x3c\n"
    "strb r2, [r0]\n"
    "adds r3, #3\n"
    "adds r0, r6, r3\n"
    "movs r1, #0x73\n"
    "strb r1, [r0]\n"
    "adds r4, #3\n"
    "adds r0, r6, r4\n"
    "strb r2, [r0]\n"
    "adds r3, #2\n"
    "adds r0, r6, r3\n"
    "strb r1, [r0]\n"
    "adds r4, #2\n"
    "adds r0, r6, r4\n"
    "strb r2, [r0]\n"
    "ldr r2, .Lchicken_festival_0830\n"
    "adds r0, r6, r2\n"
    "strb r1, [r0]\n"
    "adds r3, #3\n"
    "adds r4, r6, r3\n"
    "movs r0, #0x2d\n"
    "strh r0, [r4]\n"
    "ldr r1, .Lchicken_festival_0834\n"
    "adds r0, r6, r1\n"
    "movs r1, #0xb4\n"
    "strb r1, [r0]\n"
    "adds r3, #3\n"
    "adds r2, r6, r3\n"
    "movs r0, #0x78\n"
    "strb r0, [r2]\n"
    "ldr r2, .Lchicken_festival_0838\n"
    "adds r0, r6, r2\n"
    "strb r1, [r0]\n"
    "adds r3, #2\n"
    "adds r0, r6, r3\n"
    "strb r1, [r0]\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "bl strcpy\n"
    "mov r0, sb\n"
    "ldrb r1, [r0, #0x10]\n"
    "ldr r2, .Lchicken_festival_083c\n"
    "adds r0, r6, r2\n"
    "strb r1, [r0]\n"
    "mov r3, sb\n"
    "ldrb r1, [r3, #0x11]\n"
    "adds r2, #1\n"
    "adds r0, r6, r2\n"
    "strb r1, [r0]\n"
    "ldrh r0, [r4]\n"
    "lsls r0, r0, #0x10\n"
    "movs r1, #0xb4\n"
    "lsls r1, r1, #1\n"
    "bl __divsi3\n"
    "strh r0, [r4]\n"
    "ldr r3, .Lchicken_festival_0840\n"
    "adds r4, r6, r3\n"
    "ldr r1, [r4, #4]\n"
    "adds r0, r4, #0\n"
    "bl ReleaseObjPaletteHandle\n"
    "adds r0, r4, #0\n"
    "bl AllocateObjPaletteHandle\n"
    "str r0, [r4, #4]\n"
    "ldr r0, .Lchicken_festival_0844\n"
    "adds r4, r6, r0\n"
    "ldr r1, [r4, #4]\n"
    "adds r0, r4, #0\n"
    "bl ReleaseObjPaletteHandle\n"
    "adds r0, r4, #0\n"
    "bl AllocateObjPaletteHandle\n"
    "str r0, [r4, #4]\n"
    "movs r7, #0\n"
    "movs r1, #0xe6\n"
    "lsls r1, r1, #3\n"
    "adds r5, r6, r1\n"
    ".Lchicken_festival_0778:\n"
    "lsls r4, r7, #3\n"
    "adds r4, r4, r6\n"
    "ldr r2, .Lchicken_festival_0848\n"
    "adds r4, r4, r2\n"
    "ldr r1, [r5]\n"
    "adds r0, r4, #0\n"
    "bl ReleaseObjPaletteHandle\n"
    "adds r0, r4, #0\n"
    "bl AllocateObjPaletteHandle\n"
    "str r0, [r5]\n"
    "adds r5, #8\n"
    "adds r7, #1\n"
    "cmp r7, #1\n"
    "ble .Lchicken_festival_0778\n"
    "movs r7, #0\n"
    "movs r3, #0xe8\n"
    "lsls r3, r3, #3\n"
    "adds r5, r6, r3\n"
    ".Lchicken_festival_07a0:\n"
    "lsls r4, r7, #3\n"
    "adds r4, r4, r6\n"
    "ldr r0, .Lchicken_festival_084c\n"
    "adds r4, r4, r0\n"
    "ldr r1, [r5]\n"
    "adds r0, r4, #0\n"
    "bl ReleaseObjPaletteHandle\n"
    "adds r0, r4, #0\n"
    "bl AllocateObjPaletteHandle\n"
    "str r0, [r5]\n"
    "adds r5, #8\n"
    "adds r7, #1\n"
    "cmp r7, #7\n"
    "ble .Lchicken_festival_07a0\n"
    "movs r1, #0xe3\n"
    "lsls r1, r1, #3\n"
    "adds r0, r6, r1\n"
    "ldr r0, [r0]\n"
    "movs r1, #0\n"
    "bl ShowPortrait__C12UiStateOwnerUi\n"
    "adds r0, r6, #0\n"
    "add sp, #0x70\n"
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov sb, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r1}\n"
    "bx r1\n"
    ".align 2, 0\n"
    ".Lchicken_festival_07e0: .word 0x974\n"
    ".Lchicken_festival_07e4: .word 0x998\n"
    ".Lchicken_festival_07e8: .word 0x99c\n"
    ".Lchicken_festival_07ec: .word 0x9c4\n"
    ".Lchicken_festival_07f0: .word 0x9e8\n"
    ".Lchicken_festival_07f4: .word 0xa34\n"
    ".Lchicken_festival_07f8: .word 0xa3c\n"
    ".Lchicken_festival_07fc: .word 0xa7c\n"
    ".Lchicken_festival_0800: .word 0xa84\n"
    ".Lchicken_festival_0804: .word 0xaa8\n"
    ".Lchicken_festival_0808: .word 0xacc\n"
    ".Lchicken_festival_080c: .word 0xb1c\n"
    ".Lchicken_festival_0810: .word 0xb58\n"
    ".Lchicken_festival_0814: .word 0xb59\n"
    ".Lchicken_festival_0818: .word 0xb5b\n"
    ".Lchicken_festival_081c: .word 0xb5e\n"
    ".Lchicken_festival_0820: .word 0xb64\n"
    ".Lchicken_festival_0824: .word 0xb66\n"
    ".Lchicken_festival_0828: .word 0xb68\n"
    ".Lchicken_festival_082c: .word 0xb6c\n"
    ".Lchicken_festival_0830: .word 0xb71\n"
    ".Lchicken_festival_0834: .word 0xb74\n"
    ".Lchicken_festival_0838: .word 0xb76\n"
    ".Lchicken_festival_083c: .word 0xb2c\n"
    ".Lchicken_festival_0840: .word 0x71c\n"
    ".Lchicken_festival_0844: .word 0x724\n"
    ".Lchicken_festival_0848: .word 0x72c\n"
    ".Lchicken_festival_084c: .word 0x73c\n"
);

bool ChickenFestivalMinigameCore::HasWon() const
{
    return won;
}

SceneTransitionOwner ChickenFestivalMinigameCore::Run()
{
    PrepareDisplay();
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareDisplayRegisterValue control(0x3F);
    display->SetBlendControl(control);
    ResetRun();
    music_player_0.Start(0x21);
    while (!finished) {
        UpdateHardwareFrame(this);
        switch (phase) {
        case 1: UpdateRoundIntroduction(); break;
        case 2: UpdateActiveRound(); break;
        case 0: UpdateRoundPreview(); break;
        case 3: UpdateRoundResult(); break;
        }
    }
    while (blend.IsQueued())
        UpdateHardwareFrame(this);
    return SceneTransitionOwner();
}

void ChickenFestivalMinigameCore::PrepareDisplay()
{
    EnableHardwareForcedBlank(this);
}

void ChickenFestivalMinigameCore::ResetRun()
{
    paused = 0;
    finished = false;
    round_index = starting_round;
    phase = 0;
    opponent_indices[0] = 22;
    opponent_indices[1] = 22;
    opponent_indices[2] = 22;
    UiStateOwner * window = ui_state.Get();
    HardwareInputState * input = &GetHardwareCoreState(&this->state)->input;
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&this->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&this->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&this->state);
    HardwareMusicPlayerSlot * music = &music_player_1;
    window->Update(input, sprites, display, commands, interrupts, music);
}

asm_unified(
    "    .align 2, 0\n"
    "thumb_func_start UpdateRoundIntroduction__27ChickenFestivalMinigameCore\n"
    "UpdateRoundIntroduction__27ChickenFestivalMinigameCore:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, sb\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
    "sub sp, #0xb8\n"
    "adds r7, r0, #0\n"
    "movs r0, #0xe3\n"
    "lsls r0, r0, #3\n"
    "adds r4, r7, r0\n"
    "movs r5, #0\n"
    "ldr r0, [r4]\n"
    "cmp r5, r0\n"
    "beq .Lchicken_festival_0a32\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_0a32\n"
    "movs r1, #3\n"
    "bl _._12UiStateOwner\n"
    ".Lchicken_festival_0a32:\n"
    "str r5, [r4]\n"
    "movs r0, #4\n"
    "bl __builtin_new\n"
    "adds r5, r0, #0\n"
    "add r0, sp, #0xc\n"
    "bl __17ObjTileCollection\n"
    "add r4, sp, #0x10\n"
    "adds r0, r4, #0\n"
    "bl __20ObjPaletteCollection\n"
    "movs r0, #0\n"
    "str r0, [sp]\n"
    "add r1, sp, #0xc\n"
    "str r1, [sp, #4]\n"
    "str r4, [sp, #8]\n"
    "adds r0, r5, #0\n"
    "movs r1, #0\n"
    "movs r2, #0xf\n"
    "movs r3, #0\n"
    "bl __12UiStateOwnerUiUiUiUiRC17ObjTileCollectionRC20ObjPaletteCollection\n"
    "movs r2, #0xe3\n"
    "lsls r2, r2, #3\n"
    "adds r6, r7, r2\n"
    "adds r5, r0, #0\n"
    "ldr r0, [r6]\n"
    "cmp r5, r0\n"
    "beq .Lchicken_festival_0a78\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_0a78\n"
    "movs r1, #3\n"
    "bl _._12UiStateOwner\n"
    ".Lchicken_festival_0a78:\n"
    "str r5, [r6]\n"
    "adds r0, r4, #0\n"
    "movs r1, #2\n"
    "bl _._20ObjPaletteCollection\n"
    "add r0, sp, #0xc\n"
    "movs r1, #2\n"
    "bl _._17ObjTileCollection\n"
    "movs r3, #0xe3\n"
    "lsls r3, r3, #3\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0]\n"
    "movs r1, #0\n"
    "bl ShowPortrait__C12UiStateOwnerUi\n"
    "add r0, sp, #0xc\n"
    "bl InitializeObjTilePoolOwner\n"
    "movs r5, #0\n"
    "str r5, [sp, #0x10]\n"
    "add r6, sp, #0x14\n"
    "adds r0, r6, #0\n"
    "bl InitializeObjTilePoolOwner\n"
    "str r5, [r6, #4]\n"
    "add r4, sp, #0x1c\n"
    "mov r8, r4\n"
    "mov r0, r8\n"
    "bl InitializeObjTilePoolOwner\n"
    "str r5, [r4, #4]\n"
    "add r4, sp, #0x24\n"
    "adds r0, r4, #0\n"
    "bl InitializeObjTilePoolOwner\n"
    "str r5, [r4, #4]\n"
    "add r4, sp, #0x2c\n"
    "adds r0, r4, #0\n"
    "bl InitializeObjTilePoolOwner\n"
    "str r5, [r4, #4]\n"
    "ldr r1, [sp, #0x10]\n"
    "add r0, sp, #0xc\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0xc\n"
    "movs r1, #3\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x10]\n"
    "add r0, sp, #0xc\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x84]\n"
    "ldr r1, [sp, #0x18]\n"
    "adds r0, r6, #0\n"
    "bl ReleaseObjTileHandle\n"
    "adds r0, r6, #0\n"
    "movs r1, #7\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x18]\n"
    "adds r0, r6, #0\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x88]\n"
    "ldr r1, [sp, #0x20]\n"
    "mov r0, r8\n"
    "bl ReleaseObjTileHandle\n"
    "mov r0, r8\n"
    "movs r1, #3\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x20]\n"
    "mov r0, r8\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x8c]\n"
    "add r0, sp, #0x34\n"
    "bl ConstructObjPalettePoolOwner\n"
    "add r0, sp, #0x34\n"
    "bl AllocateObjPaletteHandle\n"
    "str r0, [sp, #0x38]\n"
    "movs r0, #0x79\n"
    "str r0, [sp, #0x90]\n"
    "ldr r1, .Lchicken_festival_0cb4\n"
    "adds r0, r7, r1\n"
    "strb r5, [r0]\n"
    "ldr r2, .Lchicken_festival_0cb8\n"
    "adds r0, r7, r2\n"
    "strb r5, [r0]\n"
    "ldr r3, .Lchicken_festival_0cbc\n"
    "adds r1, r7, r3\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    "ldr r4, .Lchicken_festival_0cc0\n"
    "adds r0, r7, r4\n"
    "strb r5, [r0]\n"
    "adds r0, r7, #0\n"
    "bl LoadChickenFestivalGraphics\n"
    "add r0, sp, #0x3c\n"
    "bl ConstructObjPalettePoolOwner\n"
    "ldr r1, [sp, #0x38]\n"
    "add r0, sp, #0x3c\n"
    "bl RetainObjPaletteHandle\n"
    "str r0, [sp, #0x40]\n"
    "add r4, sp, #0x3c\n"
    "adds r0, r7, #0\n"
    "adds r1, r4, #0\n"
    "bl InitializeChickenFestivalRoundOverlaySprites\n"
    "str r5, [sp, #0x94]\n"
    "mov r0, sp\n"
    "adds r0, #0x44\n"
    "str r0, [sp, #0x9c]\n"
    ".Lchicken_festival_0b74:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r2, .Lchicken_festival_0cc4\n"
    "adds r1, r7, r2\n"
    "ldr r1, [r1]\n"
    "movs r2, #0\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r5, r0, #0\n"
    "ldr r3, [sp, #0x94]\n"
    "lsls r3, r3, #2\n"
    "mov sb, r3\n"
    "adds r4, r3, r7\n"
    "ldr r0, .Lchicken_festival_0cc8\n"
    "adds r4, r4, r0\n"
    "ldr r0, [r4]\n"
    "cmp r5, r0\n"
    "beq .Lchicken_festival_0ba2\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_0ba2:\n"
    "str r5, [r4]\n"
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
    "mov r1, sb\n"
    "adds r5, r1, r7\n"
    "ldr r2, .Lchicken_festival_0ccc\n"
    "mov sl, r2\n"
    "add r5, sl\n"
    "ldr r0, [r5]\n"
    "adds r6, r1, r7\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_0bda\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_0bda:\n"
    "str r4, [r5]\n"
    "ldr r3, .Lchicken_festival_0cc8\n"
    "adds r3, r3, r6\n"
    "mov r8, r3\n"
    "ldr r0, [r3]\n"
    "movs r1, #2\n"
    "bl ResolveIndexedResourceHandle\n"
    "mov r4, sl\n"
    "adds r2, r6, r4\n"
    "ldr r3, [r2]\n"
    "ldr r5, [sp, #0x94]\n"
    "lsls r1, r5, #6\n"
    "adds r1, r7, r1\n"
    "adds r0, r1, #0\n"
    "adds r0, #0x8a\n"
    "ldrh r0, [r0]\n"
    "lsrs r0, r0, #8\n"
    "subs r0, #9\n"
    "strh r0, [r3]\n"
    "ldr r3, [r2]\n"
    "adds r1, #0x8c\n"
    "ldrh r0, [r1]\n"
    "lsrs r0, r0, #8\n"
    "subs r0, #0x20\n"
    "strh r0, [r3, #2]\n"
    "ldr r0, [r2]\n"
    "ldr r1, [sp, #0x8c]\n"
    "add sb, r1\n"
    "mov r3, sb\n"
    "strh r3, [r0, #6]\n"
    "ldr r4, [r2]\n"
    "ldr r5, .Lchicken_festival_0cd0\n"
    "adds r0, r7, r5\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
    "strh r0, [r4, #4]\n"
    "ldr r0, [sp, #0x94]\n"
    "lsls r6, r0, #5\n"
    "adds r5, r6, r7\n"
    "ldr r1, .Lchicken_festival_0cd4\n"
    "adds r4, r5, r1\n"
    "mov r2, r8\n"
    "ldr r0, [r2]\n"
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
    "ldr r0, [sp, #0x9c]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r0, [sp, #0x9c]\n"
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r1, r3}\n"
    "stm r4!, {r1, r3}\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "ldr r2, .Lchicken_festival_0cd8\n"
    "adds r5, r5, r2\n"
    "ldr r1, [r5]\n"
    "movs r3, #0\n"
    "str r6, [sp, #0xa4]\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_0c78\n"
    "ldrh r3, [r5, #4]\n"
    ".Lchicken_festival_0c78:\n"
    "adds r6, r0, #0\n"
    "mov r4, sb\n"
    "lsls r2, r4, #5\n"
    "ldr r5, .Lchicken_festival_0cdc\n"
    "adds r2, r2, r5\n"
    "add r0, sp, #0x3c\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r0, sp, #0x3c\n"
    "mov sl, r0\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_0ce0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_0ca4\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x3c\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_0ca4:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "ldr r5, [sp, #0x94]\n"
    "adds r5, #1\n"
    "str r5, [sp, #0xa0]\n"
    "b .Lchicken_festival_0db0\n"
    ".align 2, 0\n"
    ".Lchicken_festival_0cb4: .word 0xb33\n"
    ".Lchicken_festival_0cb8: .word 0xb34\n"
    ".Lchicken_festival_0cbc: .word 0xb3c\n"
    ".Lchicken_festival_0cc0: .word 0xb3b\n"
    ".Lchicken_festival_0cc4: .word 0x784\n"
    ".Lchicken_festival_0cc8: .word 0x91c\n"
    ".Lchicken_festival_0ccc: .word 0x924\n"
    ".Lchicken_festival_0cd0: .word 0x71c\n"
    ".Lchicken_festival_0cd4: .word 0x92c\n"
    ".Lchicken_festival_0cd8: .word 0x934\n"
    ".Lchicken_festival_0cdc: .word OBJ_VRAM0\n"
    ".Lchicken_festival_0ce0:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x68]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x64]\n"
    "add r1, sp, #0x68\n"
    "add r0, sp, #0x64\n"
    "cmp r4, #1\n"
    "bhs .Lchicken_festival_0cf8\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_0cf8:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_0d16\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_0d1a\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_0d1a\n"
    ".Lchicken_festival_0d16:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lchicken_festival_0d1a:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xb4]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "ldr r0, [sp, #0x94]\n"
    "adds r0, #1\n"
    "str r0, [sp, #0xa0]\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_0d48\n"
    ".Lchicken_festival_0d2c:\n"
    "mov r1, ip\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_0d3e\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_0d3e:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_0d2c\n"
    ".Lchicken_festival_0d48:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x68]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_0d64\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_0d60\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_0d60:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_0d8c\n"
    ".Lchicken_festival_0d64:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_0d8a\n"
    ".Lchicken_festival_0d6c:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_0d7c\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_0d7c:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_0d6c\n"
    ".Lchicken_festival_0d8a:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_0d8c:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_0d9c\n"
    ".Lchicken_festival_0d96:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_0d96\n"
    ".Lchicken_festival_0d9c:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_0da4\n"
    "bl free\n"
    ".Lchicken_festival_0da4:\n"
    "ldr r0, [sp, #0xb4]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0xb4]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_0db0:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "mov r8, r0\n"
    "ldr r2, [sp, #0xa4]\n"
    "adds r0, r2, r7\n"
    "ldr r4, .Lchicken_festival_0e14\n"
    "adds r0, r0, r4\n"
    "ldr r5, [r0]\n"
    "ldr r3, .Lchicken_festival_0e18\n"
    "adds r0, r7, r3\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
    "adds r2, r0, #0\n"
    "ldr r0, [sp, #0xa4]\n"
    "adds r6, r0, r7\n"
    "adds r6, r6, r4\n"
    "ldr r0, [r6]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_0dde\n"
    "ldrh r3, [r6, #4]\n"
    ".Lchicken_festival_0dde:\n"
    "mov r6, r8\n"
    "lsls r2, r2, #5\n"
    "ldr r1, .Lchicken_festival_0e1c\n"
    "adds r2, r2, r1\n"
    "add r0, sp, #0x3c\n"
    "adds r1, r5, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r2, sp, #0x3c\n"
    "mov sl, r2\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_0e20\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_0e0a\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x3c\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_0e0a:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_0ee8\n"
    ".align 2, 0\n"
    ".Lchicken_festival_0e14: .word 0x93c\n"
    ".Lchicken_festival_0e18: .word 0x71c\n"
    ".Lchicken_festival_0e1c: .word OBJ_PLTT\n"
    ".Lchicken_festival_0e20:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x70]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x6c]\n"
    "add r1, sp, #0x70\n"
    "add r0, sp, #0x6c\n"
    "cmp r4, #1\n"
    "bhs .Lchicken_festival_0e38\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_0e38:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_0e56\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_0e5a\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_0e5a\n"
    ".Lchicken_festival_0e56:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lchicken_festival_0e5a:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xb4]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_0e80\n"
    ".Lchicken_festival_0e66:\n"
    "mov r0, ip\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_0e76\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_0e76:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_0e66\n"
    ".Lchicken_festival_0e80:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x70]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_0e9c\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_0e98\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_0e98:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_0ec4\n"
    ".Lchicken_festival_0e9c:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_0ec2\n"
    ".Lchicken_festival_0ea4:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_0eb4\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_0eb4:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_0ea4\n"
    ".Lchicken_festival_0ec2:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_0ec4:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_0ed4\n"
    ".Lchicken_festival_0ece:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_0ece\n"
    ".Lchicken_festival_0ed4:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_0edc\n"
    "bl free\n"
    ".Lchicken_festival_0edc:\n"
    "ldr r0, [sp, #0xb4]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0xb4]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_0ee8:\n"
    "ldr r2, [sp, #0xa0]\n"
    "str r2, [sp, #0x94]\n"
    "cmp r2, #1\n"
    "bhi .Lchicken_festival_0ef2\n"
    "b .Lchicken_festival_0b74\n"
    ".Lchicken_festival_0ef2:\n"
    "ldr r3, .Lchicken_festival_0f30\n"
    "adds r4, r7, r3\n"
    "ldr r5, .Lchicken_festival_0f34\n"
    "adds r3, r7, r5\n"
    "movs r0, #0xb4\n"
    "lsls r0, r0, #4\n"
    "adds r2, r7, r0\n"
    "subs r5, #8\n"
    "adds r1, r7, r5\n"
    "movs r0, #1\n"
    "str r0, [r1]\n"
    "str r0, [r2]\n"
    "str r0, [r3]\n"
    "str r0, [r4]\n"
    "ldr r0, .Lchicken_festival_0f38\n"
    "adds r2, r7, r0\n"
    "movs r3, #0xb5\n"
    "lsls r3, r3, #4\n"
    "adds r1, r7, r3\n"
    "movs r0, #0\n"
    "str r0, [r1]\n"
    "str r0, [r2]\n"
    "adds r0, r7, #0\n"
    "ldr r1, [sp, #0x88]\n"
    "bl LoadChickenFestivalArenaSprites\n"
    "movs r4, #0\n"
    "str r4, [sp, #0x98]\n"
    "subs r5, #0x30\n"
    "b .Lchicken_festival_15fe\n"
    ".align 2, 0\n"
    ".Lchicken_festival_0f30: .word 0xb48\n"
    ".Lchicken_festival_0f34: .word 0xb4c\n"
    ".Lchicken_festival_0f38: .word 0xb54\n"
    ".Lchicken_festival_0f3c:\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareFrame\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareInput\n"
    "movs r1, #0xf4\n"
    "lsls r1, r1, #3\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "ldr r1, [r0]\n"
    "rsbs r0, r1, #0\n"
    "orrs r0, r1\n"
    "cmp r0, #0\n"
    "bge .Lchicken_festival_0f5c\n"
    "b .Lchicken_festival_11be\n"
    ".Lchicken_festival_0f5c:\n"
    "ldr r2, .Lchicken_festival_0f7c\n"
    "adds r0, r7, r2\n"
    "ldr r1, [r0]\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_0f70\n"
    "ldr r3, .Lchicken_festival_0f80\n"
    "adds r0, r7, r3\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_0f84\n"
    ".Lchicken_festival_0f70:\n"
    "adds r0, r7, #0\n"
    "ldr r1, [sp, #0x90]\n"
    "bl UpdateChickenFestivalDialogue\n"
    "str r0, [sp, #0x90]\n"
    "b .Lchicken_festival_11be\n"
    ".align 2, 0\n"
    ".Lchicken_festival_0f7c: .word 0xb18\n"
    ".Lchicken_festival_0f80: .word 0xb33\n"
    ".Lchicken_festival_0f84:\n"
    "subs r0, r1, #1\n"
    "cmp r0, #1\n"
    "bls .Lchicken_festival_0f8c\n"
    "b .Lchicken_festival_11be\n"
    ".Lchicken_festival_0f8c:\n"
    "movs r5, #0xe3\n"
    "lsls r5, r5, #3\n"
    "adds r4, r7, r5\n"
    "ldr r0, [r4]\n"
    "bl GetState__C12UiStateOwner\n"
    "mov sl, r0\n"
    "ldr r4, [r4]\n"
    "mov sb, r4\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCoreState\n"
    "mov r8, r0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r6, r0, #0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDisplayState\n"
    "adds r5, r0, #0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "adds r4, r0, #0\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareInterruptList\n"
    "movs r2, #0xe1\n"
    "lsls r2, r2, #3\n"
    "adds r1, r7, r2\n"
    "str r4, [sp]\n"
    "str r0, [sp, #4]\n"
    "str r1, [sp, #8]\n"
    "mov r0, sb\n"
    "mov r1, r8\n"
    "adds r2, r6, #0\n"
    "adds r3, r5, #0\n"
    "bl Update__C12UiStateOwnerP18HardwareInputStateP25HardwareSpriteBufferStateP20HardwareDisplayStateP18HardwareLinkedListP21HardwareInterruptListP23HardwareMusicPlayerSlot\n"
    "cmp r0, #6\n"
    "bls .Lchicken_festival_0fe2\n"
    "b .Lchicken_festival_11be\n"
    ".Lchicken_festival_0fe2:\n"
    "lsls r0, r0, #2\n"
    "ldr r1, .Lchicken_festival_0fec\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0]\n"
    "mov pc, r0\n"
    ".align 2, 0\n"
    ".Lchicken_festival_0fec: .word .Lchicken_festival_0ff0\n"
    ".Lchicken_festival_0ff0:\n"
    ".word .Lchicken_festival_100c\n"
    ".word .Lchicken_festival_1144\n"
    ".word .Lchicken_festival_1144\n"
    ".word .Lchicken_festival_1036\n"
    ".word .Lchicken_festival_1144\n"
    ".word .Lchicken_festival_1144\n"
    ".word .Lchicken_festival_1144\n"
    ".Lchicken_festival_100c:\n"
    "ldr r3, .Lchicken_festival_1020\n"
    "adds r0, r7, r3\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_1028\n"
    "ldr r4, .Lchicken_festival_1024\n"
    "adds r1, r7, r4\n"
    "movs r0, #2\n"
    "str r0, [r1]\n"
    "b .Lchicken_festival_11be\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1020: .word 0xb34\n"
    ".Lchicken_festival_1024: .word 0xb14\n"
    ".Lchicken_festival_1028:\n"
    "movs r5, #0xe3\n"
    "lsls r5, r5, #3\n"
    "adds r0, r7, r5\n"
    "ldr r0, [r0]\n"
    "bl OpenUiWindow\n"
    "b .Lchicken_festival_11be\n"
    ".Lchicken_festival_1036:\n"
    "mov r0, sl\n"
    "cmp r0, #5\n"
    "bgt .Lchicken_festival_1046\n"
    "cmp r0, #4\n"
    "bge .Lchicken_festival_1094\n"
    "cmp r0, #1\n"
    "beq .Lchicken_festival_105a\n"
    "b .Lchicken_festival_104c\n"
    ".Lchicken_festival_1046:\n"
    "mov r1, sl\n"
    "cmp r1, #6\n"
    "beq .Lchicken_festival_10c8\n"
    ".Lchicken_festival_104c:\n"
    "movs r2, #0xe3\n"
    "lsls r2, r2, #3\n"
    "adds r0, r7, r2\n"
    "ldr r0, [r0]\n"
    "bl CloseUiWindow\n"
    "b .Lchicken_festival_1144\n"
    ".Lchicken_festival_105a:\n"
    "ldr r3, .Lchicken_festival_1074\n"
    "adds r0, r7, r3\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_107c\n"
    "movs r4, #0xe3\n"
    "lsls r4, r4, #3\n"
    "adds r0, r7, r4\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lchicken_festival_1078\n"
    "bl SetUiWindowText\n"
    "b .Lchicken_festival_1144\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1074: .word 0xb18\n"
    ".Lchicken_festival_1078: .word gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsAnnouncement\n"
    ".Lchicken_festival_107c:\n"
    "cmp r0, #2\n"
    "bne .Lchicken_festival_1144\n"
    "movs r5, #0xe3\n"
    "lsls r5, r5, #3\n"
    "adds r0, r7, r5\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lchicken_festival_1090\n"
    "bl SetUiWindowText\n"
    "b .Lchicken_festival_1144\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1090: .word gText_HarvestSpriteMiniGame_ChickenFestival_FinalRoundAnnouncement\n"
    ".Lchicken_festival_1094:\n"
    "ldr r1, .Lchicken_festival_10b8\n"
    "adds r0, r7, r1\n"
    "ldrb r4, [r0]\n"
    "cmp r4, #0\n"
    "bne .Lchicken_festival_1144\n"
    "movs r2, #0xe3\n"
    "lsls r2, r2, #3\n"
    "adds r0, r7, r2\n"
    "ldr r0, [r0]\n"
    "ldr r1, .Lchicken_festival_10bc\n"
    "ldr r2, .Lchicken_festival_10c0\n"
    "ldr r3, .Lchicken_festival_10c4\n"
    "str r4, [sp]\n"
    "str r4, [sp, #4]\n"
    "str r4, [sp, #8]\n"
    "bl SetUiWindowPromptChoices\n"
    "b .Lchicken_festival_1144\n"
    ".align 2, 0\n"
    ".Lchicken_festival_10b8: .word 0xb34\n"
    ".Lchicken_festival_10bc: .word gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationQuestion\n"
    ".Lchicken_festival_10c0: .word gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationNo\n"
    ".Lchicken_festival_10c4: .word gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationYes\n"
    ".Lchicken_festival_10c8:\n"
    "movs r3, #0xe3\n"
    "lsls r3, r3, #3\n"
    "adds r4, r7, r3\n"
    "ldr r0, [r4]\n"
    "bl GetChoiceResult__C12UiStateOwner\n"
    "cmp r0, #1\n"
    "beq .Lchicken_festival_10de\n"
    "cmp r0, #2\n"
    "beq .Lchicken_festival_113c\n"
    "b .Lchicken_festival_1144\n"
    ".Lchicken_festival_10de:\n"
    "ldr r5, .Lchicken_festival_10f4\n"
    "adds r0, r7, r5\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "beq .Lchicken_festival_110c\n"
    "cmp r0, #1\n"
    "bgt .Lchicken_festival_10f8\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_10fe\n"
    "b .Lchicken_festival_1124\n"
    ".align 2, 0\n"
    ".Lchicken_festival_10f4: .word 0xb18\n"
    ".Lchicken_festival_10f8:\n"
    "cmp r0, #2\n"
    "beq .Lchicken_festival_111c\n"
    "b .Lchicken_festival_1124\n"
    ".Lchicken_festival_10fe:\n"
    "ldr r0, [r4]\n"
    "ldr r1, .Lchicken_festival_1108\n"
    "bl SetUiWindowText\n"
    "b .Lchicken_festival_1124\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1108: .word gText_HarvestSpriteMiniGame_ChickenFestival_RoundOneStart\n"
    ".Lchicken_festival_110c:\n"
    "ldr r0, [r4]\n"
    "ldr r1, .Lchicken_festival_1118\n"
    "bl SetUiWindowText\n"
    "b .Lchicken_festival_1124\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1118: .word gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsStart\n"
    ".Lchicken_festival_111c:\n"
    "ldr r0, [r4]\n"
    "ldr r1, .Lchicken_festival_1138\n"
    "bl SetUiWindowText\n"
    ".Lchicken_festival_1124:\n"
    "movs r1, #0xe3\n"
    "lsls r1, r1, #3\n"
    "adds r0, r7, r1\n"
    "ldr r0, [r0]\n"
    "bl DisableResume__C12UiStateOwner\n"
    "movs r2, #0\n"
    "str r2, [sp, #0x90]\n"
    "b .Lchicken_festival_1144\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1138: .word gText_HarvestSpriteMiniGame_ChickenFestival_FinalsStart\n"
    ".Lchicken_festival_113c:\n"
    "ldr r3, .Lchicken_festival_12c4\n"
    "adds r1, r7, r3\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    ".Lchicken_festival_1144:\n"
    "ldr r4, [sp, #0x90]\n"
    "cmp r4, #0x77\n"
    "bgt .Lchicken_festival_114e\n"
    "adds r4, #1\n"
    "str r4, [sp, #0x90]\n"
    ".Lchicken_festival_114e:\n"
    "ldr r5, [sp, #0x90]\n"
    "cmp r5, #0x78\n"
    "bne .Lchicken_festival_117c\n"
    "movs r0, #0xb5\n"
    "lsls r0, r0, #4\n"
    "adds r1, r7, r0\n"
    "movs r0, #1\n"
    "str r0, [r1]\n"
    "movs r1, #0x7a\n"
    "str r1, [sp, #0x90]\n"
    "movs r2, #0xe3\n"
    "lsls r2, r2, #3\n"
    "adds r4, r7, r2\n"
    "ldr r0, [r4]\n"
    "bl EnableResume__C12UiStateOwner\n"
    "ldr r0, [r4]\n"
    "ldr r1, .Lchicken_festival_12c8\n"
    "bl SetUiWindowText\n"
    "ldr r0, [r4]\n"
    "bl DisableResume__C12UiStateOwner\n"
    ".Lchicken_festival_117c:\n"
    "ldr r0, [sp, #0x90]\n"
    "subs r0, #0x7a\n"
    "cmp r0, #0x59\n"
    "bhi .Lchicken_festival_118a\n"
    "ldr r3, [sp, #0x90]\n"
    "adds r3, #1\n"
    "str r3, [sp, #0x90]\n"
    ".Lchicken_festival_118a:\n"
    "ldr r4, [sp, #0x90]\n"
    "cmp r4, #0xd4\n"
    "bne .Lchicken_festival_11be\n"
    "movs r5, #0xb5\n"
    "lsls r5, r5, #4\n"
    "adds r0, r7, r5\n"
    "movs r5, #0\n"
    "str r5, [r0]\n"
    "movs r0, #0x79\n"
    "str r0, [sp, #0x90]\n"
    "movs r1, #0xe3\n"
    "lsls r1, r1, #3\n"
    "adds r4, r7, r1\n"
    "ldr r0, [r4]\n"
    "bl EnableResume__C12UiStateOwner\n"
    "ldr r0, [r4]\n"
    "bl CloseUiWindow\n"
    "ldr r2, .Lchicken_festival_12c4\n"
    "adds r0, r7, r2\n"
    "strb r5, [r0]\n"
    "ldr r3, .Lchicken_festival_12cc\n"
    "adds r1, r7, r3\n"
    "movs r0, #1\n"
    "strb r0, [r1]\n"
    ".Lchicken_festival_11be:\n"
    "adds r0, r7, #0\n"
    "ldr r1, [sp, #0x88]\n"
    "bl DrawChickenFestivalArenaSprites\n"
    "adds r0, r7, #0\n"
    "bl UpdateParticipantSlots__27ChickenFestivalMinigameCore\n"
    "movs r4, #0\n"
    "mov sl, r4\n"
    ".Lchicken_festival_11d0:\n"
    "mov r5, sl\n"
    "lsls r1, r5, #0x18\n"
    "lsrs r1, r1, #0x18\n"
    "adds r0, r7, #0\n"
    "ldr r2, [sp, #0x84]\n"
    "bl DrawChickenFestivalParticipant\n"
    "lsls r0, r5, #6\n"
    "adds r3, r7, r0\n"
    "adds r0, r3, #0\n"
    "adds r0, #0xab\n"
    "ldrb r0, [r0]\n"
    "adds r5, #1\n"
    "str r5, [sp, #0xa8]\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_11f2\n"
    "b .Lchicken_festival_151a\n"
    ".Lchicken_festival_11f2:\n"
    "mov r0, sl\n"
    "lsls r4, r0, #2\n"
    "adds r0, r4, r7\n"
    "ldr r1, .Lchicken_festival_12d0\n"
    "adds r0, r0, r1\n"
    "ldr r2, [r0]\n"
    "adds r0, r3, #0\n"
    "adds r0, #0x8a\n"
    "ldrh r0, [r0]\n"
    "lsrs r0, r0, #8\n"
    "subs r0, #9\n"
    "strh r0, [r2]\n"
    "adds r0, r4, r7\n"
    "adds r0, r0, r1\n"
    "ldr r1, [r0]\n"
    "adds r0, r3, #0\n"
    "adds r0, #0x8c\n"
    "ldrh r0, [r0]\n"
    "lsrs r0, r0, #8\n"
    "subs r0, #0x20\n"
    "strh r0, [r1, #2]\n"
    "adds r0, r4, r7\n"
    "ldr r1, .Lchicken_festival_12d4\n"
    "adds r0, r0, r1\n"
    "ldr r0, [r0]\n"
    "bl UpdateIndexedResourceHandle\n"
    "lsls r0, r0, #0x1e\n"
    "str r4, [sp, #0xac]\n"
    "mov r2, sl\n"
    "lsls r2, r2, #5\n"
    "str r2, [sp, #0xb0]\n"
    "cmp r0, #0\n"
    "blt .Lchicken_festival_1238\n"
    "b .Lchicken_festival_14e8\n"
    ".Lchicken_festival_1238:\n"
    "adds r5, r2, r7\n"
    "ldr r3, .Lchicken_festival_12d8\n"
    "adds r4, r5, r3\n"
    "ldr r1, [sp, #0xac]\n"
    "adds r0, r1, r7\n"
    "ldr r2, .Lchicken_festival_12d4\n"
    "adds r0, r0, r2\n"
    "ldr r0, [r0]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x3c\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "add r0, sp, #0x3c\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "add r0, sp, #0x3c\n"
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r1, r3}\n"
    "stm r4!, {r1, r3}\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "ldr r2, .Lchicken_festival_12dc\n"
    "adds r5, r5, r2\n"
    "ldr r0, [r5]\n"
    "adds r1, r0, #0\n"
    "ldr r3, [sp, #0xac]\n"
    "ldr r0, [sp, #0x8c]\n"
    "adds r2, r3, r0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_1294\n"
    "ldrh r3, [r5, #4]\n"
    ".Lchicken_festival_1294:\n"
    "adds r6, r4, #0\n"
    "lsls r2, r2, #5\n"
    "ldr r4, .Lchicken_festival_12e0\n"
    "adds r2, r2, r4\n"
    "add r0, sp, #0x3c\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_12e4\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_12ba\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x3c\n"
    "ldm r1!, {r2, r3, r5}\n"
    "stm r0!, {r2, r3, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_12ba:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_13b4\n"
    ".align 2, 0\n"
    ".Lchicken_festival_12c4: .word 0xb33\n"
    ".Lchicken_festival_12c8: .word gText_HarvestSpriteMiniGame_ChickenFestival_Start\n"
    ".Lchicken_festival_12cc: .word 0xb34\n"
    ".Lchicken_festival_12d0: .word 0x924\n"
    ".Lchicken_festival_12d4: .word 0x91c\n"
    ".Lchicken_festival_12d8: .word 0x92c\n"
    ".Lchicken_festival_12dc: .word 0x934\n"
    ".Lchicken_festival_12e0: .word OBJ_VRAM0\n"
    ".Lchicken_festival_12e4:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x78]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x74]\n"
    "add r1, sp, #0x78\n"
    "add r0, sp, #0x74\n"
    "cmp r4, #1\n"
    "bhs .Lchicken_festival_12fc\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_12fc:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_131a\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_131e\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_131e\n"
    ".Lchicken_festival_131a:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lchicken_festival_131e:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xb4]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "mov r4, sl\n"
    "adds r4, #1\n"
    "str r4, [sp, #0xa8]\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_134c\n"
    ".Lchicken_festival_1330:\n"
    "mov r5, ip\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_1342\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_1342:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_1330\n"
    ".Lchicken_festival_134c:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x78]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_1368\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_1364\n"
    "adds r0, r5, #0\n"
    "add r1, sp, #0x3c\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_1364:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_1390\n"
    ".Lchicken_festival_1368:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_138e\n"
    ".Lchicken_festival_1370:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_1380\n"
    "adds r0, r2, #0\n"
    "add r1, sp, #0x3c\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_1380:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_1370\n"
    ".Lchicken_festival_138e:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_1390:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_13a0\n"
    ".Lchicken_festival_139a:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_139a\n"
    ".Lchicken_festival_13a0:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_13a8\n"
    "bl free\n"
    ".Lchicken_festival_13a8:\n"
    "ldr r0, [sp, #0xb4]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0xb4]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_13b4:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "ldr r2, [sp, #0xb0]\n"
    "adds r0, r2, r7\n"
    "ldr r4, .Lchicken_festival_1414\n"
    "adds r0, r0, r4\n"
    "ldr r5, [r0]\n"
    "ldr r3, .Lchicken_festival_1418\n"
    "adds r0, r7, r3\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
    "adds r2, r0, #0\n"
    "ldr r0, [sp, #0xb0]\n"
    "adds r1, r0, r7\n"
    "adds r1, r1, r4\n"
    "ldr r0, [r1]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_13e2\n"
    "ldrh r3, [r1, #4]\n"
    ".Lchicken_festival_13e2:\n"
    "lsls r2, r2, #5\n"
    "ldr r1, .Lchicken_festival_141c\n"
    "adds r2, r2, r1\n"
    "add r0, sp, #0x3c\n"
    "adds r1, r5, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r2, sp, #0x3c\n"
    "mov sl, r2\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_1420\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_140c\n"
    "adds r0, r1, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_140c:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_14e8\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1414: .word 0x93c\n"
    ".Lchicken_festival_1418: .word 0x71c\n"
    ".Lchicken_festival_141c: .word OBJ_PLTT\n"
    ".Lchicken_festival_1420:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x80]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x7c]\n"
    "add r1, sp, #0x80\n"
    "add r0, sp, #0x7c\n"
    "cmp r4, #1\n"
    "bhs .Lchicken_festival_1438\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_1438:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_1456\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_145a\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_145a\n"
    ".Lchicken_festival_1456:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lchicken_festival_145a:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xb4]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_1480\n"
    ".Lchicken_festival_1466:\n"
    "mov r0, ip\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_1476\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_1476:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_1466\n"
    ".Lchicken_festival_1480:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x80]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_149c\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_1498\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_1498:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_14c4\n"
    ".Lchicken_festival_149c:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_14c2\n"
    ".Lchicken_festival_14a4:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_14b4\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_14b4:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_14a4\n"
    ".Lchicken_festival_14c2:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_14c4:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_14d4\n"
    ".Lchicken_festival_14ce:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_14ce\n"
    ".Lchicken_festival_14d4:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_14dc\n"
    "bl free\n"
    ".Lchicken_festival_14dc:\n"
    "ldr r0, [sp, #0xb4]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0xb4]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_14e8:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r6, r0, #0\n"
    "ldr r2, [sp, #0xb0]\n"
    "adds r0, r2, r7\n"
    "ldr r1, .Lchicken_festival_1560\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "adds r5, r2, r7\n"
    "adds r5, r5, r1\n"
    "ldr r0, [r5]\n"
    "movs r2, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_1508\n"
    "ldrh r2, [r5, #4]\n"
    ".Lchicken_festival_1508:\n"
    "ldr r3, [sp, #0xac]\n"
    "adds r0, r3, r7\n"
    "ldr r5, .Lchicken_festival_1564\n"
    "adds r0, r0, r5\n"
    "ldr r3, [r0]\n"
    "adds r0, r6, #0\n"
    "adds r1, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lchicken_festival_151a:\n"
    "ldr r0, [sp, #0xa8]\n"
    "mov sl, r0\n"
    "cmp r0, #1\n"
    "bgt .Lchicken_festival_1524\n"
    "b .Lchicken_festival_11d0\n"
    ".Lchicken_festival_1524:\n"
    "movs r1, #0\n"
    "mov sb, r1\n"
    "ldr r2, .Lchicken_festival_1568\n"
    "adds r5, r7, r2\n"
    "mov r8, r1\n"
    ".Lchicken_festival_152e:\n"
    "mov r3, sb\n"
    "cmp r3, #7\n"
    "bgt .Lchicken_festival_1574\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r0, .Lchicken_festival_156c\n"
    "adds r3, r7, r0\n"
    "ldr r0, [r3]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_154c\n"
    "ldrh r2, [r3, #4]\n"
    ".Lchicken_festival_154c:\n"
    "mov r3, r8\n"
    "adds r0, r3, r7\n"
    "ldr r3, .Lchicken_festival_1570\n"
    "adds r0, r0, r3\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "b .Lchicken_festival_15be\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1560: .word 0x92c\n"
    ".Lchicken_festival_1564: .word 0x924\n"
    ".Lchicken_festival_1568: .word 0xfffffe8a\n"
    ".Lchicken_festival_156c: .word 0xacc\n"
    ".Lchicken_festival_1570: .word 0xaec\n"
    ".Lchicken_festival_1574:\n"
    "mov r4, r8\n"
    "adds r0, r4, r7\n"
    "ldr r6, .Lchicken_festival_1678\n"
    "adds r0, r0, r6\n"
    "ldr r1, [r0]\n"
    "ldrh r0, [r5]\n"
    "lsrs r0, r0, #8\n"
    "strh r0, [r1]\n"
    "adds r0, r4, r7\n"
    "adds r0, r0, r6\n"
    "ldr r1, [r0]\n"
    "ldrh r0, [r5, #2]\n"
    "lsrs r0, r0, #8\n"
    "strh r0, [r1, #2]\n"
    "adds r0, r4, r7\n"
    "adds r0, r0, r6\n"
    "ldr r1, [r0]\n"
    "ldrb r0, [r5, #0xb]\n"
    "strh r0, [r1, #8]\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r1, .Lchicken_festival_167c\n"
    "adds r0, r7, r1\n"
    "ldr r1, [r0]\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_15b0\n"
    "ldrh r2, [r0, #4]\n"
    ".Lchicken_festival_15b0:\n"
    "mov r3, r8\n"
    "adds r0, r3, r7\n"
    "adds r0, r0, r6\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lchicken_festival_15be:\n"
    "adds r5, #0x40\n"
    "movs r4, #4\n"
    "add r8, r4\n"
    "movs r0, #1\n"
    "add sb, r0\n"
    "mov r1, sb\n"
    "cmp r1, #9\n"
    "ble .Lchicken_festival_152e\n"
    "ldr r2, [sp, #0x98]\n"
    "cmp r2, #0\n"
    "bne .Lchicken_festival_15fc\n"
    "movs r3, #0xf4\n"
    "lsls r3, r3, #3\n"
    "adds r4, r7, r3\n"
    "ldr r0, [r4]\n"
    "ldr r1, .Lchicken_festival_1680\n"
    "adds r0, #0xc\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl BeginHardwareBlend\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r4]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    "movs r4, #1\n"
    "str r4, [sp, #0x98]\n"
    ".Lchicken_festival_15fc:\n"
    "ldr r5, .Lchicken_festival_1684\n"
    ".Lchicken_festival_15fe:\n"
    "adds r0, r7, r5\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_1608\n"
    "b .Lchicken_festival_0f3c\n"
    ".Lchicken_festival_1608:\n"
    "ldr r1, [sp, #0x38]\n"
    "add r0, sp, #0x34\n"
    "bl ReleaseObjPaletteHandle\n"
    "add r0, sp, #0x34\n"
    "movs r1, #2\n"
    "bl _._19ObjPalettePoolOwner\n"
    "ldr r1, [sp, #0x30]\n"
    "add r0, sp, #0x2c\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x2c\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x28]\n"
    "add r0, sp, #0x24\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x24\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x20]\n"
    "add r0, sp, #0x1c\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x1c\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x18]\n"
    "add r0, sp, #0x14\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x14\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x10]\n"
    "add r0, sp, #0xc\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0xc\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "add sp, #0xb8\n"
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov sb, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r0}\n"
    "bx r0\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1678: .word 0xaec\n"
    ".Lchicken_festival_167c: .word 0xaa8\n"
    ".Lchicken_festival_1680: .word 0x889\n"
    ".Lchicken_festival_1684: .word 0xb14\n"
    "\n"
);

extern "C" i32 GetChickenFestivalRingBoundaryResult(ChickenFestivalMinigameCore *, u32, u32);

extern "C" void UpdateChickenFestivalInstructionDemo(ChickenFestivalMinigameCore * core)
{
    if (core->unk_B3B[1] > 6)
        return;
    switch (core->unk_B3B[1])
    {
    case 1:
        core->round_sprite_frames[0] = 0;
        core->round_sprite_frames[1] = 1;
        break;
    case 2:
        core->slots[0].state = 0;
        core->slots[0].direction = 2;
        core->unk_B3B[0] = 0;
        core->slots[0].unk_1C = 0;
        core->round_sprite_frames[0] = 1;
        core->round_sprite_frames[1] = 1;
        core->music_player_2.StartIfChangedOrPaused(204);
        break;
    case 3:
        if (core->unk_B3B[0] == 1)
        {
            core->music_player_2.Start(166);
            ResolveIndexedResourceHandle(core->handles_91C[1].value, 2);
            core->slots[1].presentation.effect_active = 1;
        }
        if (core->unk_B3B[0] <= 59)
        {
            core->round_sprite_frames[0] = 2;
            ++core->slots[0].unk_1C;
            core->slots[0].state = 5;
            core->slots[1].state = 3;
        }
        else if (core->unk_B3B[0] <= 179)
        {
            core->round_sprite_frames[0] = 1;
            core->slots[0].state = 1;
            core->slots[1].state = 1;
            core->slots[1].movement_step = core->unk_B64;
            core->slots[1].direction = 2;
        }
        else
        {
            core->slots[1].presentation.effect_active = 0;
            core->slots[0].state = 0;
            core->slots[1].state = 0;
            core->unk_B3B[0] = 180;
        }
        break;
    case 4:
        core->music_player_2.StartIfChangedOrPaused(204);
        core->unk_B3B[0] = 0;
        core->slots[0].unk_1C = 0;
        core->slots[1].state = 2;
        core->slots[1].direction = 1;
        core->slots[0].direction = 3;
        core->slots[0].ring_boundary_result = GetChickenFestivalRingBoundaryResult(core, core->slots[0].y_q8, core->slots[0].x_q8);
        if (core->slots[0].ring_boundary_result > 0)
            core->slots[0].state = 1;
        else if (core->slots[0].ring_boundary_result == 0)
        {
            core->slots[0].state = 0;
            core->ui_state.Get()->EnableResume();
        }
        break;
    case 5:
        core->slots[1].state = 2;
        core->slots[1].direction = 1;
        if (core->unk_B3B[0] == 1)
            core->music_player_2.Start(166);
        if (core->unk_B3B[0] <= 59)
        {
            core->round_sprite_frames[0] = 2;
            ++core->slots[0].unk_1C;
            core->slots[0].state = 5;
        }
        else if (core->unk_B3B[0] <= 179)
        {
            core->slots[0].state = 1;
            core->round_sprite_frames[0] = 1;
        }
        else
            core->unk_B3B[0] = 180;
        if (core->slots[0].ring_boundary_result >= 0)
        {
            core->slots[0].ring_boundary_result = GetChickenFestivalRingBoundaryResult(core, core->slots[0].y_q8, core->slots[0].x_q8);
            if (core->slots[0].ring_boundary_result < 0)
            {
                core->ui_state.Get()->EnableResume();
                core->unk_B3B[0] = 180;
                core->slots[0].state = 0;
                if (core->slots[0].x_q8 >> 11 <= 9)
                    core->slots[0].unk_29 = 2;
                core->slots[0].x_q8 += 768;
            }
        }
        break;
    case 6:
        core->slots[0].unk_1C = 0;
        core->unk_B3B[0] = 0;
        core->slots[0].unk_29 = 1;
        for (u32 index = 0; index < 2; ++index)
        {
            core->slots[index].state = 2;
            core->slots[index].y_q8 = 120 << 8;
            core->slots[index].x_q8 = (index * 24 + 58) << 8;
        }
        core->slots[0].direction = 2;
        core->slots[1].direction = 0;
        core->round_sprite_frames[0] = 0;
        break;
    }
    ++core->unk_B3B[0];
}

void LoadChickenFestivalGraphics(ChickenFestivalMinigameCore * core)
{
    u16 tilemap[4096];
    EnableHardwareForcedBlank(core);
    Unpack(gFarmOutdoorBaseTilemapLz, tilemap);
    enum {
        MAP_ROW_TILES = 60,
        CROP_COLUMN = 13,
        CROP_ROW = 18,
        SCREEN_ROW_TILES = 32,
        SCREEN_ROWS = 32,
    };
    u16 * screen = BG_SCREEN_BLOCKS[30];
    for (i32 row = 0; row < SCREEN_ROWS; ++row) {
        u16 const * source = tilemap + (CROP_ROW + row) * MAP_ROW_TILES + CROP_COLUMN;
        CopyHardwareDma3(source, screen + row * SCREEN_ROW_TILES, SCREEN_ROW_TILES * sizeof(u16));
    }
    Unpack(gFarmOutdoorTilesLz, BG_CHAR_BLOCKS[0]);
    Unpack(gFarmOutdoorPaletteLz, BG_PLTT_BANKS[0]);
    Unpack(gUiLayeredSceneAuxMap0, BG_SCREEN_BLOCKS[29]);
    Unpack(gUiLayeredSceneAuxMap1, BG_SCREEN_BLOCKS[31]);
    Unpack(gUiLayeredSceneAuxTiles, BG_CHAR_BLOCKS[1]);
    CopyHardwareDma3(gChickenFestivalArenaPaletteBank7, BG_PLTT_BANKS[7], 512);
    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31) | BGCNT_CHARBASE(1));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(2) | BGCNT_MOSAIC | BGCNT_SCREENBASE(29) | BGCNT_CHARBASE(1));
    FillHardwareDma3(0, &BG_CHAR_BLOCKS[2][511 * TILE_SIZE_4BPP], TILE_SIZE_4BPP);
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(1, 184);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(1, 224);
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(3, 184);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(3, 224);
    ResetChickenFestivalParticipants(core);
    UiStateOwner * ui = core->ui_state.value;
    HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
    HardwareMusicPlayerSlot * music = &core->music_player_1;
    ui->Update(&hardware->input, sprites, display, commands, interrupts, music);
}

extern "C" void LoadChickenFestivalParticipantGraphic(ChickenFestivalMinigameCore *, u8 index);

extern "C" void ResetChickenFestivalParticipants(ChickenFestivalMinigameCore * core)
{
    for (i32 i = 0; i < 2; ++i) {
        core->slots[i].y_q8 = 120 << 8;
        core->slots[i].x_q8 = (58 + i * 24) << 8;
        core->slots[i].movement_step = core->default_movement_step;
        core->slots[i].unk_31 = 1;
        core->slots[i].unk_29 = 1;
        core->slots[i].state = 2;
        core->slots[i].cached_state = 2;
        core->slots[i].presentation.effect_active = 0;
    }
    core->slots[0].direction = 3;
    core->slots[0].cached_direction = 3;
    core->slots[1].direction = 1;
    core->slots[1].cached_direction = 1;
    LoadChickenFestivalParticipantGraphic(core, 0);
    LoadChickenFestivalParticipantGraphic(core, 1);
}

asm_unified(
    "thumb_func_start UpdateRoundPreview__27ChickenFestivalMinigameCore\n"
    "UpdateRoundPreview__27ChickenFestivalMinigameCore:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, sb\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
    "sub sp, #0x1a4\n"
    "str r0, [sp, #0x138]\n"
    "add r5, sp, #0x30\n"
    "adds r0, r5, #0\n"
    "bl InitializeObjTilePoolOwner\n"
    "movs r4, #0\n"
    "str r4, [r5, #4]\n"
    "add r6, sp, #0x38\n"
    "adds r0, r6, #0\n"
    "bl InitializeObjTilePoolOwner\n"
    "str r4, [r6, #4]\n"
    "add r0, sp, #0x40\n"
    "mov r8, r0\n"
    "bl InitializeObjTilePoolOwner\n"
    "mov r1, r8\n"
    "str r4, [r1, #4]\n"
    "add r2, sp, #0x48\n"
    "mov sb, r2\n"
    "mov r0, sb\n"
    "bl InitializeObjTilePoolOwner\n"
    "mov r3, sb\n"
    "str r4, [r3, #4]\n"
    "add r7, sp, #0x50\n"
    "mov sl, r7\n"
    "mov r0, sl\n"
    "bl InitializeObjTilePoolOwner\n"
    "str r4, [r7, #4]\n"
    "add r7, sp, #0x58\n"
    "adds r0, r7, #0\n"
    "bl InitializeObjTilePoolOwner\n"
    "str r4, [r7, #4]\n"
    "ldr r1, [sp, #0x34]\n"
    "adds r0, r5, #0\n"
    "bl ReleaseObjTileHandle\n"
    "adds r0, r5, #0\n"
    "movs r1, #6\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x34]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x13c]\n"
    "ldr r1, [sp, #0x3c]\n"
    "adds r0, r6, #0\n"
    "bl ReleaseObjTileHandle\n"
    "adds r0, r6, #0\n"
    "movs r1, #5\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x3c]\n"
    "adds r0, r6, #0\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x140]\n"
    "ldr r1, [sp, #0x44]\n"
    "mov r0, r8\n"
    "bl ReleaseObjTileHandle\n"
    "mov r0, r8\n"
    "movs r1, #8\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x44]\n"
    "mov r0, r8\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x144]\n"
    "ldr r1, [sp, #0x4c]\n"
    "mov r0, sb\n"
    "bl ReleaseObjTileHandle\n"
    "mov r0, sb\n"
    "movs r1, #3\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x4c]\n"
    "mov r0, sb\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x148]\n"
    "ldr r1, [sp, #0x54]\n"
    "mov r0, sl\n"
    "bl ReleaseObjTileHandle\n"
    "mov r0, sl\n"
    "movs r1, #7\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x54]\n"
    "mov r0, sl\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x14c]\n"
    "ldr r1, [sp, #0x5c]\n"
    "adds r0, r7, #0\n"
    "bl ReleaseObjTileHandle\n"
    "adds r0, r7, #0\n"
    "movs r1, #6\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x5c]\n"
    "adds r0, r7, #0\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x150]\n"
    "ldr r0, [sp, #0x138]\n"
    "bl SelectRoundOpponent__27ChickenFestivalMinigameCore\n"
    "ldr r0, [sp, #0x138]\n"
    "ldr r1, [sp, #0x13c]\n"
    "bl PrepareChickenFestivalNameDisplay\n"
    "mov r0, sp\n"
    "adds r0, #0x60\n"
    "str r0, [sp, #0x180]\n"
    "mov r1, sp\n"
    "adds r1, #0x80\n"
    "str r1, [sp, #0x184]\n"
    "mov r2, sp\n"
    "adds r2, #0x88\n"
    "str r2, [sp, #0x188]\n"
    "mov r3, sp\n"
    "adds r3, #0xa0\n"
    "str r3, [sp, #0x164]\n"
    "mov r4, sp\n"
    "adds r4, #0xb0\n"
    "str r4, [sp, #0x16c]\n"
    "mov r4, sp\n"
    "movs r5, #5\n"
    "mov sb, r5\n"
    ".Lchicken_festival_1cc2:\n"
    "movs r0, #0\n"
    "adds r1, r4, #0\n"
    "movs r2, #8\n"
    "bl FillHardwareDma3\n"
    "adds r4, #8\n"
    "movs r7, #1\n"
    "rsbs r7, r7, #0\n"
    "add sb, r7\n"
    "mov r0, sb\n"
    "cmp r0, #0\n"
    "bge .Lchicken_festival_1cc2\n"
    "movs r1, #0\n"
    "mov sb, r1\n"
    "ldr r2, [sp, #0x140]\n"
    "lsls r2, r2, #5\n"
    "mov sl, r2\n"
    "ldr r3, [sp, #0x144]\n"
    "lsls r3, r3, #5\n"
    "str r3, [sp, #0x17c]\n"
    "ldr r4, [sp, #0x144]\n"
    "adds r4, #0x6e\n"
    "str r4, [sp, #0x168]\n"
    "ldr r5, [sp, #0x144]\n"
    "adds r5, #0xdc\n"
    "str r5, [sp, #0x170]\n"
    "movs r7, #0x3f\n"
    "mov r8, r7\n"
    "mov r4, sp\n"
    "movs r6, #0x58\n"
    "movs r5, #0x38\n"
    ".Lchicken_festival_1d00:\n"
    "mov r0, sb\n"
    "lsls r3, r0, #3\n"
    "ldrb r1, [r4, #3]\n"
    "mov r0, r8\n"
    "ands r0, r1\n"
    "movs r1, #0x80\n"
    "orrs r0, r1\n"
    "strb r0, [r4, #3]\n"
    "ldrb r0, [r4, #1]\n"
    "mov r2, r8\n"
    "ands r2, r0\n"
    "movs r0, #0x40\n"
    "orrs r2, r0\n"
    "ldrb r1, [r4, #5]\n"
    "movs r0, #0xf\n"
    "ands r0, r1\n"
    "strb r0, [r4, #5]\n"
    "ldr r1, [sp, #0x13c]\n"
    "adds r3, r3, r1\n"
    "ldr r7, .Lchicken_festival_1d68\n"
    "adds r0, r7, #0\n"
    "ands r3, r0\n"
    "ldrh r0, [r4, #4]\n"
    "ldr r7, .Lchicken_festival_1d6c\n"
    "adds r1, r7, #0\n"
    "ands r0, r1\n"
    "orrs r0, r3\n"
    "strh r0, [r4, #4]\n"
    "movs r0, #0x10\n"
    "orrs r2, r0\n"
    "strb r2, [r4, #1]\n"
    "mov r0, sb\n"
    "cmp r0, #2\n"
    "bgt .Lchicken_festival_1d78\n"
    "ldr r0, [sp, #0x138]\n"
    "adds r0, #0x9e\n"
    "bl strlen\n"
    "lsrs r0, r0, #1\n"
    "lsls r0, r0, #3\n"
    "subs r0, r5, r0\n"
    "ldr r2, .Lchicken_festival_1d70\n"
    "adds r1, r2, #0\n"
    "ands r0, r1\n"
    "ldrh r1, [r4, #2]\n"
    "ldr r3, .Lchicken_festival_1d74\n"
    "ands r1, r3\n"
    "orrs r1, r0\n"
    "strh r1, [r4, #2]\n"
    "movs r0, #0x30\n"
    "b .Lchicken_festival_1d98\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1d68: .word 0x3ff\n"
    ".Lchicken_festival_1d6c: .word 0xfffffc00\n"
    ".Lchicken_festival_1d70: .word 0x1ff\n"
    ".Lchicken_festival_1d74: .word 0xfffffe00\n"
    ".Lchicken_festival_1d78:\n"
    "ldr r0, [sp, #0x138]\n"
    "adds r0, #0xde\n"
    "bl strlen\n"
    "lsrs r0, r0, #1\n"
    "lsls r0, r0, #3\n"
    "subs r0, r6, r0\n"
    "ldr r7, .Lchicken_festival_1ebc\n"
    "adds r1, r7, #0\n"
    "ands r0, r1\n"
    "ldrh r1, [r4, #2]\n"
    "ldr r2, .Lchicken_festival_1ec0\n"
    "ands r1, r2\n"
    "orrs r1, r0\n"
    "strh r1, [r4, #2]\n"
    "movs r0, #0x88\n"
    ".Lchicken_festival_1d98:\n"
    "strb r0, [r4]\n"
    "adds r4, #8\n"
    "adds r6, #0x20\n"
    "adds r5, #0x20\n"
    "movs r3, #1\n"
    "add sb, r3\n"
    "mov r7, sb\n"
    "cmp r7, #5\n"
    "ble .Lchicken_festival_1d00\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r2, [sp, #0x138]\n"
    "movs r3, #0xf1\n"
    "lsls r3, r3, #3\n"
    "adds r1, r2, r3\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "ldr r5, [sp, #0x138]\n"
    "ldr r7, .Lchicken_festival_1ec4\n"
    "adds r6, r5, r7\n"
    "ldr r0, [r6]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_1dd6\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_1dd6:\n"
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
    "ldr r0, [sp, #0x138]\n"
    "movs r1, #0x97\n"
    "lsls r1, r1, #4\n"
    "adds r5, r0, r1\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_1e0a\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_1e0a:\n"
    "str r4, [r5]\n"
    "ldr r0, [r6]\n"
    "ldr r2, [sp, #0x138]\n"
    "ldr r3, .Lchicken_festival_1ec8\n"
    "adds r1, r2, r3\n"
    "ldr r1, [r1]\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r1, [r5]\n"
    "movs r0, #0x60\n"
    "strh r0, [r1]\n"
    "ldr r1, [r5]\n"
#if defined(REGION_US)
    "movs r0, #0xa\n"
#elif defined(REGION_JP) || defined(REGION_EU) || defined(REGION_DE)
#if defined(REGION_EU)
    "movs r0, #0xa\n"
#elif defined(REGION_JP) || defined(REGION_US) || defined(REGION_DE)
    "movs r0, #8\n"
#endif
#endif
    "strh r0, [r1, #2]\n"
    "ldr r0, [r5]\n"
    "add r4, sp, #0x140\n"
    "ldrh r4, [r4]\n"
    "strh r4, [r0, #6]\n"
    "ldr r0, [r5]\n"
    "movs r1, #1\n"
    "movs r7, #1\n"
    "mov r8, r7\n"
    "mov r2, r8\n"
    "strh r2, [r0, #4]\n"
    "ldr r0, [r5]\n"
    "strb r1, [r0, #0x18]\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r5, .Lchicken_festival_1ecc\n"
    "adds r4, r3, r5\n"
    "ldr r0, [r6]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x60\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x180]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r0, [sp, #0x180]\n"
    "ldm r0!, {r1, r2, r7}\n"
    "stm r4!, {r1, r2, r7}\n"
    "ldm r0!, {r3, r5, r7}\n"
    "stm r4!, {r3, r5, r7}\n"
    "ldm r0!, {r1, r2}\n"
    "stm r4!, {r1, r2}\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r4, .Lchicken_festival_1ed0\n"
    "adds r2, r3, r4\n"
    "ldr r1, [r2]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_1e8a\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_1e8a:\n"
    "adds r6, r0, #0\n"
    "ldr r2, .Lchicken_festival_1ed4\n"
    "add r2, sl\n"
    "ldr r0, [sp, #0x180]\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r5, [sp, #0x180]\n"
    "mov sb, r5\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_1ed8\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_1eb2\n"
    "adds r0, r1, #0\n"
    "adds r1, r5, #0\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_1eb2:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_1fa4\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1ebc: .word 0x1ff\n"
    ".Lchicken_festival_1ec0: .word 0xfffffe00\n"
    ".Lchicken_festival_1ec4: .word 0x96c\n"
    ".Lchicken_festival_1ec8: .word 0xb18\n"
    ".Lchicken_festival_1ecc: .word 0x974\n"
    ".Lchicken_festival_1ed0: .word 0x97c\n"
    ".Lchicken_festival_1ed4: .word OBJ_VRAM0\n"
    ".Lchicken_festival_1ed8:\n"
    "str r1, [sp, #0x19c]\n"
    "add r1, sp, #0xd4\n"
    "mov r4, r8\n"
    "str r4, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x19c]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xd0\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lchicken_festival_1ef6\n"
    "mov r0, sl\n"
    ".Lchicken_festival_1ef6:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_1f14\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_1f18\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_1f18\n"
    ".Lchicken_festival_1f14:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_1f18:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x19c]\n"
    "cmp r2, r7\n"
    "beq .Lchicken_festival_1f40\n"
    ".Lchicken_festival_1f26:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_1f36\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_1f36:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x19c]\n"
    "cmp r2, r0\n"
    "bne .Lchicken_festival_1f26\n"
    ".Lchicken_festival_1f40:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lchicken_festival_1f5e\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_1f5a\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r7}\n"
    "stm r0!, {r3, r4, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_1f5a:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_1f80\n"
    ".Lchicken_festival_1f5e:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_1f7e\n"
    ".Lchicken_festival_1f66:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_1f76\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_1f76:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_1f66\n"
    ".Lchicken_festival_1f7e:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_1f80:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_1f90\n"
    ".Lchicken_festival_1f8a:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_1f8a\n"
    ".Lchicken_festival_1f90:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_1f98\n"
    "bl free\n"
    ".Lchicken_festival_1f98:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1a0]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_1fa4:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r5, .Lchicken_festival_1fec\n"
    "adds r2, r3, r5\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_1fbe\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_1fbe:\n"
    "adds r6, r4, #0\n"
    "add r0, sp, #0x60\n"
    "ldr r2, .Lchicken_festival_1ff0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r7, [sp, #0x180]\n"
    "mov sb, r7\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_1ff4\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_1fe4\n"
    "adds r0, r1, #0\n"
    "adds r1, r7, #0\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_1fe4:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_20c0\n"
    ".align 2, 0\n"
    ".Lchicken_festival_1fec: .word 0x984\n"
    ".Lchicken_festival_1ff0: .word OBJ_PLTT + PLTT_SIZE_4BPP\n"
    ".Lchicken_festival_1ff4:\n"
    "str r1, [sp, #0x19c]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xdc\n"
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x19c]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xd8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lchicken_festival_2012\n"
    "mov r0, sl\n"
    ".Lchicken_festival_2012:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2030\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_2034\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_2034\n"
    ".Lchicken_festival_2030:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_2034:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x19c]\n"
    "cmp r2, r7\n"
    "beq .Lchicken_festival_205c\n"
    ".Lchicken_festival_2042:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_2052\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2052:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x19c]\n"
    "cmp r2, r0\n"
    "bne .Lchicken_festival_2042\n"
    ".Lchicken_festival_205c:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lchicken_festival_207a\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_2076\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r7}\n"
    "stm r0!, {r3, r4, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2076:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_209c\n"
    ".Lchicken_festival_207a:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_209a\n"
    ".Lchicken_festival_2082:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_2092\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2092:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_2082\n"
    ".Lchicken_festival_209a:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_209c:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_20ac\n"
    ".Lchicken_festival_20a6:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_20a6\n"
    ".Lchicken_festival_20ac:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_20b4\n"
    "bl free\n"
    ".Lchicken_festival_20b4:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1a0]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_20c0:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r2, [sp, #0x138]\n"
    "ldr r3, .Lchicken_festival_21c4\n"
    "adds r1, r2, r3\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "ldr r5, [sp, #0x138]\n"
    "ldr r7, .Lchicken_festival_21c8\n"
    "adds r6, r5, r7\n"
    "ldr r0, [r6]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_20ea\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_20ea:\n"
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
    "ldr r0, [sp, #0x138]\n"
    "ldr r1, .Lchicken_festival_21cc\n"
    "adds r5, r0, r1\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_211c\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_211c:\n"
    "str r4, [r5]\n"
    "ldr r0, [r6]\n"
    "movs r1, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r1, [r5]\n"
    "movs r0, #0x10\n"
    "strh r0, [r1]\n"
    "ldr r1, [r5]\n"
    "movs r0, #0x4a\n"
    "strh r0, [r1, #2]\n"
    "ldr r0, [r5]\n"
    "add r2, sp, #0x144\n"
    "ldrh r2, [r2]\n"
    "strh r2, [r0, #6]\n"
    "ldr r1, [r5]\n"
    "movs r0, #2\n"
    "strh r0, [r1, #4]\n"
    "ldr r0, [r5]\n"
    "movs r5, #1\n"
    "strb r5, [r0, #0x18]\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r7, .Lchicken_festival_21d0\n"
    "adds r4, r3, r7\n"
    "ldr r0, [r6]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x60\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x180]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r0, [sp, #0x180]\n"
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r1, r2, r7}\n"
    "stm r4!, {r1, r2, r7}\n"
    "ldm r0!, {r3, r7}\n"
    "stm r4!, {r3, r7}\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "ldr r1, [sp, #0x138]\n"
    "ldr r3, .Lchicken_festival_21d4\n"
    "adds r2, r1, r3\n"
    "ldr r1, [r2]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2192\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_2192:\n"
    "adds r6, r0, #0\n"
    "ldr r4, [sp, #0x17c]\n"
    "ldr r7, .Lchicken_festival_21d8\n"
    "adds r2, r4, r7\n"
    "ldr r0, [sp, #0x180]\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r0, [sp, #0x180]\n"
    "mov sb, r0\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_21dc\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_21bc\n"
    "adds r0, r1, #0\n"
    "ldr r1, [sp, #0x180]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_21bc:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_22a6\n"
    ".align 2, 0\n"
    ".Lchicken_festival_21c4: .word 0x78c\n"
    ".Lchicken_festival_21c8: .word 0x994\n"
    ".Lchicken_festival_21cc: .word 0x998\n"
    ".Lchicken_festival_21d0: .word 0x99c\n"
    ".Lchicken_festival_21d4: .word 0x9a4\n"
    ".Lchicken_festival_21d8: .word OBJ_VRAM0\n"
    ".Lchicken_festival_21dc:\n"
    "str r1, [sp, #0x19c]\n"
    "add r1, sp, #0xe4\n"
    "str r5, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x19c]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xe0\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lchicken_festival_21f8\n"
    "mov r0, sl\n"
    ".Lchicken_festival_21f8:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2216\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_221a\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_221a\n"
    ".Lchicken_festival_2216:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_221a:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x19c]\n"
    "cmp r2, r7\n"
    "beq .Lchicken_festival_2242\n"
    ".Lchicken_festival_2228:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_2238\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2238:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x19c]\n"
    "cmp r2, r0\n"
    "bne .Lchicken_festival_2228\n"
    ".Lchicken_festival_2242:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lchicken_festival_2260\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_225c\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r7}\n"
    "stm r0!, {r3, r4, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_225c:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_2282\n"
    ".Lchicken_festival_2260:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_2280\n"
    ".Lchicken_festival_2268:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_2278\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2278:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_2268\n"
    ".Lchicken_festival_2280:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_2282:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_2292\n"
    ".Lchicken_festival_228c:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_228c\n"
    ".Lchicken_festival_2292:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_229a\n"
    "bl free\n"
    ".Lchicken_festival_229a:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1a0]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_22a6:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r5, .Lchicken_festival_22f0\n"
    "adds r2, r3, r5\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_22c0\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_22c0:\n"
    "adds r6, r4, #0\n"
    "add r0, sp, #0x60\n"
    "ldr r2, .Lchicken_festival_22f4\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r7, [sp, #0x180]\n"
    "mov sb, r7\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_22f8\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_22e6\n"
    "adds r0, r1, #0\n"
    "adds r1, r7, #0\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_22e6:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_23c4\n"
    ".align 2, 0\n"
    ".Lchicken_festival_22f0: .word 0x9ac\n"
    ".Lchicken_festival_22f4: .word OBJ_PLTT + 2 * PLTT_SIZE_4BPP\n"
    ".Lchicken_festival_22f8:\n"
    "str r1, [sp, #0x19c]\n"
    "movs r0, #1\n"
    "add r1, sp, #0xec\n"
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x19c]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xe8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lchicken_festival_2316\n"
    "mov r0, sl\n"
    ".Lchicken_festival_2316:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2334\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_2338\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_2338\n"
    ".Lchicken_festival_2334:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_2338:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x19c]\n"
    "cmp r2, r7\n"
    "beq .Lchicken_festival_2360\n"
    ".Lchicken_festival_2346:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_2356\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2356:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x19c]\n"
    "cmp r2, r0\n"
    "bne .Lchicken_festival_2346\n"
    ".Lchicken_festival_2360:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lchicken_festival_237e\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_237a\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r7}\n"
    "stm r0!, {r3, r4, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_237a:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_23a0\n"
    ".Lchicken_festival_237e:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_239e\n"
    ".Lchicken_festival_2386:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_2396\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2396:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_2386\n"
    ".Lchicken_festival_239e:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_23a0:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_23b0\n"
    ".Lchicken_festival_23aa:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_23aa\n"
    ".Lchicken_festival_23b0:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_23b8\n"
    "bl free\n"
    ".Lchicken_festival_23b8:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1a0]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_23c4:\n"
    "movs r1, #0\n"
    "movs r0, #0\n"
    "ldr r2, [sp, #0x180]\n"
    "strh r0, [r2, #8]\n"
    "str r0, [r2, #0xc]\n"
    "strb r1, [r2, #0x10]\n"
    "strb r1, [r2, #0x11]\n"
    "str r0, [r2, #0x14]\n"
    "movs r0, #0x90\n"
    "strh r0, [r2]\n"
    "movs r0, #0x26\n"
    "strh r0, [r2, #2]\n"
    "add r3, sp, #0x168\n"
    "ldrh r3, [r3]\n"
    "strh r3, [r2, #6]\n"
    "movs r0, #3\n"
    "strh r0, [r2, #4]\n"
    "movs r4, #1\n"
    "strb r4, [r2, #0x18]\n"
    "ldr r5, [sp, #0x138]\n"
    "movs r7, #0xf2\n"
    "lsls r7, r7, #3\n"
    "adds r0, r5, r7\n"
    "ldr r1, [r0]\n"
    "ldr r2, [r1]\n"
    "ldr r0, [sp, #0x184]\n"
    "ldr r3, [r2, #0x10]\n"
    "movs r2, #0\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "adds r2, r0, #0\n"
    "ldr r1, [sp, #0x188]\n"
    "ldr r0, [r1]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2418\n"
    "ldr r5, [sp, #0x188]\n"
    "ldrh r3, [r5, #4]\n"
    ".Lchicken_festival_2418:\n"
    "adds r6, r2, #0\n"
    "ldr r7, [sp, #0x17c]\n"
    "ldr r0, .Lchicken_festival_244c\n"
    "adds r2, r7, r0\n"
    "add r0, sp, #0xa0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r1, [sp, #0x164]\n"
    "mov sb, r1\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_2450\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2442\n"
    "adds r0, r1, #0\n"
    "ldr r1, [sp, #0x164]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2442:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_251a\n"
    ".align 2, 0\n"
    ".Lchicken_festival_244c: .word 0x6010dc0\n"
    ".Lchicken_festival_2450:\n"
    "str r1, [sp, #0x19c]\n"
    "add r1, sp, #0xf4\n"
    "str r4, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x19c]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xf0\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lchicken_festival_246c\n"
    "mov r0, sl\n"
    ".Lchicken_festival_246c:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_248a\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_248e\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_248e\n"
    ".Lchicken_festival_248a:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_248e:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x19c]\n"
    "cmp r2, r7\n"
    "beq .Lchicken_festival_24b6\n"
    ".Lchicken_festival_249c:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_24ac\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_24ac:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x19c]\n"
    "cmp r2, r0\n"
    "bne .Lchicken_festival_249c\n"
    ".Lchicken_festival_24b6:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lchicken_festival_24d4\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_24d0\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r7}\n"
    "stm r0!, {r3, r4, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_24d0:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_24f6\n"
    ".Lchicken_festival_24d4:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_24f4\n"
    ".Lchicken_festival_24dc:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_24ec\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_24ec:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_24dc\n"
    ".Lchicken_festival_24f4:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_24f6:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_2506\n"
    ".Lchicken_festival_2500:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_2500\n"
    ".Lchicken_festival_2506:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_250e\n"
    "bl free\n"
    ".Lchicken_festival_250e:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1a0]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_251a:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r2, [sp, #0x138]\n"
    "movs r3, #0xf2\n"
    "lsls r3, r3, #3\n"
    "adds r1, r2, r3\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "ldr r5, [sp, #0x138]\n"
    "ldr r7, .Lchicken_festival_2630\n"
    "adds r6, r5, r7\n"
    "ldr r0, [r6]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_2546\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_2546:\n"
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
    "ldr r0, [sp, #0x138]\n"
    "movs r1, #0x9c\n"
    "lsls r1, r1, #4\n"
    "adds r5, r0, r1\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_257a\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_257a:\n"
    "str r4, [r5]\n"
    "ldr r0, [r6]\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r4, .Lchicken_festival_2634\n"
    "adds r2, r3, r4\n"
    "ldr r7, .Lchicken_festival_2638\n"
    "adds r1, r3, r7\n"
    "ldr r2, [r2]\n"
    "adds r1, r1, r2\n"
    "ldrb r1, [r1]\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r1, [r5]\n"
    "movs r0, #0x90\n"
    "strh r0, [r1]\n"
    "ldr r1, [r5]\n"
    "movs r0, #0x26\n"
    "strh r0, [r1, #2]\n"
    "ldr r0, [r5]\n"
    "add r1, sp, #0x170\n"
    "ldrh r1, [r1]\n"
    "strh r1, [r0, #6]\n"
    "ldr r1, [r5]\n"
    "movs r0, #3\n"
    "strh r0, [r1, #4]\n"
    "ldr r0, [r5]\n"
    "movs r5, #1\n"
    "strb r5, [r0, #0x18]\n"
    "ldr r2, [sp, #0x138]\n"
    "ldr r3, .Lchicken_festival_263c\n"
    "adds r4, r2, r3\n"
    "ldr r0, [r6]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0xb0\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x16c]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r0, [sp, #0x16c]\n"
    "ldm r0!, {r1, r2, r7}\n"
    "stm r4!, {r1, r2, r7}\n"
    "ldm r0!, {r1, r3, r7}\n"
    "stm r4!, {r1, r3, r7}\n"
    "ldm r0!, {r2, r3}\n"
    "stm r4!, {r2, r3}\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "ldr r4, [sp, #0x138]\n"
    "ldr r7, .Lchicken_festival_2640\n"
    "adds r2, r4, r7\n"
    "ldr r1, [r2]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_25fe\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_25fe:\n"
    "adds r6, r0, #0\n"
    "ldr r0, [sp, #0x17c]\n"
    "ldr r4, .Lchicken_festival_2644\n"
    "adds r2, r0, r4\n"
    "add r0, sp, #0xa0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r7, [sp, #0x164]\n"
    "mov sb, r7\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_2648\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2628\n"
    "adds r0, r1, #0\n"
    "adds r1, r7, #0\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2628:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_2712\n"
    ".align 2, 0\n"
    ".Lchicken_festival_2630: .word 0x9bc\n"
    ".Lchicken_festival_2634: .word 0xb18\n"
    ".Lchicken_festival_2638: .word 0xb3d\n"
    ".Lchicken_festival_263c: .word 0x9c4\n"
    ".Lchicken_festival_2640: .word 0x9cc\n"
    ".Lchicken_festival_2644: .word 0x6011b80\n"
    ".Lchicken_festival_2648:\n"
    "str r1, [sp, #0x19c]\n"
    "add r1, sp, #0xfc\n"
    "str r5, [r1]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x19c]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0xf8\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "mov sl, r1\n"
    "cmp r4, r2\n"
    "bhs .Lchicken_festival_2664\n"
    "mov r0, sl\n"
    ".Lchicken_festival_2664:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2682\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_2686\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_2686\n"
    ".Lchicken_festival_2682:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_2686:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x19c]\n"
    "cmp r2, r7\n"
    "beq .Lchicken_festival_26ae\n"
    ".Lchicken_festival_2694:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_26a4\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_26a4:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x19c]\n"
    "cmp r2, r0\n"
    "bne .Lchicken_festival_2694\n"
    ".Lchicken_festival_26ae:\n"
    "adds r5, r3, #0\n"
    "mov r2, sl\n"
    "ldr r1, [r2]\n"
    "cmp r1, #1\n"
    "bne .Lchicken_festival_26cc\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_26c8\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r3, r4, r7}\n"
    "stm r0!, {r3, r4, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_26c8:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_26ee\n"
    ".Lchicken_festival_26cc:\n"
    "adds r3, r1, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_26ec\n"
    ".Lchicken_festival_26d4:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_26e4\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_26e4:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_26d4\n"
    ".Lchicken_festival_26ec:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_26ee:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_26fe\n"
    ".Lchicken_festival_26f8:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_26f8\n"
    ".Lchicken_festival_26fe:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2706\n"
    "bl free\n"
    ".Lchicken_festival_2706:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1a0]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_2712:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r5, .Lchicken_festival_275c\n"
    "adds r2, r3, r5\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_272c\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_272c:\n"
    "adds r6, r4, #0\n"
    "add r0, sp, #0xa0\n"
    "ldr r2, .Lchicken_festival_2760\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r7, [sp, #0x164]\n"
    "mov sb, r7\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_2764\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2752\n"
    "adds r0, r1, #0\n"
    "adds r1, r7, #0\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2752:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_282e\n"
    ".align 2, 0\n"
    ".Lchicken_festival_275c: .word 0x9d4\n"
    ".Lchicken_festival_2760: .word OBJ_PLTT + 3 * PLTT_SIZE_4BPP\n"
    ".Lchicken_festival_2764:\n"
    "mov sl, r1\n"
    "movs r0, #1\n"
    "add r1, sp, #0x104\n"
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
    "mov r5, sl\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x100\n"
    "str r4, [r0]\n"
    "adds r2, r1, #0\n"
    "ldr r0, [r1]\n"
    "add r1, sp, #0x100\n"
    "cmp r4, r0\n"
    "bhs .Lchicken_festival_2784\n"
    "adds r1, r2, #0\n"
    ".Lchicken_festival_2784:\n"
    "ldr r0, [r1]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_27a2\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_27a6\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_27a6\n"
    ".Lchicken_festival_27a2:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_27a6:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "cmp r2, sl\n"
    "beq .Lchicken_festival_27ca\n"
    ".Lchicken_festival_27b2:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_27c2\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_27c2:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, sl\n"
    "bne .Lchicken_festival_27b2\n"
    ".Lchicken_festival_27ca:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x104\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_27e8\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_27e4\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_27e4:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_280a\n"
    ".Lchicken_festival_27e8:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_2808\n"
    ".Lchicken_festival_27f0:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_2800\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2800:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_27f0\n"
    ".Lchicken_festival_2808:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_280a:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_281a\n"
    ".Lchicken_festival_2814:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_2814\n"
    ".Lchicken_festival_281a:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2822\n"
    "bl free\n"
    ".Lchicken_festival_2822:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1a0]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_282e:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r2, [sp, #0x138]\n"
    "ldr r3, .Lchicken_festival_295c\n"
    "adds r1, r2, r3\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "ldr r7, [sp, #0x138]\n"
    "ldr r0, .Lchicken_festival_2960\n"
    "adds r5, r7, r0\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_2858\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_2858:\n"
    "str r4, [r5]\n"
    "adds r0, r4, #0\n"
    "movs r1, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "movs r1, #0\n"
    "mov sb, r1\n"
    "movs r3, #0x9f\n"
    "lsls r3, r3, #4\n"
    "ldr r2, [sp, #0x138]\n"
    "adds r3, r2, r3\n"
    "str r3, [sp, #0x18c]\n"
    "movs r4, #0\n"
    "str r4, [sp, #0x190]\n"
    "ldr r5, .Lchicken_festival_2964\n"
    "adds r5, r2, r5\n"
    "str r5, [sp, #0x194]\n"
    "ldr r7, [sp, #0x148]\n"
    "str r7, [sp, #0x198]\n"
    ".Lchicken_festival_287e:\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "movs r0, #0\n"
    "strh r0, [r4]\n"
    "strh r0, [r4, #2]\n"
    "strh r0, [r4, #4]\n"
    "strh r0, [r4, #6]\n"
    "strh r0, [r4, #8]\n"
    "movs r1, #0\n"
    "str r1, [r4, #0xc]\n"
    "strb r0, [r4, #0x10]\n"
    "strb r0, [r4, #0x11]\n"
    "str r1, [r4, #0x14]\n"
    "strb r0, [r4, #0x18]\n"
    "ldr r2, [sp, #0x194]\n"
    "ldr r0, [r2]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_28aa\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_28aa:\n"
    "ldr r3, [sp, #0x194]\n"
    "str r4, [r3]\n"
    "movs r0, #0x9e\n"
    "mov r5, sb\n"
    "muls r5, r0, r5\n"
    "adds r0, r5, #0\n"
    "adds r0, #0x28\n"
    "strh r0, [r4]\n"
    "movs r0, #0xe\n"
    "strh r0, [r4, #2]\n"
    "add r7, sp, #0x198\n"
    "ldrh r7, [r7]\n"
    "strh r7, [r4, #6]\n"
    "movs r0, #4\n"
    "strh r0, [r4, #4]\n"
    "movs r5, #1\n"
    "strb r5, [r4, #0x18]\n"
    "mov r0, sb\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_28dc\n"
    "ldr r1, [sp, #0x138]\n"
    "ldr r2, .Lchicken_festival_2964\n"
    "adds r0, r1, r2\n"
    "ldr r0, [r0]\n"
    "strb r5, [r0, #0x10]\n"
    ".Lchicken_festival_28dc:\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r4, .Lchicken_festival_2960\n"
    "adds r0, r3, r4\n"
    "ldr r0, [r0]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0xa0\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x164]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r1, [sp, #0x18c]\n"
    "ldr r0, [sp, #0x164]\n"
    "ldm r0!, {r2, r3, r7}\n"
    "stm r1!, {r2, r3, r7}\n"
    "ldm r0!, {r2, r4, r7}\n"
    "stm r1!, {r2, r4, r7}\n"
    "ldm r0!, {r3, r4}\n"
    "stm r1!, {r3, r4}\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "ldr r7, [sp, #0x18c]\n"
    "ldr r1, [r7, #8]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2926\n"
    "ldrh r3, [r7, #0xc]\n"
    ".Lchicken_festival_2926:\n"
    "adds r6, r0, #0\n"
    "ldr r0, [sp, #0x198]\n"
    "lsls r2, r0, #5\n"
    "ldr r4, .Lchicken_festival_2968\n"
    "adds r2, r2, r4\n"
    "ldr r0, [sp, #0x164]\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r7, [sp, #0x164]\n"
    "mov sl, r7\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_296c\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2952\n"
    "adds r0, r1, #0\n"
    "adds r1, r7, #0\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2952:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_2a34\n"
    ".align 2, 0\n"
    ".Lchicken_festival_295c: .word 0x794\n"
    ".Lchicken_festival_2960: .word 0x9e4\n"
    ".Lchicken_festival_2964: .word 0x9e8\n"
    ".Lchicken_festival_2968: .word OBJ_VRAM0\n"
    ".Lchicken_festival_296c:\n"
    "str r1, [sp, #0x19c]\n"
    "add r2, sp, #0x10c\n"
    "str r5, [r2]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x19c]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x108\n"
    "str r4, [r0]\n"
    "ldr r1, [r2]\n"
    "cmp r4, r1\n"
    "bhs .Lchicken_festival_2986\n"
    "adds r0, r2, #0\n"
    ".Lchicken_festival_2986:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_29a4\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_29a8\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_29a8\n"
    ".Lchicken_festival_29a4:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_29a8:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r7, [sp, #0x19c]\n"
    "cmp r2, r7\n"
    "beq .Lchicken_festival_29d0\n"
    ".Lchicken_festival_29b6:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_29c6\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_29c6:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x19c]\n"
    "cmp r2, r0\n"
    "bne .Lchicken_festival_29b6\n"
    ".Lchicken_festival_29d0:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x10c\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_29ee\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_29ea\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_29ea:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_2a10\n"
    ".Lchicken_festival_29ee:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_2a0e\n"
    ".Lchicken_festival_29f6:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_2a06\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2a06:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_29f6\n"
    ".Lchicken_festival_2a0e:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_2a10:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_2a20\n"
    ".Lchicken_festival_2a1a:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_2a1a\n"
    ".Lchicken_festival_2a20:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2a28\n"
    "bl free\n"
    ".Lchicken_festival_2a28:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x1a0]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_2a34:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "ldr r1, [sp, #0x190]\n"
    "ldr r2, [sp, #0x138]\n"
    "adds r0, r1, r2\n"
    "movs r1, #0xa0\n"
    "lsls r1, r1, #4\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "ldr r3, [sp, #0x190]\n"
    "adds r2, r3, r2\n"
    "adds r2, r2, r1\n"
    "ldr r0, [r2]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2a5a\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_2a5a:\n"
    "adds r6, r5, #0\n"
    "add r0, sp, #0xa0\n"
    "adds r1, r4, #0\n"
    "ldr r2, .Lchicken_festival_2a8c\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r4, [sp, #0x164]\n"
    "mov sl, r4\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_2a90\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2a82\n"
    "adds r0, r1, #0\n"
    "adds r1, r4, #0\n"
    "ldm r1!, {r2, r5, r7}\n"
    "stm r0!, {r2, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2a82:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_2b5a\n"
    ".align 2, 0\n"
    ".Lchicken_festival_2a8c: .word OBJ_PLTT + 4 * PLTT_SIZE_4BPP\n"
    ".Lchicken_festival_2a90:\n"
    "str r1, [sp, #0x19c]\n"
    "movs r0, #1\n"
    "add r2, sp, #0x114\n"
    "str r0, [r2]\n"
    "ldr r0, [r6]\n"
    "ldr r3, [sp, #0x19c]\n"
    "subs r0, r3, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x110\n"
    "str r4, [r0]\n"
    "ldr r1, [r2]\n"
    "cmp r4, r1\n"
    "bhs .Lchicken_festival_2aac\n"
    "adds r0, r2, #0\n"
    ".Lchicken_festival_2aac:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2aca\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_2ace\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_2ace\n"
    ".Lchicken_festival_2aca:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_2ace:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "ldr r4, [sp, #0x19c]\n"
    "cmp r2, r4\n"
    "beq .Lchicken_festival_2af6\n"
    ".Lchicken_festival_2adc:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_2aec\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2aec:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r5, [sp, #0x19c]\n"
    "cmp r2, r5\n"
    "bne .Lchicken_festival_2adc\n"
    ".Lchicken_festival_2af6:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x114\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_2b14\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_2b10\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2b10:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_2b36\n"
    ".Lchicken_festival_2b14:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_2b34\n"
    ".Lchicken_festival_2b1c:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_2b2c\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2b2c:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_2b1c\n"
    ".Lchicken_festival_2b34:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_2b36:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_2b46\n"
    ".Lchicken_festival_2b40:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_2b40\n"
    ".Lchicken_festival_2b46:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2b4e\n"
    "bl free\n"
    ".Lchicken_festival_2b4e:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1a0]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_2b5a:\n"
    "ldr r2, [sp, #0x18c]\n"
    "adds r2, #0x20\n"
    "str r2, [sp, #0x18c]\n"
    "ldr r3, [sp, #0x190]\n"
    "adds r3, #0x20\n"
    "str r3, [sp, #0x190]\n"
    "ldr r4, [sp, #0x194]\n"
    "adds r4, #4\n"
    "str r4, [sp, #0x194]\n"
    "ldr r5, [sp, #0x198]\n"
    "adds r5, #4\n"
    "str r5, [sp, #0x198]\n"
    "movs r7, #1\n"
    "add sb, r7\n"
    "mov r0, sb\n"
    "cmp r0, #1\n"
    "bgt .Lchicken_festival_2b7e\n"
    "b .Lchicken_festival_287e\n"
    ".Lchicken_festival_2b7e:\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r2, [sp, #0x138]\n"
    "movs r3, #0xf3\n"
    "lsls r3, r3, #3\n"
    "adds r1, r2, r3\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "ldr r7, [sp, #0x138]\n"
    "movs r0, #0xa3\n"
    "lsls r0, r0, #4\n"
    "adds r5, r7, r0\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_2bac\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_2bac:\n"
    "str r4, [r5]\n"
    "adds r0, r4, #0\n"
    "movs r1, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r1, [r5]\n"
    "movs r0, #0x90\n"
    "strh r0, [r1, #0x10]\n"
    "movs r1, #0\n"
    "mov sb, r1\n"
    "movs r2, #0\n"
    "mov r8, r2\n"
    "movs r5, #0\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r4, .Lchicken_festival_2d1c\n"
    "adds r6, r3, r4\n"
    "movs r7, #0\n"
    ".Lchicken_festival_2bce:\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r4, r0, #0\n"
    "strh r5, [r4]\n"
    "strh r5, [r4, #2]\n"
    "strh r5, [r4, #4]\n"
    "strh r5, [r4, #6]\n"
    "strh r5, [r4, #8]\n"
    "str r5, [r4, #0xc]\n"
    "mov r0, r8\n"
    "strb r0, [r4, #0x10]\n"
    "strb r0, [r4, #0x11]\n"
    "str r5, [r4, #0x14]\n"
    "strb r0, [r4, #0x18]\n"
    "ldr r0, [r6]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_2bf6\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_2bf6:\n"
    "stm r6!, {r4}\n"
    "mov r1, sb\n"
    "lsls r0, r1, #7\n"
    "adds r0, #0x10\n"
    "strh r0, [r4]\n"
    "movs r0, #0x4a\n"
    "subs r0, r0, r7\n"
    "strh r0, [r4, #2]\n"
    "add r2, sp, #0x14c\n"
    "ldrh r2, [r2]\n"
    "strh r2, [r4, #6]\n"
    "movs r0, #5\n"
    "strh r0, [r4, #4]\n"
    "movs r3, #1\n"
    "mov sl, r3\n"
    "mov r0, sl\n"
    "strb r0, [r4, #0x18]\n"
    "adds r7, #0x24\n"
    "add sb, r3\n"
    "mov r1, sb\n"
    "cmp r1, #1\n"
    "ble .Lchicken_festival_2bce\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "ldr r2, [sp, #0x138]\n"
    "ldr r3, .Lchicken_festival_2d20\n"
    "adds r1, r2, r3\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "ldr r7, [sp, #0x138]\n"
    "ldr r0, .Lchicken_festival_2d24\n"
    "adds r5, r7, r0\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_2c4c\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_2c4c:\n"
    "str r4, [r5]\n"
    "adds r0, r4, #0\n"
    "movs r1, #0\n"
    "bl ResolveIndexedResourceHandle\n"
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
    "ldr r1, [sp, #0x138]\n"
    "movs r2, #0xa8\n"
    "lsls r2, r2, #4\n"
    "adds r5, r1, r2\n"
    "ldr r0, [r5]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_2c88\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_2c88:\n"
    "str r4, [r5]\n"
    "movs r0, #0x60\n"
    "strh r0, [r4]\n"
    "movs r0, #0x48\n"
    "strh r0, [r4, #2]\n"
    "add r3, sp, #0x150\n"
    "ldrh r3, [r3]\n"
    "strh r3, [r4, #6]\n"
    "movs r0, #6\n"
    "strh r0, [r4, #4]\n"
    "mov r5, sl\n"
    "strb r5, [r4, #0x18]\n"
    "movs r7, #1\n"
    "str r7, [sp, #0x154]\n"
    "movs r0, #0\n"
    "str r0, [sp, #0x158]\n"
    "ldr r1, [sp, #0x138]\n"
    "ldr r2, .Lchicken_festival_2d28\n"
    "adds r0, r1, r2\n"
    "ldr r0, [r0]\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2cb6\n"
    "b .Lchicken_festival_345a\n"
    ".Lchicken_festival_2cb6:\n"
    "movs r3, #0xf4\n"
    "lsls r3, r3, #3\n"
    "adds r3, r1, r3\n"
    "str r3, [sp, #0x15c]\n"
    ".Lchicken_festival_2cbe:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl UpdateHardwareFrame\n"
    "ldr r0, [sp, #0x138]\n"
    "bl UpdateHardwareInput\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareRepeatedKeys\n"
    "adds r4, r0, #0\n"
    "ldr r5, [sp, #0x154]\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_2cfc\n"
    "ldr r7, [sp, #0x15c]\n"
    "ldr r0, [r7]\n"
    "adds r0, #0xc\n"
    "ldr r1, .Lchicken_festival_2d2c\n"
    "movs r2, #1\n"
    "movs r3, #1\n"
    "bl BeginHardwareBlend\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r7]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    "movs r0, #0\n"
    "str r0, [sp, #0x154]\n"
    ".Lchicken_festival_2cfc:\n"
    "ldr r1, [sp, #0x158]\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2d30\n"
    "ldr r2, [sp, #0x15c]\n"
    "ldr r0, [r2]\n"
    "ldr r1, [r0]\n"
    "rsbs r0, r1, #0\n"
    "orrs r0, r1\n"
    "cmp r0, #0\n"
    "blt .Lchicken_festival_2d6c\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r4, .Lchicken_festival_2d28\n"
    "adds r0, r3, r4\n"
    "movs r5, #1\n"
    "str r5, [r0]\n"
    "b .Lchicken_festival_2d6c\n"
    ".align 2, 0\n"
    ".Lchicken_festival_2d1c: .word 0xa34\n"
    ".Lchicken_festival_2d20: .word 0x79c\n"
    ".Lchicken_festival_2d24: .word 0xa7c\n"
    ".Lchicken_festival_2d28: .word 0xb14\n"
    ".Lchicken_festival_2d2c: .word 0x889\n"
    ".Lchicken_festival_2d30:\n"
    "movs r7, #1\n"
    "ands r4, r7\n"
    "cmp r4, #0\n"
    "beq .Lchicken_festival_2d6c\n"
    "ldr r0, [sp, #0x138]\n"
    "movs r1, #0xf4\n"
    "lsls r1, r1, #3\n"
    "adds r4, r0, r1\n"
    "ldr r2, [r4]\n"
    "ldr r1, [r2]\n"
    "rsbs r0, r1, #0\n"
    "orrs r0, r1\n"
    "cmp r0, #0\n"
    "blt .Lchicken_festival_2d6c\n"
    "movs r3, #1\n"
    "str r3, [sp, #0x158]\n"
    "adds r0, r2, #0\n"
    "adds r0, #0xc\n"
    "ldr r1, .Lchicken_festival_2f3c\n"
    "movs r2, #1\n"
    "bl EndHardwareBlend\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareCommandList\n"
    "ldr r2, [r0, #8]\n"
    "ldr r1, [r4]\n"
    "ldr r2, [r2, #0x10]\n"
    "bl _call_via_r2\n"
    ".Lchicken_festival_2d6c:\n"
    "mov r4, sp\n"
    "movs r5, #5\n"
    "mov sb, r5\n"
    ".Lchicken_festival_2d72:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r3, r0, #0\n"
    "ldrb r2, [r3]\n"
    "cmp r2, #0x7f\n"
    "bhi .Lchicken_festival_2d92\n"
    "lsls r0, r2, #3\n"
    "adds r0, #4\n"
    "adds r0, r3, r0\n"
    "ldr r1, [r4]\n"
    "str r1, [r0]\n"
    "ldrh r1, [r4, #4]\n"
    "strh r1, [r0, #4]\n"
    "adds r0, r2, #1\n"
    "strb r0, [r3]\n"
    ".Lchicken_festival_2d92:\n"
    "adds r4, #8\n"
    "movs r7, #1\n"
    "rsbs r7, r7, #0\n"
    "add sb, r7\n"
    "mov r0, sb\n"
    "cmp r0, #0\n"
    "bge .Lchicken_festival_2d72\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r1, [sp, #0x138]\n"
    "ldr r2, .Lchicken_festival_2f40\n"
    "adds r0, r1, r2\n"
    "ldr r1, [r0]\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2db8\n"
    "ldrh r2, [r0, #4]\n"
    ".Lchicken_festival_2db8:\n"
    "ldr r3, [sp, #0x138]\n"
    "movs r5, #0x97\n"
    "lsls r5, r5, #4\n"
    "adds r0, r3, r5\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r7, [sp, #0x138]\n"
    "ldr r1, .Lchicken_festival_2f44\n"
    "adds r0, r7, r1\n"
    "ldr r1, [r0]\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2de0\n"
    "ldrh r2, [r0, #4]\n"
    ".Lchicken_festival_2de0:\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r5, .Lchicken_festival_2f48\n"
    "adds r0, r3, r5\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "ldr r7, [sp, #0x138]\n"
    "ldr r0, .Lchicken_festival_2f4c\n"
    "adds r1, r7, r0\n"
    "ldr r2, .Lchicken_festival_2f50\n"
    "adds r0, r7, r2\n"
    "ldr r1, [r1]\n"
    "adds r0, r0, r1\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2e28\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r3, .Lchicken_festival_2f54\n"
    "adds r0, r7, r3\n"
    "ldr r1, [r0]\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2e18\n"
    "ldrh r2, [r0, #4]\n"
    ".Lchicken_festival_2e18:\n"
    "ldr r5, [sp, #0x138]\n"
    "movs r7, #0x9c\n"
    "lsls r7, r7, #4\n"
    "adds r0, r5, r7\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lchicken_festival_2e28:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r3, r0, #0\n"
    "ldr r1, [sp, #0x184]\n"
    "ldr r0, [r1]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2e40\n"
    "ldr r4, [sp, #0x184]\n"
    "ldrh r2, [r4, #4]\n"
    ".Lchicken_festival_2e40:\n"
    "adds r0, r3, #0\n"
    "ldr r3, [sp, #0x180]\n"
    "bl DrawIndexedResourceSprites\n"
    "movs r5, #0\n"
    "mov sb, r5\n"
    "ldr r7, [sp, #0x138]\n"
    "movs r0, #0x9f\n"
    "lsls r0, r0, #4\n"
    "adds r4, r7, r0\n"
    ".Lchicken_festival_2e54:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r5, r0, #0\n"
    "ldr r0, [r4]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2e68\n"
    "ldrh r2, [r4, #4]\n"
    ".Lchicken_festival_2e68:\n"
    "mov r3, sb\n"
    "lsls r0, r3, #2\n"
    "ldr r7, [sp, #0x138]\n"
    "adds r0, r0, r7\n"
    "ldr r3, .Lchicken_festival_2f58\n"
    "adds r0, r0, r3\n"
    "ldr r3, [r0]\n"
    "adds r0, r5, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "adds r4, #0x20\n"
    "movs r5, #1\n"
    "add sb, r5\n"
    "mov r7, sb\n"
    "cmp r7, #1\n"
    "ble .Lchicken_festival_2e54\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    "movs r2, #0xa3\n"
    "lsls r2, r2, #4\n"
    "ldr r1, [sp, #0x138]\n"
    "adds r2, r1, r2\n"
    "str r2, [sp, #0x160]\n"
    ".Lchicken_festival_2e96:\n"
    "ldr r3, [sp, #0x160]\n"
    "ldr r0, [r3]\n"
    "bl UpdateIndexedResourceHandle\n"
    "lsls r0, r0, #0x1e\n"
    "mov r4, sb\n"
    "adds r4, #1\n"
    "str r4, [sp, #0x174]\n"
    "mov r5, sb\n"
    "lsls r5, r5, #5\n"
    "mov sl, r5\n"
    "mov r7, sb\n"
    "lsls r7, r7, #2\n"
    "str r7, [sp, #0x178]\n"
    "cmp r0, #0\n"
    "blt .Lchicken_festival_2eb8\n"
    "b .Lchicken_festival_315e\n"
    ".Lchicken_festival_2eb8:\n"
    "ldr r5, [sp, #0x138]\n"
    "add r5, sl\n"
    "ldr r0, .Lchicken_festival_2f5c\n"
    "adds r4, r5, r0\n"
    "ldr r1, [sp, #0x160]\n"
    "ldr r0, [r1]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0xa0\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x164]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r0, [sp, #0x164]\n"
    "ldm r0!, {r2, r3, r7}\n"
    "stm r4!, {r2, r3, r7}\n"
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r1, r7}\n"
    "stm r4!, {r1, r7}\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "adds r2, r0, #0\n"
    "ldr r3, .Lchicken_festival_2f60\n"
    "adds r5, r5, r3\n"
    "ldr r0, [r5]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2f0a\n"
    "ldrh r3, [r5, #4]\n"
    ".Lchicken_festival_2f0a:\n"
    "adds r6, r2, #0\n"
    "ldr r4, [sp, #0x14c]\n"
    "lsls r2, r4, #5\n"
    "ldr r0, [sp, #0x164]\n"
    "ldr r5, .Lchicken_festival_2f64\n"
    "adds r2, r2, r5\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_2f68\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_2f32\n"
    "adds r0, r1, #0\n"
    "ldr r1, [sp, #0x164]\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2f32:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_303e\n"
    ".align 2, 0\n"
    ".Lchicken_festival_2f3c: .word 0x889\n"
    ".Lchicken_festival_2f40: .word 0x974\n"
    ".Lchicken_festival_2f44: .word 0x99c\n"
    ".Lchicken_festival_2f48: .word 0x998\n"
    ".Lchicken_festival_2f4c: .word 0xb18\n"
    ".Lchicken_festival_2f50: .word 0xb3d\n"
    ".Lchicken_festival_2f54: .word 0x9c4\n"
    ".Lchicken_festival_2f58: .word 0x9e8\n"
    ".Lchicken_festival_2f5c: .word 0xa3c\n"
    ".Lchicken_festival_2f60: .word 0xa44\n"
    ".Lchicken_festival_2f64: .word OBJ_VRAM0\n"
    ".Lchicken_festival_2f68:\n"
    "str r1, [sp, #0x19c]\n"
    "add r2, sp, #0x11c\n"
    "movs r4, #1\n"
    "str r4, [r2]\n"
    "ldr r0, [r6]\n"
    "ldr r5, [sp, #0x19c]\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x118\n"
    "str r4, [r0]\n"
    "ldr r1, [r2]\n"
    "cmp r4, r1\n"
    "bhs .Lchicken_festival_2f84\n"
    "adds r0, r2, #0\n"
    ".Lchicken_festival_2f84:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_2fa2\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_2fa6\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_2fa6\n"
    ".Lchicken_festival_2fa2:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_2fa6:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "mov r7, sb\n"
    "adds r7, #1\n"
    "str r7, [sp, #0x174]\n"
    "mov r0, sb\n"
    "lsls r0, r0, #2\n"
    "str r0, [sp, #0x178]\n"
    "ldr r1, [sp, #0x19c]\n"
    "cmp r2, r1\n"
    "beq .Lchicken_festival_2fda\n"
    ".Lchicken_festival_2fc0:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_2fd0\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2fd0:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "ldr r0, [sp, #0x19c]\n"
    "cmp r2, r0\n"
    "bne .Lchicken_festival_2fc0\n"
    ".Lchicken_festival_2fda:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x11c\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_2ff8\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_2ff4\n"
    "adds r0, r5, #0\n"
    "add r1, sp, #0xa0\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_2ff4:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_301a\n"
    ".Lchicken_festival_2ff8:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_3018\n"
    ".Lchicken_festival_3000:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_3010\n"
    "adds r0, r2, #0\n"
    "add r1, sp, #0xa0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3010:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_3000\n"
    ".Lchicken_festival_3018:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_301a:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_302a\n"
    ".Lchicken_festival_3024:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_3024\n"
    ".Lchicken_festival_302a:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3032\n"
    "bl free\n"
    ".Lchicken_festival_3032:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x1a0]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_303e:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "ldr r0, [sp, #0x138]\n"
    "add r0, sl\n"
    "ldr r1, .Lchicken_festival_3090\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "ldr r2, [sp, #0x138]\n"
    "add r2, sl\n"
    "adds r2, r2, r1\n"
    "ldr r0, [r2]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3060\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_3060:\n"
    "adds r6, r5, #0\n"
    "add r0, sp, #0xa0\n"
    "adds r1, r4, #0\n"
    "ldr r2, .Lchicken_festival_3094\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r0, [sp, #0x164]\n"
    "mov sb, r0\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_3098\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_3088\n"
    "adds r0, r1, #0\n"
    "ldr r1, [sp, #0x164]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3088:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_315e\n"
    ".align 2, 0\n"
    ".Lchicken_festival_3090: .word 0xa4c\n"
    ".Lchicken_festival_3094: .word OBJ_PLTT + 5 * PLTT_SIZE_4BPP\n"
    ".Lchicken_festival_3098:\n"
    "str r1, [sp, #0x19c]\n"
    "add r2, sp, #0x124\n"
    "movs r5, #1\n"
    "str r5, [r2]\n"
    "ldr r0, [r6]\n"
    "ldr r7, [sp, #0x19c]\n"
    "subs r0, r7, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x120\n"
    "str r4, [r0]\n"
    "ldr r1, [r2]\n"
    "cmp r4, r1\n"
    "bhs .Lchicken_festival_30b4\n"
    "adds r0, r2, #0\n"
    ".Lchicken_festival_30b4:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_30d2\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_30d6\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_30d6\n"
    ".Lchicken_festival_30d2:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_30d6:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "b .Lchicken_festival_30f4\n"
    ".Lchicken_festival_30e0:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_30f0\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_30f0:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    ".Lchicken_festival_30f4:\n"
    "ldr r0, [sp, #0x19c]\n"
    "cmp r2, r0\n"
    "bne .Lchicken_festival_30e0\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x124\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_3118\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_3114\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3114:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_313a\n"
    ".Lchicken_festival_3118:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_3138\n"
    ".Lchicken_festival_3120:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_3130\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3130:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_3120\n"
    ".Lchicken_festival_3138:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_313a:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_314a\n"
    ".Lchicken_festival_3144:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_3144\n"
    ".Lchicken_festival_314a:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3152\n"
    "bl free\n"
    ".Lchicken_festival_3152:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r7, [sp, #0x1a0]\n"
    "str r7, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_315e:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r6, r0, #0\n"
    "ldr r0, [sp, #0x138]\n"
    "add r0, sl\n"
    "ldr r1, .Lchicken_festival_3234\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "ldr r5, [sp, #0x138]\n"
    "add r5, sl\n"
    "adds r5, r5, r1\n"
    "ldr r0, [r5]\n"
    "movs r2, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3180\n"
    "ldrh r2, [r5, #4]\n"
    ".Lchicken_festival_3180:\n"
    "ldr r1, [sp, #0x178]\n"
    "ldr r3, [sp, #0x138]\n"
    "adds r0, r1, r3\n"
    "ldr r5, .Lchicken_festival_3238\n"
    "adds r0, r0, r5\n"
    "ldr r3, [r0]\n"
    "adds r0, r6, #0\n"
    "adds r1, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "ldr r7, [sp, #0x174]\n"
    "mov sb, r7\n"
    "mov r0, sb\n"
    "cmp r0, #1\n"
    "bgt .Lchicken_festival_31a0\n"
    "b .Lchicken_festival_2e96\n"
    ".Lchicken_festival_31a0:\n"
    "ldr r1, [sp, #0x138]\n"
    "ldr r2, .Lchicken_festival_323c\n"
    "adds r4, r1, r2\n"
    "ldr r0, [r4]\n"
    "bl UpdateIndexedResourceHandle\n"
    "lsls r0, r0, #0x1e\n"
    "cmp r0, #0\n"
    "blt .Lchicken_festival_31b4\n"
    "b .Lchicken_festival_3424\n"
    ".Lchicken_festival_31b4:\n"
    "ldr r0, [r4]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0xa0\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "ldr r0, [sp, #0x164]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r4, .Lchicken_festival_3240\n"
    "adds r1, r3, r4\n"
    "ldr r0, [sp, #0x164]\n"
    "ldm r0!, {r2, r5, r7}\n"
    "stm r1!, {r2, r5, r7}\n"
    "ldm r0!, {r3, r4, r5}\n"
    "stm r1!, {r3, r4, r5}\n"
    "ldm r0!, {r2, r7}\n"
    "stm r1!, {r2, r7}\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r4, .Lchicken_festival_3244\n"
    "adds r2, r3, r4\n"
    "ldr r1, [r2]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_3200\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_3200:\n"
    "adds r6, r0, #0\n"
    "ldr r5, [sp, #0x150]\n"
    "lsls r2, r5, #5\n"
    "ldr r0, [sp, #0x164]\n"
    "ldr r7, .Lchicken_festival_3248\n"
    "adds r2, r2, r7\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r0, [sp, #0x164]\n"
    "mov sb, r0\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_324c\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_322c\n"
    "adds r0, r1, #0\n"
    "ldr r1, [sp, #0x164]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_322c:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_3310\n"
    ".align 2, 0\n"
    ".Lchicken_festival_3234: .word 0xa3c\n"
    ".Lchicken_festival_3238: .word 0xa34\n"
    ".Lchicken_festival_323c: .word 0xa7c\n"
    ".Lchicken_festival_3240: .word 0xa84\n"
    ".Lchicken_festival_3244: .word 0xa8c\n"
    ".Lchicken_festival_3248: .word OBJ_VRAM0\n"
    ".Lchicken_festival_324c:\n"
    "mov sl, r1\n"
    "add r2, sp, #0x12c\n"
    "movs r5, #1\n"
    "str r5, [r2]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x128\n"
    "str r4, [r0]\n"
    "ldr r1, [r2]\n"
    "cmp r4, r1\n"
    "bhs .Lchicken_festival_3266\n"
    "adds r0, r2, #0\n"
    ".Lchicken_festival_3266:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3284\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_3288\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_3288\n"
    ".Lchicken_festival_3284:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_3288:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "cmp r2, sl\n"
    "beq .Lchicken_festival_32ac\n"
    ".Lchicken_festival_3294:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_32a4\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_32a4:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, sl\n"
    "bne .Lchicken_festival_3294\n"
    ".Lchicken_festival_32ac:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x12c\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_32ca\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_32c6\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_32c6:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_32ec\n"
    ".Lchicken_festival_32ca:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_32ea\n"
    ".Lchicken_festival_32d2:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_32e2\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_32e2:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_32d2\n"
    ".Lchicken_festival_32ea:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_32ec:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_32fc\n"
    ".Lchicken_festival_32f6:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_32f6\n"
    ".Lchicken_festival_32fc:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3304\n"
    "bl free\n"
    ".Lchicken_festival_3304:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1a0]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_3310:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "ldr r3, [sp, #0x138]\n"
    "ldr r5, .Lchicken_festival_3358\n"
    "adds r2, r3, r5\n"
    "ldr r0, [r2]\n"
    "adds r1, r0, #0\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_332a\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_332a:\n"
    "adds r6, r4, #0\n"
    "add r0, sp, #0xa0\n"
    "ldr r2, .Lchicken_festival_335c\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r7, [sp, #0x164]\n"
    "mov sb, r7\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_3360\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_3350\n"
    "adds r0, r1, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3350:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_3424\n"
    ".align 2, 0\n"
    ".Lchicken_festival_3358: .word 0xa94\n"
    ".Lchicken_festival_335c: .word OBJ_PLTT + 6 * PLTT_SIZE_4BPP\n"
    ".Lchicken_festival_3360:\n"
    "mov sl, r1\n"
    "add r2, sp, #0x134\n"
    "movs r5, #1\n"
    "str r5, [r2]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x130\n"
    "str r4, [r0]\n"
    "ldr r1, [r2]\n"
    "cmp r4, r1\n"
    "bhs .Lchicken_festival_337a\n"
    "adds r0, r2, #0\n"
    ".Lchicken_festival_337a:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3398\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov r8, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_339c\n"
    "mov r0, r8\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_339c\n"
    ".Lchicken_festival_3398:\n"
    "movs r0, #0\n"
    "mov r8, r0\n"
    ".Lchicken_festival_339c:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0x1a0]\n"
    "ldr r2, [r6]\n"
    "adds r3, r5, #0\n"
    "cmp r2, sl\n"
    "beq .Lchicken_festival_33c0\n"
    ".Lchicken_festival_33a8:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_33b8\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_33b8:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, sl\n"
    "bne .Lchicken_festival_33a8\n"
    ".Lchicken_festival_33c0:\n"
    "adds r5, r3, #0\n"
    "add r0, sp, #0x134\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_33de\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_33da\n"
    "adds r0, r5, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r2, r3, r7}\n"
    "stm r0!, {r2, r3, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_33da:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_3400\n"
    ".Lchicken_festival_33de:\n"
    "adds r3, r0, #0\n"
    "adds r2, r5, #0\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_33fe\n"
    ".Lchicken_festival_33e6:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_33f6\n"
    "adds r0, r2, #0\n"
    "mov r1, sb\n"
    "ldm r1!, {r4, r5, r7}\n"
    "stm r0!, {r4, r5, r7}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_33f6:\n"
    "subs r3, #1\n"
    "adds r2, #0x10\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_33e6\n"
    ".Lchicken_festival_33fe:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_3400:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_3410\n"
    ".Lchicken_festival_340a:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_340a\n"
    ".Lchicken_festival_3410:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3418\n"
    "bl free\n"
    ".Lchicken_festival_3418:\n"
    "ldr r0, [sp, #0x1a0]\n"
    "add r0, r8\n"
    "ldr r1, [sp, #0x1a0]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_3424:\n"
    "ldr r0, [sp, #0x138]\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r2, [sp, #0x138]\n"
    "ldr r5, .Lchicken_festival_34cc\n"
    "adds r3, r2, r5\n"
    "ldr r0, [r3]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_343e\n"
    "ldrh r2, [r3, #4]\n"
    ".Lchicken_festival_343e:\n"
    "ldr r7, [sp, #0x138]\n"
    "movs r3, #0xa8\n"
    "lsls r3, r3, #4\n"
    "adds r0, r7, r3\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "ldr r4, .Lchicken_festival_34d0\n"
    "adds r0, r7, r4\n"
    "ldr r0, [r0]\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_345a\n"
    "b .Lchicken_festival_2cbe\n"
    ".Lchicken_festival_345a:\n"
    "ldr r1, [sp, #0x5c]\n"
    "add r0, sp, #0x58\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x58\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x54]\n"
    "add r0, sp, #0x50\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x50\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x4c]\n"
    "add r0, sp, #0x48\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x48\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x44]\n"
    "add r0, sp, #0x40\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x40\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x3c]\n"
    "add r0, sp, #0x38\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x38\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x34]\n"
    "add r0, sp, #0x30\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x30\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "add sp, #0x1a4\n"
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov sb, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r0}\n"
    "bx r0\n"
    ".align 2, 0\n"
    ".Lchicken_festival_34cc: .word 0xa84\n"
    ".Lchicken_festival_34d0: .word 0xb14\n"
    "\n"
);

extern "C" {
extern u8 const gUiTwoLayerBackgroundMap0[];
extern u8 const gUiTwoLayerBackgroundMap1[];
extern u8 const gUiTwoLayerBackgroundTiles[];
extern u16 const gChickenFestivalNameEntryBackgroundPalette[];
u8 * CopyChickenFestivalNamePart(ChickenFestivalMinigameCore *, i32, i32, u8 const *);
}

extern "C" void PrepareChickenFestivalNameDisplay(ChickenFestivalMinigameCore * core, u32 first_tile)
{
    enum {
        LowerLayerBlock = 30,
        UpperLayerBlock = 31,
        BlankBackgroundTile = 1535,
        NameParts = 3,
        NamePartCharacterPairs = 2,
    };
    typedef NewGameTextTileBuffer<4> NamePart;
    i32 part;

    EnableHardwareForcedBlank(core);
    Unpack(gUiTwoLayerBackgroundMap0, BG_SCREEN_BLOCKS[LowerLayerBlock]);
    Unpack(gUiTwoLayerBackgroundMap1, BG_SCREEN_BLOCKS[UpperLayerBlock]);
    Unpack(gUiTwoLayerBackgroundTiles, BG_CHAR_BLOCKS[0]);
    FillHardwareDma3(0, BG_VRAM_TILES[BlankBackgroundTile], TILE_SIZE_4BPP);
    CopyHardwareDma3(gChickenFestivalNameEntryBackgroundPalette, BG_PLTT_BANKS, BG_PLTT_SIZE);

    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_SCREENBASE(UpperLayerBlock) | BGCNT_MOSAIC);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(2) | BGCNT_SCREENBASE(LowerLayerBlock) | BGCNT_MOSAIC);
    GetHardwareDisplayState(&core->state)->SetHorizontalOffset(1, 0);
    GetHardwareDisplayState(&core->state)->SetVerticalOffset(1, 0);

    volatile u16 * const colors = OBJ_PLTT_BANKS[0];
    colors[0] = RGB(0, 31, 0);
    colors[1] = RGB(30, 31, 31) | (1u << 15);
    colors[2] = RGB(20, 25, 31);

    for (part = 0; part < NameParts; ++part) {
        core->name_tiles[0][part].Clear();
        u8 * name = CopyChickenFestivalNamePart(core, NamePartCharacterPairs,
            part * NamePartCharacterPairs,
            reinterpret_cast<u8 const *>(core->slots[0].presentation.name));
        core->name_tiles[0][part].DrawStringExt(0, 0,
            reinterpret_cast<char const *>(name), 0, 1);
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
            core->name_tiles[0][part].TileData(),
            OBJ_VRAM_TILES[first_tile + part * NamePart::TileCount],
            core->name_tiles[0][part].TileBytes());

        core->name_tiles[1][part].Clear();
        name = CopyChickenFestivalNamePart(core, NamePartCharacterPairs,
            part * NamePartCharacterPairs,
            reinterpret_cast<u8 const *>(core->slots[1].presentation.name));
        core->name_tiles[1][part].DrawStringExt(0, 0,
            reinterpret_cast<char const *>(name), 0, 1);
        QueueHardwareDmaTransfer(GetHardwareDmaQueue(&core->state),
            core->name_tiles[1][part].TileData(),
            OBJ_VRAM_TILES[first_tile + (NameParts + part) * NamePart::TileCount],
            core->name_tiles[1][part].TileBytes());
    }
}

static inline u32 RandomChickenFestivalChoice(u32 limit)
{
    u32 sample = static_cast<u32>(rand()) & 0xFFFF;
    return (sample * limit) >> 16;
}

void ChickenFestivalMinigameCore::SelectRoundOpponent()
{
    u32 choice = 0;
    i32 index = 0;
    char * player = reinterpret_cast<char *>(&slots[0].presentation);
    char empty_byte = 0;
    char * opponent = reinterpret_cast<char *>(&slots[1].presentation);
    char * player_name = slots[0].presentation.name;
    char * opponent_name = slots[1].presentation.name;
    for (; index < static_cast<i32>(sizeof(ChickenFestivalSlotPresentation)); ++index) {
        player[index] = empty_byte;
        opponent[index] = empty_byte;
    }
    strcpy(player_name, player_entrant.name);
    switch (round_index) {
    case 0:
        choice = RandomChickenFestivalChoice(6);
        break;
    case 1:
        choice = RandomChickenFestivalChoice(7);
        choice += 6;
        break;
    case 2:
        choice = RandomChickenFestivalChoice(7);
        choice += 13;
        break;
    }
    opponent_indices[round_index] = choice;
    strcpy(opponent_name, gText_ChickenFestival_ContestantNames[choice]);
}

asm_unified(
    "thumb_func_start UpdateActiveRound__27ChickenFestivalMinigameCore\n"
    "UpdateActiveRound__27ChickenFestivalMinigameCore:\n"
    "push {r4, r5, r6, r7, lr}\n"
    "mov r7, sl\n"
    "mov r6, sb\n"
    "mov r5, r8\n"
    "push {r5, r6, r7}\n"
    "sub sp, #0xc0\n"
    "adds r7, r0, #0\n"
    "mov r0, sp\n"
    "bl InitializeObjTilePoolOwner\n"
    "movs r0, #0\n"
    "mov sl, r0\n"
    "str r0, [sp, #4]\n"
    "add r4, sp, #8\n"
    "adds r0, r4, #0\n"
    "bl InitializeObjTilePoolOwner\n"
    "mov r1, sl\n"
    "str r1, [r4, #4]\n"
    "add r5, sp, #0x10\n"
    "adds r0, r5, #0\n"
    "bl InitializeObjTilePoolOwner\n"
    "mov r2, sl\n"
    "str r2, [r5, #4]\n"
    "add r6, sp, #0x18\n"
    "adds r0, r6, #0\n"
    "bl InitializeObjTilePoolOwner\n"
    "mov r3, sl\n"
    "str r3, [r6, #4]\n"
    "add r0, sp, #0x20\n"
    "mov r8, r0\n"
    "bl InitializeObjTilePoolOwner\n"
    "mov r1, sl\n"
    "mov r2, r8\n"
    "str r1, [r2, #4]\n"
    "add r3, sp, #0x28\n"
    "mov sb, r3\n"
    "mov r0, sb\n"
    "bl InitializeObjTilePoolOwner\n"
    "mov r0, sl\n"
    "mov r1, sb\n"
    "str r0, [r1, #4]\n"
    "ldr r1, [sp, #4]\n"
    "mov r0, sp\n"
    "bl ReleaseObjTileHandle\n"
    "mov r0, sp\n"
    "movs r1, #6\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #4]\n"
    "mov r0, sp\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x90]\n"
    "ldr r1, [sp, #0xc]\n"
    "adds r0, r4, #0\n"
    "bl ReleaseObjTileHandle\n"
    "adds r0, r4, #0\n"
    "movs r1, #3\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0xc]\n"
    "adds r0, r4, #0\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x94]\n"
    "ldr r1, [sp, #0x14]\n"
    "adds r0, r5, #0\n"
    "bl ReleaseObjTileHandle\n"
    "adds r0, r5, #0\n"
    "movs r1, #7\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x14]\n"
    "adds r0, r5, #0\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x98]\n"
    "ldr r1, [sp, #0x1c]\n"
    "adds r0, r6, #0\n"
    "bl ReleaseObjTileHandle\n"
    "adds r0, r6, #0\n"
    "movs r1, #3\n"
    "bl AllocateObjTileHandle\n"
    "adds r1, r0, #0\n"
    "str r1, [sp, #0x1c]\n"
    "adds r0, r6, #0\n"
    "bl GetObjTileIndex\n"
    "str r0, [sp, #0x9c]\n"
    "ldr r1, [sp, #0x24]\n"
    "mov r0, r8\n"
    "bl ReleaseObjTileHandle\n"
    "mov r0, r8\n"
    "movs r1, #2\n"
    "bl AllocateObjTileHandle\n"
    "str r0, [sp, #0x24]\n"
    "ldr r1, [sp, #0x2c]\n"
    "mov r0, sb\n"
    "bl ReleaseObjTileHandle\n"
    "mov r0, sb\n"
    "movs r1, #3\n"
    "bl AllocateObjTileHandle\n"
    "str r0, [sp, #0x2c]\n"
    "add r0, sp, #0x30\n"
    "bl ConstructObjPalettePoolOwner\n"
    "add r0, sp, #0x30\n"
    "bl AllocateObjPaletteHandle\n"
    "str r0, [sp, #0x34]\n"
    "movs r0, #0x14\n"
    "bl __builtin_new\n"
    "movs r2, #0xf0\n"
    "lsls r2, r2, #3\n"
    "adds r1, r7, r2\n"
    "ldr r1, [r1]\n"
    "movs r3, #0x80\n"
    "lsls r3, r3, #1\n"
    "movs r2, #0\n"
    "bl __21IndexedResourceHandleP23IndexedResourceProviderUii\n"
    "adds r4, r0, #0\n"
    "ldr r3, .Lchicken_festival_3bbc\n"
    "adds r6, r7, r3\n"
    "ldr r0, [r6]\n"
    "cmp r4, r0\n"
    "beq .Lchicken_festival_3ade\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_3ade:\n"
    "str r4, [r6]\n"
    "movs r0, #0x1c\n"
    "bl __builtin_new\n"
    "adds r5, r0, #0\n"
    "movs r0, #0\n"
    "mov r4, sl\n"
    "strh r4, [r5]\n"
    "strh r4, [r5, #2]\n"
    "strh r4, [r5, #4]\n"
    "strh r4, [r5, #6]\n"
    "strh r4, [r5, #8]\n"
    "mov r1, sl\n"
    "str r1, [r5, #0xc]\n"
    "strb r0, [r5, #0x10]\n"
    "strb r0, [r5, #0x11]\n"
    "str r1, [r5, #0x14]\n"
    "strb r0, [r5, #0x18]\n"
    "ldr r2, .Lchicken_festival_3bc0\n"
    "adds r4, r7, r2\n"
    "ldr r0, [r4]\n"
    "cmp r5, r0\n"
    "beq .Lchicken_festival_3b10\n"
    "bl __builtin_delete\n"
    ".Lchicken_festival_3b10:\n"
    "str r5, [r4]\n"
    "ldr r0, [r6]\n"
    "movs r1, #0\n"
    "bl ResolveIndexedResourceHandle\n"
    "ldr r0, [r4]\n"
    "movs r1, #0x40\n"
    "strh r1, [r0]\n"
    "ldr r0, [r4]\n"
    "strh r1, [r0, #2]\n"
    "ldr r0, [r4]\n"
    "add r3, sp, #0x90\n"
    "ldrh r3, [r3]\n"
    "strh r3, [r0, #6]\n"
    "ldr r4, [r4]\n"
    "ldr r5, .Lchicken_festival_3bc4\n"
    "adds r0, r7, r5\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
    "strh r0, [r4, #4]\n"
    "ldr r0, .Lchicken_festival_3bc8\n"
    "adds r4, r7, r0\n"
    "ldr r0, [r6]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x38\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "add r5, sp, #0x38\n"
    "adds r0, r5, #0\n"
    "adds r1, r5, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "adds r0, r5, #0\n"
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r1, r2, r6}\n"
    "stm r4!, {r1, r2, r6}\n"
    "ldm r0!, {r3, r6}\n"
    "stm r4!, {r3, r6}\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "ldr r1, .Lchicken_festival_3bcc\n"
    "adds r2, r7, r1\n"
    "ldr r1, [r2]\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_3b84\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_3b84:\n"
    "str r0, [sp, #0xb8]\n"
    "ldr r4, [sp, #0x90]\n"
    "lsls r2, r4, #5\n"
    "ldr r5, .Lchicken_festival_3bd0\n"
    "adds r2, r2, r5\n"
    "add r0, sp, #0x38\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r6, sp, #0x38\n"
    "mov sl, r6\n"
    "ldr r0, [sp, #0xb8]\n"
    "ldr r1, [r0, #4]\n"
    "ldr r0, [r0, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_3bd4\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_3bb2\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x38\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3bb2:\n"
    "ldr r5, [sp, #0xb8]\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r5, #4]\n"
    "b .Lchicken_festival_3ca2\n"
    ".align 2, 0\n"
    ".Lchicken_festival_3bbc: .word 0x8f4\n"
    ".Lchicken_festival_3bc0: .word 0x8f8\n"
    ".Lchicken_festival_3bc4: .word 0x724\n"
    ".Lchicken_festival_3bc8: .word 0x8fc\n"
    ".Lchicken_festival_3bcc: .word 0x904\n"
    ".Lchicken_festival_3bd0: .word OBJ_VRAM0\n"
    ".Lchicken_festival_3bd4:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x5c]\n"
    "ldr r6, [sp, #0xb8]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x58]\n"
    "add r1, sp, #0x5c\n"
    "add r0, sp, #0x58\n"
    "cmp r4, #1\n"
    "bhs .Lchicken_festival_3bee\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_3bee:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3c0c\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_3c10\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_3c10\n"
    ".Lchicken_festival_3c0c:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lchicken_festival_3c10:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xbc]\n"
    "ldr r0, [sp, #0xb8]\n"
    "ldr r2, [r0]\n"
    "adds r3, r5, #0\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_3c36\n"
    ".Lchicken_festival_3c1e:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_3c2e\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3c2e:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_3c1e\n"
    ".Lchicken_festival_3c36:\n"
    "adds r5, r3, #0\n"
    "ldr r0, [sp, #0x5c]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_3c52\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_3c4e\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3c4e:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_3c7a\n"
    ".Lchicken_festival_3c52:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3c78\n"
    ".Lchicken_festival_3c5a:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_3c6a\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r5, r6}\n"
    "stm r0!, {r3, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3c6a:\n"
    "movs r4, #1\n"
    "rsbs r4, r4, #0\n"
    "add r8, r4\n"
    "adds r2, #0x10\n"
    "mov r5, r8\n"
    "cmp r5, #0\n"
    "bne .Lchicken_festival_3c5a\n"
    ".Lchicken_festival_3c78:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_3c7a:\n"
    "ldr r6, [sp, #0xb8]\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_3c8c\n"
    ".Lchicken_festival_3c86:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_3c86\n"
    ".Lchicken_festival_3c8c:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3c94\n"
    "bl free\n"
    ".Lchicken_festival_3c94:\n"
    "ldr r0, [sp, #0xbc]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0xbc]\n"
    "ldr r2, [sp, #0xb8]\n"
    "str r1, [r2]\n"
    "str r5, [r2, #4]\n"
    "str r0, [r2, #0xc]\n"
    ".Lchicken_festival_3ca2:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "ldr r3, .Lchicken_festival_3d00\n"
    "adds r4, r7, r3\n"
    "ldr r6, [r4]\n"
    "mov r8, r6\n"
    "ldr r1, .Lchicken_festival_3d04\n"
    "adds r0, r7, r1\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
    "adds r2, r0, #0\n"
    "ldr r0, [r4]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3cc8\n"
    "ldrh r3, [r4, #4]\n"
    ".Lchicken_festival_3cc8:\n"
    "str r5, [sp, #0xb8]\n"
    "lsls r2, r2, #5\n"
    "ldr r4, .Lchicken_festival_3d08\n"
    "adds r2, r2, r4\n"
    "add r0, sp, #0x38\n"
    "mov r1, r8\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r5, sp, #0x38\n"
    "mov sl, r5\n"
    "ldr r6, [sp, #0xb8]\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_3d0c\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_3cf6\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x38\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3cf6:\n"
    "ldr r5, [sp, #0xb8]\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r5, #4]\n"
    "b .Lchicken_festival_3dda\n"
    ".align 2, 0\n"
    ".Lchicken_festival_3d00: .word 0x90c\n"
    ".Lchicken_festival_3d04: .word 0x724\n"
    ".Lchicken_festival_3d08: .word OBJ_PLTT\n"
    ".Lchicken_festival_3d0c:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x64]\n"
    "ldr r6, [sp, #0xb8]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x60]\n"
    "add r1, sp, #0x64\n"
    "add r0, sp, #0x60\n"
    "cmp r4, #1\n"
    "bhs .Lchicken_festival_3d26\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_3d26:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3d44\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_3d48\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_3d48\n"
    ".Lchicken_festival_3d44:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lchicken_festival_3d48:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xbc]\n"
    "ldr r0, [sp, #0xb8]\n"
    "ldr r2, [r0]\n"
    "adds r3, r5, #0\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_3d6e\n"
    ".Lchicken_festival_3d56:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_3d66\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3d66:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_3d56\n"
    ".Lchicken_festival_3d6e:\n"
    "adds r5, r3, #0\n"
    "ldr r0, [sp, #0x64]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_3d8a\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_3d86\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3d86:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_3db2\n"
    ".Lchicken_festival_3d8a:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3db0\n"
    ".Lchicken_festival_3d92:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_3da2\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r5, r6}\n"
    "stm r0!, {r3, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3da2:\n"
    "movs r4, #1\n"
    "rsbs r4, r4, #0\n"
    "add r8, r4\n"
    "adds r2, #0x10\n"
    "mov r5, r8\n"
    "cmp r5, #0\n"
    "bne .Lchicken_festival_3d92\n"
    ".Lchicken_festival_3db0:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_3db2:\n"
    "ldr r6, [sp, #0xb8]\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_3dc4\n"
    ".Lchicken_festival_3dbe:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_3dbe\n"
    ".Lchicken_festival_3dc4:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3dcc\n"
    "bl free\n"
    ".Lchicken_festival_3dcc:\n"
    "ldr r0, [sp, #0xbc]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0xbc]\n"
    "ldr r2, [sp, #0xb8]\n"
    "str r1, [r2]\n"
    "str r5, [r2, #4]\n"
    "str r0, [r2, #0xc]\n"
    ".Lchicken_festival_3dda:\n"
    "adds r0, r7, #0\n"
    "bl InitializeChickenFestivalRound\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "movs r3, #0xab\n"
    "lsls r3, r3, #4\n"
    "adds r4, r7, r3\n"
    "ldr r6, [r4]\n"
    "mov r8, r6\n"
    "ldr r1, [sp, #0x24]\n"
    "add r0, sp, #0x20\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "ldr r0, [r4]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3e06\n"
    "ldrh r3, [r4, #4]\n"
    ".Lchicken_festival_3e06:\n"
    "str r5, [sp, #0xb8]\n"
    "lsls r2, r2, #5\n"
    "ldr r0, .Lchicken_festival_3e3c\n"
    "adds r2, r2, r0\n"
    "add r0, sp, #0x38\n"
    "mov r1, r8\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r1, sp, #0x38\n"
    "mov sl, r1\n"
    "ldr r1, [r5, #4]\n"
    "ldr r0, [r5, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_3e40\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_3e32\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x38\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3e32:\n"
    "ldr r5, [sp, #0xb8]\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r5, #4]\n"
    "b .Lchicken_festival_3f0e\n"
    ".align 2, 0\n"
    ".Lchicken_festival_3e3c: .word OBJ_VRAM0\n"
    ".Lchicken_festival_3e40:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x6c]\n"
    "ldr r6, [sp, #0xb8]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x68]\n"
    "add r1, sp, #0x6c\n"
    "add r0, sp, #0x68\n"
    "cmp r4, #1\n"
    "bhs .Lchicken_festival_3e5a\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_3e5a:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3e78\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_3e7c\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_3e7c\n"
    ".Lchicken_festival_3e78:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lchicken_festival_3e7c:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xbc]\n"
    "ldr r0, [sp, #0xb8]\n"
    "ldr r2, [r0]\n"
    "adds r3, r5, #0\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_3ea2\n"
    ".Lchicken_festival_3e8a:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_3e9a\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3e9a:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_3e8a\n"
    ".Lchicken_festival_3ea2:\n"
    "adds r5, r3, #0\n"
    "ldr r0, [sp, #0x6c]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_3ebe\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_3eba\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3eba:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_3ee6\n"
    ".Lchicken_festival_3ebe:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3ee4\n"
    ".Lchicken_festival_3ec6:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_3ed6\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r5, r6}\n"
    "stm r0!, {r3, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3ed6:\n"
    "movs r4, #1\n"
    "rsbs r4, r4, #0\n"
    "add r8, r4\n"
    "adds r2, #0x10\n"
    "mov r5, r8\n"
    "cmp r5, #0\n"
    "bne .Lchicken_festival_3ec6\n"
    ".Lchicken_festival_3ee4:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_3ee6:\n"
    "ldr r6, [sp, #0xb8]\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_3ef8\n"
    ".Lchicken_festival_3ef2:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_3ef2\n"
    ".Lchicken_festival_3ef8:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3f00\n"
    "bl free\n"
    ".Lchicken_festival_3f00:\n"
    "ldr r0, [sp, #0xbc]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0xbc]\n"
    "ldr r2, [sp, #0xb8]\n"
    "str r1, [r2]\n"
    "str r5, [r2, #4]\n"
    "str r0, [r2, #0xc]\n"
    ".Lchicken_festival_3f0e:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r5, r0, #0\n"
    "ldr r3, .Lchicken_festival_3f68\n"
    "adds r4, r7, r3\n"
    "ldr r6, [r4]\n"
    "mov r8, r6\n"
    "ldr r1, [sp, #0x2c]\n"
    "add r0, sp, #0x28\n"
    "bl GetObjTileIndex\n"
    "adds r2, r0, #0\n"
    "ldr r0, [r4]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3f32\n"
    "ldrh r3, [r4, #4]\n"
    ".Lchicken_festival_3f32:\n"
    "str r5, [sp, #0xb8]\n"
    "lsls r2, r2, #5\n"
    "ldr r0, .Lchicken_festival_3f6c\n"
    "adds r2, r2, r0\n"
    "add r0, sp, #0x38\n"
    "mov r1, r8\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r1, sp, #0x38\n"
    "mov sl, r1\n"
    "ldr r1, [r5, #4]\n"
    "ldr r0, [r5, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_3f70\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_3f5e\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x38\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3f5e:\n"
    "ldr r5, [sp, #0xb8]\n"
    "ldr r0, [r5, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r5, #4]\n"
    "b .Lchicken_festival_403e\n"
    ".align 2, 0\n"
    ".Lchicken_festival_3f68: .word 0xad4\n"
    ".Lchicken_festival_3f6c: .word OBJ_VRAM0\n"
    ".Lchicken_festival_3f70:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x74]\n"
    "ldr r6, [sp, #0xb8]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x70]\n"
    "add r1, sp, #0x74\n"
    "add r0, sp, #0x70\n"
    "cmp r4, #1\n"
    "bhs .Lchicken_festival_3f8a\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_3f8a:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_3fa8\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_3fac\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_3fac\n"
    ".Lchicken_festival_3fa8:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lchicken_festival_3fac:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xbc]\n"
    "ldr r0, [sp, #0xb8]\n"
    "ldr r2, [r0]\n"
    "adds r3, r5, #0\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_3fd2\n"
    ".Lchicken_festival_3fba:\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_3fca\n"
    "adds r0, r3, #0\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r4, r5, r6}\n"
    "stm r0!, {r4, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3fca:\n"
    "adds r2, #0x10\n"
    "adds r3, #0x10\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_3fba\n"
    ".Lchicken_festival_3fd2:\n"
    "adds r5, r3, #0\n"
    "ldr r0, [sp, #0x74]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_3fee\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_3fea\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_3fea:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_4016\n"
    ".Lchicken_festival_3fee:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_4014\n"
    ".Lchicken_festival_3ff6:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_4006\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r5, r6}\n"
    "stm r0!, {r3, r5, r6}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_4006:\n"
    "movs r4, #1\n"
    "rsbs r4, r4, #0\n"
    "add r8, r4\n"
    "adds r2, #0x10\n"
    "mov r5, r8\n"
    "cmp r5, #0\n"
    "bne .Lchicken_festival_3ff6\n"
    ".Lchicken_festival_4014:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_4016:\n"
    "ldr r6, [sp, #0xb8]\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_4028\n"
    ".Lchicken_festival_4022:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_4022\n"
    ".Lchicken_festival_4028:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_4030\n"
    "bl free\n"
    ".Lchicken_festival_4030:\n"
    "ldr r0, [sp, #0xbc]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0xbc]\n"
    "ldr r2, [sp, #0xb8]\n"
    "str r1, [r2]\n"
    "str r5, [r2, #4]\n"
    "str r0, [r2, #0xc]\n"
    ".Lchicken_festival_403e:\n"
    "movs r3, #0\n"
    "mov sb, r3\n"
    "ldr r4, .Lchicken_festival_4054\n"
    "adds r5, r7, r4\n"
    ".Lchicken_festival_4046:\n"
    "mov r6, sb\n"
    "cmp r6, #7\n"
    "bgt .Lchicken_festival_4058\n"
    "ldr r4, [r5]\n"
    "ldr r1, [sp, #0x2c]\n"
    "add r0, sp, #0x28\n"
    "b .Lchicken_festival_405e\n"
    ".align 2, 0\n"
    ".Lchicken_festival_4054: .word 0xaec\n"
    ".Lchicken_festival_4058:\n"
    "ldr r4, [r5]\n"
    "ldr r1, [sp, #0x24]\n"
    "add r0, sp, #0x20\n"
    ".Lchicken_festival_405e:\n"
    "bl GetObjTileIndex\n"
    "strh r0, [r4, #6]\n"
    "ldm r5!, {r1}\n"
    "movs r0, #1\n"
    "strb r0, [r1, #0x18]\n"
    "add sb, r0\n"
    "mov r0, sb\n"
    "cmp r0, #9\n"
    "ble .Lchicken_festival_4046\n"
    "movs r1, #0\n"
    "mov sb, r1\n"
    "ldr r2, .Lchicken_festival_40ac\n"
    "adds r6, r7, r2\n"
    "mov r8, r1\n"
    ".Lchicken_festival_407c:\n"
    "mov r3, sb\n"
    "cmp r3, #7\n"
    "bgt .Lchicken_festival_40b8\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r5, .Lchicken_festival_40b0\n"
    "adds r3, r7, r5\n"
    "ldr r0, [r3]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_409a\n"
    "ldrh r2, [r3, #4]\n"
    ".Lchicken_festival_409a:\n"
    "mov r3, r8\n"
    "adds r0, r3, r7\n"
    "ldr r5, .Lchicken_festival_40b4\n"
    "adds r0, r0, r5\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "b .Lchicken_festival_4104\n"
    ".align 2, 0\n"
    ".Lchicken_festival_40ac: .word 0xfffffe8a\n"
    ".Lchicken_festival_40b0: .word 0xacc\n"
    ".Lchicken_festival_40b4: .word 0xaec\n"
    ".Lchicken_festival_40b8:\n"
    "mov r1, r8\n"
    "adds r0, r1, r7\n"
    "ldr r5, .Lchicken_festival_4184\n"
    "adds r0, r0, r5\n"
    "ldr r1, [r0]\n"
    "ldrh r0, [r6]\n"
    "lsrs r0, r0, #8\n"
    "strh r0, [r1]\n"
    "mov r2, r8\n"
    "adds r0, r2, r7\n"
    "adds r0, r0, r5\n"
    "ldr r1, [r0]\n"
    "ldrh r0, [r6, #2]\n"
    "lsrs r0, r0, #8\n"
    "strh r0, [r1, #2]\n"
    "adds r0, r2, r7\n"
    "adds r0, r0, r5\n"
    "ldr r1, [r0]\n"
    "ldrb r0, [r6, #0xb]\n"
    "strh r0, [r1, #8]\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r3, .Lchicken_festival_4188\n"
    "adds r0, r7, r3\n"
    "ldr r1, [r0]\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_40f6\n"
    "ldrh r2, [r0, #4]\n"
    ".Lchicken_festival_40f6:\n"
    "mov r3, r8\n"
    "adds r0, r3, r7\n"
    "adds r0, r0, r5\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lchicken_festival_4104:\n"
    "adds r6, #0x40\n"
    "movs r4, #4\n"
    "add r8, r4\n"
    "movs r5, #1\n"
    "add sb, r5\n"
    "mov r0, sb\n"
    "cmp r0, #9\n"
    "ble .Lchicken_festival_407c\n"
    "movs r1, #0\n"
    "mov sb, r1\n"
    ".Lchicken_festival_4118:\n"
    "mov r2, sb\n"
    "lsls r1, r2, #2\n"
    "adds r0, r1, r7\n"
    "ldr r3, .Lchicken_festival_418c\n"
    "adds r0, r0, r3\n"
    "ldr r0, [r0]\n"
    "ldr r4, [sp, #0x9c]\n"
    "adds r5, r4, r1\n"
    "strh r5, [r0, #6]\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "mov r0, sb\n"
    "lsls r2, r0, #5\n"
    "adds r0, r2, r7\n"
    "ldr r1, .Lchicken_festival_4190\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "adds r2, r2, r7\n"
    "adds r2, r2, r1\n"
    "ldr r0, [r2]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_414c\n"
    "ldrh r3, [r2, #4]\n"
    ".Lchicken_festival_414c:\n"
    "lsls r2, r5, #5\n"
    "ldr r1, .Lchicken_festival_4194\n"
    "adds r2, r2, r1\n"
    "add r0, sp, #0x38\n"
    "adds r1, r4, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "mov r2, sp\n"
    "adds r2, #0x38\n"
    "str r2, [sp, #0xa0]\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_4198\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_4178\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x38\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_4178:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "movs r6, #1\n"
    "add sb, r6\n"
    "b .Lchicken_festival_4266\n"
    ".align 2, 0\n"
    ".Lchicken_festival_4184: .word 0xaec\n"
    ".Lchicken_festival_4188: .word 0xaa8\n"
    ".Lchicken_festival_418c: .word 0x924\n"
    ".Lchicken_festival_4190: .word 0x934\n"
    ".Lchicken_festival_4194: .word OBJ_VRAM0\n"
    ".Lchicken_festival_4198:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "str r0, [sp, #0x7c]\n"
    "ldr r0, [r6]\n"
    "subs r0, r1, r0\n"
    "asrs r4, r0, #4\n"
    "str r4, [sp, #0x78]\n"
    "add r1, sp, #0x7c\n"
    "add r0, sp, #0x78\n"
    "cmp r4, #1\n"
    "bhs .Lchicken_festival_41b0\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_41b0:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_41ce\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sl, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_41d2\n"
    "mov r0, sl\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_41d2\n"
    ".Lchicken_festival_41ce:\n"
    "movs r0, #0\n"
    "mov sl, r0\n"
    ".Lchicken_festival_41d2:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xbc]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "movs r0, #1\n"
    "add sb, r0\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_41fe\n"
    ".Lchicken_festival_41e2:\n"
    "mov r1, ip\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_41f4\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_41f4:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_41e2\n"
    ".Lchicken_festival_41fe:\n"
    "mov r5, ip\n"
    "ldr r0, [sp, #0x7c]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_421a\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_4216\n"
    "adds r0, r5, #0\n"
    "ldr r1, [sp, #0xa0]\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_4216:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_4242\n"
    ".Lchicken_festival_421a:\n"
    "mov r8, r0\n"
    "adds r2, r5, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_4240\n"
    ".Lchicken_festival_4222:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_4232\n"
    "adds r0, r2, #0\n"
    "ldr r1, [sp, #0xa0]\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_4232:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_4222\n"
    ".Lchicken_festival_4240:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_4242:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_4252\n"
    ".Lchicken_festival_424c:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_424c\n"
    ".Lchicken_festival_4252:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_425a\n"
    "bl free\n"
    ".Lchicken_festival_425a:\n"
    "ldr r0, [sp, #0xbc]\n"
    "add r0, sl\n"
    "ldr r1, [sp, #0xbc]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_4266:\n"
    "mov r2, sb\n"
    "cmp r2, #1\n"
    "bgt .Lchicken_festival_426e\n"
    "b .Lchicken_festival_4118\n"
    ".Lchicken_festival_426e:\n"
    "adds r0, r7, #0\n"
    "ldr r1, [sp, #0x98]\n"
    "bl DrawChickenFestivalCachedArenaSprites\n"
    "ldr r3, .Lchicken_festival_427c\n"
    "adds r0, r7, r3\n"
    "b .Lchicken_festival_4854\n"
    ".align 2, 0\n"
    ".Lchicken_festival_427c: .word 0xb14\n"
    ".Lchicken_festival_4280:\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareFrame\n"
    "adds r0, r7, #0\n"
    "bl UpdateHardwareInput\n"
    "adds r0, r7, #0\n"
    "bl ToggleChickenFestivalPauseOnStart\n"
    "ldr r4, .Lchicken_festival_4308\n"
    "adds r0, r7, r4\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_429e\n"
    "b .Lchicken_festival_43f6\n"
    ".Lchicken_festival_429e:\n"
    "adds r0, r7, #0\n"
    "bl UpdateChickenFestivalRoundInput\n"
    "adds r0, r7, #0\n"
    "bl func_080BA284\n"
    "movs r5, #0\n"
    "mov sb, r5\n"
    "adds r6, r7, #0\n"
    "adds r6, #0x84\n"
    "adds r0, r7, #0\n"
    "adds r0, #0x8c\n"
    "str r0, [sp, #0xb0]\n"
    "adds r1, r7, #0\n"
    "adds r1, #0xcc\n"
    "str r1, [sp, #0xb4]\n"
    ".Lchicken_festival_42be:\n"
    "mov r2, sb\n"
    "lsls r4, r2, #6\n"
    "adds r5, r7, r4\n"
    "adds r0, r5, #0\n"
    "adds r0, #0x8a\n"
    "ldrh r1, [r0]\n"
    "adds r0, #2\n"
    "ldrh r2, [r0]\n"
    "adds r0, r7, #0\n"
    "bl GetChickenFestivalRingBoundaryResult\n"
    "adds r1, r6, r4\n"
    "str r0, [r1]\n"
    "adds r0, r5, #0\n"
    "adds r0, #0x9c\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_4334\n"
    "adds r0, r5, #0\n"
    "adds r0, #0x99\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_4316\n"
    "adds r0, r5, #0\n"
    "adds r0, #0x9a\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_4316\n"
    "mov r3, sb\n"
    "cmp r3, #0\n"
    "bne .Lchicken_festival_430c\n"
    "adds r0, r7, #0\n"
    "movs r1, #0\n"
    "movs r2, #1\n"
    "bl UpdateChickenFestivalAttack\n"
    "b .Lchicken_festival_4316\n"
    ".align 2, 0\n"
    ".Lchicken_festival_4308: .word 0xb31\n"
    ".Lchicken_festival_430c:\n"
    "adds r0, r7, #0\n"
    "movs r1, #1\n"
    "movs r2, #0\n"
    "bl UpdateChickenFestivalAttack\n"
    ".Lchicken_festival_4316:\n"
    "adds r4, r7, r4\n"
    "adds r0, r4, #0\n"
    "adds r0, #0x9a\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #1\n"
    "bne .Lchicken_festival_432a\n"
    "adds r0, r7, #0\n"
    "mov r1, sb\n"
    "bl UpdateChickenFestivalParticipantAction\n"
    ".Lchicken_festival_432a:\n"
    "adds r0, r4, #0\n"
    "adds r0, #0x9c\n"
    "ldrb r0, [r0]\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_43d8\n"
    ".Lchicken_festival_4334:\n"
    "mov r4, sb\n"
    "lsls r5, r4, #6\n"
    "adds r0, r7, r5\n"
    "adds r4, r0, #0\n"
    "adds r4, #0x91\n"
    "ldr r0, .Lchicken_festival_4370\n"
    "adds r1, r7, r0\n"
    "ldrb r0, [r4]\n"
    "ldrb r1, [r1]\n"
    "cmp r0, r1\n"
    "bls .Lchicken_festival_4358\n"
    "adds r0, r5, #0\n"
    "adds r0, #0x6c\n"
    "adds r0, r7, r0\n"
    "bl SelectChickenFestivalParticipantAction\n"
    "movs r0, #0\n"
    "strb r0, [r4]\n"
    ".Lchicken_festival_4358:\n"
    "adds r0, r7, #0\n"
    "adds r0, #0x7c\n"
    "adds r0, r0, r5\n"
    "ldr r0, [r0]\n"
    "cmp r0, #1\n"
    "beq .Lchicken_festival_4398\n"
    "cmp r0, #1\n"
    "bgt .Lchicken_festival_4374\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_437e\n"
    "b .Lchicken_festival_43c6\n"
    ".align 2, 0\n"
    ".Lchicken_festival_4370: .word 0xb59\n"
    ".Lchicken_festival_4374:\n"
    "cmp r0, #2\n"
    "beq .Lchicken_festival_43a8\n"
    "cmp r0, #3\n"
    "beq .Lchicken_festival_43b8\n"
    "b .Lchicken_festival_43c6\n"
    ".Lchicken_festival_437e:\n"
    "ldr r1, .Lchicken_festival_4394\n"
    "adds r0, r7, r1\n"
    "movs r1, #0xcc\n"
    "bl StartIfChangedOrPaused__23HardwareMusicPlayerSlotUs\n"
    "adds r0, r7, #0\n"
    "mov r1, sb\n"
    "bl UpdateChickenFestivalAiAction\n"
    "b .Lchicken_festival_43c6\n"
    ".align 2, 0\n"
    ".Lchicken_festival_4394: .word 0x70c\n"
    ".Lchicken_festival_4398:\n"
    "ldrb r0, [r4]\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_43c6\n"
    "adds r0, r7, #0\n"
    "mov r1, sb\n"
    "bl SetSlotState2__27ChickenFestivalMinigameCoreUc\n"
    "b .Lchicken_festival_43c6\n"
    ".Lchicken_festival_43a8:\n"
    "ldrb r0, [r4]\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_43c6\n"
    "adds r0, r7, #0\n"
    "mov r1, sb\n"
    "bl SetSlotState4__27ChickenFestivalMinigameCoreUc\n"
    "b .Lchicken_festival_43c6\n"
    ".Lchicken_festival_43b8:\n"
    "ldrb r0, [r4]\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_43c6\n"
    "adds r0, r7, #0\n"
    "mov r1, sb\n"
    "bl UpdateChickenFestivalIdleFacing\n"
    ".Lchicken_festival_43c6:\n"
    "adds r1, r7, #0\n"
    "adds r1, #0x91\n"
    "ldrb r0, [r1]\n"
    "adds r0, #1\n"
    "strb r0, [r1]\n"
    "adds r1, #0x40\n"
    "ldrb r0, [r1]\n"
    "adds r0, #1\n"
    "strb r0, [r1]\n"
    ".Lchicken_festival_43d8:\n"
    "mov r0, sb\n"
    "adds r0, #1\n"
    "lsls r0, r0, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "mov sb, r0\n"
    "cmp r0, #1\n"
    "bhi .Lchicken_festival_43e8\n"
    "b .Lchicken_festival_42be\n"
    ".Lchicken_festival_43e8:\n"
    "adds r0, r7, #0\n"
    "bl CheckChickenFestivalRoundWinner\n"
    "adds r0, r7, #0\n"
    "bl UpdateParticipantSlots__27ChickenFestivalMinigameCore\n"
    "b .Lchicken_festival_4424\n"
    ".Lchicken_festival_43f6:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r2, .Lchicken_festival_4440\n"
    "adds r0, r7, r2\n"
    "ldr r1, [r0]\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_440c\n"
    "ldrh r2, [r0, #4]\n"
    ".Lchicken_festival_440c:\n"
    "ldr r3, .Lchicken_festival_4444\n"
    "adds r0, r7, r3\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "adds r4, r7, #0\n"
    "adds r4, #0x8c\n"
    "str r4, [sp, #0xb0]\n"
    "adds r5, r7, #0\n"
    "adds r5, #0xcc\n"
    "str r5, [sp, #0xb4]\n"
    ".Lchicken_festival_4424:\n"
    "movs r6, #0\n"
    "mov sb, r6\n"
    ".Lchicken_festival_4428:\n"
    "ldr r1, [sp, #0xb0]\n"
    "ldrh r0, [r1]\n"
    "ldr r2, [sp, #0xb4]\n"
    "ldrh r2, [r2]\n"
    "cmp r0, r2\n"
    "bls .Lchicken_festival_4448\n"
    "adds r0, r7, #0\n"
    "mov r1, sb\n"
    "ldr r2, [sp, #0x94]\n"
    "bl DrawChickenFestivalParticipant\n"
    "b .Lchicken_festival_445a\n"
    ".align 2, 0\n"
    ".Lchicken_festival_4440: .word 0x8fc\n"
    ".Lchicken_festival_4444: .word 0x8f8\n"
    ".Lchicken_festival_4448:\n"
    "movs r1, #1\n"
    "mov r3, sb\n"
    "subs r1, r1, r3\n"
    "lsls r1, r1, #0x18\n"
    "lsrs r1, r1, #0x18\n"
    "adds r0, r7, #0\n"
    "ldr r2, [sp, #0x94]\n"
    "bl DrawChickenFestivalParticipant\n"
    ".Lchicken_festival_445a:\n"
    "mov r4, sb\n"
    "lsls r0, r4, #6\n"
    "adds r3, r7, r0\n"
    "adds r0, r3, #0\n"
    "adds r0, #0xab\n"
    "ldrb r0, [r0]\n"
    "adds r4, #1\n"
    "str r4, [sp, #0xa4]\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_4470\n"
    "b .Lchicken_festival_4790\n"
    ".Lchicken_festival_4470:\n"
    "mov r5, sb\n"
    "lsls r4, r5, #2\n"
    "adds r0, r4, r7\n"
    "ldr r1, .Lchicken_festival_453c\n"
    "adds r0, r0, r1\n"
    "ldr r2, [r0]\n"
    "adds r0, r3, #0\n"
    "adds r0, #0x8a\n"
    "ldrh r0, [r0]\n"
    "lsrs r0, r0, #8\n"
    "subs r0, #9\n"
    "strh r0, [r2]\n"
    "adds r0, r4, r7\n"
    "adds r0, r0, r1\n"
    "ldr r1, [r0]\n"
    "adds r0, r3, #0\n"
    "adds r0, #0x8c\n"
    "ldrh r0, [r0]\n"
    "lsrs r0, r0, #8\n"
    "subs r0, #0x20\n"
    "strh r0, [r1, #2]\n"
    "adds r0, r4, r7\n"
    "ldr r6, .Lchicken_festival_4540\n"
    "adds r0, r0, r6\n"
    "ldr r0, [r0]\n"
    "bl UpdateIndexedResourceHandle\n"
    "lsls r0, r0, #0x1e\n"
    "str r4, [sp, #0xa8]\n"
    "lsls r5, r5, #5\n"
    "str r5, [sp, #0xac]\n"
    "cmp r0, #0\n"
    "blt .Lchicken_festival_44b4\n"
    "b .Lchicken_festival_475e\n"
    ".Lchicken_festival_44b4:\n"
    "adds r5, r5, r7\n"
    "ldr r0, .Lchicken_festival_4544\n"
    "adds r4, r5, r0\n"
    "ldr r1, [sp, #0xa8]\n"
    "adds r0, r1, r7\n"
    "adds r0, r0, r6\n"
    "ldr r0, [r0]\n"
    "ldr r1, [r0]\n"
    "ldr r3, [r1]\n"
    "ldrh r2, [r0, #0xc]\n"
    "lsls r2, r2, #2\n"
    "ldr r0, [r0, #4]\n"
    "adds r0, r0, r2\n"
    "ldrh r2, [r0]\n"
    "add r0, sp, #0x38\n"
    "ldr r3, [r3, #0x10]\n"
    "bl _call_via_r3\n"
    "add r0, sp, #0x38\n"
    "adds r1, r0, #0\n"
    "movs r2, #0x20\n"
    "bl memcpy\n"
    "add r0, sp, #0x38\n"
    "ldm r0!, {r2, r3, r6}\n"
    "stm r4!, {r2, r3, r6}\n"
    "ldm r0!, {r1, r2, r3}\n"
    "stm r4!, {r1, r2, r3}\n"
    "ldm r0!, {r1, r6}\n"
    "stm r4!, {r1, r6}\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r4, r0, #0\n"
    "ldr r2, .Lchicken_festival_4548\n"
    "adds r5, r5, r2\n"
    "ldr r0, [r5]\n"
    "adds r1, r0, #0\n"
    "ldr r3, [sp, #0xa8]\n"
    "ldr r6, [sp, #0x9c]\n"
    "adds r2, r3, r6\n"
    "movs r3, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_450e\n"
    "ldrh r3, [r5, #4]\n"
    ".Lchicken_festival_450e:\n"
    "adds r6, r4, #0\n"
    "lsls r2, r2, #5\n"
    "ldr r0, .Lchicken_festival_454c\n"
    "adds r2, r2, r0\n"
    "add r0, sp, #0x38\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_4550\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_4534\n"
    "adds r0, r1, #0\n"
    "add r1, sp, #0x38\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_4534:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_4624\n"
    ".align 2, 0\n"
    ".Lchicken_festival_453c: .word 0x924\n"
    ".Lchicken_festival_4540: .word 0x91c\n"
    ".Lchicken_festival_4544: .word 0x92c\n"
    ".Lchicken_festival_4548: .word 0x934\n"
    ".Lchicken_festival_454c: .word OBJ_VRAM0\n"
    ".Lchicken_festival_4550:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "add r1, sp, #0x84\n"
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
    "mov r5, r8\n"
    "subs r0, r5, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x80\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lchicken_festival_456c\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_456c:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_458a\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sl, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_458e\n"
    "mov r0, sl\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_458e\n"
    ".Lchicken_festival_458a:\n"
    "movs r0, #0\n"
    "mov sl, r0\n"
    ".Lchicken_festival_458e:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xbc]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "mov r0, sb\n"
    "adds r0, #1\n"
    "str r0, [sp, #0xa4]\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_45bc\n"
    ".Lchicken_festival_45a0:\n"
    "mov r1, ip\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_45b2\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_45b2:\n"
    "adds r2, #0x10\n"
    "movs r0, #0x10\n"
    "add ip, r0\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_45a0\n"
    ".Lchicken_festival_45bc:\n"
    "mov r5, ip\n"
    "ldr r1, [sp, #0x84]\n"
    "cmp r1, #1\n"
    "bne .Lchicken_festival_45d8\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_45d4\n"
    "adds r0, r5, #0\n"
    "add r1, sp, #0x38\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_45d4:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_4600\n"
    ".Lchicken_festival_45d8:\n"
    "mov r8, r1\n"
    "adds r2, r5, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_45fe\n"
    ".Lchicken_festival_45e0:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_45f0\n"
    "adds r0, r2, #0\n"
    "add r1, sp, #0x38\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_45f0:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_45e0\n"
    ".Lchicken_festival_45fe:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_4600:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_4610\n"
    ".Lchicken_festival_460a:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_460a\n"
    ".Lchicken_festival_4610:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_4618\n"
    "bl free\n"
    ".Lchicken_festival_4618:\n"
    "ldr r0, [sp, #0xbc]\n"
    "add r0, sl\n"
    "ldr r1, [sp, #0xbc]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_4624:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareDmaQueue\n"
    "adds r6, r0, #0\n"
    "ldr r2, [sp, #0xac]\n"
    "adds r0, r2, r7\n"
    "ldr r4, .Lchicken_festival_4684\n"
    "adds r0, r0, r4\n"
    "ldr r5, [r0]\n"
    "ldr r3, .Lchicken_festival_4688\n"
    "adds r0, r7, r3\n"
    "ldr r1, [r0, #4]\n"
    "bl GetObjPaletteBank\n"
    "adds r2, r0, #0\n"
    "ldr r0, [sp, #0xac]\n"
    "adds r1, r0, r7\n"
    "adds r1, r1, r4\n"
    "ldr r0, [r1]\n"
    "movs r3, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_4652\n"
    "ldrh r3, [r1, #4]\n"
    ".Lchicken_festival_4652:\n"
    "lsls r2, r2, #5\n"
    "ldr r1, .Lchicken_festival_468c\n"
    "adds r2, r2, r1\n"
    "add r0, sp, #0x38\n"
    "adds r1, r5, #0\n"
    "bl __21DmaTransferDescriptorPCvPvUi\n"
    "add r2, sp, #0x38\n"
    "mov sl, r2\n"
    "ldr r1, [r6, #4]\n"
    "ldr r0, [r6, #0xc]\n"
    "cmp r1, r0\n"
    "beq .Lchicken_festival_4690\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_467c\n"
    "adds r0, r1, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_467c:\n"
    "ldr r0, [r6, #4]\n"
    "adds r0, #0x10\n"
    "str r0, [r6, #4]\n"
    "b .Lchicken_festival_475e\n"
    ".align 2, 0\n"
    ".Lchicken_festival_4684: .word 0x93c\n"
    ".Lchicken_festival_4688: .word 0x71c\n"
    ".Lchicken_festival_468c: .word OBJ_PLTT\n"
    ".Lchicken_festival_4690:\n"
    "mov r8, r1\n"
    "movs r0, #1\n"
    "add r1, sp, #0x8c\n"
    "str r0, [r1]\n"
    "ldr r0, [r6]\n"
    "mov r2, r8\n"
    "subs r0, r2, r0\n"
    "asrs r4, r0, #4\n"
    "add r0, sp, #0x88\n"
    "str r4, [r0]\n"
    "ldr r2, [r1]\n"
    "cmp r4, r2\n"
    "bhs .Lchicken_festival_46ac\n"
    "adds r0, r1, #0\n"
    ".Lchicken_festival_46ac:\n"
    "ldr r0, [r0]\n"
    "adds r0, r4, r0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_46ca\n"
    "lsls r4, r0, #4\n"
    "adds r0, r4, #0\n"
    "bl malloc\n"
    "mov sb, r4\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_46ce\n"
    "mov r0, sb\n"
    "bl RetryMemoryAllocation\n"
    "b .Lchicken_festival_46ce\n"
    ".Lchicken_festival_46ca:\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    ".Lchicken_festival_46ce:\n"
    "adds r5, r0, #0\n"
    "str r5, [sp, #0xbc]\n"
    "ldr r2, [r6]\n"
    "mov ip, r5\n"
    "cmp r2, r8\n"
    "beq .Lchicken_festival_46f6\n"
    ".Lchicken_festival_46da:\n"
    "mov r3, ip\n"
    "cmp r3, #0\n"
    "beq .Lchicken_festival_46ec\n"
    "mov r0, ip\n"
    "adds r1, r2, #0\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_46ec:\n"
    "adds r2, #0x10\n"
    "movs r4, #0x10\n"
    "add ip, r4\n"
    "cmp r2, r8\n"
    "bne .Lchicken_festival_46da\n"
    ".Lchicken_festival_46f6:\n"
    "mov r5, ip\n"
    "ldr r1, [sp, #0x8c]\n"
    "cmp r1, #1\n"
    "bne .Lchicken_festival_4712\n"
    "cmp r5, #0\n"
    "beq .Lchicken_festival_470e\n"
    "adds r0, r5, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r2, r3, r4}\n"
    "stm r0!, {r2, r3, r4}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_470e:\n"
    "adds r5, #0x10\n"
    "b .Lchicken_festival_473a\n"
    ".Lchicken_festival_4712:\n"
    "mov r8, r1\n"
    "adds r2, r5, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_4738\n"
    ".Lchicken_festival_471a:\n"
    "cmp r2, #0\n"
    "beq .Lchicken_festival_472a\n"
    "adds r0, r2, #0\n"
    "mov r1, sl\n"
    "ldm r1!, {r3, r4, r5}\n"
    "stm r0!, {r3, r4, r5}\n"
    "ldr r1, [r1]\n"
    "str r1, [r0]\n"
    ".Lchicken_festival_472a:\n"
    "movs r5, #1\n"
    "rsbs r5, r5, #0\n"
    "add r8, r5\n"
    "adds r2, #0x10\n"
    "mov r0, r8\n"
    "cmp r0, #0\n"
    "bne .Lchicken_festival_471a\n"
    ".Lchicken_festival_4738:\n"
    "adds r5, r2, #0\n"
    ".Lchicken_festival_473a:\n"
    "ldr r2, [r6, #4]\n"
    "ldr r0, [r6]\n"
    "adds r1, r0, #0\n"
    "cmp r0, r2\n"
    "beq .Lchicken_festival_474a\n"
    ".Lchicken_festival_4744:\n"
    "adds r1, #0x10\n"
    "cmp r1, r2\n"
    "bne .Lchicken_festival_4744\n"
    ".Lchicken_festival_474a:\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_4752\n"
    "bl free\n"
    ".Lchicken_festival_4752:\n"
    "ldr r0, [sp, #0xbc]\n"
    "add r0, sb\n"
    "ldr r1, [sp, #0xbc]\n"
    "str r1, [r6]\n"
    "str r5, [r6, #4]\n"
    "str r0, [r6, #0xc]\n"
    ".Lchicken_festival_475e:\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r6, r0, #0\n"
    "ldr r2, [sp, #0xac]\n"
    "adds r0, r2, r7\n"
    "ldr r1, .Lchicken_festival_47e0\n"
    "adds r0, r0, r1\n"
    "ldr r4, [r0]\n"
    "adds r5, r2, r7\n"
    "adds r5, r5, r1\n"
    "ldr r0, [r5]\n"
    "movs r2, #0\n"
    "cmp r0, #0\n"
    "beq .Lchicken_festival_477e\n"
    "ldrh r2, [r5, #4]\n"
    ".Lchicken_festival_477e:\n"
    "ldr r3, [sp, #0xa8]\n"
    "adds r0, r3, r7\n"
    "ldr r5, .Lchicken_festival_47e4\n"
    "adds r0, r0, r5\n"
    "ldr r3, [r0]\n"
    "adds r0, r6, #0\n"
    "adds r1, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lchicken_festival_4790:\n"
    "ldr r6, [sp, #0xa4]\n"
    "lsls r0, r6, #0x18\n"
    "lsrs r0, r0, #0x18\n"
    "mov sb, r0\n"
    "cmp r0, #1\n"
    "bhi .Lchicken_festival_479e\n"
    "b .Lchicken_festival_4428\n"
    ".Lchicken_festival_479e:\n"
    "adds r0, r7, #0\n"
    "ldr r1, [sp, #0x98]\n"
    "bl DrawChickenFestivalArenaSprites\n"
    "movs r0, #0\n"
    "mov sb, r0\n"
    "ldr r1, .Lchicken_festival_47e8\n"
    "adds r5, r7, r1\n"
    "mov r8, r0\n"
    ".Lchicken_festival_47b0:\n"
    "mov r2, sb\n"
    "cmp r2, #7\n"
    "bgt .Lchicken_festival_47f4\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r6, .Lchicken_festival_47ec\n"
    "adds r3, r7, r6\n"
    "ldr r0, [r3]\n"
    "adds r1, r0, #0\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_47ce\n"
    "ldrh r2, [r3, #4]\n"
    ".Lchicken_festival_47ce:\n"
    "mov r3, r8\n"
    "adds r0, r3, r7\n"
    "ldr r6, .Lchicken_festival_47f0\n"
    "adds r0, r0, r6\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    "b .Lchicken_festival_4840\n"
    ".align 2, 0\n"
    ".Lchicken_festival_47e0: .word 0x92c\n"
    ".Lchicken_festival_47e4: .word 0x924\n"
    ".Lchicken_festival_47e8: .word 0xfffffe8a\n"
    ".Lchicken_festival_47ec: .word 0xacc\n"
    ".Lchicken_festival_47f0: .word 0xaec\n"
    ".Lchicken_festival_47f4:\n"
    "mov r1, r8\n"
    "adds r0, r1, r7\n"
    "ldr r6, .Lchicken_festival_48dc\n"
    "adds r0, r0, r6\n"
    "ldr r1, [r0]\n"
    "ldrh r0, [r5]\n"
    "lsrs r0, r0, #8\n"
    "strh r0, [r1]\n"
    "mov r2, r8\n"
    "adds r0, r2, r7\n"
    "adds r0, r0, r6\n"
    "ldr r1, [r0]\n"
    "ldrh r0, [r5, #2]\n"
    "lsrs r0, r0, #8\n"
    "strh r0, [r1, #2]\n"
    "adds r0, r2, r7\n"
    "adds r0, r0, r6\n"
    "ldr r1, [r0]\n"
    "ldrb r0, [r5, #0xb]\n"
    "strh r0, [r1, #8]\n"
    "adds r0, r7, #0\n"
    "bl GetHardwareSpriteBuffer\n"
    "adds r4, r0, #0\n"
    "ldr r3, .Lchicken_festival_48e0\n"
    "adds r0, r7, r3\n"
    "ldr r1, [r0]\n"
    "movs r2, #0\n"
    "cmp r1, #0\n"
    "beq .Lchicken_festival_4832\n"
    "ldrh r2, [r0, #4]\n"
    ".Lchicken_festival_4832:\n"
    "mov r3, r8\n"
    "adds r0, r3, r7\n"
    "adds r0, r0, r6\n"
    "ldr r3, [r0]\n"
    "adds r0, r4, #0\n"
    "bl DrawIndexedResourceSprites\n"
    ".Lchicken_festival_4840:\n"
    "adds r5, #0x40\n"
    "movs r4, #4\n"
    "add r8, r4\n"
    "movs r6, #1\n"
    "add sb, r6\n"
    "mov r0, sb\n"
    "cmp r0, #9\n"
    "ble .Lchicken_festival_47b0\n"
    "ldr r1, .Lchicken_festival_48e4\n"
    "adds r0, r7, r1\n"
    ".Lchicken_festival_4854:\n"
    "ldr r0, [r0]\n"
    "cmp r0, #2\n"
    "bne .Lchicken_festival_485c\n"
    "b .Lchicken_festival_4280\n"
    ".Lchicken_festival_485c:\n"
    "ldr r1, [sp, #0x34]\n"
    "add r0, sp, #0x30\n"
    "bl ReleaseObjPaletteHandle\n"
    "add r0, sp, #0x30\n"
    "movs r1, #2\n"
    "bl _._19ObjPalettePoolOwner\n"
    "ldr r1, [sp, #0x2c]\n"
    "add r0, sp, #0x28\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x28\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x24]\n"
    "add r0, sp, #0x20\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x20\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x1c]\n"
    "add r0, sp, #0x18\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x18\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0x14]\n"
    "add r0, sp, #0x10\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #0x10\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #0xc]\n"
    "add r0, sp, #8\n"
    "bl ReleaseObjTileHandle\n"
    "add r0, sp, #8\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "ldr r1, [sp, #4]\n"
    "mov r0, sp\n"
    "bl ReleaseObjTileHandle\n"
    "mov r0, sp\n"
    "movs r1, #2\n"
    "bl _._16ObjTilePoolOwner\n"
    "add sp, #0xc0\n"
    "pop {r3, r4, r5}\n"
    "mov r8, r3\n"
    "mov sb, r4\n"
    "mov sl, r5\n"
    "pop {r4, r5, r6, r7}\n"
    "pop {r0}\n"
    "bx r0\n"
    ".align 2, 0\n"
    ".Lchicken_festival_48dc: .word 0xaec\n"
    ".Lchicken_festival_48e0: .word 0xaa8\n"
    ".Lchicken_festival_48e4: .word 0xb14\n"
    "\n"
);

extern "C" void InitializeChickenFestivalRound(ChickenFestivalMinigameCore * core)
{
    GetHardwareDisplayState(&core->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON
        | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&core->state)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(29));
    for (u8 index = 0; index < 2; ++index) {
        core->slots[index].unk_2C[0] = 0;
        core->slots[index].unk_1C = 0;
        core->slots[index].unk_1D = 0;
        core->slots[index].unk_2C[1] = 0;
        core->slots[index].unk_2C[2] = 0;
        core->slots[index].y_q8 = 120 << 8;
        core->slots[index].x_q8 = (index * 24 + 58) << 8;
        core->slots[index].movement_step = core->default_movement_step;
        core->slots[index].unk_2F = 0;
        core->slots[index].state = 2;
        core->slots[index].cached_state = 2;
        core->slots[index].unk_31 = 1;
        core->slots[index].action_choice = 3;
        core->slots[index].flags = 0;
        core->slots[index].unk_24[0] = 0;
        core->slots[index].unk_30 = 1;
        core->slots[index].unk_24[1] = 0;
        core->slots[index].unk_26 = 0;
        core->slots[index].ai_turn_ticks = core->ai_turn_interval;
        core->slots[index].ai_action_ticks = 2;
        core->slots[index].unk_29 = 1;
        core->slots[index].presentation.effect_active = 0;
    }
    core->slots[0].direction = ChickenFestivalSlot::DIRECTION_RIGHT;
    core->slots[0].cached_direction = ChickenFestivalSlot::DIRECTION_UP;
    core->slots[1].direction = ChickenFestivalSlot::DIRECTION_LEFT;
    core->slots[1].cached_direction = ChickenFestivalSlot::DIRECTION_DOWN;

    LoadChickenFestivalParticipantGraphic(core, 0);
    LoadChickenFestivalParticipantGraphic(core, 1);
    core->round_sprite_frames[0] = core->round_sprite_frames[1] = 1;
    core->match_sprite_frame = 0;

    switch (core->round_index) {
    case 0:
        if (core->player_entrant.year == 0) {
            core->slots[1].affection = RandomChickenFestivalChoice(86);
        }
        else
            core->slots[1].affection = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
        break;
    case 1:
        if (core->player_entrant.year == 0) {
            core->slots[1].affection = RandomChickenFestivalChoice(171);
        }
        else
            core->slots[1].affection = (static_cast<u32>(rand()) & 0xFFFF) >> 8;
        break;
    case 2:
        if (core->player_entrant.year == 0)
            core->slots[1].affection = (static_cast<u32>(rand()) & 0xFFFF) >> 8;
        else {
            u32 range = 85;
            u32 scaled_roll = (static_cast<u32>(rand()) & 0xFFFF) * range;
            u8 & opponent_affection = core->slots[1].affection;
            opponent_affection = (scaled_roll >> 16) + 171;
        }
        break;
    }
    core->slots[0].affection = core->player_entrant.affection;
    core->opponent_response_ticks = 0;
}


void ChickenFestivalMinigameCore::PrepareRoundDisplay()
{
    GetHardwareDisplayState(&this->state)->SetDisplayFlags(
        DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON
        | DISPCNT_BG3_ON | DISPCNT_OBJ_ON);
    GetHardwareDisplayState(&this->state)->SetBackgroundFlags(1,
        BGCNT_PRIORITY(1) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(31));
    GetHardwareDisplayState(&this->state)->SetBackgroundFlags(2,
        BGCNT_PRIORITY(3) | BGCNT_MOSAIC | BGCNT_SCREENBASE(30));
    GetHardwareDisplayState(&this->state)->SetBackgroundFlags(3,
        BGCNT_PRIORITY(2) | BGCNT_CHARBASE(1) | BGCNT_MOSAIC | BGCNT_SCREENBASE(29));
    FillHardwareDma3(0, &BG_CHAR_BLOCKS[2][BG_CHAR_SIZE - TILE_SIZE_4BPP], TILE_SIZE_4BPP);
    UiStateOwner * window = ui_state.Get();
    HardwareInputState * input = &GetHardwareCoreState(&this->state)->input;
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&this->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&this->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&this->state);
    window->Update(input, sprites, display, commands, interrupts, nullptr);
    slots[1].unk_31 = 1;
    slots[0].unk_31 = 1;
}

void ChickenFestivalMinigameCore::UpdateRoundResult()
{
    ui_state = nullptr;
    {
        void * storage = ::operator new(sizeof(UiStateOwner));
        ObjTileCollection tiles;
        ObjPaletteCollection palettes;
        ui_state = ConstructUiStateOwner(storage, 0, 15, 0, 0, tiles, palettes);
    }
    ui_state.Get()->ShowPortrait(0);

    ObjTileCollectionEntry participant_tiles;
    ObjTileCollectionEntry arena_tiles;
    ObjTileCollectionEntry result_tiles;
    ObjTileCollectionEntry reserved_tiles_0;
    ObjTileCollectionEntry reserved_tiles_1;
    participant_tiles.Reset(3);
    u32 participant_tile_index = participant_tiles.GetTileIndex();
    arena_tiles.Reset(7);
    u32 arena_tile_index = arena_tiles.GetTileIndex();
    result_tiles.Reset(5);
    ObjPaletteCollectionEntry result_palette;

    winner_message[0] = '\0';
    if (slots[1].ring_boundary_result < 0)
        winner_message += slots[0].presentation.name;
    else
        winner_message += slots[1].presentation.name;

    enum { WINNER_MESSAGE_DELAY = 180 };
    i32 resume_timer = WINNER_MESSAGE_DELAY + 1;
    i32 message_step = 0;
    PrepareRoundDisplay();
    InitializeChickenFestivalRoundOverlaySprites(this, result_palette);
    DrawChickenFestivalParticipant(this, 0, participant_tile_index);
    DrawChickenFestivalParticipant(this, 1, participant_tile_index);
    LoadChickenFestivalArenaSprites(this, arena_tile_index);
    music_player_3.StartOrContinue(AUDIO_SEQUENCE_180);

    bool fading_out = false;
    while (phase == 3) {
        GameSceneTalkWindowOwner & dialogue = ui_state;
        UpdateHardwareFrame(this);
        UpdateHardwareInput(&this->state);
        i32 previous_state = dialogue.Get()->GetState();
        UiStateOwner const * window = dialogue.Get();
        HardwareInputState * input = &GetHardwareCoreState(&this->state)->input;
        HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&this->state);
        HardwareDisplayState * display = GetHardwareDisplayState(&this->state);
        HardwareLinkedList * commands = GetHardwareCommandList(&this->state);
        HardwareInterruptList * interrupts = GetHardwareInterruptList(&this->state);
        HardwareMusicPlayerSlot * music = &music_player_1;
        i32 state = window->Update(input, sprites, display, commands, interrupts, music);

        if (fading_out) {
            if (!blend.IsQueued())
                phase = 0;
        } else {
            switch (state) {
            case 0:
                if (message_step >= 2) {
                    fading_out = true;
                    blend.End(0x889, 1, 1);
                    GetHardwareCommandList(&this->state)->Append(blend.object);
                    if (slots[1].ring_boundary_result < 0) {
                        if (round_index < 2) {
                            ++round_index;
                        } else {
                            finished = true;
                            won = true;
                        }
                    } else {
                        finished = true;
                    }
                } else {
                    OpenUiWindow(dialogue.Get());
                }
                break;
            case 3:
                if (previous_state != 1) {
                    CloseUiWindow(dialogue.Get());
                } else {
                    switch (message_step) {
                    case 0:
                        SetUiWindowText(dialogue.Get(),
                            gText_HarvestSpriteMiniGame_ChickenFestival_Stop);
                        message_step = 1;
                        break;
                    case 1:
                        music_player_3.Stop();
                        round_sprite_frames[0] = 0;
                        round_sprite_frames[1] = 1;
                        match_sprite_frame = 0;
                        winner_message += gText_HarvestSpriteMiniGame_ChickenFestival_WinnerSuffix;
                        SetUiWindowText(dialogue.Get(), winner_message);
                        dialogue.Get()->DisableResume();
                        resume_timer = 0;
                        ++message_step;
                        break;
                    }
                }
                break;
            }
        }

        if (resume_timer < WINNER_MESSAGE_DELAY)
            ++resume_timer;
        if (resume_timer == WINNER_MESSAGE_DELAY)
            dialogue.Get()->EnableResume();

        for (i32 i = 0; i < 2; ++i) {
            if (slots[0].ring_boundary_result < 0)
                DrawChickenFestivalParticipant(this, 1 - i, participant_tile_index);
            else
                DrawChickenFestivalParticipant(this, i, participant_tile_index);
        }
        DrawChickenFestivalArenaSprites(this, arena_tile_index);
        for (i32 i = 0; i < 10; ++i) {
            if (i < 8) {
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
                DrawIndexedResourceSprites(buffer, group_ACC.sprites.Data(),
                    group_ACC.sprites.Count(), parameters_AEC[i].Get());
            } else {
                ChickenFestivalSlot const & slot = slots[i - 8];
                parameters_AEC[i].Get()->x = slot.y_q8 >> 8;
                parameters_AEC[i].Get()->y = slot.x_q8 >> 8;
                parameters_AEC[i].Get()->priority = slot.unk_29;
                HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&this->state);
                DrawIndexedResourceSprites(buffer, group_AA8.sprites.Data(),
                    group_AA8.sprites.Count(), parameters_AEC[i].Get());
            }
        }
    }
}

extern "C" u16 func_080B8DAC(ChickenFestivalMinigameCore * core, i32 a, i32 b, u8 c)
{
    if (c == 1)
        c = core->round_index + 1;

    return gUnk_HarvestSpriteMiniGameChickenFestivalValues[c][a]
         + gUnk_HarvestSpriteMiniGameChickenFestivalOffsets[b];
}

extern "C" void LoadChickenFestivalParticipantGraphic(ChickenFestivalMinigameCore * core, u8 index)
{
    const i16 scroll_delta = 0x100;
    core->handles_7A4[index] = new IndexedResourceHandle(core->archive_77C.value, 0, scroll_delta);
    core->parameters_7AC[index] = new IndexedResourceSpriteParameters;

    IndexedResourceHandle * handle = core->handles_7A4[index].Get();
    ResolveIndexedResourceHandle(handle,
        func_080B8DAC(core, core->slots[index].state, core->slots[index].direction, index));
    core->handles_7A4[index].Get()->SetScrollDelta(scroll_delta);
}

// Both a 4bpp tile and a palette bank occupy 32 bytes. Keep the index separate until DMA setup.
static inline void TransferChickenGraphics(HardwareDmaQueue * queue, DmaTransferDescriptor & copy,
                                           void const * data, u32 index, uptr base, u32 size)
{
    copy.SetCopy(data, reinterpret_cast<void *>(base + index * TILE_SIZE_4BPP), size);
    // Pass the descriptor by address to preserve its lifetime across queue growth.
    DmaTransferDescriptor * element = &copy;
    queue->Append<true>(*element);
}

extern "C" void DrawChickenFestivalParticipant(ChickenFestivalMinigameCore * core, u8 index,
                                               u32 first_tile)
{
    if (core->slots[index].cached_direction != core->slots[index].direction
        || core->slots[index].cached_state != core->slots[index].state) {
        core->slots[index].cached_direction = core->slots[index].direction;
        core->slots[index].cached_state = core->slots[index].state;
        ResolveIndexedResourceHandle(
            core->handles_7A4[index].Get(),
            func_080B8DAC(core, core->slots[index].state, core->slots[index].direction, index));
    }

    u32 changed = core->slots[index].unk_31 != 0;
    IndexedResourceUpdateResult update = UpdateIndexedResourceHandle(core->handles_7A4[index].Get());
    // The original tests the low byte of the group-change flags.
    changed |= ((static_cast<u8>(update.value) >> 1) & 1);
    core->slots[index].unk_31 = changed;

    IndexedResourceGroupResult group = core->handles_7A4[index].Get()->GetGroupData();
    IndexedResourceSpriteParameters parameters;
    DmaTransferDescriptor copy;
    u32 state;
    // Keep the copied sprite parameters and the state in the same Thumb allocation scope.
    THUMB_REGISTER_SCOPE(1,
        parameters = *core->parameters_7AC[index].Get();
        parameters.x = core->slots[index].y_q8 >> 8;
        state = core->slots[index].state;);
    if (state != 5)
        parameters.y = core->slots[index].x_q8 >> 8;
    else
        parameters.y = core->slots[index].unk_2A >> 8;
    u32 tile;
    parameters.tile_offset = tile = first_tile + index * 4;
    parameters.palette_offset = core->palettes_72C[index].GetIndex();
    parameters.mosaic = 1;
    parameters.priority = core->slots[index].unk_29;
    {
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        // Retain the record pointer while resolving the optional sprite count.
        HardwareSpriteOamRecord * records = group.sprites.data;
        HardwareSpriteOamRecord * data = records;
        u32 count = group.sprites.Count();
        DrawIndexedResourceSprites(buffer, data, count, &parameters);
    }

    // Keep queue acquisition separate from the tile and palette lookups.
    if (core->slots[index].unk_31) {
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileRange const * tiles = &group.tiles;
            IndexedResourceTileUnit const * data = tiles->data;
            u32 size = tiles->GetByteCount();
            HardwareDmaQueue * pending = queue;
            TransferChickenGraphics(pending, copy, data, tile, OBJ_VRAM0, size);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourcePaletteBank const * palette = group.palettes.data;
            u32 bank = core->palettes_72C[index].GetIndex();
            u32 size = group.palettes.GetByteCount();
            HardwareDmaQueue * pending = queue;
            TransferChickenGraphics(pending, copy, palette, bank, OBJ_PLTT, size);
        }
        core->slots[index].unk_31 = 0;
    }
}

extern "C" void UpdateChickenFestivalOpponentResponse(ChickenFestivalMinigameCore * core)
{
    if (core->slots[1].state <= 1) {
        if (IsChickenFestivalTargetInCone(core, core->slots[1].y_q8, core->slots[1].x_q8,
            core->slots[1].direction, core->slots[0].y_q8, core->slots[0].x_q8,
            core->cone_radii[1], core->cone_half_angle)) {
            if (core->slots[1].affection > 80) {
                u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
                if (roll < core->response_thresholds[0].high_affection)
                    func_080B9428(core);
            } else {
                u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
                if (roll > core->response_thresholds[0].low_affection)
                    func_080B9428(core);
            }
        } else if (core->GetRelativeTargetDirection(1, 0) == 0) {
            if (core->slots[1].affection > 80) {
                u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
                if (roll < core->response_thresholds[1].high_affection)
                    func_080B9428(core);
            } else {
                u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
                if (roll > core->response_thresholds[1].low_affection)
                    func_080B9428(core);
            }
        } else if (core->slots[1].affection > 80) {
            u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
            if (roll > core->response_thresholds[2].high_affection)
                func_080B9428(core);
        } else {
            u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
            if (roll < core->response_thresholds[2].low_affection)
                func_080B9428(core);
        }
    } else if (core->slots[1].affection > 80) {
        u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
        if (roll < core->response_thresholds[3].high_affection)
            func_080B9428(core);
    } else {
        u32 roll = (static_cast<u32>(rand()) & 0xFFFF) >> 9;
        if (roll > core->response_thresholds[3].low_affection)
            func_080B9428(core);
    }
}

extern "C" void func_080B9428(ChickenFestivalMinigameCore * self)
{
    self->slots[1].unk_2C[0] = 1;

    if (self->slots[1].state > 1)
    {
        return;
    }

    self->slots[1].unk_30 = 0;
    self->slots[1].unk_1C = 0;
    self->slots[1].unk_2C[1] = 1;
    self->slots[1].state = 5;

    self->music_player_2.Start(0xCC);
}

extern "C" i32 GetChickenFestivalRingBoundaryResult(ChickenFestivalMinigameCore *, u32 y_q8, u32 x_q8)
{
    u32 y_bits = y_q8 << 16;
    u32 x_bits = x_q8 << 16;
    i32 a;
    i32 b;
    i32 v;

    a = (y_bits >> 24) - 120;
    b = (x_bits >> 24) - 76;
    v = 0x384000 - (a * a * 1600 + b * b * 2304);

    if ((u32)(v - 1) <= 0x2c6fe)
        v = 0;

    return v;
}

extern "C" void func_080B97FC(ChickenFestivalMinigameCore * self, u8 flag);
extern "C" void func_080B9828(ChickenFestivalMinigameCore * self, u8 flag);

extern "C" void UpdateChickenFestivalAttack(ChickenFestivalMinigameCore * core,
    u8 index, u8 target_index)
{
    ++core->slots[index].unk_1C;
    ++core->slots[index].unk_1D;
    if (core->slots[index].unk_1D < core->cone_radii[0])
    {
        if (core->slots[target_index].state == 5)
        {
            if (IsChickenFestivalTargetInCone(core, core->slots[target_index].y_q8, core->slots[target_index].x_q8,
                    core->slots[target_index].direction, core->slots[index].y_q8, core->slots[index].x_q8,
                    core->cone_radii[1], core->cone_half_angle)
                && IsChickenFestivalTargetInCone(core, core->slots[index].y_q8, core->slots[index].x_q8,
                    core->slots[index].direction, core->slots[target_index].y_q8, core->slots[target_index].x_q8,
                    core->cone_radii[1], core->cone_half_angle))
            {
                core->slots[index].unk_2C[1] = 0;
                core->slots[index].unk_2C[2] = 1;
                core->slots[target_index].unk_2C[1] = 0;
                core->slots[target_index].unk_2C[2] = 1;
                core->slots[target_index].unk_30 = 0;
                core->slots[index].unk_24[0] = 0;
                core->slots[target_index].unk_24[0] = 0;
                ResolveChickenFestivalClash(core);
                return;
            }
        }
    }
    else
    {
        if (IsChickenFestivalTargetInCone(core, core->slots[index].y_q8, core->slots[index].x_q8,
            core->slots[index].direction, core->slots[target_index].y_q8, core->slots[target_index].x_q8,
            core->cone_radii[1], core->cone_half_angle))
        {
            func_080B97FC(core, index);
            ResolveIndexedResourceHandle(core->handles_91C[target_index].Get(), 2);
            core->slots[target_index].presentation.effect_active = 1;
            core->slots[index].unk_2F = 1;
            core->slots[index].unk_2C[1] = 0;
            core->slots[index].unk_2C[2] = 1;
            core->slots[target_index].unk_2C[1] = 0;
            core->slots[target_index].unk_2C[2] = 1;
            core->slots[target_index].unk_30 = 0;
            core->slots[target_index].unk_24[0] = 0;
            return;
        }
    }
    if (core->slots[index].unk_1D > 1)
        core->slots[index].unk_1D = 0;
    if (core->slots[index].unk_1C > 59)
    {
        core->slots[index].unk_1C = 0;
        func_080B9828(core, index);
        core->slots[index].unk_2F = 0;
        core->slots[index].unk_2C[1] = 0;
        core->slots[index].unk_2C[2] = 1;
        core->music_player_3.Start(0xB5);
    }
}


extern "C" bool IsChickenFestivalTargetInCone(ChickenFestivalMinigameCore const *,
    u16 origin_y, u16 origin_x, i32 direction, u16 target_y, u16 target_x,
    u8 radius, u16 half_angle)
{
    // The downward cone wraps around zero on the 16-bit angle circle.
    u32 wrapped_half_width = half_angle;
    i32 signed_half_width = static_cast<u16>(wrapped_half_width);
    i32 dy = (target_y >> 8) - (origin_y >> 8);
    i32 dx = (origin_x >> 8) - (target_x >> 8);
    if (dy * dy + dx * dx > radius * radius)
        return false;
    u16 angle = ArcTan2(dy, dx);
    i32 lower_bound;
    if (direction == ChickenFestivalSlot::DIRECTION_DOWN) {
        if (angle < wrapped_half_width)
            return true;
        lower_bound = 0x10000 - wrapped_half_width;
    } else {
        i32 center = direction;
        if (center == ChickenFestivalSlot::DIRECTION_UP)
            center = ChickenFestivalSlot::DIRECTION_DOWN;
        ++center;
        center <<= 14;
        if (angle >= signed_half_width + center)
            return false;
        lower_bound = center - signed_half_width;
    }
    if (angle <= lower_bound)
        return false;
    return true;
}

extern "C" void ResolveChickenFestivalClash(ChickenFestivalMinigameCore * core)
{
    u32 percentage_range = 100;
    u32 roll = (percentage_range * (static_cast<u32>(rand()) & 0xFFFF)) >> 16;
    if (core->slots[0].affection > core->slots[1].affection) {
        if (roll < 90) {
            core->slots[0].flags = 3;
            ResolveIndexedResourceHandle(core->handles_91C[1].value, 2);
            core->slots[1].presentation.effect_active = 1;
            core->slots[1].flags = 5;
        } else {
            core->slots[0].flags = 5;
            ResolveIndexedResourceHandle(core->handles_91C[0].value, 2);
            core->slots[0].presentation.effect_active = 1;
            core->slots[1].flags = 3;
        }
    } else {
        if (roll >= 90) {
            core->slots[0].flags = 3;
            ResolveIndexedResourceHandle(core->handles_91C[1].value, 2);
            core->slots[1].presentation.effect_active = 1;
            core->slots[1].flags = 5;
        } else {
            core->slots[0].flags = 5;
            ResolveIndexedResourceHandle(core->handles_91C[0].value, 2);
            core->slots[0].presentation.effect_active = 1;
            core->slots[1].flags = 3;
        }
    }
    for (i32 index = 0; index < 2; ++index) {
        if (core->slots[index].flags == 5)
            core->slots[index].unk_2F = 0;
        else
            core->slots[index].unk_2F = 1;
    }
}

extern "C" void func_080B97FC(ChickenFestivalMinigameCore * self, u8 flag)
{
    if (flag != 0)
    {
        self->slots[0].flags = 4;
        self->slots[1].flags = 2;
    }
    else
    {
        self->slots[0].flags = 2;
        self->slots[1].flags = 4;
    }
}

extern "C" void func_080B9828(ChickenFestivalMinigameCore * self, u8 flag)
{
    if (flag)
        self->slots[1].flags = 1;
    else
        self->slots[0].flags = 1;
}

static inline void ResetChickenFestivalParticipantAction(ChickenFestivalMinigameCore * core,
    u32 index)
{
    core->slots[index].unk_24[0] = 0;
    core->slots[index].flags = 0;
    core->slots[index].unk_30 = 1;
    core->slots[index].unk_2C[2] = 0;
    core->slots[index].movement_step = core->default_movement_step;
    core->slots[index].unk_24[1] = core->unk_B59 + 1;
}

extern "C" void UpdateChickenFestivalParticipantAction(ChickenFestivalMinigameCore * core, u8 index)
{
    u8 other = index + 1;
    if (other > 1)
        other = 0;
    if (static_cast<u8>(core->slots[index].unk_1C - 1) <= 58 && core->slots[index].state == 5) {
        if (++core->slots[index].unk_1C > 59) {
            core->slots[index].unk_1C = 0;
            core->music_player_3.Start(181);
        }
        return;
    }

    switch (core->slots[index].flags) {
    case 0:
        core->slots[index].unk_30 = 1;
        core->slots[index].unk_2C[2] = 0;
        break;
    case 1:
        if (core->slots[index].unk_24[0] < core->unk_B75) {
            core->slots[index].movement_step = core->unk_B60;
            core->slots[index].state = 1;
        } else
            ResetChickenFestivalParticipantAction(core, index);
        break;
    case 2:
        if (core->slots[index].unk_24[0] < core->unk_B74 - 60) {
            core->slots[index].movement_step = core->unk_B62;
            core->slots[index].state = 1;
        } else
            ResetChickenFestivalParticipantAction(core, index);
        break;
    case 3:
        if (core->slots[index].unk_24[0] < 60) {
            core->slots[index].state = 5;
            core->slots[index].unk_1C = 1;
            core->slots[index].unk_24[0] = 60;
        } else if (core->slots[index].unk_24[0] < core->unk_B76) {
            core->slots[index].movement_step = core->unk_B64;
            core->slots[index].state = 1;
        } else
            ResetChickenFestivalParticipantAction(core, index);
        break;
    case 4:
        if (core->slots[index].unk_24[0] < 60) {
            if (core->slots[index].unk_24[0] == 0) {
                if (core->slots[index].state <= 1)
                    core->slots[index].movement_step = core->unk_B66;
                if (core->slots[index].state == 2 || core->slots[index].state == 4)
                    core->slots[index].movement_step = core->unk_B64;
            }
            core->slots[index].state = 3;
        } else if (core->slots[index].unk_24[0] < core->unk_B74) {
            if (core->slots[index].unk_24[0] == 60)
                core->slots[index].direction = core->slots[other].direction;
            core->slots[index].state = 1;
        } else {
            core->slots[index].presentation.effect_active = 0;
            ResetChickenFestivalParticipantAction(core, index);
        }
        break;
    case 5:
        if (core->slots[index].unk_24[0] < 30)
            core->slots[index].state = 3;
        else if (core->slots[index].unk_24[0] < core->unk_B77 - 60) {
            if (core->slots[index].unk_24[0] == 30)
                core->slots[index].direction = core->slots[other].direction;
            core->slots[index].movement_step = core->unk_B68;
            core->slots[index].state = 1;
        } else {
            core->slots[index].presentation.effect_active = 0;
            ResetChickenFestivalParticipantAction(core, index);
        }
        break;
    }
    ++core->slots[index].unk_24[0];
}


void ChickenFestivalMinigameCore::UpdateParticipantSlots()
{
    for (u32 index = 0; index < 2; ++index) {
        switch (slots[index].state) {
        case 1:
            slots[index].Move();
            break;
        case 2:
            func_080BA1F4(&slots[index]);
            break;
        case 4:
            func_080BA1F8(&slots[index]);
            break;
        case 0:
            func_080BA1FC(&slots[index]);
            break;
        case 3:
            func_080BA200(&slots[index]);
            break;
        case 5:
            UpdateChickenFestivalState5Offset(&slots[index]);
            break;
        }
    }
}

extern "C" void UpdateChickenFestivalAiAction(ChickenFestivalMinigameCore * core, u8 index)
{
    u8 target = index + 1;
    if (target > 1)
        target -= 2;

    i32 direction = core->slots[index].direction;
    i32 affection_roll = (static_cast<u32>(rand()) & 0xFFFF) >> 8;
    if (core->slots[index].ai_turn_ticks > core->ai_turn_interval - 1) {
        core->slots[index].ai_turn_ticks = 0;
        if (affection_roll <= core->slots[index].affection) {
            i32 roll = RandomChickenFestivalChoice(100);
            switch (static_cast<i32>(core->GetRelativeTargetDirection(index, target))) {
            case 0:
                if (roll >= 90 && roll <= 94)
                    // Give the facing pointer priority over the new direction in Thumb code.
                    THUMB_REGISTER_SCOPE(9, direction = core->slots[index].direction + 3;);
                else if (roll >= 95 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                break;
            case 1:
                if (roll >= 95 && roll <= 99)
                    direction = core->slots[index].direction + 2;
                else if (roll <= 89)
                    direction = core->slots[index].direction + 1;
                break;
            case 2:
                if (roll >= 90 && roll <= 94)
                    direction = core->slots[index].direction + 3;
                else if (roll >= 95 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                else
                    direction = core->slots[index].direction + 2;
                break;
            case 3:
                if (roll >= 95 && roll <= 99)
                    direction = core->slots[index].direction + 2;
                else if (roll <= 89)
                    direction = core->slots[index].direction + 3;
                break;
            }
        } else {
            i32 roll = RandomChickenFestivalChoice(100);
            switch (static_cast<i32>(core->GetRelativeTargetDirection(index, target))) {
            case 0:
                if (roll >= 75 && roll <= 79)
                    direction = core->slots[index].direction + 2;
                else if (roll >= 80 && roll <= 89)
                    direction = core->slots[index].direction + 3;
                else if (roll >= 90 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                break;
            case 1:
                if (roll >= 10 && roll <= 19)
                    direction = core->slots[index].direction + 2;
                else if (roll >= 20 && roll <= 24)
                    direction = core->slots[index].direction + 3;
                else if (roll >= 25 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                break;
            case 2:
                if (roll >= 5 && roll <= 79)
                    direction = core->slots[index].direction + 2;
                else if (roll >= 80 && roll <= 89)
                    direction = core->slots[index].direction + 3;
                else if (roll >= 90 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                break;
            case 3:
                if (roll >= 10 && roll <= 19)
                    direction = core->slots[index].direction + 2;
                else if (roll >= 20 && roll <= 94)
                    direction = core->slots[index].direction + 3;
                else if (roll >= 95 && roll <= 99)
                    direction = core->slots[index].direction + 1;
                break;
            }
        }
    }
    if (direction > 3)
        direction -= 4;
    core->slots[index].direction = direction;

    if (core->slots[index].ai_action_ticks > 1) {
        // Reuse the reset value when a chicken faces its target without attacking.
        core->slots[index].ai_action_ticks = direction = 0;
        if (IsChickenFestivalTargetInCone(core, core->slots[index].y_q8, core->slots[index].x_q8,
                                          core->slots[index].direction, core->slots[target].y_q8,
                                          core->slots[target].x_q8, 16, 0x2000)) {
            if (core->slots[index].affection > 239
                && ((static_cast<u32>(rand()) & 0xFFFF) >> 9) > 120) {
                if (index == 0) {
                    if (core->slots[0].state <= 1) {
                        core->slots[0].unk_30 = 0;
                        core->slots[0].unk_1C = 0;
                        core->slots[0].unk_2C[1] = 1;
                        core->slots[0].state = 5;
                        core->music_player_2.Start(AUDIO_SFX_CHICKEN_CLUCK);
                    }
                } else if (index == 1) {
                    if (core->slots[1].state <= 1) {
                        core->slots[1].unk_30 = 0;
                        core->slots[1].unk_1C = 0;
                        core->slots[1].unk_2C[1] = 1;
                        core->slots[1].state = 5;
                        core->music_player_2.Start(AUDIO_SFX_CHICKEN_CLUCK);
                    }
                }
            } else
                core->slots[index].state = direction;
        } else {
            i32 boundary;
            // Keep the boundary result available for the idle-state write.
            THUMB_REGISTER_SCOPE(1, boundary = core->slots[index].ring_boundary_result;);
            if (boundary == 0
                && (((static_cast<u32>(rand()) & 0xFFFF) >> 9) < core->slots[index].affection
                    || ((static_cast<u32>(rand()) & 0xFFFF) >> 9) <= 110))
                core->slots[index].state = boundary;
            else
                core->slots[index].state = 1;
        }
    }
    ++core->slots[index].ai_action_ticks;
    ++core->slots[index].ai_turn_ticks;
}

extern "C" void UpdateChickenFestivalIdleFacing(ChickenFestivalMinigameCore * core, u8 index)
{
    u8 target = index + 1;
    if (target > 1)
        target = 0;

    i32 direction = core->slots[index].direction;
    if (((static_cast<u32>(rand()) & 0xFFFF) >> 8) < core->slots[index].affection) {
        i32 choice = (static_cast<u32>(rand()) & 0xFFFF) >> 15;
        switch (core->GetRelativeTargetDirection(index, target)) {
        case 0:
            direction = core->slots[index].direction;
            break;
        case 4:
            if (choice <= 0)
                break;
        case 1:
            direction = core->slots[index].direction + 1;
            break;
        case 5:
            if (choice > 0) {
                direction = core->slots[index].direction + 1;
                break;
            }
        case 2:
            direction = core->slots[index].direction + 2;
            break;
        case 6:
            if (choice <= 0) {
                direction = core->slots[index].direction + 2;
                break;
            }
        case 3:
            direction = core->slots[index].direction + 3;
            break;
        case 7:
            if (choice > 0)
                direction = core->slots[index].direction + 3;
            break;
        }
    }

    if (direction > ChickenFestivalSlot::DIRECTION_UP)
        direction -= 4;
    core->slots[index].direction = direction;
    core->slots[index].state = 0;
}

void ChickenFestivalMinigameCore::SetSlotState2(u8 index)
{
    slots[index].state = 2;
    u32 choice = (static_cast<u32>(rand()) & 0xFFFF) >> 14;
    slots[index].direction = choice;
}

void ChickenFestivalMinigameCore::SetSlotState4(u8 index)
{
    slots[index].state = 4;
    u32 choice = (static_cast<u32>(rand()) & 0xFFFF) >> 14;
    slots[index].direction = choice;
}

u8 ChickenFestivalMinigameCore::GetRelativeTargetDirection(u8 origin, u8 target) const
{
    u8 relative = 0;
    i32 dy = slots[target].y_q8 - slots[origin].y_q8;
    i32 dx = slots[origin].x_q8 - slots[target].x_q8;
    if ((dy > 0 && dx > 0 && dx > dy)
        || (dy < 0 && dx > 0 && dx > -dy)
        || (dx > 0 && dy == 0))
        relative = 4 - slots[origin].direction;
    else if (dy > 0 && ((dx > 0 && dy > dx)
        || (dx < 0 && dy > -dx) || dx == 0))
        relative = 5 - slots[origin].direction;
    else if ((dy > 0 && dx < 0 && dy < -dx)
        || (dy < 0 && dx < 0 && dy > dx)
        || (dx < 0 && dy == 0))
        relative = 6 - slots[origin].direction;
    else if (dy < 0 && ((dx < 0 && dy < dx)
        || (dx > 0 && dy < -dx) || dx == 0))
        relative = 7 - slots[origin].direction;
    else if (dy > 0 && dx > 0 && dy == dx)
        relative = 12 - slots[origin].direction;
    else if (dy > 0 && dx < 0 && dy == -dx)
        relative = 13 - slots[origin].direction;
    else if (dy < 0 && dx < 0 && dy == dx)
        relative = 14 - slots[origin].direction;
    else if (dy < 0 && dx > 0 && dy == -dx)
        relative = 15 - slots[origin].direction;
    u8 cardinal = relative - 4;
    if (cardinal <= 7)
        relative = cardinal;
    else if (relative > 11)
        relative -= 8;
    return relative;
}
extern "C" void SelectChickenFestivalParticipantAction(ChickenFestivalSlot * slot)
{
    u32 percentage_range = 100;
    u32 roll = (percentage_range * (static_cast<u32>(rand()) & 0xFFFF)) >> 16;
    u8 affection = slot->affection;
    if (slot->affection <= 80) {
        if (slot->unk_2F) {
            if (roll < 30)
                slot->action_choice = 0;
            else if (roll < 45)
                slot->action_choice = 1;
            else if (roll < 60)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        } else {
            if (roll < 35)
                slot->action_choice = 0;
            else if (roll < 55)
                slot->action_choice = 1;
            else if (roll < 75)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        }
    } else if (static_cast<u8>(affection - 81) <= 159) {
        if (slot->unk_2F) {
            if (roll < 35)
                slot->action_choice = 0;
            else if (roll < 45)
                slot->action_choice = 1;
            else if (roll < 55)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        } else {
            if (roll < 40)
                slot->action_choice = 0;
            else if (roll < 55)
                slot->action_choice = 1;
            else if (roll < 70)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        }
    } else if (slot->affection > 240) {
        if (slot->unk_2F) {
            if (roll < 40)
                slot->action_choice = 0;
            else if (roll < 45)
                slot->action_choice = 1;
            else if (roll < 50)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        } else {
            if (roll < 45)
                slot->action_choice = 0;
            else if (roll < 55)
                slot->action_choice = 1;
            else if (roll < 65)
                slot->action_choice = 2;
            else
                slot->action_choice = 3;
        }
    }
}

void ChickenFestivalSlot::Move()
{
    if (direction == DIRECTION_LEFT)
        x_q8 -= movement_step;
    else if (direction == DIRECTION_DOWN)
        y_q8 += movement_step;
    else if (direction == DIRECTION_RIGHT)
        x_q8 += movement_step;
    else if (direction == DIRECTION_UP)
        y_q8 -= movement_step;
}

// Anonymous four-byte stubs reached from the minigame phase dispatch. The JP
// object keeps them as bare returns; the dispatch already holds the receiver
// in r0, so an unused parameter reproduces the same entry.
extern "C" void func_080BA1F4(void * self)
{
}

extern "C" void func_080BA1F8(void * self)
{
}

extern "C" void func_080BA1FC(void * self)
{
}

extern "C" void func_080BA200(void * self)
{
}

extern "C" void UpdateChickenFestivalState5Offset(ChickenFestivalSlot * slot)
{
    if (slot->unk_1C == 0 || slot->unk_1C == 1)
        slot->unk_2A = slot->x_q8;
    else if (slot->unk_1C == 2)
        slot->unk_2A = slot->x_q8;
    else if (slot->unk_1C == 9)
        slot->unk_2A = slot->x_q8 - 0x350;
    else if (slot->unk_1C == 19)
        slot->unk_2A = slot->x_q8 - 0x600;
    else if (slot->unk_1C == 29)
        slot->unk_2A = slot->x_q8 - 0x800;
    else if (slot->unk_1C == 39)
        slot->unk_2A = slot->x_q8 - 0x600;
    else if (slot->unk_1C == 49)
        slot->unk_2A = slot->x_q8 - 0x350;
    else if (slot->unk_1C == 57)
        slot->unk_2A = slot->x_q8;
    else if (slot->unk_1C > 57)
        slot->unk_2A = slot->x_q8;
}

extern "C" void func_080BA284(ChickenFestivalMinigameCore * self)
{
    for (i32 i = 0; i <= 1; i++)
    {
        if (self->slots[i].unk_2C[0] == 0)
            continue;

        self->round_sprite_frames[i] = 2;

        if (++self->slots[i].unk_26 > 0x3C)
        {
            self->round_sprite_frames[i] = 1;
            self->slots[i].unk_2C[0] = 0;
            self->slots[i].unk_26 = 0;
        }
    }
}

extern "C" i32 UpdateChickenFestivalDialogue(ChickenFestivalMinigameCore * core, i32 timer)
{
    i32 previous_state = core->ui_state.Get()->GetState();
    UiStateOwner * window = core->ui_state.Get();
    HardwareCoreState * hardware = GetHardwareCoreState(&core->state);
    HardwareSpriteBufferState * sprites = GetHardwareSpriteBuffer(&core->state);
    HardwareDisplayState * display = GetHardwareDisplayState(&core->state);
    HardwareLinkedList * commands = GetHardwareCommandList(&core->state);
    HardwareInterruptList * interrupts = GetHardwareInterruptList(&core->state);
    HardwareMusicPlayerSlot * music = &core->music_player_1;
    switch (window->Update(&hardware->input, sprites, display, commands, interrupts, music))
    {
    case 0:
        if (core->unk_B33[1])
            core->phase = 2;
        else
        {
            if (core->unk_B3B[1] == 3 && core->unk_B3B[0] <= 179)
                break;
            OpenUiWindow(core->ui_state.Get());
        }
        break;
    case 3:
        switch (previous_state)
        {
        default:
            CloseUiWindow(core->ui_state.Get());
            break;
        case 1:
            if (core->unk_B3B[1] == 4 && core->slots[0].ring_boundary_result > 0)
                core->ui_state.Get()->DisableResume();
            if (core->unk_B3B[1] == 5 && core->slots[0].ring_boundary_result == 0)
                core->ui_state.Get()->DisableResume();
            ShowChickenFestivalInstruction(core, core->unk_B3B[1]);
            break;
        case 4:
        case 5:
            ++core->unk_B3B[1];
            if (core->unk_B3B[1] == 6)
                SetUiWindowPromptChoices(core->ui_state.Get(),
                    gText_HarvestSpriteMiniGame_ChickenFestival_UnderstandQuestion,
                    gText_HarvestSpriteMiniGame_ChickenFestival_UnderstandYes,
#if defined(REGION_JP)
                    gText_HarvestSpriteMiniGame_ChickenFestival_ExplanationYes,
#else
                    gText_HarvestSpriteMiniGame_ChickenFestival_UnderstandAgain,
#endif
                    nullptr, nullptr, nullptr);
            break;
        case 6:
            switch (core->ui_state.Get()->GetChoiceResult())
            {
            case 1:
                switch (core->round_index)
                {
                case 0:
                    SetUiWindowText(core->ui_state.Get(),
#if defined(REGION_DE)
                        gText_HarvestSpriteMiniGame_ChickenFestival_RoundOneStart_2);
#else
                        gText_HarvestSpriteMiniGame_ChickenFestival_RoundOneStart);
#endif
                    break;
                case 1:
                    SetUiWindowText(core->ui_state.Get(),
#if defined(REGION_DE)
                        gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsStart_2);
#else
                        gText_HarvestSpriteMiniGame_ChickenFestival_SemiFinalsStart);
#endif
                    break;
                case 2:
                    SetUiWindowText(core->ui_state.Get(),
#if defined(REGION_DE)
                        gText_HarvestSpriteMiniGame_ChickenFestival_FinalsStart_2);
#else
                        gText_HarvestSpriteMiniGame_ChickenFestival_FinalsStart);
#endif
                    break;
                }
                core->ui_state.Get()->DisableResume();
                timer = 0;
                break;
            case 2:
                core->unk_B3B[1] = 1;
                core->unk_B33[0] = 1;
                break;
            }
            break;
        }
        // Continue the inter-round timing even when no instruction changed.
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
        if (timer <= 119)
            ++timer;
        if (timer == 120)
        {
            core->match_sprite_frame = 1;
            timer = 122;
            core->ui_state.Get()->EnableResume();
            SetUiWindowText(core->ui_state.Get(),
#if defined(REGION_DE)
                gText_HarvestSpriteMiniGame_ChickenFestival_Start_2);
#else
                gText_HarvestSpriteMiniGame_ChickenFestival_Start);
#endif
            core->ui_state.Get()->DisableResume();
        }
        if (static_cast<u32>(timer - 122) <= 89)
            ++timer;
        if (timer == 212)
        {
            core->match_sprite_frame = 0;
            timer = 121;
            core->ui_state.Get()->EnableResume();
            CloseUiWindow(core->ui_state.Get());
            core->unk_B33[0] = 0;
            core->unk_B33[1] = 1;
        }
        break;
    }
    UpdateChickenFestivalInstructionDemo(core);
    return timer;
}

void ShowChickenFestivalInstruction(ChickenFestivalMinigameCore * core, u32 instruction)
{
    switch (instruction) {
    case 1:
        SetUiWindowText(core->ui_state.value,
            gText_HarvestSpriteMiniGame_ChickenFestival_Introduction);
        break;
    case 2:
        SetUiWindowText(core->ui_state.value,
            gText_HarvestSpriteMiniGame_ChickenFestival_Rules);
        break;
    case 3:
        SetUiWindowText(core->ui_state.value,
            gText_HarvestSpriteMiniGame_ChickenFestival_Encouragement);
        break;
    case 4:
        SetUiWindowText(core->ui_state.value,
            gText_HarvestSpriteMiniGame_ChickenFestival_CautionAtRingEdge);
        break;
    case 5:
        SetUiWindowText(core->ui_state.value,
            gText_HarvestSpriteMiniGame_ChickenFestival_CautionLeavingRing);
        break;
    }
}


extern "C" void ToggleChickenFestivalPauseOnStart(ChickenFestivalMinigameCore * self)
{
    if ((GetHardwarePressedKeys(
            &self->state) & 8) == 0)
    {
        return;
    }

    self->music_player_4.Start(0xB8);

    if (self->paused != 0)
    {
        self->paused = 0;

        self->handles_7A4[0].value->SetScrollDelta(0x100);
        self->handles_7A4[1].value->SetScrollDelta(0x100);

        self->handles_87C[0].value->SetScrollDelta(0x100);
        self->handles_87C[1].value->SetScrollDelta(0x100);

        self->handles_91C[0].value->SetScrollDelta(0x100);
        self->handles_91C[1].value->SetScrollDelta(0x100);
    }
    else
    {
        self->handles_7A4[0].value->SetScrollDelta(0);
        self->handles_7A4[1].value->SetScrollDelta(0);

        self->handles_87C[0].value->SetScrollDelta(0);
        self->handles_87C[1].value->SetScrollDelta(0);

        self->handles_91C[0].value->SetScrollDelta(0);
        self->handles_91C[1].value->SetScrollDelta(0);

        self->paused = 1;
    }
}


extern "C" void UpdateChickenFestivalRoundInput(ChickenFestivalMinigameCore * self)
{
    u32 const keys = GetHardwareRepeatedKeys(&self->state);

    if (self->slots[0].unk_30 == 1 && (keys & 1) != 0)
    {
        self->slots[0].unk_2C[0] = 1;

        if (self->slots[0].state <= 1)
        {
            self->slots[0].unk_30 = 0;
            self->slots[0].unk_1C = 0;
            self->slots[0].unk_2C[1] = 1;
            self->slots[0].state = 5;

            self->music_player_2.Start(0xCC);
        }
    }

    if (self->slots[1].unk_30 == 1)
    {
        self->opponent_response_ticks++;

        if (self->opponent_response_ticks > self->opponent_response_interval - 1)
        {
            self->opponent_response_ticks = 0;

            UpdateChickenFestivalOpponentResponse(self);
        }
    }
}

extern "C" void CheckChickenFestivalRoundWinner(ChickenFestivalMinigameCore * self)
{
    if (self->slots[0].ring_boundary_result < 0)
    {
        if ((self->slots[0].x_q8 >> 8) <= 0x47)
        {
            self->slots[0].unk_29 = 2;
        }

        self->slots[0].x_q8 += 0x300;

        self->phase = 3;
        self->round_sprite_frames[0] = 0;
        self->round_sprite_frames[1] = 3;
        self->match_sprite_frame = 1;
    }
    else if (self->slots[1].ring_boundary_result < 0)
    {
        if ((self->slots[0].x_q8 >> 8) <= 0x47)
        {
            self->slots[1].unk_29 = 2;
        }

        self->slots[1].x_q8 += 0x300;

        self->phase = 3;
        self->round_sprite_frames[1] = 1;
        self->round_sprite_frames[0] = 3;
        self->match_sprite_frame = 1;
    }
}

enum {
    ArenaTilesPerDecoration = 15,
    ArenaSecondRow = 5 * ArenaTilesPerDecoration,
    ArenaMatchBanner = 7 * ArenaTilesPerDecoration,
};

extern "C" void DrawChickenFestivalCachedArenaSprites(ChickenFestivalMinigameCore * core,
                                                      u32 first_tile)
{
    DmaTransferDescriptor transfer;
    for (u32 i = 0; i < 5; ++i) {
        u32 tile = i * ArenaTilesPerDecoration + first_tile;
        core->parameters_7C8[i].Get()->tile_offset = tile;
    }

    u32 second = 0;
    u32 banner_tile = first_tile + ArenaMatchBanner;
    for (; second < 2; ++second) {
        u32 tile = second * ArenaTilesPerDecoration + first_tile + ArenaSecondRow;
        core->parameters_884[second].Get()->tile_offset = tile;
    }
    core->sprite_8CC_parameters.Get()->tile_offset = banner_tile;

    for (u32 i = 0; i < 5; ++i) {
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            // Form the group stride before adding the tile field, then release the scratch address.
            u32 stride = i * sizeof(core->groups_7DC[0]);
            uptr entry = stride + reinterpret_cast<uptr>(core);
            IndexedResourceTileUnit const * tiles =
                reinterpret_cast<IndexedResourceTileRange *>(
                    entry + offsetof(ChickenFestivalMinigameCore, groups_7DC[0].tiles))
                    ->data;
            entry = 0;
            u32 tile = i * ArenaTilesPerDecoration + first_tile;
            u32 bytes = core->groups_7DC[i].tiles.GetByteCount();
            TransferChickenGraphics(queue, transfer, tiles, tile, OBJ_VRAM0, bytes);
        }
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_7DC[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_7DC[i].sprites.Count(),
                                   core->parameters_7C8[i].Get());
    }

    for (u32 i = 0; i < 2; ++i) {
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * tiles = core->groups_88C[i].tiles.GetData();
            u32 bytes = core->groups_88C[i].tiles.GetByteCount();
            uptr destination = i * ArenaTilesPerDecoration + first_tile;
            destination = (destination + ArenaSecondRow) * TILE_SIZE_4BPP + OBJ_VRAM0;
            transfer.SetCopy(tiles, reinterpret_cast<void *>(destination), bytes);
            queue->Append<true>(transfer);
        }
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_88C[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_88C[i].sprites.Count(),
                                   core->parameters_884[i].Get());
    }

    TransferChickenGraphics(
        GetHardwareDmaQueue(&core->state), transfer, core->sprite_8CC_group.tiles.GetData(), first_tile,
        OBJ_VRAM0 + ArenaMatchBanner * TILE_SIZE_4BPP, core->sprite_8CC_group.tiles.GetByteCount());
    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
    HardwareSpriteOamRecord * sprites = core->sprite_8CC_group.sprites.Data();
    DrawIndexedResourceSprites(buffer, sprites, core->sprite_8CC_group.sprites.Count(),
                               core->sprite_8CC_parameters.Get());

    // Empty statements retain the spill order of the two sets of row indices in agbcp.
    asm(""); asm(""); asm(""); asm("");
    asm(""); asm(""); asm(""); asm("");
    asm(""); asm(""); asm(""); asm("");
}

// Prepare palette DMA separately so the descriptor address is recomputed at the call site.
static inline void SetChickenFestivalPaletteCopy(DmaTransferDescriptor * copy, void const * data,
                                                 void * destination, u32 size)
{
    copy->SetCopy(data, destination, size);
}

extern "C" void LoadChickenFestivalArenaSprites(ChickenFestivalMinigameCore * core, u32 first_tile)
{
    // Reuse the index across setup and uploads to preserve the original loop strides.
    i32 i;
    ChickenFestivalDecorationPosition positions[8];
    memcpy(positions, gChickenFestivalArenaDecorationPositions, sizeof(positions));

    for (i = 0; i < 5; ++i) {
        core->handles_7B4[i] = new IndexedResourceHandle(core->archive_77C.value, 0, 256);
        core->parameters_7C8[i] = new IndexedResourceSpriteParameters;
        IndexedResourceHandle * handle = core->handles_7B4[i].Get();
        ResolveIndexedResourceHandle(handle, core->GetSpriteAnimationIndex(0, i, 0));
        core->parameters_7C8[i].Get()->tile_offset = i * ArenaTilesPerDecoration + first_tile;
        core->parameters_7C8[i].Get()->palette_offset = core->palettes_73C[i].GetIndex();
        core->parameters_7C8[i].Get()->priority = 1;
        core->parameters_7C8[i].Get()->mosaic = 1;
        core->parameters_7C8[i].Get()->x = positions[i].x;
        core->parameters_7C8[i].Get()->y = positions[i].y;
    }

    for (i = 0; i < 2; ++i) {
        core->handles_87C[i] = new IndexedResourceHandle(core->archive_77C.value, 0, 256);
        core->parameters_884[i] = new IndexedResourceSpriteParameters;
        IndexedResourceHandle * handle = core->handles_87C[i].Get();
        ResolveIndexedResourceHandle(handle,
                                     core->GetSpriteAnimationIndex(1, i, core->round_sprite_frames[i]));
        core->parameters_884[i].Get()->tile_offset = first_tile + ArenaSecondRow + i * ArenaTilesPerDecoration;
        core->parameters_884[i].Get()->palette_offset = core->palettes_73C[i + 5].GetIndex();
        core->parameters_884[i].Get()->priority = 1;
        // Keep the priority and mosaic stores separate during loop optimization.
        asm("");
        core->parameters_884[i].Get()->mosaic = 1;
        core->parameters_884[i].Get()->x = positions[i + 5].x;
        core->parameters_884[i].Get()->y = positions[i + 5].y;
    }

    {
        core->sprite_8CC_handle = new IndexedResourceHandle(core->archive_77C.value, 0, 256);
        core->sprite_8CC_parameters = new IndexedResourceSpriteParameters;
        IndexedResourceHandle * handle = core->sprite_8CC_handle.Get();
        ResolveIndexedResourceHandle(handle,
                                     core->GetSpriteAnimationIndex(2, 0, core->match_sprite_frame));
        core->sprite_8CC_parameters.Get()->tile_offset = first_tile + ArenaMatchBanner;
        core->sprite_8CC_parameters.Get()->palette_offset = core->palettes_73C[7].GetIndex();
        core->sprite_8CC_parameters.Get()->priority = 1;
        core->sprite_8CC_parameters.Get()->mosaic = 1;
        core->sprite_8CC_parameters.Get()->x = positions[7].x;
        core->sprite_8CC_parameters.Get()->y = positions[7].y;
    }

    for (i = 0; i < 5; ++i) {
        core->groups_7DC[i] = core->handles_7B4[i].Get()->GetGroupData();
        DmaTransferDescriptor transfer;
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * tiles = core->groups_7DC[i].tiles.GetData();
            u32 bytes = core->groups_7DC[i].tiles.GetByteCount();
            HardwareDmaQueue * pending = queue;
            transfer.SetCopy(tiles, OBJ_VRAM_TILES[i * ArenaTilesPerDecoration + first_tile], bytes);
            DmaTransferDescriptor * element = &transfer;
            pending->Append<true>(*element);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            // Form the group stride before the palette offset and end the address lifetime here.
            u32 stride = i * sizeof(core->groups_7DC[0]);
            uptr entry = stride + reinterpret_cast<uptr>(core);
            IndexedResourcePaletteBank const * palette =
                reinterpret_cast<IndexedResourcePaletteRange *>(
                    entry + offsetof(ChickenFestivalMinigameCore, groups_7DC[0].palettes))
                    ->data;
            entry = 0;
            u32 bank = core->palettes_73C[i].GetIndex();
            u32 bytes = core->groups_7DC[i].palettes.GetByteCount();
            SetChickenFestivalPaletteCopy(&transfer, palette, OBJ_PLTT_BANKS[bank], bytes);
            DmaTransferDescriptor * element = &transfer;
            queue->Append<true>(*element);
        }
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_7DC[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_7DC[i].sprites.Count(),
                                   core->parameters_7C8[i].Get());
    }

    for (i = 0; i < 2; ++i) {
        core->groups_88C[i] = core->handles_87C[i].Get()->GetGroupData();
        DmaTransferDescriptor transfer;
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * tiles = core->groups_88C[i].tiles.GetData();
            u32 bytes = core->groups_88C[i].tiles.GetByteCount();
            HardwareDmaQueue * pending = queue;
            uptr destination = i * ArenaTilesPerDecoration + first_tile;
            destination = (destination + ArenaSecondRow) * TILE_SIZE_4BPP + OBJ_VRAM0;
            transfer.SetCopy(tiles, reinterpret_cast<void *>(destination), bytes);
            DmaTransferDescriptor * element = &transfer;
            pending->Append<true>(*element);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourcePaletteBank const * palette = core->groups_88C[i].palettes.GetData();
            u32 bank = core->palettes_73C[i + 5].GetIndex();
            u32 bytes = core->groups_88C[i].palettes.GetByteCount();
            SetChickenFestivalPaletteCopy(&transfer, palette, OBJ_PLTT_BANKS[bank], bytes);
            DmaTransferDescriptor * element = &transfer;
            queue->Append<true>(*element);
        }
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_88C[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_88C[i].sprites.Count(),
                                   core->parameters_884[i].Get());
    }

    {
        core->sprite_8CC_group = core->sprite_8CC_handle.Get()->GetGroupData();
        DmaTransferDescriptor transfer;
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * tiles = core->sprite_8CC_group.tiles.data;
            u32 bytes = core->sprite_8CC_group.tiles.GetByteCount();
            HardwareDmaQueue * pending = queue;
            transfer.SetCopy(tiles, OBJ_VRAM_TILES[first_tile + ArenaMatchBanner], bytes);
            DmaTransferDescriptor * element = &transfer;
            pending->Append<true>(*element);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourcePaletteBank const * palette = core->sprite_8CC_group.palettes.data;
            u32 bank = core->palettes_73C[7].GetIndex();
            u32 bytes = core->sprite_8CC_group.palettes.GetByteCount();
            HardwareDmaQueue * pending = queue;
            SetChickenFestivalPaletteCopy(&transfer, palette, OBJ_PLTT_BANKS[bank], bytes);
            DmaTransferDescriptor * element = &transfer;
            pending->Append<true>(*element);
        }
        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->sprite_8CC_group.sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->sprite_8CC_group.sprites.Count(),
                                   core->sprite_8CC_parameters.Get());
    }
}

u16 ChickenFestivalMinigameCore::GetSpriteAnimationIndex(i32 kind, u32 index, u32 frame) const
{
    u16 animation = 0;
    switch (kind) {
    case 0:
        animation = gUnk_080BB890FirstValues[index];
        break;
    case 1:
        if (index != 0)
            index += round_index;
        animation = gUnk_080BB890TableValues[index][frame];
        break;
    case 2:
        animation = gUnk_080BB890LastValues[frame];
        break;
    }
    return animation;
}

extern "C" void DrawChickenFestivalArenaSprites(ChickenFestivalMinigameCore * core, u32 first_tile)
{

    i32 i;
    // Both rows reuse the counter and each DMA upload retains its queue through setup.
    for (i = 0; i < 5; ++i) {
        if (UpdateIndexedResourceHandle(core->handles_7B4[i].Get()).flags.group_changed) {
            core->groups_7DC[i] = core->handles_7B4[i].Get()->GetGroupData();
            DmaTransferDescriptor transfer;
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                IndexedResourceTileUnit const * tiles = core->groups_7DC[i].tiles.GetData();
                u32 bytes = core->groups_7DC[i].tiles.GetByteCount();
                HardwareDmaQueue * pending = queue;
                // The zero term keeps the loop induction variable in tiles rather than VRAM addresses.
                transfer.SetCopy(
                    tiles,
                    OBJ_VRAM_TILES[i * ArenaTilesPerDecoration + first_tile + (static_cast<u16>(i) >> 16)],
                    bytes);
                pending->Append<true>(transfer);
            }
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                IndexedResourcePaletteBank const * palette = core->groups_7DC[i].palettes.GetData();
                u32 bank = core->palettes_73C[i].GetIndex();
                u32 bytes = core->groups_7DC[i].palettes.GetByteCount();
                TransferChickenGraphics(queue, transfer, palette, bank, OBJ_PLTT, bytes);
            }
        }

        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_7DC[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_7DC[i].sprites.Count(),
                                   core->parameters_7C8[i].Get());
    }

    for (i = 0; i < 2; ++i) {
        if (core->cached_round_sprite_frames[i] != core->round_sprite_frames[i]) {
            ResolveIndexedResourceHandle(
                core->handles_87C[i].Get(),
                core->GetSpriteAnimationIndex(1, i, core->round_sprite_frames[i]));
            core->cached_round_sprite_frames[i] = core->round_sprite_frames[i];
        }

        if (UpdateIndexedResourceHandle(core->handles_87C[i].Get()).flags.group_changed) {
            core->groups_88C[i] = core->handles_87C[i].Get()->GetGroupData();
            DmaTransferDescriptor transfer;
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                IndexedResourceTileUnit const * tiles = core->groups_88C[i].tiles.GetData();
                u32 bytes = core->groups_88C[i].tiles.GetByteCount();
                HardwareDmaQueue * pending = queue;
                // Scale the second row's index before forming the DMA destination.
                uptr destination = i * ArenaTilesPerDecoration + first_tile;
                destination = (destination + ArenaSecondRow) * TILE_SIZE_4BPP + OBJ_VRAM0;
                transfer.SetCopy(tiles, reinterpret_cast<void *>(destination), bytes);
                pending->Append<true>(transfer);
            }
            {
                HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
                IndexedResourcePaletteBank const * palette = core->groups_88C[i].palettes.GetData();
                u32 bank = core->palettes_73C[i + 5].GetIndex();
                u32 bytes = core->groups_88C[i].palettes.GetByteCount();
                TransferChickenGraphics(queue, transfer, palette, bank, OBJ_PLTT, bytes);
            }
        }

        HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
        HardwareSpriteOamRecord * sprites = core->groups_88C[i].sprites.Data();
        DrawIndexedResourceSprites(buffer, sprites, core->groups_88C[i].sprites.Count(),
                                   core->parameters_884[i].Get());
    }

    if (core->cached_match_sprite_frame != core->match_sprite_frame) {
        ResolveIndexedResourceHandle(core->sprite_8CC_handle.Get(),
                                     core->GetSpriteAnimationIndex(2, 0, core->match_sprite_frame));
        core->cached_match_sprite_frame = core->match_sprite_frame;
    }

    if (UpdateIndexedResourceHandle(core->sprite_8CC_handle.Get()).flags.group_changed) {
        core->sprite_8CC_group = core->sprite_8CC_handle.Get()->GetGroupData();
        DmaTransferDescriptor transfer;
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourceTileUnit const * tiles = core->sprite_8CC_group.tiles.data;
            u32 bytes = core->sprite_8CC_group.tiles.GetByteCount();
            HardwareDmaQueue * pending = queue;
            TransferChickenGraphics(pending, transfer, tiles, first_tile + ArenaMatchBanner, OBJ_VRAM0,
                                    bytes);
        }
        {
            HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
            IndexedResourcePaletteBank const * palette = core->sprite_8CC_group.palettes.data;
            u32 bank = core->palettes_73C[7].GetIndex();
            u32 bytes = core->sprite_8CC_group.palettes.GetByteCount();
            HardwareDmaQueue * pending = queue;
            TransferChickenGraphics(pending, transfer, palette, bank, OBJ_PLTT, bytes);
        }
    }

    HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
    HardwareSpriteOamRecord * sprites = core->sprite_8CC_group.sprites.Data();
    DrawIndexedResourceSprites(buffer, sprites, core->sprite_8CC_group.sprites.Count(),
                               core->sprite_8CC_parameters.Get());
}

extern "C" u8 * CopyChickenFestivalNamePart(ChickenFestivalMinigameCore * self, i32 pair_count,
    i32 pair_offset, u8 const * name)
{
    for (i32 i = 0; i < pair_count * 2; i++)
    {
        self->name_part[i] = name[pair_offset * 2 + i];
    }

    return self->name_part;
}

extern "C" void InitializeChickenFestivalRoundOverlaySprites(ChickenFestivalMinigameCore * core,
                                                             ObjPaletteCollectionEntry palette)
{
    ObjTileCollectionEntry participant_tiles;
    ObjTileCollectionEntry decoration_tiles;
    participant_tiles.Reset(2);
    decoration_tiles.Reset(3);

    ChickenFestivalDecorationPosition positions[8];
    memcpy(positions, gChickenFestivalResultDecorationPositions, sizeof(positions));

    core->handle_AA4 = new IndexedResourceHandle(core->archive_77C.value, 0, 256);
    core->handle_AC8 = new IndexedResourceHandle(core->archive_77C.value, 0, 256);
    ResolveIndexedResourceHandle(core->handle_AA4.Get(), 0x91A);
    ResolveIndexedResourceHandle(core->handle_AC8.Get(), 0x91B);

    core->group_AA8 = core->handle_AA4.Get()->GetGroupData();
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        void const * data = core->group_AA8.tiles.data;
        u32 index = participant_tiles.GetTileIndex();
        u32 bytes = core->group_AA8.tiles.GetByteCount();

        DmaTransferDescriptor transfer;
        TransferChickenGraphics(queue, transfer, data, index, OBJ_VRAM0, bytes);
    }
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        void const * data = core->group_AA8.palettes.data;
        u32 index = palette.GetIndex();
        u32 bytes = core->group_AA8.palettes.GetByteCount();

        // Retain the queue through descriptor setup in the last two transfers.
        HardwareDmaQueue * pending = queue;
        DmaTransferDescriptor transfer;
        TransferChickenGraphics(pending, transfer, data, index, OBJ_PLTT, bytes);
    }

    core->group_ACC = core->handle_AC8.Get()->GetGroupData();
    {
        HardwareDmaQueue * queue = GetHardwareDmaQueue(&core->state);
        void const * data = core->group_ACC.tiles.data;
        u32 index = decoration_tiles.GetTileIndex();
        u32 bytes = core->group_ACC.tiles.GetByteCount();

        HardwareDmaQueue * pending = queue;
        DmaTransferDescriptor transfer;
        TransferChickenGraphics(pending, transfer, data, index, OBJ_VRAM0, bytes);
    }

    // The first eight entries are fixed. Keep the participant cursor as an integer
    // until the last two entries reach the actual slots.
    u32 i = 0;
    ChickenFestivalSpriteParametersOwner * current = core->parameters_AEC;
    uptr position = reinterpret_cast<uptr>(&core->slots[0].y_q8) - 8 * sizeof(ChickenFestivalSlot);
    // Keep the coordinate cursor in a low register ahead of the owner offset.
    asm("" : "+l"(position));
    u32 offset = 0;
    for (; i < 10; ++i) {
        IndexedResourceSpriteParameters * parameters = new IndexedResourceSpriteParameters;
        *current = parameters;
        if (i < 8) {
            parameters->x = positions[i].x;
            parameters->y = positions[i].y;
            parameters->tile_offset = decoration_tiles.GetTileIndex();
            current->Get()->palette_offset = palette.GetIndex();
            current->Get()->priority = 2;
            HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
            HardwareSpriteOamRecord * sprites = core->group_ACC.sprites.Data();
            u32 count = 0;
            // Compute the owner stride before the member offset, independently of the write cursor.
            uptr base = offset + reinterpret_cast<uptr>(core);
            if (sprites != nullptr)
                count = core->group_ACC.sprites.Count();
            ChickenFestivalSpriteParametersOwner * owner =
                reinterpret_cast<ChickenFestivalSpriteParametersOwner *>(
                    base + offsetof(ChickenFestivalMinigameCore, parameters_AEC));
            DrawIndexedResourceSprites(buffer, sprites, count, owner->Get());
        } else {
            ChickenFestivalSlot const & slot = *reinterpret_cast<ChickenFestivalSlot const *>(
                position - offsetof(ChickenFestivalSlot, y_q8));
            parameters->x = slot.y_q8 >> 8;
            parameters->y = slot.x_q8 >> 8;
            parameters->tile_offset = participant_tiles.GetTileIndex();
            current->Get()->palette_offset = palette.GetIndex();
            current->Get()->x = slot.y_q8 >> 8;
            current->Get()->y = slot.x_q8 >> 8;
            current->Get()->priority = slot.unk_29;
            HardwareSpriteBufferState * buffer = GetHardwareSpriteBuffer(&core->state);
            HardwareSpriteOamRecord * sprites = core->group_AA8.sprites.Data();
            u32 count = 0;
            uptr base = offset + reinterpret_cast<uptr>(core);
            if (sprites != nullptr)
                count = core->group_AA8.sprites.Count();
            ChickenFestivalSpriteParametersOwner * owner =
                reinterpret_cast<ChickenFestivalSpriteParametersOwner *>(
                    base + offsetof(ChickenFestivalMinigameCore, parameters_AEC));
            DrawIndexedResourceSprites(buffer, sprites, count, owner->Get());
        }

        current->Get()->mosaic = 1;
        ++current;
        position += sizeof(ChickenFestivalSlot);
        offset += sizeof(*current);
    }
}

ChickenFestivalMinigameScene::ChickenFestivalMinigameScene(ChickenFestivalEntrant const & entrant)
    : core(new ChickenFestivalMinigameCore(entrant))
{
}

ChickenFestivalMinigameScene::~ChickenFestivalMinigameScene()
{
    delete core;
}

bool ChickenFestivalMinigameScene::HasWon() const
{
    return core->HasWon();
}

SceneTransitionOwner ChickenFestivalMinigameScene::Run()
{
    return core->Run();
}

#include FOMT_TEXT_INCLUDE(scene_chicken_festival_1.cc)

// The native Chicken Festival code selects a row with a twelve-byte stride,
// then adds one of these four byte offsets to the selected u16 value.  JP
// places the table at a two-byte (rather than four-byte) boundary.
u16 const gUnk_HarvestSpriteMiniGameChickenFestivalValues[4][6] ALIGN(2) = {
    { 0x071C, 0x0720, 0x0724, 0x0728, 0x072C, 0x0730 },
    { 0x06EA, 0x06EE, 0x06F2, 0x06F6, 0x06FA, 0x06FE },
    { 0x0703, 0x0707, 0x070B, 0x070F, 0x0713, 0x0717 },
    { 0x06D1, 0x06D5, 0x06D9, 0x06DD, 0x06E1, 0x06E5 },
};

u8 const gUnk_HarvestSpriteMiniGameChickenFestivalOffsets[4] = {
    1, 3, 0, 2,
};

#include FOMT_TEXT_INCLUDE(scene_chicken_festival_2.cc)

// These tables are read by the native Chicken Festival routines in this module.
// Their dimensions follow the actual indexed loads; gameplay meanings that
// remain unproven keep their gUnk names.
ChickenFestivalDecorationPosition const gChickenFestivalArenaDecorationPositions[8] = {
    {  75,  40 },
    { 200, 114 },
    { 205,  48 },
    {  90, 146 },
    {  36, 125 },
    { 120,  22 },
    { 120, 142 },
    {  58,  80 },
};

u16 const gUnk_080BB890FirstValues[5] ALIGN(2) = {
    0x09A1, 0x07B4, 0x08C2, 0x0230, 0x09F2,
};
u16 const gUnk_080BB890TableValues[4][4] ALIGN(2) = {
    { 0x0192, 0x01CA, 0x019A, 0x01C2 },
    { 0x0641, 0x063D, 0x0639, 0x0641 },
    { 0x064D, 0x0649, 0x0645, 0x064D },
    { 0x0635, 0x0631, 0x062D, 0x0635 },
};
u16 const gUnk_080BB890LastValues[3] ALIGN(2) = {
    0x0216, 0x0222, 0,
};

ChickenFestivalDecorationPosition const gChickenFestivalResultDecorationPositions[8] = {
    {  75,  40 },
    { 200, 114 },
    { 205,  48 },
    {  90, 146 },
    {  36, 125 },
    { 120,  22 },
    { 120, 142 },
    {  58,  80 },
};
