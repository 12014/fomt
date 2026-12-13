#ifndef STATUS_SCREEN_TRANSITIONS_HH
#define STATUS_SCREEN_TRANSITIONS_HH

#include "scene.hh"
#include "farm_map_screen.hh"
#include "records_screen.hh"
#include "farm_status_screen.hh"

struct GameStateSaveImage;

#pragma interface "status_screen_transitions.hh"

// The three factories and their tables occupy consecutive native ranges.
// Construction definitions stay with callers; tables follow reverse declaration order.
struct FarmStatusScreenTransition : SceneTransition
{
    inline FarmStatusScreenTransition(SceneTransitionOwner next, GameStateSaveImage * image, u8 argument);
    virtual SceneOwner CreateScene()
    {
        return SceneOwner(new FarmStatusScreenScene(continuation, save, unk_0C));
    }
    SceneTransitionOwner continuation;
    GameStateSaveImage * save;
    u8 unk_0C;
};

struct RecordsScreenTransition : SceneTransition
{
    inline RecordsScreenTransition(SceneTransitionOwner next, GameStateSaveImage * image);
    virtual SceneOwner CreateScene()
    {
        return SceneOwner(new RecordsScreenScene(SceneTransitionOwner(continuation.release()), save));
    }
    SceneTransitionOwner continuation;
    GameStateSaveImage * save;
};

struct FarmMapScreenTransition : SceneTransition
{
    inline FarmMapScreenTransition(GameStateSaveImage * image, SceneTransitionOwner next);
    virtual SceneOwner CreateScene()
    {
        return SceneOwner(new FarmMapScreenScene(save, SceneTransitionOwner(continuation.release())));
    }
    GameStateSaveImage * save;
    SceneTransitionOwner continuation;
};

#endif // STATUS_SCREEN_TRANSITIONS_HH
