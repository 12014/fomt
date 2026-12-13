#ifndef FRISBEE_HH
#define FRISBEE_HH

#include "scene.hh"
#include "smart_ptr.hh"

struct GameStateSaveImage;

struct FrisbeeCore;

#pragma interface "frisbee.hh"
struct FrisbeeScene : AScene {
    FrisbeeScene(SceneTransitionOwner next, GameStateSaveImage * image, bool contest);
    virtual ~FrisbeeScene();
    virtual SceneTransitionOwner Run();
    SmartPtr<FrisbeeCore> core;
    SceneTransitionOwner continuation;

private:
    FrisbeeScene(FrisbeeScene const &);
    FrisbeeScene & operator=(FrisbeeScene const &);
};

#endif // FRISBEE_HH
