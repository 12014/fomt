#ifndef SCENE_CALENDAR_HH
#define SCENE_CALENDAR_HH

#include "scene.hh"

struct GameStateSaveImage;

struct CalendarSceneCore;

struct CalendarSceneCoreOwner {
    explicit CalendarSceneCoreOwner(CalendarSceneCore * input) : value(input) {}
    ~CalendarSceneCoreOwner();
    CalendarSceneCore * value;
};

#pragma interface "scene_calendar.hh"
struct CalendarScene : AScene {
    CalendarScene(SceneTransitionOwner next, GameStateSaveImage * image);
    virtual SceneTransitionOwner Run();

    CalendarSceneCoreOwner core;
    SceneTransitionOwner continuation;
};

#pragma interface "scene_calendar.hh"

// Retained calendar-theme trailer; no current direct reader is established.
extern char const gText_Calendar_FallbackNone[];

#endif // SCENE_CALENDAR_HH
