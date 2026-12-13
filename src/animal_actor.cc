#include "animal_actor.hh"
#include <stdlib.h>
#include "player_actor.hh"
#include "world_prop_entities.hh"
#include "dog.hh"
#include "cow.hh"
#include "sheep.hh"
#include "chicken.hh"
#include "game_world.hh"
#include "game_scene.hh"
#include "game_scene_actions.hh"
#include "random.hh"

extern "C" u32 CalculateAnimalResponseRadius(u32 value)
{
    return 48 + value * value * 432 / 62500;
}

static inline i32 AnimalActorDistance(i32 a, i32 b)
{
    return abs(a - b);
}

static inline u32 SelectAnimalBehaviorDuration(ActorBehaviorTiming const & timing, u32 frames_per_unit)
{
    return timing.base_duration * frames_per_unit + RandomBelow(timing.random_duration * frames_per_unit);
}

static inline u32 GetBarnAnimalBehavior(BarnAnimal const & animal)
{
    switch (static_cast<i32>(animal.state)) {
    default:
        return 0;
    case BarnAnimal::STATE_MOVEMENT:
        return animal.movement.behavior;
    case BarnAnimal::STATE_REACTION:
        return animal.reaction.bits.retreat_frames ? 6 : 1;
    case BarnAnimal::STATE_APPROACH:
    case BarnAnimal::STATE_PUSHED:
        return 1;
    }
}

AnimalActor::AnimalActor(GameObject * game_object, ActorLocation const & location, u32 animation)
    : AActorEntity(game_object, location, 2, animation), sound_requested(false)
{
}

bool AActorEntity::IsOnCurrentMap() const
{
    return game_object->vfunc_14() == location_map;
}

void AActorEntity::SetMovementSpeed(i32 speed_q16)
{
    i32 x_speed = 0;
    i32 y_speed = 0;
    if (speed_q16 != 0) {
        fu8 direction = facing;
        switch (direction) {
        case FACING_DOWN: y_speed = speed_q16; break;
        case FACING_UP: y_speed = -speed_q16; break;
        case FACING_LEFT: x_speed = -speed_q16; break;
        case FACING_RIGHT: x_speed = speed_q16; break;
        }
    }
    x_speed_q16 = x_speed;
    y_speed_q16 = y_speed;
}

void AnimalActor::RequestSound(u32 song_id)
{
    if (sound_requested || !IsOnCurrentMap())
        return;
    GameSceneSongPlayerPool & pool =
        static_cast<GameSceneWorld *>(game_object)->GetSongPlayerPool();
    FindActorSoundPlayer(pool)->Start(song_id);
    sound_requested = true;
}

bool AActorEntity::IsAnimationComplete() const
{
    EntitySpriteController * sprite = static_cast<EntitySpriteController *>(unk_10.Get());
    if (sprite != 0) {
        bool complete = false;
        IndexedResourceHandle const * animation = &sprite->sprite.handle;
        u32 active = 0;
        if (animation->metric_scaled != 0)
            active = animation->scroll_delta != 0;
        if (active == 0 || WouldIndexedResourceHandleWrap(animation))
            complete = true;
        return complete;
    }
    return true;
}

void AActorEntity::ApplyMovement(ActorMovementBounds * bounds)
{
    i32 old_x_q16 = x_q16;
    i32 old_y_q16 = y_q16;
    i32 next_x_q16 = old_x_q16 + x_speed_q16;
    i32 next_y_q16 = old_y_q16 + y_speed_q16;
    if (bounds != 0) {
        ActorMovementBounds & limits = *bounds;
        i32 old_x = old_x_q16 >> 16;
        i32 old_y = old_y_q16 >> 16;
        i32 dy = (next_y_q16 >> 16) - old_y;
        i32 dx = (next_x_q16 >> 16) - old_x;
        if (dy > 0 && dy > limits.GetDown())
            next_y_q16 = (old_y + limits.GetDown()) << 16;
        if (dy < 0 && dy < limits.GetUp())
            next_y_q16 = (old_y + limits.GetUp()) << 16;
        if (dx < 0 && dx < limits.GetLeft())
            next_x_q16 = (old_x + limits.GetLeft()) << 16;
        if (dx > 0 && dx > limits.GetRight())
            next_x_q16 = (old_x + limits.GetRight()) << 16;
    }
    x_q16 = next_x_q16;
    y_q16 = next_y_q16;
}

Box AnimalActor::GetBox() const
{
    return Box(-7, -9, 7, 5, x_q16 >> 16, y_q16 >> 16);
}

// Trivial virtual stubs. Both regions keep them as one-instruction entries; the
// shared base class reports "no" for every capability and does nothing on the
// behaviour hooks, so the C++ forms reproduce those bytes exactly in all regions.
void AnimalActor::RespondToBell(Location const & origin)
{
}

void AnimalActor::vfunc_40()
{
}

bool AnimalActor::CanBeHit() const
{
    return false;
}

bool AnimalActor::CanReceiveCowMiraclePotion() const
{
    return false;
}

bool AnimalActor::CanReceiveSheepMiraclePotion() const
{
    return false;
}

bool AnimalActor::CanBeBrushed() const
{
    return false;
}

bool AnimalActor::CanBeMilked() const
{
    return false;
}

bool AnimalActor::CanBeSheared() const
{
    return false;
}

bool AnimalActor::IsSick() const
{
    return false;
}

bool AnimalActor::CanBeAttackedByWildDog() const
{
    return false;
}

void AnimalActor::ReactToToolHit()
{
}

void AnimalActor::StartCowPregnancy()
{
}

void AnimalActor::StartSheepPregnancy()
{
}

void AnimalActor::Brush()
{
}

Livestock::ProductRank AnimalActor::Milk()
{
    return (Livestock::ProductRank)5;
}

Livestock::ProductRank AnimalActor::Shear()
{
    return (Livestock::ProductRank)5;
}

void AnimalActor::CureSickness()
{
}

void AnimalActor::ReactToDogAttack()
{
}

void AnimalActor::RespondToPush(u32 facing, u32 frames)
{
}

static inline void UpdateAnimalActorVisual(AnimalActor & actor)
{
    actor.sound_requested = false;
    if (actor.animation_countdown != 0)
        --actor.animation_countdown;
    else
        actor.animation_countdown = actor.animation_reload;
    EntityVisualController * visual = actor.unk_10.Get();
    if (visual != nullptr)
        visual->Update();
}

DogActor::DogActor(GameObject * world, Dog * saved, Location * ball_location)
    : AnimalActor(world, saved->GetLocation(), ANIMATION_ID_0832),
      dog(saved), ball_location(ball_location), jump_in_progress(false)
{
    if (saved->state == Dog::STATE_RETURN_BALL) {
        DogBallEntity * ball = static_cast<DogBallEntity *>(world->GetEntity(ENTITY_BALL));
        if (ball != 0) {
            if (ball->GetMap() == GetMap())
                ball->SetCarriedPosition(GetQ16X(), GetQ16Y(), GetAnim(), facing);
            else
                PauseMovement(0);
        }
    }
    SetBehavior(GetBehavior(), facing);
}

DogActor::~DogActor()
{
    if (jump_in_progress) {
        x_q16 = jump_target_x * 65536;
        y_q16 = jump_target_y * 65536;
    }
    dog->SetLocation(GetLocation());
}

void DogActor::PauseMovement(u32 frames)
{
    if (dog->state == Dog::STATE_RETURN_BALL)
        DropBall();
    DogMovementState command;
    command.frames_remaining = frames;
    command.behavior = 0;
    dog->SetMovementState(&command);
    SetBehavior(0, facing);
}

bool IsDogActorCarryingBall(DogActor const * actor)
{
    return actor->dog->state == Dog::STATE_RETURN_BALL;
}

void DogActor::Update(EntityUpdateContext const & context)
{
    UpdateBehavior();
    UpdateAnimalActorVisual(*this);
}

void DogActor::UpdateWhileSuspended(EntityUpdateContext const & context)
{
    if (IsActorAxisMotionComplete(*this))
        UpdateBehavior();
    AActorEntity::UpdateWhileSuspended(context);
}

static inline bool IsOutdoorAnimalMap(i32 map)
{
    return map < MAP_HORSE_STABLE;
}

void DogActor::UpdateBehavior()
{
    GameObject & world = *GetGameWorld(*this);
    Dog * saved = dog;
    Dog::GrowthStage growth = saved->GetGrowthStage();
    u32 map = GetMap();
    MapTerrainView terrain = world.GetMapTerrain(map);
    Box box = GetBox();
    bool can_jump = IsOutdoorAnimalMap(map) && growth == Dog::STAGE_1;
    i32 x_probe = can_jump ? box.x2 - box.x1 + 16 : 0;
    i32 y_probe = can_jump ? box.y2 - box.y1 + 16 : 0;
    ActorMovementBounds bounds(terrain, box, 32, x_probe, y_probe);
    AEntity * player = world.GetEntity(ENTITY_PLAYER);
    AEntity * basket = world.GetEntity(ENTITY_BASKET);
    DogBallEntity * ball = nullptr;
    if (jump_in_progress && IsAnimationCountdownZero()) {
        jump_in_progress = false;
        x_q16 = jump_target_x * 65536;
        y_q16 = jump_target_y * 65536;
        box = GetBox();
        i32 landing_x_probe = box.x2 - box.x1 + 16;
        i32 landing_y_probe = box.y2 - box.y1 + 16;
        bounds = ActorMovementBounds(terrain, box, 32, landing_x_probe, landing_y_probe);
        if (player != nullptr && player->GetMap() == map)
            bounds.ClipAgainstBox(player->GetBox(), 1);
        if (basket != nullptr && basket->GetMap() == map)
            bounds.ClipAgainstBox(basket->GetBox(), 0);
        SetBehavior(GetBehavior(), facing);
        if (saved->state == Dog::STATE_RETURN_BALL) {
            if (ball != nullptr || (ball = static_cast<DogBallEntity *>(world.GetEntity(ENTITY_BALL))) != nullptr) {
                if (ball->GetMap() == map)
                    ball->UpdateCarriedAnimation(anim_id, facing);
            }
        }
    } else {
        if (player != nullptr && player->GetMap() == map)
            bounds.ClipAgainstBox(player->GetBox(), 1);
        if (basket != nullptr && basket->GetMap() == map)
            bounds.ClipAgainstBox(basket->GetBox(), 0);
        if (!jump_in_progress && growth == Dog::STAGE_1) {
            i32 x = GetQ16X() >> 16;
            i32 y = GetQ16Y() >> 16;
            i32 dx = x_speed_q16;
            i32 dy = y_speed_q16;
            i32 next_x = x;
            i32 next_y = y;
            if (dy > 0 && bounds.GetDown() == 0 && bounds.GetDownProbeFlag())
                next_y += y_probe;
            if (dy < 0 && bounds.GetUp() == 0 && bounds.GetUpProbeFlag())
                next_y -= y_probe;
            if (dx < 0 && bounds.GetLeft() == 0 && bounds.GetLeftProbeFlag())
                next_x -= x_probe;
            if (dx > 0 && bounds.GetRight() == 0 && bounds.GetRightProbeFlag())
                next_x += x_probe;
            if (next_x != x || next_y != y) {
                jump_target_x = next_x;
                jump_target_y = next_y;
                jump_in_progress = true;
                SetBehavior(12, facing);
                if (saved->state == Dog::STATE_RETURN_BALL) {
                    if (ball != nullptr || (ball = static_cast<DogBallEntity *>(world.GetEntity(ENTITY_BALL))) != nullptr) {
                        if (ball->GetMap() == map)
                            ball->UpdateCarriedAnimation(anim_id, facing);
                    }
                }
            }
        }
        switch (saved->state) {
        case Dog::STATE_MOVEMENT: {
            DogMovementState & movement = saved->state_data.movement;
            u32 remaining = movement.frames_remaining;
            if (remaining != 0) {
                i32 dx = x_speed_q16;
                i32 dy = y_speed_q16;
                bool blocked = (dx < 0 && bounds.GetLeft() > -16)
                    || (dx > 0 && bounds.GetRight() < 16)
                    || (dy < 0 && bounds.GetUp() > -16)
                    || (dy > 0 && bounds.GetDown() < 16);
                if (blocked)
                    remaining = 0;
                else
                    --remaining;
            } else if (!jump_in_progress && IsAnimationComplete()) {
                AnimalActor * visitor;
                if (saved->GetGrowthStage() == Dog::STAGE_1
                    && (visitor = static_cast<AnimalActor *>(world.GetEntity(ENTITY_FRISBEE))) != nullptr
                    && visitor->GetMap() == map) {
                    RequestSound(AUDIO_SFX_DOG_BARK);
                    DogAttackState command;
                    command.retarget_frames = 0;
                    command.attack_animation_active = 0;
                    saved->SetAttackState(&command);
                    SetBehavior(GetBehavior(), facing);
                    break;
                }
                u32 hour = world.GetClock()->calendar.time.clock_hour;
                u32 night = hour - 6 > 14;
                u32 stage = saved->GetGrowthStage();
                ActorBehaviorTiming const * table = gDogBehaviorTimings[night][stage];
                u32 behavior = SelectActorBehaviorTimingIndex(table, 13);
                ActorBehaviorTiming const & timing = table[behavior];
                remaining = SelectAnimalBehaviorDuration(timing, 60);
                u32 direction = facing;
                u32 relative = RandomBelow(4);
                if (relative != 0 && relative != 3)
                    direction = GetRelativeFacing(direction, relative);
                movement.behavior = behavior;
                SetBehavior(behavior, direction);
            }
            movement.frames_remaining = remaining;
            break;
        }
        case Dog::STATE_APPROACH: {
            AnimalApproachPayload & approach = saved->state_data.approach;
            u32 remaining = approach.frames_remaining;
            if (remaining != 0)
                --remaining;
            u32 retarget = approach.retarget_frames;
            if (retarget != 0)
                --retarget;
            if (jump_in_progress) {
                approach.frames_remaining = remaining;
                approach.retarget_frames = retarget;
                break;
            }
            if (remaining != 0 && player != nullptr && player->GetMap() == map) {
                i32 x = GetQ16X() >> 16;
                i32 y = GetQ16Y() >> 16;
                i32 target_x = player->GetQ16X() >> 16;
                i32 target_y = player->GetQ16Y() >> 16;
                if (abs(target_x - x) >= 16 || abs(target_y - y) >= 16) {
                    if (retarget == 0 || (abs(approach.last_target_x - x) < 16
                        && abs(approach.last_target_y - y) < 16)) {
                        u32 direction = GetFacing();
                        direction = SelectApproachFacing(x, y, target_x, target_y, bounds, direction);
                        SetBehavior(2, direction);
                        retarget = RandomBelow(30) + 1;
                        approach.last_target_x = target_x;
                        approach.last_target_y = target_y;
                    }
                    approach.frames_remaining = remaining;
                    approach.retarget_frames = retarget;
                    break;
                }
            }
            DogMovementState command;
            command.frames_remaining = 180;
            command.behavior = 0;
            saved->SetMovementState(&command);
            SetBehavior(GetBehavior(), facing);
            break;
        }
        case Dog::STATE_REACTION: {
            AnimalReactionPayload & reaction = saved->state_data.reaction;
            u32 remaining = reaction.bits.frames_remaining;
            if (remaining != 0)
                --remaining;
            AnimalReactionPayload::WordBits const flags = saved->state_data.reaction.word_bits;
            u32 retreat = flags.retreat_frames;
            if (retreat != 0)
                --retreat;
            u32 retarget = reaction.bits.retarget_frames;
            if (retarget != 0)
                --retarget;
            // While airborne, advance the reaction timers without retargeting.
            if (jump_in_progress) {
                reaction.bits.frames_remaining = remaining;
                reaction.bits.retreat_frames = retreat;
                reaction.bits.retarget_frames = retarget;
                break;
            }
            AEntity * target = nullptr;
            if (remaining != 0
                && (target = flags.target_is_dog ? world.GetEntity(ENTITY_FRISBEE) : player) != nullptr
                && target->GetMap() == map) {
                if (retarget == 0) {
                    i32 x = GetQ16X() >> 16;
                    i32 y = GetQ16Y() >> 16;
                    i32 target_x = target->GetQ16X() >> 16;
                    i32 target_y = target->GetQ16Y() >> 16;
                    u32 direction = GetFacing();
                    direction = SelectRetreatFacing(x, y, target_x, target_y, bounds, direction);
                    SetBehavior(2, direction);
                    retarget = RandomBelow(30) + 1;
                }
                reaction.bits.frames_remaining = remaining;
                reaction.bits.retreat_frames = retreat;
                reaction.bits.retarget_frames = retarget;
            } else {
                StopActorSpriteEffect(*this);
                DogMovementState command;
                command.frames_remaining = 180;
                command.behavior = 0;
                saved->SetMovementState(&command);
                SetBehavior(GetBehavior(), facing);
            }
            break;
        }
        case Dog::STATE_CHASE_BALL: {
            AnimalApproachPayload & approach = saved->state_data.approach;
            u32 remaining = approach.frames_remaining;
            if (remaining != 0)
                --remaining;
            u32 retarget = approach.retarget_frames;
            if (retarget != 0)
                --retarget;
            if (jump_in_progress) {
                approach.frames_remaining = remaining;
                approach.retarget_frames = retarget;
                break;
            }
            if (remaining != 0) {
                ball = static_cast<DogBallEntity *>(world.GetEntity(ENTITY_BALL));
                if (ball != nullptr && ball->GetMap() == map) {
                    i32 x = GetQ16X() >> 16;
                    i32 y = GetQ16Y() >> 16;
                    i32 target_x = ball->GetQ16X() >> 16;
                    i32 target_y = ball->GetQ16Y() >> 16;
                    if (abs(target_x - x) >= 8 || abs(target_y - y) >= 8) {
                        if (retarget == 0 || (abs(approach.last_target_x - x) < 8
                            && abs(approach.last_target_y - y) < 8)) {
                            u32 direction = GetFacing();
                            direction = SelectApproachFacing(x, y, target_x, target_y, bounds, direction);
                            SetBehavior(2, direction);
                            retarget = RandomBelow(30) + 1;
                            approach.last_target_x = target_x;
                            approach.last_target_y = target_y;
                        }
                    } else {
                        DogBallPickupState command;
                        command.frames_remaining = static_cast<u16>(RandomBelow(120));
                        saved->SetBallPickupState(&command);
                        SetBehavior(GetBehavior(), facing);
                        break;
                    }
                    approach.frames_remaining = remaining;
                    approach.retarget_frames = retarget;
                    break;
                }
                if (retarget != 0) {
                    approach.frames_remaining = remaining;
                    approach.retarget_frames = retarget;
                    break;
                }
                RequestSound(AUDIO_SFX_MENU_CANCEL_DUPLICATE);
            }
            DogMovementState command;
            command.frames_remaining = 180;
            command.behavior = 0;
            saved->SetMovementState(&command);
            SetBehavior(GetBehavior(), facing);
            break;
        }
        case Dog::STATE_PICK_UP_BALL: {
            DogBallPickupState & pickup = saved->state_data.ball_pickup;
            ball = static_cast<DogBallEntity *>(world.GetEntity(ENTITY_BALL));
            u32 remaining = pickup.frames_remaining;
            if (remaining != 0)
                --remaining;
            if (ball != nullptr && ball->GetMap() == map) {
                if (remaining == 0) {
                    RequestSound(AUDIO_SFX_DOG_BARK);
                    AnimalApproachPayload command;
                    command.frames_remaining = static_cast<u16>(480 + saved->GetAffection() * 960 / 251);
                    command.retarget_frames = 0;
                    dog->SetBallReturnState(&command);
                    SetBehavior(GetBehavior(), facing);
                    ball->SetCarriedPosition(x_q16, y_q16, anim_id, facing);
                } else {
                    pickup.frames_remaining = remaining;
                }
                break;
            }
            RequestSound(AUDIO_SFX_MENU_CANCEL_DUPLICATE);
            DogMovementState command;
            command.frames_remaining = 180;
            command.behavior = 0;
            saved->SetMovementState(&command);
            SetBehavior(GetBehavior(), facing);
            break;
        }
        case Dog::STATE_RETURN_BALL: {
            AnimalApproachPayload & approach = saved->state_data.approach;
            ball = static_cast<DogBallEntity *>(world.GetEntity(ENTITY_BALL));
            u32 remaining = approach.frames_remaining;
            if (remaining != 0)
                --remaining;
            u32 retarget = approach.retarget_frames;
            if (retarget != 0)
                --retarget;
            if (jump_in_progress) {
                approach.frames_remaining = remaining;
                approach.retarget_frames = retarget;
                break;
            }
            if (ball != nullptr && ball->GetMap() == map) {
                if (remaining != 0 && player != nullptr && player->GetMap() == map) {
                    i32 x = GetQ16X() >> 16;
                    i32 y = GetQ16Y() >> 16;
                    i32 target_x = player->GetQ16X() >> 16;
                    i32 target_y = player->GetQ16Y() >> 16;
                    if (abs(target_x - x) >= 16 || abs(target_y - y) >= 16) {
                        if (retarget == 0 || (abs(approach.last_target_x - x) < 16
                            && abs(approach.last_target_y - y) < 16)) {
                            u32 direction = GetFacing();
                            direction = SelectApproachFacing(x, y, target_x, target_y, bounds, direction);
                            SetBehavior(2, direction);
                            ball->UpdateCarriedAnimation(anim_id, facing);
                            retarget = RandomBelow(30) + 1;
                            approach.last_target_x = target_x;
                            approach.last_target_y = target_y;
                        }
                        approach.frames_remaining = remaining;
                        approach.retarget_frames = retarget;
                        break;
                    }
                    RequestSound(AUDIO_SFX_DOG_BARK);
                }
            } else {
                if (retarget != 0) {
                    approach.frames_remaining = remaining;
                    approach.retarget_frames = retarget;
                    break;
                }
                RequestSound(AUDIO_SFX_MENU_CANCEL_DUPLICATE);
            }
            DropBall();
            DogMovementState command;
            command.frames_remaining = 180;
            command.behavior = 0;
            saved->SetMovementState(&command);
            SetBehavior(GetBehavior(), facing);
            break;
        }
        case Dog::STATE_ATTACK: {
            DogAttackState & attack = saved->state_data.attack;
            u32 remaining = attack.retarget_frames;
            if (remaining != 0)
                --remaining;
            if (jump_in_progress) {
                attack.retarget_frames = remaining;
                break;
            }
            AnimalActor * visitor = static_cast<AnimalActor *>(world.GetEntity(ENTITY_FRISBEE));
            if (visitor != nullptr && visitor->GetMap() == map) {
                i32 x = GetQ16X() >> 16;
                i32 y = GetQ16Y() >> 16;
                i32 target_x = visitor->GetQ16X() >> 16;
                i32 target_y = visitor->GetQ16Y() >> 16;
                if (attack.attack_animation_active) {
                    if (remaining == 0) {
                        if (abs(target_x - x) < 16 && abs(target_y - y) < 16
                            && visitor->CanBeHit())
                            visitor->ReactToDogAttack();
                        u32 draw = RandomBelow(251);
                        if (draw < 251 - saved->GetAdequacy()) {
                            DogMovementState command;
                            command.frames_remaining = static_cast<u16>(RandomBelow(180));
                            command.behavior = 0;
                            saved->SetMovementState(&command);
                            SetBehavior(GetBehavior(), facing);
                            break;
                        }
                        attack.attack_animation_active = 0;
                        remaining = RandomBelow(30) + 1;
                    }
                    attack.retarget_frames = remaining;
                } else if (abs(target_x - x) >= 16 || abs(target_y - y) >= 16) {
                    if (remaining == 0) {
                        u32 direction = GetFacing();
                        direction = SelectApproachFacing(x, y, target_x, target_y, bounds, direction);
                        SetBehavior(2, direction);
                        remaining = RandomBelow(30) + 1;
                    }
                    attack.retarget_frames = remaining;
                } else {
                    RequestSound(AUDIO_SEQUENCE_210);
                    SetBehavior(11, facing);
                    attack.attack_animation_active = 1;
                    attack.retarget_frames = 36;
                }
                break;
            }
            DogMovementState command;
            command.frames_remaining = 180;
            command.behavior = 0;
            saved->SetMovementState(&command);
            SetBehavior(GetBehavior(), facing);
            break;
        }
        }
    }
    if ((x_speed_q16 != 0 || y_speed_q16 != 0) && (map == MAP_FARM || map == world.vfunc_14())) {
        bool jumping = jump_in_progress;
        ActorMovementBounds * movement_bounds = &bounds;
        if (jumping)
            movement_bounds = nullptr;
        ApplyMovement(movement_bounds);
    }
    if (saved->state == Dog::STATE_RETURN_BALL && ball != nullptr && ball->GetMap() == map) {
        ball->SetQ16X(x_q16);
        ball->SetQ16Y(y_q16);
    }
}

u32 DogActor::GetBehaviorAnimation(u32 behavior) const
{
    return gDogBehaviorAnimations[dog->GetGrowthStage() == Dog::STAGE_1 ? 1 : 0][behavior];
}

i32 DogActor::GetBehaviorMoveSpeed(u32 behavior) const
{
    switch (behavior) {
    default:
    case 0:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        return 0;
    case 1:
        return 0x8000;
    case 2:
        return 0x10000;
    case 12: {
        Box const & box = GetBox();
        i32 distance = 16;
        switch (static_cast<i32>(facing)) {
        default:
            break;
        case FACING_DOWN:
        case FACING_UP:
            distance += box.y2 - box.y1;
            break;
        case FACING_LEFT:
        case FACING_RIGHT:
            distance += box.x2 - box.x1;
            break;
        }
        return (distance << 16) / 30;
    }
    }
}

void DogActor::SetBehavior(u32 behavior, u32 direction)
{
    if (behavior != 12 && jump_in_progress)
        behavior = 12;
    SetAnimIfChanged(GetBehaviorAnimation(behavior));
    SetFacingIfChanged(direction);
    SetMovementSpeed(GetBehaviorMoveSpeed(behavior));
    if (behavior != last_behavior) {
        i32 effect = -1;
        if (behavior == 8)
            effect = 8;
        if (effect >= 0)
            StartActorSpriteEffect(*this, effect, true);
        else
            StopActorSpriteEffect(*this);
    }
    last_behavior = behavior;
}

u32 DogActor::GetBehavior() const
{
    switch (dog->state) {
    default:
    case Dog::STATE_PICK_UP_BALL:
        return 3;
    case Dog::STATE_MOVEMENT:
        return dog->state_data.movement.behavior;
    case Dog::STATE_APPROACH:
    case Dog::STATE_REACTION:
    case Dog::STATE_CHASE_BALL:
    case Dog::STATE_RETURN_BALL:
        return 2;
    case Dog::STATE_ATTACK: {
        return dog->state_data.attack.attack_animation_active ? 11 : 2;
    }
    }
}

void DogActor::DropBall()
{
    DogBallEntity * ball = static_cast<DogBallEntity *>(game_object->GetEntity(ENTITY_BALL));
    if (ball != 0 && ball->carried) {
        i32 x = GetQ16X();
        i32 y = GetQ16Y();
        i32 distance = 8;
        u32 map = GetMap();
        GameObject * world = GetGameWorld(*this);
        if (map != world->vfunc_14() && map != MAP_FARM)
            distance = 0;
        MapTerrainView const & terrain = world->GetMapTerrain(map);
        do {
            i32 offset = distance << 16;
            fu8 direction = facing;
            switch (direction) {
            case FACING_DOWN:
                ball->SetQ16X(x);
                ball->SetQ16Y(y + offset);
                break;
            case FACING_UP:
                ball->SetQ16X(x);
                ball->SetQ16Y(y - offset);
                break;
            case FACING_LEFT:
                ball->SetQ16X(x - offset);
                ball->SetQ16Y(y);
                break;
            case FACING_RIGHT:
                ball->SetQ16X(x + offset);
                ball->SetQ16Y(y);
                break;
            }
            --distance;
        } while (distance >= 0 && IsMapTerrainBoxBlocked(terrain, ball->GetBox()));
        ball->StopBeingCarried();
    }
}

bool DogActor::CanBeHit() const
{
    return !jump_in_progress;
}

void DogActor::ReactToToolHit()
{
    if (jump_in_progress)
        return;
    if (dog->state == Dog::STATE_RETURN_BALL)
        DropBall();
    AnimalReactionPayload command;
    command.bits.frames_remaining = 240 + RandomBelow(120);
    command.bits.retreat_frames = 60;
    command.bits.target_is_dog = 0;
    command.bits.retarget_frames = 0;
    dog->SetReaction(&command);
    SetBehavior(GetBehavior(), facing);
    dog->SubtractAffection(10);
    StartActorSpriteEffect(*this, 2, false);
    RequestSound(0xAA);
}

void DogActor::RespondToCall(Location const & origin)
{
    if (origin.GetMap() == GetMap() && dog->state != Dog::STATE_RETURN_BALL) {
        u32 affection = dog->GetAffection();
        i32 radius = CalculateAnimalResponseRadius(affection);
        i32 pixel_x = GetQ16X() >> 16;
        i32 dx = origin.GetX() - pixel_x;
        i32 pixel_y = GetQ16Y() >> 16;
        i32 dy = origin.GetY() - pixel_y;
        if (dx * dx + dy * dy <= radius * radius) {
            if (dog->state == Dog::STATE_RETURN_BALL)
                DropBall();
            AnimalApproachPayload command;
            command.frames_remaining = static_cast<u16>(480 + affection * 960 / 251);
            command.retarget_frames = 0;
            dog->SetApproachState(&command);
            if (!jump_in_progress)
                SetBehavior(GetBehavior(), facing);
            dog->SetHasTalkedToday();
        }
    }
}

extern "C" void NotifyDogActorBallLanded(DogActor * actor, Location const & origin)
{
    if (actor->dog->GetGrowthStage() == Dog::STAGE_1 && origin.GetMap() == actor->GetMap()) {
        u32 adequacy = actor->dog->GetAdequacy();
        i32 radius = CalculateAnimalResponseRadius(adequacy);
        i32 pixel_x = actor->GetQ16X() >> 16;
        i32 dx = origin.GetX() - pixel_x;
        i32 pixel_y = actor->GetQ16Y() >> 16;
        i32 dy = origin.GetY() - pixel_y;
        if (dx * dx + dy * dy <= radius * radius) {
            actor->RequestSound(AUDIO_SFX_DOG_BARK);
            if (actor->dog->state == Dog::STATE_RETURN_BALL)
                actor->DropBall();
            AnimalApproachPayload command;
            command.frames_remaining = static_cast<u16>(480 + adequacy * 960 / 251);
            command.retarget_frames = 0;
            actor->dog->SetBallChaseState(&command);
            if (!actor->jump_in_progress)
                actor->SetBehavior(actor->GetBehavior(), actor->facing);
            actor->dog->SetHasPlayedToday();
        }
    }
}

Box DogActor::GetBox() const
{
    return Box(-7, -4, 7, 5, x_q16 >> 16, y_q16 >> 16);
}

extern "C" u32 GetDogAuxRenderProfile(u32 growth_stage)
{
    return ENTITY_AUX_RENDER_SMALL_ANIMAL;
}

extern "C" u32 GetDogEffectOffsetKind(u32 growth_stage)
{
    switch (growth_stage)
    {
    case Dog::STAGE_0:
        return 6;
    case Dog::STAGE_1:
        return 8;
    }
    return 6;
}

EntityVisualController * DogActor::CreateVisualController()
{
    u32 growth = dog->GetGrowthStage();
    EntitySpriteController * controller = new EntitySpriteController(this, 2, 6,
        GetDogAuxRenderProfile(growth), GetDogEffectOffsetKind(growth), 0, false);
    EntityVisualController * visual = controller;
    if (last_behavior == 8)
        StartEntitySpriteEffect(controller, 8, ENTITY_SPRITE_EFFECT_PERSISTENT);
    return visual;
}

HorseActor::HorseActor(GameObject * world, Horse * saved)
    : AnimalActor(world, saved->GetLocation(), ANIMATION_ID_1922), horse(saved), jump_in_progress(false)
{
    PlayerActor * player = static_cast<PlayerActor *>(world->GetEntity(ENTITY_PLAYER));
    rider_mounted = player != 0 && player->IsRidingHorse();
    SetBehavior(GetBehavior(), facing);
}

HorseActor::~HorseActor()
{
    if (jump_in_progress) {
        x_q16 = jump_target_x * 65536;
        y_q16 = jump_target_y * 65536;
    }
    horse->SetLocation(GetLocation());
}

void HorseActor::PauseMovement(u32 frames)
{
    HorseMovementState command;
    command.frames_remaining = frames;
    command.behavior = 0;
    horse->SetMovementState(&command);
    SetBehavior(GetBehavior(), facing);
}

void HorseActor::Update(EntityUpdateContext const & context)
{
    GameObject & world = *GetGameWorld(*this);
    if (!rider_mounted) {
        Horse * saved = horse;
        Horse::GrowthStage growth = saved->GetGrowthStage();
        u32 map = GetMap();
        MapTerrainView terrain = world.GetMapTerrain(map);
        Box box = GetBox();
        bool can_jump = IsOutdoorAnimalMap(map) && growth == Horse::STAGE_1;
        i32 x_probe = can_jump ? box.x2 - box.x1 + 16 : 0;
        i32 y_probe = can_jump ? box.y2 - box.y1 + 16 : 0;
        ActorMovementBounds bounds(terrain, box, 32, x_probe, y_probe);
        AEntity * player = world.GetEntity(ENTITY_PLAYER);
        AEntity * basket = world.GetEntity(ENTITY_BASKET);
        if (jump_in_progress && IsAnimationCountdownZero()) {
            jump_in_progress = false;
            x_q16 = jump_target_x * 65536;
            y_q16 = jump_target_y * 65536;
            box = GetBox();
            i32 landing_x_probe = box.x2 - box.x1 + 16;
            i32 landing_y_probe = box.y2 - box.y1 + 16;
            bounds = ActorMovementBounds(terrain, box, 32, landing_x_probe, landing_y_probe);
            if (player != nullptr && player->GetMap() == map)
                bounds.ClipAgainstBox(player->GetBox(), 1);
            if (basket != nullptr && basket->GetMap() == map)
                bounds.ClipAgainstBox(basket->GetBox(), 0);
            SetBehavior(GetBehavior(), facing);
        } else {
            if (player != nullptr && player->GetMap() == map)
                bounds.ClipAgainstBox(player->GetBox(), 1);
            if (basket != nullptr && basket->GetMap() == map)
                bounds.ClipAgainstBox(basket->GetBox(), 0);
            if (!jump_in_progress && growth == Horse::STAGE_1) {
                i32 x = GetQ16X() >> 16;
                i32 y = GetQ16Y() >> 16;
                i32 dx = x_speed_q16;
                i32 dy = y_speed_q16;
                i32 next_x = x;
                i32 next_y = y;
                if (dy > 0 && bounds.GetDown() == 0 && bounds.GetDownProbeFlag())
                    next_y += y_probe;
                if (dy < 0 && bounds.GetUp() == 0 && bounds.GetUpProbeFlag())
                    next_y -= y_probe;
                if (dx < 0 && bounds.GetLeft() == 0 && bounds.GetLeftProbeFlag())
                    next_x -= x_probe;
                if (dx > 0 && bounds.GetRight() == 0 && bounds.GetRightProbeFlag())
                    next_x += x_probe;
                if (next_x != x || next_y != y) {
                    jump_target_x = next_x;
                    jump_target_y = next_y;
                    jump_in_progress = true;
                    SetBehavior(6, facing);
                }
            }
            switch (static_cast<i32>(saved->unk_20)) {
            case 0: {
                HorseMovementState & movement = saved->movement;
                u32 remaining = movement.frames_remaining;
                if (remaining != 0) {
                    i32 dx = x_speed_q16;
                    i32 dy = y_speed_q16;
                    bool blocked = (dx < 0 && bounds.GetLeft() > -16)
                        || (dx > 0 && bounds.GetRight() < 16)
                        || (dy < 0 && bounds.GetUp() > -16)
                        || (dy > 0 && bounds.GetDown() < 16);
                    if (blocked)
                        remaining = 0;
                    else
                        --remaining;
                } else if (!jump_in_progress && IsAnimationComplete()) {
                    u32 hour = world.GetClock()->calendar.time.clock_hour;
                    u32 night = hour - 6 > 14;
                    u32 stage = saved->GetGrowthStage();
                    ActorBehaviorTiming const * table = gHorseBehaviorTimings[night][stage];
                    u32 behavior = SelectActorBehaviorTimingIndex(table, 7);
                    ActorBehaviorTiming const & timing = table[behavior];
                    remaining = SelectAnimalBehaviorDuration(timing, 60);
                    u32 direction = facing;
                    u32 relative = RandomBelow(4);
                    if (relative != 0 && relative != 3)
                        direction = GetRelativeFacing(direction, relative);
                    movement.behavior = behavior;
                    SetBehavior(behavior, direction);
                }
                movement.frames_remaining = remaining;
                break;
            }
            case 1: {
                AnimalApproachPayload & approach = saved->approach;
                u32 remaining = approach.frames_remaining;
                if (remaining != 0)
                    --remaining;
                u32 retarget = approach.retarget_frames;
                if (retarget != 0)
                    --retarget;
                if (remaining != 0 && player != nullptr && player->GetMap() == map) {
                    i32 x = GetQ16X() >> 16;
                    i32 y = GetQ16Y() >> 16;
                    i32 target_x = player->GetQ16X() >> 16;
                    i32 target_y = player->GetQ16Y() >> 16;
                    if (abs(target_x - x) >= 16 || abs(target_y - y) >= 16) {
                        if (!jump_in_progress) {
                            if (retarget == 0 || (abs(approach.last_target_x - x) < 16
                                && abs(approach.last_target_y - y) < 16)) {
                                u32 direction = GetFacing();
                                direction = SelectApproachFacing(x, y, target_x, target_y, bounds, direction);
                                SetBehavior(2, direction);
                                retarget = RandomBelow(30) + 1;
                                approach.last_target_x = target_x;
                                approach.last_target_y = target_y;
                            }
                        }
                        approach.frames_remaining = remaining;
                        approach.retarget_frames = retarget;
                        break;
                    }
                }
                HorseMovementState movement;
                movement.frames_remaining = 180;
                movement.behavior = 0;
                saved->SetMovementState(&movement);
                SetBehavior(GetBehavior(), facing);
                break;
            }
            case 2: {
                HorseMovementState & movement = saved->movement;
                u32 direction = facing;
                i32 x = GetQ16X() >> 16;
                i32 y = GetQ16Y() >> 16;
                Vec2 inside(120, 208);
                Vec2 outside(752, 132);
                if (map == MAP_HORSE_STABLE && direction == FACING_DOWN) {
                    if (AnimalActorDistance(inside.y, y - 8) < 8)
                        AEntity::SetLocation(MAP_FARM, outside.x, outside.y + 16);
                } else if (map == MAP_FARM && direction == FACING_UP) {
                    if (abs(outside.x - x) < 16
                        && AnimalActorDistance(outside.y, y + 8) < 8)
                        AEntity::SetLocation(MAP_HORSE_STABLE, inside.x, inside.y - 32);
                }
                u32 remaining = movement.frames_remaining;
                if (remaining != 0)
                    movement.frames_remaining = remaining - 1;
                else {
                    HorseMovementState next;
                    next.frames_remaining = 180;
                    next.behavior = 0;
                    saved->SetMovementState(&next);
                    SetBehavior(GetBehavior(), facing);
                }
                break;
            }
            }
        }
        u32 jumping = jump_in_progress;
        ActorMovementBounds * movement_bounds = &bounds;
        if (jumping)
            movement_bounds = nullptr;
        ApplyMovement(movement_bounds);
    }
    sound_requested = false;
    u32 countdown = animation_countdown;
    if (countdown != 0)
        --countdown;
    else
        countdown = animation_reload;
    animation_countdown = countdown;
    EntityVisualController * visual = unk_10.Get();
    if (visual != nullptr)
        visual->Update();
}

void HorseActor::UpdateWhileSuspended(EntityUpdateContext const & context)
{
    if (rider_mounted != 0 && static_cast<PlayerActor *>(game_object->GetEntity(ENTITY_PLAYER))
        ->GetUpdateSuspended() != 0)
        return;
    AActorEntity::UpdateWhileSuspended(context);
}

void HorseActor::BeginRiding()
{
    Horse::GrowthStage growth = horse->GetGrowthStage();
    if (growth == Horse::STAGE_1) {
        HorseMovementState command;
        command.frames_remaining = 120;
        command.behavior = 0;
        horse->SetMovementState(&command);
        SetBehavior(GetBehavior(), facing);
        rider_mounted = true;
        horse->SetHasPlayedToday();
    }
}

void HorseActor::EndRiding()
{
    rider_mounted = 0;
    HorseMovementState command;
    command.frames_remaining = 120;
    command.behavior = 0;
    horse->SetMovementState(&command);
    SetBehavior(GetBehavior(), facing);
}

u32 HorseActor::GetBehaviorAnimation(u32 behavior) const
{
    return gHorseBehaviorAnimations[horse->GetGrowthStage()][behavior];
}

i32 HorseActor::GetBehaviorMoveSpeed(u32 behavior) const
{
    switch (behavior) {
    default:
    case 0:
    case 3:
    case 4:
    case 5:
        return 0;
    case 1:
        return 0x8000;
    case 2:
        return 0x10000;
    case 6: {
        Box const & box = GetBox();
        i32 distance = 16;
        switch (static_cast<i32>(facing)) {
        default:
            break;
        case FACING_DOWN:
        case FACING_UP:
            distance += box.y2 - box.y1;
            break;
        case FACING_LEFT:
        case FACING_RIGHT:
            distance += box.x2 - box.x1;
            break;
        }
        return (distance << 16) / 12;
    }
    }
}

void HorseActor::SetBehavior(u32 behavior, u32 direction)
{
    if (behavior != 6 && jump_in_progress)
        behavior = 6;
    SetAnimIfChanged(GetBehaviorAnimation(behavior));
    SetFacingIfChanged(direction);
    SetMovementSpeed(GetBehaviorMoveSpeed(behavior));
    if (behavior != last_behavior && !rider_mounted) {
        i32 effect = -1;
        if (behavior == 4)
            effect = 8;
        if (effect >= 0)
            StartActorSpriteEffect(*this, effect, true);
        else
            StopActorSpriteEffect(*this);
    }
    last_behavior = behavior;
}

u32 HorseActor::GetBehavior() const
{
    switch (static_cast<i32>(horse->unk_20)) {
    default:
        return 0;
    case 0:
        return horse->movement.behavior;
    case 1:
        return 2;
    case 2:
        return 1;
    }
}

void HorseActor::vfunc_40()
{
    if (horse->unk_20 == 2) {
        HorseMovementState command;
        command.frames_remaining = 180;
        command.behavior = 0;
        horse->SetMovementState(&command);
        if (!jump_in_progress)
            SetBehavior(GetBehavior(), facing);
    }
}

bool HorseActor::CanBeBrushed() const
{
    return !horse->HasBeenBrushedToday();
}

void HorseActor::Brush()
{
    if (!horse->HasBeenBrushedToday()) {
        horse->AddAffection(1);
        horse->SetBrushed();
    }
    StartActorSpriteEffect(*this, 1, false);
    RequestSound(AUDIO_SFX_FOAL_NEIGH);
}

void HorseActor::RespondToPush(u32 direction, u32 frames)
{
    if (frames >= 60) {
        SetFacingIfChanged(direction);
        UnkBarnAnimal2C command;
        command.unk_00 = 60;
        horse->SetPushedState(&command);
        if (!jump_in_progress)
            SetBehavior(GetBehavior(), facing);
    }
}

void HorseActor::RespondToCall(Location const & origin)
{
    if (origin.GetMap() == GetMap()) {
        i32 radius = CalculateAnimalResponseRadius(horse->GetAffection());
        i32 pixel_x = GetQ16X() >> 16;
        i32 dx = origin.GetX() - pixel_x;
        i32 pixel_y = GetQ16Y() >> 16;
        i32 dy = origin.GetY() - pixel_y;
        if (dx * dx + dy * dy <= radius * radius) {
            AnimalApproachPayload command;
            command.frames_remaining = static_cast<u16>(480 + horse->GetAffection() * 960 / 256);
            command.retarget_frames = 0;
            horse->SetApproachState(&command);
            if (!jump_in_progress)
                SetBehavior(GetBehavior(), facing);
            horse->SetHasTalkedToday();
        }
    }
}

extern "C" u32 GetHorseAuxRenderProfile(u32 growth_stage);
extern "C" u32 GetHorseEffectOffsetKind(u32 growth_stage);

HorseSpriteController::HorseSpriteController(AActorEntity * owner, u32 growth_stage)
    : EntitySpriteController(owner, 5, 13, GetHorseAuxRenderProfile(growth_stage),
          GetHorseEffectOffsetKind(growth_stage), 0, false)
{
}

void HorseSpriteController::Draw(EntityDrawContext const & context)
{
    priority_mode = GetActorSpritePriorityMode(entity->GetMap(), entity->GetQ16X() >> 16, entity->GetQ16Y() >> 16);
    EntitySpriteController::Draw(context);
}

extern "C" u32 GetHorseAuxRenderProfile(u32 growth_stage)
{
    switch (growth_stage) {
    case Horse::STAGE_0:
        return ENTITY_AUX_RENDER_DEFAULT;
    case Horse::STAGE_1:
        return ENTITY_AUX_RENDER_LIVESTOCK;
    default:
        return ENTITY_AUX_RENDER_DEFAULT;
    }
}

extern "C" u32 GetHorseEffectOffsetKind(u32 growth_stage)
{
    switch (growth_stage) {
    case Horse::STAGE_0:
        return 14;
    case Horse::STAGE_1:
        return 15;
    }
    return 14;
}

EntityVisualController * HorseActor::CreateVisualController()
{
    HorseSpriteController * controller = new HorseSpriteController(this, horse->GetGrowthStage());
    EntityVisualController * visual = controller;
    if (last_behavior == 4)
        StartEntitySpriteEffect(controller, 8, ENTITY_SPRITE_EFFECT_PERSISTENT);
    return visual;
}

ChickenActor::ChickenActor(GameObject * world, Chicken * saved)
    : AnimalActor(world, saved->GetLocation(), 0x720)
{
    livestock = saved;

    SetBehavior(GetBehavior(), facing);
}

ChickenActor::~ChickenActor()
{
    livestock->SetLocation(GetLocation());
}

void ChickenActor::PauseMovement(u32 frames)
{
    ChickenMovementState command;
    command.frames_remaining = frames;
    command.behavior = 0;
    livestock->SetMovementState(&command);
    SetBehavior(GetBehavior(), facing);
}

void ChickenActor::Update(EntityUpdateContext const & context)
{
    UpdateBehavior(context);
    UpdateAnimalActorVisual(*this);
}

void ChickenActor::UpdateWhileSuspended(EntityUpdateContext const & context)
{
    if (IsActorAxisMotionComplete(*this))
        UpdateBehavior(context);
    AActorEntity::UpdateWhileSuspended(context);
}

void ChickenActor::UpdateBehavior(EntityUpdateContext const & context)
{
    Chicken * saved = livestock;
    GameObject & world = *GetGameWorld(*this);
    u32 map = GetMap();
    if (map == MAP_FARM && context.minute_advanced) {
        u32 previous = saved->GetCurrentOutdoorMinutes();
        saved->AddOutdoorMinutes(1);
        u32 current = saved->GetCurrentOutdoorMinutes();
        if (previous < 180 && current >= 180
            && world.GetClock()->weather_today != 0 && !saved->IsUnhappy())
            saved->SetUnhappy();
        if (previous < 240 && current >= 240)
            saved->SetFed();
        if (previous < 300 && current >= 300 && world.GetClock()->weather_today == 0) {
            if (saved->IsUnhappy() && RandomBelow(100) < 30)
                saved->ResetUnhappy();
            saved->AddAffection(1);
        }
    }
    MapTerrainView const & terrain = world.GetMapTerrain(map);
    Box const & box = GetBox();
    ActorMovementBounds bounds(terrain, box, 16);
    AEntity * player = world.GetEntity(ENTITY_PLAYER);
    AEntity * basket = world.GetEntity(ENTITY_BASKET);
    if (player != nullptr && player->GetMap() == map)
        bounds.ClipAgainstBox(player->GetBox(), 0);
    if (basket != nullptr && basket->GetMap() == map)
        bounds.ClipAgainstBox(basket->GetBox(), 0);
    switch (static_cast<i32>(saved->unk_24)) {
    case 0: {
        ChickenMovementState & movement = saved->movement;
        u32 remaining = movement.frames_remaining;
        if (remaining != 0) {
            i32 dx = x_speed_q16;
            i32 dy = y_speed_q16;
            bool blocked = (dx < 0 && bounds.GetLeft() > -16)
                || (dx > 0 && bounds.GetRight() < 16)
                || (dy < 0 && bounds.GetUp() > -16)
                || (dy > 0 && bounds.GetDown() < 16);
            if (blocked)
                remaining = 0;
            else
                --remaining;
        } else if (IsAnimationComplete()) {
            u32 hour = world.GetClock()->calendar.time.clock_hour;
            u32 night = hour - 6 > 14;
            u32 growth = saved->GetGrowthStage();
            ActorBehaviorTiming const * table = gChickenBehaviorTimings[night][growth][saved->IsSick()];
            u32 behavior = SelectActorBehaviorTimingIndex(table, 5);
            ActorBehaviorTiming const & timing = table[behavior];
            remaining = SelectAnimalBehaviorDuration(timing, 60);
            u32 direction = facing;
            u32 relative = RandomBelow(4);
            if (relative != 0 && relative != 3)
                direction = GetRelativeFacing(direction, relative);
            SetBehavior(behavior, direction);
            movement.behavior = behavior;
        }
        movement.frames_remaining = remaining;
        break;
    }
    case 1: {
        AnimalReactionPayload & reaction = saved->reaction;
        u32 remaining = reaction.bits.frames_remaining;
        if (remaining != 0)
            --remaining;
        AnimalReactionPayload::WordBits const flags = saved->reaction.word_bits;
        u32 retreat = flags.retreat_frames;
        if (retreat != 0)
            --retreat;
        u32 retarget = reaction.bits.retarget_frames;
        if (retarget != 0)
            --retarget;
        if (remaining != 0) {
            AEntity * target = flags.target_is_dog ? world.GetEntity(ENTITY_FRISBEE) : player;
            if (target != nullptr && target->GetMap() == map) {
                if (retarget == 0) {
                    i32 x = GetQ16X() >> 16;
                    i32 y = GetQ16Y() >> 16;
                    i32 target_x = target->GetQ16X() >> 16;
                    i32 target_y = target->GetQ16Y() >> 16;
                    u32 behavior = retreat ? 4 : 1;
                    u32 direction = GetFacing();
                    direction = SelectRetreatFacing(x, y, target_x, target_y, bounds, direction);
                    SetBehavior(behavior, direction);
                    retarget = RandomBelow(30) + 1;
                }
                reaction.bits.frames_remaining = remaining;
                reaction.bits.retreat_frames = retreat;
                reaction.bits.retarget_frames = retarget;
                break;
            }
        }
        ChickenMovementState command;
        command.frames_remaining = 180;
        command.behavior = 0;
        saved->SetMovementState(&command);
        SetBehavior(GetBehavior(), facing);
        break;
    }
    }
    ApplyMovement(&bounds);
}

void ChickenActor::SetBehavior(u32 behavior, u32 direction)
{
    SetAnimIfChanged(GetBehaviorAnimation(behavior));
    SetFacingIfChanged(direction);
    SetMovementSpeed(GetBehaviorMoveSpeed(behavior));
    if (behavior != last_behavior) {
        i32 effect = -1;
        u32 sleeping_behavior = livestock->GetGrowthStage() == Chicken::STAGE_0 ? 0 : 3;
        if (behavior == sleeping_behavior) {
            u32 hour = GetGameWorld(*this)->GetClock()->calendar.time.clock_hour;
            if (hour < 6 || hour > 20)
                effect = 8;
        }
        if (effect >= 0)
            StartActorSpriteEffect(*this, effect, true);
        else
            StopActorSpriteEffect(*this);
    }
    last_behavior = behavior;
}

u32 ChickenActor::GetBehavior() const
{
    switch (livestock->unk_24) {
    case 0:
        return livestock->movement.behavior;
    case 1: {
        return (livestock->movement.behavior & 0x7F) ? 4 : 1;
    }
    default:
        return 0;
    }
}

u32 ChickenActor::GetBehaviorAnimation(u32 behavior) const
{
    return gChickenBehaviorAnimations[livestock->GetGrowthStage()][behavior];
}

i32 ChickenActor::GetBehaviorMoveSpeed(u32 behavior) const
{
    switch (behavior) {
    case 1:
        return 0x8000;
    default:
        return 0;
    }
}

bool ChickenActor::CanBeHit() const
{
    return true;
}

bool ChickenActor::IsSick() const
{
    return livestock->IsSick();
}

bool ChickenActor::CanBeAttackedByWildDog() const
{
    bool allowed = false;
    if (location_map == MAP_FARM && !livestock->IsSick() && !livestock->IsUnhappy())
        allowed = true;
    return allowed;
}

void ChickenActor::ReactToToolHit()
{
    AnimalReactionPayload command;
    command.bits.frames_remaining = 240 + RandomBelow(120);
    command.bits.retreat_frames = 60;
    command.bits.target_is_dog = 0;
    command.bits.retarget_frames = 0;
    livestock->SetReaction(&command);
    SetBehavior(GetBehavior(), facing);
    livestock->SubtractAffection(10);
    livestock->SetUnhappy();
    StartActorSpriteEffect(*this, 2, false);
    RequestSound(livestock->GetGrowthStage() == Chicken::STAGE_1 ? AUDIO_SEQUENCE_166 : AUDIO_SEQUENCE_165);
}

void ChickenActor::CureSickness()
{
    livestock->ResetSick();
    if (livestock->IsUnhappy())
        livestock->ResetUnhappy();
}

void ChickenActor::ReactToDogAttack()
{
    AnimalReactionPayload command;
    command.bits.frames_remaining = 240 + RandomBelow(120);
    command.bits.retreat_frames = 60;
    command.bits.target_is_dog = 1;
    command.bits.retarget_frames = 0;
    livestock->SetReaction(&command);
    SetBehavior(GetBehavior(), facing);
    livestock->SubtractAffection(10);
    livestock->SetUnhappy();
    StartActorSpriteEffect(*this, 2, false);
    RequestSound(livestock->GetGrowthStage() == Chicken::STAGE_1 ? AUDIO_SEQUENCE_166 : AUDIO_SEQUENCE_165);
}

Box ChickenActor::GetBox() const
{
    return Box(-7, -4, 7, 5, x_q16 >> 16, y_q16 >> 16);
}

extern "C" u32 GetChickenAuxRenderProfile(u32 growth_stage)
{
    return ENTITY_AUX_RENDER_SMALL_ANIMAL;
}

extern "C" u32 GetChickenEffectOffsetKind(u32 growth_stage)
{
    switch (growth_stage)
    {
    case Chicken::STAGE_0:
        return 6;
    case Chicken::STAGE_1:
        return 7;
    }
    return 6;
}

EntityVisualController * ChickenActor::CreateVisualController()
{
    Chicken::GrowthStage growth = livestock->GetGrowthStage();
    EntitySpriteController * controller = new EntitySpriteController(this, 2, 9,
        GetChickenAuxRenderProfile(growth), GetChickenEffectOffsetKind(growth), 0, false);
    u32 sleeping_behavior = livestock->GetGrowthStage() == Chicken::STAGE_0 ? 0 : 3;
    if (last_behavior == sleeping_behavior) {
        u32 hour = GetGameWorld(*this)->GetClock()->calendar.time.clock_hour;
        if (hour < 6 || hour > 20) {
            StartEntitySpriteEffect(controller, 8, ENTITY_SPRITE_EFFECT_PERSISTENT);
        }
    }
    return controller;
}

CowActor::CowActor(GameObject * world, Cow * saved)
    : AnimalActor(world, saved->GetLocation(), 0x2B0)
{
    livestock = saved;

    SetBehavior(GetBehavior(), facing);
}

CowActor::~CowActor()
{
    livestock->SetLocation(GetLocation());
}

void CowActor::PauseMovement(u32 frames)
{
    BarnAnimalMovementState command;
    command.frames_remaining = frames;
    command.behavior = 0;
    livestock->SetMovementState(&command);
    SetBehavior(GetBehavior(), facing);
}

void CowActor::Update(EntityUpdateContext const & context)
{
    GameObject & world = *GetGameWorld(*this);
    Cow * saved = livestock;
    u32 map = GetMap();
    if (map == MAP_FARM && context.minute_advanced) {
        u32 previous = saved->GetCurrentOutdoorMinutes();
        saved->AddOutdoorMinutes(1);
        u32 current = saved->GetCurrentOutdoorMinutes();
        if (previous < 180 && current >= 180
            && world.GetClock()->weather_today != 0 && !saved->IsUnhappy())
            saved->SetUnhappy();
        if (previous < 240 && current >= 240) {
            if (world.GrazeNearestMatureGrass(Vec2((GetQ16X() >> 16), (GetQ16Y() >> 16))))
                saved->SetFed();
        }
        if (previous < 300 && current >= 300 && world.GetClock()->weather_today == 0) {
            if (saved->IsUnhappy() && RandomBelow(100) < 30)
                saved->ResetUnhappy();
            saved->AddAffection(1);
        }
    }
    MapTerrainView const & terrain = world.GetMapTerrain(map);
    Box const & box = GetBox();
    ActorMovementBounds bounds(terrain, box, 16);
    AEntity * player = world.GetEntity(ENTITY_PLAYER);
    AEntity * basket = world.GetEntity(ENTITY_BASKET);
    if (player != nullptr && player->GetMap() == map)
        bounds.ClipAgainstBox(player->GetBox(), 0);
    if (basket != nullptr && basket->GetMap() == map)
        bounds.ClipAgainstBox(basket->GetBox(), 0);
    switch (static_cast<i32>(saved->state)) {
    case BarnAnimal::STATE_MOVEMENT: {
        BarnAnimalMovementState & movement = saved->movement;
        u32 remaining = movement.frames_remaining;
        if (remaining != 0) {
            i32 dx = x_speed_q16;
            i32 dy = y_speed_q16;
            bool blocked = (dx < 0 && bounds.GetLeft() > -16)
                || (dx > 0 && bounds.GetRight() < 16)
                || (dy < 0 && bounds.GetUp() > -16)
                || (dy > 0 && bounds.GetDown() < 16);
            if (blocked)
                remaining = 0;
            else
                --remaining;
        } else if (IsAnimationComplete()) {
            u32 hour = world.GetClock()->calendar.time.clock_hour;
            u32 night = hour - 6 > 14;
            ActorBehaviorTiming const (*profile)[2][7] = gCowBehaviorTimings[night];
            i32 sick = saved->IsSick();
            ActorBehaviorTiming const * table = profile[saved->IsPregnant() ? 3 : saved->GetGrowthStage()][sick];
            u32 behavior = SelectActorBehaviorTimingIndex(table, 7);
            ActorBehaviorTiming const & timing = table[behavior];
            remaining = SelectAnimalBehaviorDuration(timing, 60);
            u32 direction = facing;
            u32 relative = RandomBelow(4);
            if (relative != 0 && relative != 3)
                direction = GetRelativeFacing(direction, relative);
            SetBehavior(behavior, direction);
            movement.behavior = behavior;
        }
        movement.frames_remaining = remaining;
        break;
    }
    case BarnAnimal::STATE_REACTION: {
        AnimalReactionPayload & reaction = saved->reaction;
        u32 remaining = reaction.bits.frames_remaining;
        if (remaining != 0)
            --remaining;
        AnimalReactionPayload::WordBits const flags = saved->reaction.word_bits;
        u32 retreat = flags.retreat_frames;
        if (retreat != 0)
            --retreat;
        u32 retarget = reaction.bits.retarget_frames;
        if (retarget != 0)
            --retarget;
        if (remaining != 0) {
            AEntity * target = flags.target_is_dog ? world.GetEntity(ENTITY_FRISBEE) : player;
            if (target != nullptr && target->GetMap() == map) {
                if (retarget == 0) {
                    i32 x = (GetQ16X() >> 16);
                    i32 y = (GetQ16Y() >> 16);
                    i32 target_x = (target->GetQ16X() >> 16);
                    i32 target_y = (target->GetQ16Y() >> 16);
                    u32 behavior = retreat ? 6 : 1;
                    u32 direction = GetFacing();
                    direction = SelectRetreatFacing(x, y, target_x, target_y, bounds, direction);
                    SetBehavior(behavior, direction);
                    retarget = RandomBelow(30) + 1;
                }
                reaction.bits.frames_remaining = remaining;
                reaction.bits.retreat_frames = retreat;
                reaction.bits.retarget_frames = retarget;
                break;
            }
        }
        BarnAnimalMovementState movement;
        movement.frames_remaining = 180;
        movement.behavior = 0;
        saved->SetMovementState(&movement);
        SetBehavior(GetBehavior(), facing);
        break;
    }
    case BarnAnimal::STATE_APPROACH: {
        AnimalApproachPayload & approach = saved->approach;
        u32 remaining = approach.frames_remaining;
        if (remaining != 0)
            --remaining;
        u32 retarget = approach.retarget_frames;
        if (retarget != 0)
            --retarget;
        if (remaining != 0 && player != nullptr && player->GetMap() == map) {
            i32 x = (GetQ16X() >> 16);
            i32 y = (GetQ16Y() >> 16);
            i32 target_x = (player->GetQ16X() >> 16);
            i32 target_y = (player->GetQ16Y() >> 16);
            if (abs(target_x - x) >= 16 || abs(target_y - y) >= 16) {
                if (retarget == 0 || (abs(approach.last_target_x - x) < 16
                    && abs(approach.last_target_y - y) < 16)) {
                    u32 direction = GetFacing();
                    direction = SelectApproachFacing(x, y, target_x, target_y, bounds, direction);
                    SetBehavior(1, direction);
                    retarget = RandomBelow(30) + 1;
                    approach.last_target_x = target_x;
                    approach.last_target_y = target_y;
                }
                approach.frames_remaining = remaining;
                approach.retarget_frames = retarget;
                break;
            }
        }
        BarnAnimalMovementState movement;
        movement.frames_remaining = 180;
        movement.behavior = 0;
        saved->SetMovementState(&movement);
        SetBehavior(GetBehavior(), facing);
        break;
    }
    case BarnAnimal::STATE_PUSHED: {
        BarnAnimalMovementState & movement = saved->movement;
        u32 direction = facing;
        i32 x = (GetQ16X() >> 16);
        i32 y = (GetQ16Y() >> 16);
        if (map == MAP_BARN && direction == FACING_DOWN) {
            Vec2 const & inside = Barn::method_0800CE58();
            if (AnimalActorDistance(inside.y, y - 8) < 8) {
                Vec2 const & outside = Farm::GetBarnExitPosition();
                AEntity::SetLocation(MAP_FARM, outside.x, outside.y + 16);
            }
        } else if (map == MAP_FARM && direction == FACING_UP) {
            Vec2 const & outside = Farm::GetBarnExitPosition();
            if (abs(outside.x - x) < 16 && AnimalActorDistance(outside.y, y + 8) < 8) {
                Vec2 const & inside = Barn::method_0800CE58();
                AEntity::SetLocation(MAP_BARN, inside.x, inside.y - 32);
                saved->ResetCurrentOutdoorMinutes();
            }
        }
        u32 remaining = movement.frames_remaining;
        if (remaining != 0)
            movement.frames_remaining = remaining - 1;
        else {
            BarnAnimalMovementState next;
            next.frames_remaining = 180;
            next.behavior = 0;
            saved->SetMovementState(&next);
            SetBehavior(GetBehavior(), facing);
        }
        break;
    }
    }
    ApplyMovement(&bounds);
    UpdateAnimalActorVisual(*this);
}

void CowActor::SetBehavior(u32 behavior, u32 direction)
{
    SetAnimIfChanged(GetBehaviorAnimation(behavior));
    SetFacingIfChanged(direction);
    SetMovementSpeed(GetBehaviorMoveSpeed(behavior));
    if (behavior != last_behavior) {
        i32 effect = -1;
        if (behavior == 4)
            effect = 8;
        if (effect >= 0)
            StartActorSpriteEffect(*this, effect, true);
        else
            StopActorSpriteEffect(*this);
    }
    last_behavior = behavior;
}

u32 CowActor::GetBehavior() const
{
    return GetBarnAnimalBehavior(*livestock);
}

u32 CowActor::GetBehaviorAnimation(u32 behavior) const
{
    bool pregnant = false;
    if (livestock->IsPregnant())
        pregnant = livestock->GetDaysPregnant() != 0;
    return gCowBehaviorAnimations[pregnant ? 3 : livestock->GetGrowthStage()][behavior];
}

i32 CowActor::GetBehaviorMoveSpeed(u32 behavior) const
{
    switch (behavior) {
    case 1:
        return 0x8000;
    default:
        return 0;
    }
}

void CowActor::RespondToBell(Location const & origin)
{
    if (origin.GetMap() == GetMap() && !livestock->IsPregnant()) {
        u32 affection = livestock->GetAffection();
        i32 radius = CalculateAnimalResponseRadius(affection);
        i32 pixel_x = GetQ16X() >> 16;
        i32 dx = origin.GetX() - pixel_x;
        i32 pixel_y = GetQ16Y() >> 16;
        i32 dy = origin.GetY() - pixel_y;
        if (dx * dx + dy * dy <= radius * radius) {
            u32 chance;
            if (livestock->IsSick())
                chance = 30;
            else
                chance = livestock->IsUnhappy() ? 70 : 100;
            if (RandomBelow(100) < chance) {
                AnimalApproachPayload command;
                command.frames_remaining = static_cast<u16>(480 + affection * 960 / 256);
                command.retarget_frames = 0;
                livestock->SetApproachState(&command);
                SetBehavior(GetBehavior(), facing);
            }
        }
    }
}

void CowActor::vfunc_40()
{
    if (livestock->state == BarnAnimal::STATE_PUSHED) {
        BarnAnimalMovementState command;
        command.frames_remaining = 180;
        command.behavior = 0;
        livestock->SetMovementState(&command);
        SetBehavior(GetBehavior(), facing);
    }
}

bool CowActor::CanBeHit() const
{
    return true;
}

bool CowActor::CanReceiveCowMiraclePotion() const
{
    return !livestock->IsPregnant() && livestock->CanBeMadePregnant();
}

bool CowActor::CanBeBrushed() const
{
    return !livestock->HasBeenBrushedToday();
}

bool CowActor::CanBeMilked() const
{
    return livestock->CanBeMilked();
}

bool CowActor::IsSick() const
{
    return livestock->IsSick();
}

bool CowActor::CanBeAttackedByWildDog() const
{
    bool allowed = false;
    if (location_map == MAP_FARM && !livestock->IsSick() && !livestock->IsUnhappy())
        allowed = true;
    return allowed;
}

void CowActor::ReactToToolHit()
{
    if (!livestock->IsPregnant()) {
        AnimalReactionPayload command;
        command.bits.frames_remaining = 240 + RandomBelow(120);
        command.bits.retreat_frames = 60;
        command.bits.target_is_dog = 0;
        command.bits.retarget_frames = 0;
        livestock->SetReaction(&command);
        SetBehavior(GetBehavior(), facing);
    }
    livestock->SubtractAffection(10);
    livestock->SetUnhappy();
    StartActorSpriteEffect(*this, 0, false);
    RequestSound(AUDIO_SEQUENCE_162);
}

void CowActor::StartCowPregnancy()
{
    livestock->StartPregnancy();
}

void CowActor::Brush()
{
    if (!livestock->HasBeenBrushedToday()) {
        livestock->AddAffection(1);
        livestock->SetBrushed();
    }
    if (livestock->IsUnhappy() && RandomBelow(100) < 30)
        livestock->ResetUnhappy();
    if (!livestock->IsSick()) {
        StartActorSpriteEffect(*this, 1, false);
        RequestSound(AUDIO_SFX_COW_MOO);
    }
}

Livestock::ProductRank CowActor::Milk()
{
    StartActorSpriteEffect(*this, 1, false);
    RequestSound(AUDIO_SFX_COW_MOO);
    return livestock->ConsumeProduct();
}

void CowActor::CureSickness()
{
    livestock->ResetSick();
    if (livestock->IsUnhappy())
        livestock->ResetUnhappy();
}

void CowActor::ReactToDogAttack()
{
    if (!livestock->IsPregnant()) {
        AnimalReactionPayload command;
        command.bits.frames_remaining = 240 + RandomBelow(120);
        command.bits.retreat_frames = 60;
        command.bits.target_is_dog = 1;
        command.bits.retarget_frames = 0;
        livestock->SetReaction(&command);
        SetBehavior(GetBehavior(), facing);
    }
    livestock->SubtractAffection(10);
    livestock->SetUnhappy();
    StartActorSpriteEffect(*this, 0, false);
    RequestSound(AUDIO_SEQUENCE_162);
}

void CowActor::RespondToPush(u32 direction, u32 frames)
{
    if (!livestock->IsPregnant() && frames >= 60) {
        SetFacingIfChanged(direction);
        UnkBarnAnimal2C command;
        command.unk_00 = 60;
        livestock->SetPushedState(&command);
        SetBehavior(GetBehavior(), facing);
    }
}

extern "C" u32 GetCowAuxRenderProfile(u32 growth_stage)
{
    switch (growth_stage)
    {
    case Cow::STAGE_0:
    case Cow::STAGE_1:
        return ENTITY_AUX_RENDER_DEFAULT;
    case Cow::STAGE_2:
        return ENTITY_AUX_RENDER_LIVESTOCK;
    }
    return ENTITY_AUX_RENDER_DEFAULT;
}

extern "C" u32 GetCowEffectOffsetKind(u32 growth_stage)
{
    switch (growth_stage)
    {
    case Cow::STAGE_0:
        return 9;
    case Cow::STAGE_1:
        return 0xB;
    case Cow::STAGE_2:
        return 0xC;
    }
    return 9;
}

EntityVisualController * CowActor::CreateVisualController()
{
    u32 growth = livestock->GetGrowthStage();
    EntitySpriteController * controller = new EntitySpriteController(this, 4, 12,
        GetCowAuxRenderProfile(growth), GetCowEffectOffsetKind(growth), 0, false);
    EntityVisualController * visual = controller;
    if (last_behavior == 4)
        StartEntitySpriteEffect(controller, 8, ENTITY_SPRITE_EFFECT_PERSISTENT);
    return visual;
}

SheepActor::SheepActor(GameObject * world, Sheep * saved)
    : AnimalActor(world, saved->GetLocation(), 0x921)
{
    livestock = saved;

    SetBehavior(GetBehavior(), facing);
}

SheepActor::~SheepActor()
{
    livestock->SetLocation(GetLocation());
}

void SheepActor::PauseMovement(u32 frames)
{
    BarnAnimalMovementState command;
    command.frames_remaining = frames;
    command.behavior = 0;
    livestock->SetMovementState(&command);
    SetBehavior(GetBehavior(), facing);
}

void SheepActor::Update(EntityUpdateContext const & context)
{
    GameObject & world = *GetGameWorld(*this);
    Sheep * saved = livestock;
    u32 map = GetMap();
    if (map == MAP_FARM && context.minute_advanced) {
        u32 previous = saved->GetCurrentOutdoorMinutes();
        saved->AddOutdoorMinutes(1);
        u32 current = saved->GetCurrentOutdoorMinutes();
        if (previous < 180 && current >= 180
            && world.GetClock()->weather_today != 0 && !saved->IsUnhappy())
            saved->SetUnhappy();
        if (previous < 240 && current >= 240) {
            if (world.GrazeNearestMatureGrass(Vec2((GetQ16X() >> 16), (GetQ16Y() >> 16))))
                saved->SetFed();
        }
        if (previous < 300 && current >= 300 && world.GetClock()->weather_today == 0) {
            if (saved->IsUnhappy() && RandomBelow(100) < 30)
                saved->ResetUnhappy();
            saved->AddAffection(1);
        }
    }
    MapTerrainView const & terrain = world.GetMapTerrain(map);
    Box const & box = GetBox();
    ActorMovementBounds bounds(terrain, box, 16);
    AEntity * player = world.GetEntity(ENTITY_PLAYER);
    AEntity * basket = world.GetEntity(ENTITY_BASKET);
    if (player != nullptr && player->GetMap() == map)
        bounds.ClipAgainstBox(player->GetBox(), 0);
    if (basket != nullptr && basket->GetMap() == map)
        bounds.ClipAgainstBox(basket->GetBox(), 0);
    switch (static_cast<i32>(saved->state)) {
    case BarnAnimal::STATE_MOVEMENT: {
        BarnAnimalMovementState & movement = saved->movement;
        u32 remaining = movement.frames_remaining;
        if (remaining != 0) {
            i32 dx = x_speed_q16;
            i32 dy = y_speed_q16;
            bool blocked = (dx < 0 && bounds.GetLeft() > -16)
                || (dx > 0 && bounds.GetRight() < 16)
                || (dy < 0 && bounds.GetUp() > -16)
                || (dy > 0 && bounds.GetDown() < 16);
            if (blocked)
                remaining = 0;
            else
                --remaining;
        } else if (IsAnimationComplete()) {
            u32 hour = world.GetClock()->calendar.time.clock_hour;
            u32 night = hour - 6 > 14;
            ActorBehaviorTiming const (*profile)[2][7] = gSheepBehaviorTimings[night];
            i32 sick = saved->IsSick();
            ActorBehaviorTiming const * table = profile[saved->IsPregnant() ? 3 : saved->IsSheared() ? 2 : saved->GetGrowthStage()][sick];
            u32 behavior = SelectActorBehaviorTimingIndex(table, 7);
            ActorBehaviorTiming const & timing = table[behavior];
            remaining = SelectAnimalBehaviorDuration(timing, 60);
            u32 direction = facing;
            u32 relative = RandomBelow(4);
            if (relative != 0 && relative != 3)
                direction = GetRelativeFacing(direction, relative);
            SetBehavior(behavior, direction);
            movement.behavior = behavior;
        }
        movement.frames_remaining = remaining;
        break;
    }
    case BarnAnimal::STATE_REACTION: {
        AnimalReactionPayload & reaction = saved->reaction;
        u32 remaining = reaction.bits.frames_remaining;
        if (remaining != 0)
            --remaining;
        AnimalReactionPayload::WordBits const flags = saved->reaction.word_bits;
        u32 retreat = flags.retreat_frames;
        if (retreat != 0)
            --retreat;
        u32 retarget = reaction.bits.retarget_frames;
        if (retarget != 0)
            --retarget;
        if (remaining != 0) {
            AEntity * target = flags.target_is_dog ? world.GetEntity(ENTITY_FRISBEE) : player;
            if (target != nullptr && target->GetMap() == map) {
                if (retarget == 0) {
                    i32 x = (GetQ16X() >> 16);
                    i32 y = (GetQ16Y() >> 16);
                    i32 target_x = (target->GetQ16X() >> 16);
                    i32 target_y = (target->GetQ16Y() >> 16);
                    u32 behavior = retreat ? 6 : 1;
                    u32 direction = GetFacing();
                    direction = SelectRetreatFacing(x, y, target_x, target_y, bounds, direction);
                    SetBehavior(behavior, direction);
                    retarget = RandomBelow(30) + 1;
                }
                reaction.bits.frames_remaining = remaining;
                reaction.bits.retreat_frames = retreat;
                reaction.bits.retarget_frames = retarget;
                break;
            }
        }
        BarnAnimalMovementState movement;
        movement.frames_remaining = 180;
        movement.behavior = 0;
        saved->SetMovementState(&movement);
        SetBehavior(GetBehavior(), facing);
        break;
    }
    case BarnAnimal::STATE_APPROACH: {
        AnimalApproachPayload & approach = saved->approach;
        u32 remaining = approach.frames_remaining;
        if (remaining != 0)
            --remaining;
        u32 retarget = approach.retarget_frames;
        if (retarget != 0)
            --retarget;
        if (remaining != 0 && player != nullptr && player->GetMap() == map) {
            i32 x = (GetQ16X() >> 16);
            i32 y = (GetQ16Y() >> 16);
            i32 target_x = (player->GetQ16X() >> 16);
            i32 target_y = (player->GetQ16Y() >> 16);
            if (abs(target_x - x) >= 16 || abs(target_y - y) >= 16) {
                if (retarget == 0 || (abs(approach.last_target_x - x) < 16
                    && abs(approach.last_target_y - y) < 16)) {
                    u32 direction = GetFacing();
                    direction = SelectApproachFacing(x, y, target_x, target_y, bounds, direction);
                    SetBehavior(1, direction);
                    retarget = RandomBelow(30) + 1;
                    approach.last_target_x = target_x;
                    approach.last_target_y = target_y;
                }
                approach.frames_remaining = remaining;
                approach.retarget_frames = retarget;
                break;
            }
        }
        BarnAnimalMovementState movement;
        movement.frames_remaining = 180;
        movement.behavior = 0;
        saved->SetMovementState(&movement);
        SetBehavior(GetBehavior(), facing);
        break;
    }
    case BarnAnimal::STATE_PUSHED: {
        BarnAnimalMovementState & movement = saved->movement;
        u32 direction = facing;
        i32 x = (GetQ16X() >> 16);
        i32 y = (GetQ16Y() >> 16);
        if (map == MAP_BARN && direction == FACING_DOWN) {
            Vec2 const & inside = Barn::method_0800CE58();
            if (AnimalActorDistance(inside.y, y - 8) < 8) {
                Vec2 const & outside = Farm::GetBarnExitPosition();
                AEntity::SetLocation(MAP_FARM, outside.x, outside.y + 16);
            }
        } else if (map == MAP_FARM && direction == FACING_UP) {
            Vec2 const & outside = Farm::GetBarnExitPosition();
            if (abs(outside.x - x) < 16 && AnimalActorDistance(outside.y, y + 8) < 8) {
                Vec2 const & inside = Barn::method_0800CE58();
                AEntity::SetLocation(MAP_BARN, inside.x, inside.y - 32);
                saved->ResetCurrentOutdoorMinutes();
            }
        }
        u32 remaining = movement.frames_remaining;
        if (remaining != 0)
            movement.frames_remaining = remaining - 1;
        else {
            BarnAnimalMovementState next;
            next.frames_remaining = 180;
            next.behavior = 0;
            saved->SetMovementState(&next);
            SetBehavior(GetBehavior(), facing);
        }
        break;
    }
    }
    ApplyMovement(&bounds);
    UpdateAnimalActorVisual(*this);
}

void SheepActor::SetBehavior(u32 behavior, u32 direction)
{
    SetAnimIfChanged(GetBehaviorAnimation(behavior));
    SetFacingIfChanged(direction);
    SetMovementSpeed(GetBehaviorMoveSpeed(behavior));
    if (behavior != last_behavior) {
        i32 effect = -1;
        if (behavior == 4)
            effect = 8;
        if (effect >= 0)
            StartActorSpriteEffect(*this, effect, true);
        else
            StopActorSpriteEffect(*this);
    }
    last_behavior = behavior;
}

u32 SheepActor::GetBehavior() const
{
    return GetBarnAnimalBehavior(*livestock);
}

u32 SheepActor::GetBehaviorAnimation(u32 behavior) const
{
    bool pregnant = false;
    if (livestock->IsPregnant())
        pregnant = livestock->GetDaysPregnant() != 0;
    return gSheepBehaviorAnimations[pregnant ? 3 : livestock->IsSheared() ? 2 : livestock->GetGrowthStage()][behavior];
}

i32 SheepActor::GetBehaviorMoveSpeed(u32 behavior) const
{
    switch (behavior) {
    case 1:
        return 0x8000;
    default:
        return 0;
    }
}

void SheepActor::RespondToBell(Location const & origin)
{
    if (origin.GetMap() == GetMap() && !livestock->IsPregnant()) {
        i32 radius = CalculateAnimalResponseRadius(livestock->GetAffection());
        i32 pixel_x = GetQ16X() >> 16;
        i32 dx = origin.GetX() - pixel_x;
        i32 pixel_y = GetQ16Y() >> 16;
        i32 dy = origin.GetY() - pixel_y;
        if (dx * dx + dy * dy <= radius * radius) {
            u32 chance;
            if (livestock->IsSick())
                chance = 30;
            else
                chance = livestock->IsUnhappy() ? 70 : 100;
            if (RandomBelow(100) < chance) {
                AnimalApproachPayload command;
                command.frames_remaining = static_cast<u16>(480 + livestock->GetAffection() * 960 / 256);
                command.retarget_frames = 0;
                livestock->SetApproachState(&command);
                SetBehavior(GetBehavior(), facing);
            }
        }
    }
}

void SheepActor::vfunc_40()
{
    if (livestock->state == BarnAnimal::STATE_PUSHED) {
        BarnAnimalMovementState command;
        command.frames_remaining = 180;
        command.behavior = 0;
        livestock->SetMovementState(&command);
        SetBehavior(GetBehavior(), facing);
    }
}

bool SheepActor::CanBeHit() const
{
    return true;
}

bool SheepActor::CanReceiveSheepMiraclePotion() const
{
    return !livestock->IsPregnant() && livestock->CanBeMadePregnant();
}

bool SheepActor::CanBeBrushed() const
{
    return !livestock->HasBeenBrushedToday();
}

bool SheepActor::CanBeSheared() const
{
    return livestock->CanBeSheared();
}

bool SheepActor::IsSick() const
{
    return livestock->IsSick();
}

bool SheepActor::CanBeAttackedByWildDog() const
{
    bool allowed = false;
    if (location_map == MAP_FARM && !livestock->IsSick() && !livestock->IsUnhappy())
        allowed = true;
    return allowed;
}

void SheepActor::ReactToToolHit()
{
    if (!livestock->IsPregnant()) {
        AnimalReactionPayload command;
        command.bits.frames_remaining = 240 + RandomBelow(120);
        command.bits.retreat_frames = 60;
        command.bits.target_is_dog = 0;
        command.bits.retarget_frames = 0;
        livestock->SetReaction(&command);
        SetBehavior(GetBehavior(), facing);
    }
    livestock->SubtractAffection(10);
    livestock->SetUnhappy();
    StartActorSpriteEffect(*this, 0, false);
    RequestSound(AUDIO_SEQUENCE_164);
}

void SheepActor::StartSheepPregnancy()
{
    livestock->StartPregnancy();
}

void SheepActor::Brush()
{
    if (!livestock->HasBeenBrushedToday()) {
        livestock->AddAffection(1);
        livestock->SetBrushed();
    }
    if (livestock->IsUnhappy() && RandomBelow(100) < 30)
        livestock->ResetUnhappy();
    if (!livestock->IsSick()) {
        StartActorSpriteEffect(*this, 1, false);
        RequestSound(AUDIO_SFX_SHEEP_BLEAT);
    }
}

Livestock::ProductRank SheepActor::Shear()
{
    StartActorSpriteEffect(*this, 1, false);
    RequestSound(AUDIO_SFX_SHEEP_BLEAT);
    Livestock::ProductRank rank = livestock->ConsumeProduct();
    SetAnimIfChanged(GetBehaviorAnimation(last_behavior));
    return rank;
}

void SheepActor::CureSickness()
{
    livestock->ResetSick();
    if (livestock->IsUnhappy())
        livestock->ResetUnhappy();
}

void SheepActor::ReactToDogAttack()
{
    if (!livestock->IsPregnant()) {
        AnimalReactionPayload command;
        command.bits.frames_remaining = 240 + RandomBelow(120);
        command.bits.retreat_frames = 60;
        command.bits.target_is_dog = 1;
        command.bits.retarget_frames = 0;
        livestock->SetReaction(&command);
        SetBehavior(GetBehavior(), facing);
    }
    livestock->SubtractAffection(10);
    livestock->SetUnhappy();
    StartActorSpriteEffect(*this, 0, false);
    RequestSound(AUDIO_SEQUENCE_164);
}

void SheepActor::RespondToPush(u32 direction, u32 frames)
{
    if (!livestock->IsPregnant() && frames >= 60) {
        SetFacingIfChanged(direction);
        UnkBarnAnimal2C command;
        command.unk_00 = 60;
        livestock->SetPushedState(&command);
        SetBehavior(GetBehavior(), facing);
    }
}

extern "C" u32 GetSheepAuxRenderProfile(u32 growth_stage)
{
    switch (growth_stage)
    {
    case Sheep::STAGE_0:
        return ENTITY_AUX_RENDER_DEFAULT;
    case Sheep::STAGE_1:
        return ENTITY_AUX_RENDER_LIVESTOCK;
    default:
        return ENTITY_AUX_RENDER_DEFAULT;
    }
}

extern "C" u32 GetSheepEffectOffsetKind(u32 growth_stage)
{
    switch (growth_stage)
    {
    case Sheep::STAGE_0:
        return 0xA;
    case Sheep::STAGE_1:
        return 0xD;
    }
    return 0xA;
}

EntityVisualController * SheepActor::CreateVisualController()
{
    u32 growth = livestock->GetGrowthStage();
    EntitySpriteController * controller = new EntitySpriteController(this, 4, 11,
        GetSheepAuxRenderProfile(growth), GetSheepEffectOffsetKind(growth), 0, false);
    EntityVisualController * visual = controller;
    if (last_behavior == 4)
        StartEntitySpriteEffect(controller, 8, ENTITY_SPRITE_EFFECT_PERSISTENT);
    return visual;
}

extern "C" Box func_08024308(i32 x, i32 y)
{
    return Box(-7, -4, 7, 5, x, y);
}

extern "C" Box func_0802431C(i32 x, i32 y)
{
    return Box(-7, -4, 7, 5, x, y);
}

void AnimalActor::Update(EntityUpdateContext const & context)
{
    UpdateAnimalActorVisual(*this);
}

EC Box MakeAnimalActorBounds(i32 x, i32 y)
{
    return Box(-7, -9, 7, 5, x, y);
}

#include FOMT_TEXT_INCLUDE(animal_actor.cc)

ActorBehaviorTiming const gDogBehaviorTimings[2][2][13] ALIGN(1)
    = {
    {
        {
            { 10, 1, 2, 0 }, { 30, 1, 2, 0 }, { 10, 1, 2, 0 },
            {  5, 1, 1, 0 }, { 10, 1, 1, 0 }, { 10, 1, 2, 0 },
            {  5, 1, 1, 0 }, { 10, 1, 2, 0 }, {  5, 1, 4, 0 },
            {  0, 0, 0, 0 }, {  5, 1, 1, 0 }, {  0, 0, 0, 0 },
            {  0, 0, 0, 0 },
        },
        {
            { 10, 1, 2, 0 }, { 30, 1, 2, 0 }, { 10, 1, 2, 0 },
            {  5, 1, 1, 0 }, {  5, 1, 1, 0 }, { 10, 1, 2, 0 },
            {  5, 1, 1, 0 }, { 10, 1, 2, 0 }, {  5, 1, 4, 0 },
            {  0, 0, 0, 0 }, {  5, 1, 1, 0 }, {  5, 1, 2, 0 },
            {  0, 0, 0, 0 },
        },
    },
    {
        {
            {  5, 1, 2, 0 }, { 25, 1, 2, 0 }, {  0, 0, 0, 0 },
            {  0, 0, 0, 0 }, {  0, 0, 0, 0 }, {  0, 0, 0, 0 },
            {  0, 0, 0, 0 }, { 10, 5, 3, 0 }, { 60, 8, 4, 0 },
            {  0, 0, 0, 0 }, {  0, 0, 0, 0 }, {  0, 0, 0, 0 },
            {  0, 0, 0, 0 },
        },
        {
            {  5, 1, 2, 0 }, { 25, 1, 2, 0 }, {  0, 0, 0, 0 },
            {  0, 0, 0, 0 }, {  0, 0, 0, 0 }, {  0, 0, 0, 0 },
            {  0, 0, 0, 0 }, { 10, 5, 3, 0 }, { 60, 8, 4, 0 },
            {  0, 0, 0, 0 }, {  0, 0, 0, 0 }, {  0, 0, 0, 0 },
            {  0, 0, 0, 0 },
        },
    },
};

u16 const gDogBehaviorAnimations[2][13] ALIGN(1) = {
    {
        0x03AE, 0x03B2, 0x03B6, 0x03BA, 0x03BE, 0x03C2, 0x03C6,
        0x03CA, 0x03CE, 0x03D2, 0x03D6, 0x0370, 0x0375,
    },
    {
        0x0338, 0x033C, 0x0340, 0x0344, 0x0348, 0x034C, 0x0350,
        0x0354, 0x0358, 0x035C, 0x0360, 0x0370, 0x0375,
    },
};

ActorBehaviorTiming const gHorseBehaviorTimings[2][2][7] ALIGN(1) = {
    {
        {
            { 20, 1, 1, 0 },
            { 30, 1, 2, 0 },
            { 20, 1, 2, 0 },
            { 10, 1, 1, 0 },
            { 10, 1, 2, 0 },
            { 10, 1, 2, 0 },
            {  0, 0, 0, 0 }
        },
        {
            { 20, 1, 1, 0 },
            { 30, 1, 2, 0 },
            { 20, 1, 2, 0 },
            { 10, 1, 1, 0 },
            { 10, 1, 2, 0 },
            { 10, 1, 2, 0 },
            {  0, 0, 0, 0 }
        }
    },
    {
        {
            { 10, 5, 3, 0 },
            {  0, 1, 1, 0 },
            {  0, 1, 1, 0 },
            {  0, 1, 1, 0 },
            { 80, 8, 4, 0 },
            { 10, 5, 3, 0 },
            {  0, 0, 0, 0 }
        },
        {
            { 10, 5, 3, 0 },
            {  0, 1, 1, 0 },
            {  0, 1, 1, 0 },
            {  0, 1, 1, 0 },
            { 80, 8, 4, 0 },
            { 10, 5, 3, 0 },
            {  0, 0, 0, 0 }
        }
    }
};

u16 const gHorseBehaviorAnimations[2][7] ALIGN(1) = {
    { 0x079A, 0x079E, 0x07A2, 0x07A6, 0x07AA, 0x07AE, 0x0792 },
    { 0x077A, 0x077E, 0x0782, 0x0786, 0x078A, 0x078E, 0x0792 },
};

ActorBehaviorTiming const gChickenBehaviorTimings[2][2][2][5] = {
    {
        {
            {
                {  40, 1, 2, 0 },
                {  60, 1, 2, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
            },
            {
                {  70, 1, 2, 0 },
                {  30, 1, 2, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
            },
        },
        {
            {
                {  10, 1, 2, 0 },
                {  50, 1, 2, 0 },
                {  30, 1, 2, 0 },
                {  10, 1, 2, 0 },
                {   0, 0, 0, 0 },
            },
            {
                {  10, 1, 2, 0 },
                {  10, 1, 2, 0 },
                {  30, 1, 2, 0 },
                {  50, 1, 2, 0 },
                {   0, 0, 0, 0 },
            },
        },
    },
    {
        {
            {
                {  70, 5, 3, 0 },
                {  30, 1, 2, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
            },
            {
                {  80, 5, 3, 0 },
                {  20, 1, 2, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
            },
        },
        {
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
            },
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
            },
        },
    },
};

u16 const gChickenBehaviorAnimations[2][5] = {
    { 0x0735, 0x0739, 0x0735, 0x0735, 0x0735 },
    { 0x071C, 0x0720, 0x0724, 0x072C, 0x0728 },
};

ActorBehaviorTiming const gCowBehaviorTimings[2][4][2][7] = {
    {
        {
            {
                {  10, 1, 2, 0 },
                {  45, 1, 2, 0 },
                {  30, 1, 2, 0 },
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {  15, 1, 2, 0 },
                {  30, 3, 2, 0 },
                {  40, 3, 2, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {  10, 1, 2, 0 },
                {  45, 1, 2, 0 },
                {  30, 1, 2, 0 },
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {  15, 1, 2, 0 },
                {  30, 3, 2, 0 },
                {  40, 3, 2, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {  10, 1, 2, 0 },
                {  45, 1, 2, 0 },
                {  30, 1, 2, 0 },
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {  15, 1, 2, 0 },
                {  30, 3, 2, 0 },
                {  40, 3, 2, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {  50, 3, 2, 0 },
                {   0, 0, 0, 0 },
                {  30, 1, 1, 0 },
                {  10, 3, 2, 0 },
                {  20, 1, 1, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {  10, 1, 1, 0 },
                {   0, 0, 0, 0 },
                {  10, 1, 1, 0 },
                {  30, 3, 2, 0 },
                {  50, 5, 3, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        }
    },
    {
        {
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        }
    }
};

u16 const gCowBehaviorAnimations[4][7] = {
    { 0x02FC, 0x0300, 0x0304, 0x0308, 0x030C, 0x0310, 0x0314 },
    { 0x02C8, 0x02CC, 0x02D0, 0x02D4, 0x02D8, 0x02DC, 0x02E0 },
    { 0x02AC, 0x02B0, 0x02B4, 0x02B8, 0x02BC, 0x02C0, 0x02C4 },
    { 0x02E4, 0x02B0, 0x02E8, 0x02EC, 0x02F0, 0x02F4, 0x02F8 },
};

ActorBehaviorTiming const gSheepBehaviorTimings[2][4][2][7] = {
    {
        {
            {
                {  10, 1, 2, 0 },
                {  45, 1, 2, 0 },
                {  30, 1, 2, 0 },
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {  15, 1, 2, 0 },
                {  30, 3, 2, 0 },
                {  40, 3, 2, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {  10, 1, 2, 0 },
                {  45, 1, 2, 0 },
                {  30, 1, 2, 0 },
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {  15, 1, 2, 0 },
                {  30, 3, 2, 0 },
                {  40, 3, 2, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {  10, 1, 2, 0 },
                {  45, 1, 2, 0 },
                {  30, 1, 2, 0 },
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {  10, 1, 2, 0 },
                {   5, 1, 1, 0 },
                {  15, 1, 2, 0 },
                {  30, 3, 2, 0 },
                {  40, 3, 2, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {  50, 3, 2, 0 },
                {   0, 0, 0, 0 },
                {  30, 1, 1, 0 },
                {  10, 3, 2, 0 },
                {  20, 1, 1, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {  10, 1, 1, 0 },
                {   0, 0, 0, 0 },
                {  10, 1, 1, 0 },
                {  30, 3, 2, 0 },
                {  50, 5, 3, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        }
    },
    {
        {
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        },
        {
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            },
            {
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 },
                { 100, 9, 0, 0 },
                {   0, 0, 0, 0 },
                {   0, 0, 0, 0 }
            }
        }
    }
};

u16 const gSheepBehaviorAnimations[4][7] = {
    { 0x096D, 0x0971, 0x0975, 0x0979, 0x097D, 0x0981, 0x0985 },
    { 0x091D, 0x0921, 0x0925, 0x0929, 0x092D, 0x0931, 0x0935 },
    { 0x0939, 0x093D, 0x0941, 0x0945, 0x0949, 0x094D, 0x0951 },
    { 0x0955, 0x0921, 0x0959, 0x095D, 0x0961, 0x0965, 0x0969 },
};
