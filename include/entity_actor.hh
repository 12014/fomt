#ifndef ENTITY_ACTOR_HH
#define ENTITY_ACTOR_HH

#include "prelude.h"

#include "entity.hh"
#include "scene_sprite_indexed.hh"
#include "actor_movement.hh"

// One axis command at a time. Only speed is initialized by the native constructor.
struct ActorAxisMotion
{
    ActorAxisMotion();

    u32 speed_q16;
    i16 target_pixel;
    u8 axis; // Zero selects X; every nonzero value selects Y.
};


// Mode 1 clears at a wrap; mode 2 survives that automatic clear.
enum EntitySpriteEffectMode {
    ENTITY_SPRITE_EFFECT_NONE = 0,
    ENTITY_SPRITE_EFFECT_UNTIL_WRAP = 1,
    ENTITY_SPRITE_EFFECT_PERSISTENT = 2,
};

enum ActorSpritePriorityMode {
    ACTOR_SPRITE_PRIORITY_UNIFORM,
    ACTOR_SPRITE_PRIORITY_FARM_INNER,
    ACTOR_SPRITE_PRIORITY_FARM_OUTER,
};

struct AActorEntity;

// Two independently allocated OBJ resources: the actor animation and
// its attached effect. Updates and drawing use their borrowed resource
// groups; construction and cleanup follow the observed member lifetimes.
#pragma interface "entity_actor_lifetimes.hh"
struct EntitySpriteController : EntityVisualController {
    EntitySpriteController(AActorEntity * entity, u32 size_shift, u32 palette_kind,
        u32 aux_render_profile, u32 effect_offset_kind, u32 priority_mode, bool sprite_unknown_3D);
    EntitySpriteController(AActorEntity * entity, u32 size_shift, i32 const * palette_kinds,
        u32 palette_count, u32 aux_render_profile, u32 effect_offset_kind, u32 priority_mode,
        bool sprite_unknown_3D);

    virtual void Update();
    virtual void Draw(EntityDrawContext const & context);

    GameSceneIndexedSprite sprite;
    GameSceneIndexedSprite effect;
    u8 aux_render_profile;
    i8 aux_sprite_y_offset;
    u8 effect_mode : 2;
    u8 effect_offset_kind : 6;
    u8 priority_mode;

    void SetAnimation(u32 index);
    void SetEffectOffsetKind(u32 value);
    void StartEffect(u32 index, bool persistent);
    void StopEffect();
    // Canonical values are MaryEntityAuxRenderProfile. Native callers
    // store the low byte without validation.
    void SetAuxRenderProfile(u32 profile);
    void SetAuxSpriteYOffset(u32 value);
    void SetPriorityMode(u32 value);
    // Update sets this byte when the primary resource group changes.
    u8 GetFrameChangeFlag() const;
    bool IsAnimationPlaying() const;
    // Requires the same valid resolved range as the handle predictor.
    bool WouldAnimationWrap() const;
};

struct AActorEntity : public AEntity
{
    AActorEntity(GameObjectBase * game_object, ActorLocation const & location, u32 priority, u32 anim_id);
    virtual ~AActorEntity() {}

    virtual Box GetBox() const;
    // Tick the countdown, then update the owned visual controller.
    virtual void Update(EntityUpdateContext const & context);
    virtual void UpdateWhileSuspended(EntityUpdateContext const & context);

    /* vt+34 */ virtual u32 vfunc_34();
    /* vt+38 */ virtual void SetEventScript(MaryScriptId script_id);

    bool IsOnCurrentMap() const;
    void SetMovementSpeed(i32 speed_q16);
    bool IsAnimationComplete() const;
    void ApplyMovement(ActorMovementBounds * bounds);

    void SetLocation(ActorLocation const & location);
    ActorLocation GetLocation() const;
    void SetAnimFacing(u32 facing);
    void SetAnim(u32 anim);
    // Resource index combines the base animation and raw facing byte.
    u32 GetAnimationIndex() const;
    u16 GetAnimationCountdown() const;
    bool IsAnimationCountdownZero() const;
    void SetAnimIfChanged(u32 animation);
    u16 GetAnim() const;
    void RefreshSprite(u32 sprite_anim);
    // Apply ordinary velocity with map-boundary and terrain checks.
    void ApplyWorldMovement();

    void SetFacingIfChanged(u32 facing);
    u32 GetFacing() const;
    i32 GetYSortKey() const;
    void SetObjPriority(u32 priority);
    u32 GetObjPriority() const;
    void SetYSpeedQ16(i32 speed_q16);
    i32 GetYSpeedQ16() const;
    void SetXSpeedQ16(i32 speed_q16);
    i32 GetXSpeedQ16() const;

    /* +18 */ u32 x_speed_q16;
    /* +1C */ u32 y_speed_q16;
    /* +20 */ u8 facing;
    /* +21 */ u8 obj_priority; // Low two bits select the default OBJ priority.
    /* +22 */ u16 anim_id;
    /* +24 */ u16 animation_countdown; // Remaining animation-entry metric sum.
    /* +26 */ u16 animation_reload; // Reload value, truncated to the native halfword.
    /* +28 */ ActorAxisMotion motion;
};


// Fixed native preset: size shift 6, palette kind 0x20, default auxiliary
// rendering. No new members or alternate virtual operations.
struct DefaultEntitySpriteController : EntitySpriteController {
    DefaultEntitySpriteController(AActorEntity * entity);
};

struct GameSceneControllerActorRecord;

struct ScriptVisualEffectActor : AActorEntity {
    ScriptVisualEffectActor(GameObject * world, GameSceneControllerActorRecord * record);
    virtual ~ScriptVisualEffectActor();
    virtual Box GetBox() const;
    virtual EntityVisualController * CreateVisualController();
    virtual u32 vfunc_34(); // Return the script ID from the borrowed record.
    virtual void SetEventScript(MaryScriptId script_id);

    // Destruction writes the current location and base animation back here.
    GameSceneControllerActorRecord * record;
};


EXTERN_C

// Sum the resolved animation's unscaled entry metrics; a null range is empty.
u32 GetActorAnimationDuration(IndexedResourceProvider * resource, u32 index);
u32 GetActorSpritePriorityMode(u32 map, u32 x, i32 y);
// Native movement commands replace the previous command on their axis.
void StartActorXMotion(AActorEntity & self, u32 target, i32 speed_q16);
void StartActorYMotion(AActorEntity & self, u32 target, i32 speed_q16);
// The command is complete exactly when its speed is zero.
bool IsActorAxisMotionComplete(AActorEntity & self);
void StartActorSpriteEffect(AActorEntity & self, u32 effect, bool persistent);
void StopActorSpriteEffect(AActorEntity & self);
void SetActorAuxRenderProfile(AActorEntity & self, u32 profile);
void SetActorEffectOffsetKind(AActorEntity & self, u32 value);
EXTERN_C_END

// The native entry points operate directly on these actor fields. Definitions
// are reversed so the compiler's ordinary inline tail follows the ROM order.
#pragma interface "entity_actor.hh"

inline i32 AActorEntity::GetXSpeedQ16() const { return x_speed_q16; }
inline void AActorEntity::SetXSpeedQ16(i32 speed_q16) { x_speed_q16 = speed_q16; }
inline i32 AActorEntity::GetYSpeedQ16() const { return y_speed_q16; }
inline void AActorEntity::SetYSpeedQ16(i32 speed_q16) { y_speed_q16 = speed_q16; }
inline u32 AActorEntity::GetObjPriority() const { return obj_priority; }
inline void AActorEntity::SetObjPriority(u32 priority) { obj_priority = priority; }
inline i32 AActorEntity::GetYSortKey() const { return 0x8000 - (y_q16 >> 16); }
inline u32 AActorEntity::GetFacing() const { return facing; }
inline void AActorEntity::SetFacingIfChanged(u32 new_facing)
{
    if (facing != new_facing)
        SetAnimFacing(new_facing);
}

inline u32 AActorEntity::GetAnimationIndex() const
{
    return anim_id + facing;
}

inline u16 AActorEntity::GetAnim() const
{
    return anim_id;
}

inline void AActorEntity::SetAnimIfChanged(u32 animation)
{
    if (anim_id != animation)
        SetAnim(animation);
}

// Base actors deliberately ignore script assignment; concrete actors override it.
inline void AActorEntity::SetEventScript(MaryScriptId script_id)
{
}

inline bool AActorEntity::IsAnimationCountdownZero() const
{
    bool zero = false;
    if (animation_countdown == 0)
        zero = true;
    return zero;
}

static inline void StartEntitySpriteEffect(EntitySpriteController * controller,
    u32 index, EntitySpriteEffectMode mode)
{
    controller->effect.SetAnimation(index);
    controller->effect_mode = mode;
}

#include "entity_actor_lifetimes.hh"

struct EntitySpriteEffectOffset
{
    i16 x;
    i16 y;
};

extern "C" EntitySpriteEffectOffset const gEntitySpriteEffectOffsets[][4];


extern "C" char const gCppRuntimeError_EntityUiBeforeOffsets[];

#endif // ENTITY_ACTOR_HH
