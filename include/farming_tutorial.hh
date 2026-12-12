#ifndef FARMING_TUTORIAL_HH
#define FARMING_TUTORIAL_HH
#include "farming_tutorial_scene_base.hh"

#include "hardware_context.hh"
#include "script_engine.hh"
#include "game_scene.hh"
#include "game_scene_state.hh"
#include "farming_tutorial_world.hh"
#include "farming_tutorial_script.hh"

#pragma interface "farming_tutorial.hh"

struct FarmingTutorialScene : FarmingTutorialSceneBase, HardwareContext, AScriptEngine {
    FarmingTutorialScene(SceneTransitionOwner next, MaryFarmingTutorialKind value);
    virtual ~FarmingTutorialScene();
    virtual SceneTransitionOwner Run();
    // The member ABI receives the complete scene. Its native virtual entry
    // in farming_tutorial.cc includes the AScriptEngine subobject adjustment.
    virtual int OnCall(int id);
    void Push(i32 value);

    SceneTransitionOwner continuation;
    // Run indexes gFarmingTutorialScriptIds before the Mary script table.
    MaryFarmingTutorialKind kind;
    // Run initializes this state before it is consumed.
    u32 script_state;
    FarmingTutorialWorldOwner game_object;
    GameSceneTalkWindowOwner talk_window;
    GameSceneBlendOwner screen_blend;
    HardwareMusicPlayerSlot music_player_0;
    HardwareMusicPlayerSlot music_player_1;
    HardwareMusicPlayerSlot music_player_2;
    HardwareMusicPlayerSlot music_player_3;
    HardwareMusicPlayerSlot music_player_4;
    GameSceneSongPlayerPool song_players;
    u16 wait_frames;
    AActorEntity * waiting_entity;
    u8 world_hidden;
    u8 fade_to_black;
};

#endif
