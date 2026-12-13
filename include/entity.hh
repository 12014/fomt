#ifndef ENTITY_HH
#define ENTITY_HH

#include "prelude.h"

#include "actor.hh" // TODO: move Location
#include "smart_ptr.hh"
#include "unknown_types.hh"
#include "scene_sprite.hh"

// The scene supplies the input object; the world adds a zero-or-one minute tick.
// Native world/entity callers copy this pointer word and read the flag at +4.
struct HardwareInputState;
struct EntityUpdateContext {
    HardwareInputState * input;
    bool minute_advanced;

    EntityUpdateContext(HardwareInputState * state, bool advanced)
        : input(state), minute_advanced(advanced) {}
};


// The world supplies shared queues/buffer and two signed camera pixels.
struct HardwareDmaQueue;
struct HardwareDisplayState;
struct WorldSpriteDrawBuffer;
struct EntityDrawContext {
    void Set(HardwareDmaQueue * queue, HardwareDisplayState * display,
        WorldSpriteDrawBuffer * buffer, i32 camera_x, i32 camera_y)
    {
        this->queue = queue;
        this->display = display;
        this->buffer = buffer;
        this->camera_x = camera_x;
        this->camera_y = camera_y;
    }

    HardwareDmaQueue * queue;
    HardwareDisplayState * display;
    WorldSpriteDrawBuffer * buffer;
    i16 camera_x;
    i16 camera_y;
};

struct AEntity;

#include "entity_visual_controller.hh"

struct AEntity
{
    AEntity(GameObjectBase * game_object, Location const & location);

    /* vt+08 */ virtual ~AEntity() {}
    /* vt+0C */ virtual Box GetBox() const;
    /* vt+10 */ virtual void vfunc_10();
    /* vt+14 */ virtual void vfunc_14();
    /* vt+18 */ virtual void Update(EntityUpdateContext const & context);
    /* vt+1C */ virtual void Draw(EntityDrawContext const & context);
    /* vt+20 */ virtual void SuspendNormalUpdates();
    /* vt+24 */ virtual void ResumeNormalUpdates();
    /* vt+28 */ virtual bool IsNormalUpdateSuspended() const;
    /* vt+2C */ virtual void UpdateWhileSuspended(EntityUpdateContext const & context);
    /* vt+30 */ virtual EntityVisualController * CreateVisualController() = 0;

    void SetLocation(u32 map, i32 x, i32 y);
    Location GetLocation() const;
    void SetMap(u32 map);

    i32 GetQ16X() const { return x_q16; }
    void SetQ16X(i32 x_q16) { this->x_q16 = x_q16; }
    i32 GetQ16Y() const { return y_q16; }
    void SetQ16Y(i32 y_q16) { this->y_q16 = y_q16; }
    void SetLocation(Location const & location) { SetLocation(location.map, location.x, location.y); }
    u32 GetMap() const { return location_map; }
    void PutOutOfTown() { SetMap(MAP_NONE); }
    GameObjectBase * GetGameObject() const { return game_object; }

    /* +00 */ GameObjectBase * game_object;
    /* +04 */ u16 location_map;
    /* +06 */ bool normal_update_suspended;
    /* +08 */ i32 x_q16;
    /* +0C */ i32 y_q16;
    /* +10 */ SmartPtr<EntityVisualController> unk_10;
    /* +14 */ // vtable
};

static inline i32 SquaredPixelDistance(AEntity const & entity, i32 x, i32 y)
{
    i32 dx = (entity.GetQ16X() >> 16) - x;
    i32 dy = (entity.GetQ16Y() >> 16) - y;
    return dx * dx + dy * dy;
}

// Persistent actors can use the additional world operations.
static inline GameObject * GetGameWorld(AEntity const & entity)
{
    return static_cast<GameObject *>(entity.GetGameObject());
}

#endif // ENTITY_HH
