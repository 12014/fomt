#ifndef GAME_SCENE_RETURN_HH
#define GAME_SCENE_RETURN_HH

#include "game_scene.hh"

struct GameStateSaveImage;

#pragma interface "game_scene_return.hh"

struct ReturnToGameScene : SceneTransition {
    ReturnToGameScene(GameStateSaveImage * image, GameSceneResumeRequest value);
    ReturnToGameScene(GameStateSaveImage * image, GameSceneResumeRequest const * value);
    virtual SceneOwner CreateScene();

    GameStateSaveImage * save;
    GameSceneResumeRequest request;
};


#pragma interface "game_scene.hh"

inline ReturnToGameScene::ReturnToGameScene(GameStateSaveImage * image, GameSceneResumeRequest value)
    : save(image), request(value) {}

inline ReturnToGameScene::ReturnToGameScene(GameStateSaveImage * image, GameSceneResumeRequest const * value)
    : save(image), request(*value) {}

#endif // GAME_SCENE_RETURN_HH
