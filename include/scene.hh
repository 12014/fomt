#ifndef SCENE_HH
#define SCENE_HH

#include "prelude.h"

struct AScene;
struct SceneTransition;
struct SceneOwner;
struct SceneTransitionOwner;
struct GameSceneState;
struct FestivalAnimalSelectionCore;

EXTERN_C
SceneTransitionOwner RunGameSceneState(GameSceneState * state);
SceneTransitionOwner RunFestivalAnimalSelectionCore(FestivalAnimalSelectionCore * core);
EXTERN_C_END

// The two-word conversion record holds a reference to the erased pointer slot
// and a cached typed value. Clearing the source does not discard that value.
// These are scene ownership types, not operations on the generic SmartPtr.
struct SceneOwnerTransfer
{
    void * & source;
    AScene * value;

    SceneOwnerTransfer(void * & owner, AScene * scene)
        : source(owner), value(scene) {}
    AScene * release() const;
};

// Owns a scene's core object. The native scene destructors destroy their core
// implicitly, right after the continuation, so the member needs a destructor of
// its own. Defined here (a header without a #pragma implementation companion) so
// the inline bodies are not duplicated into a separate implementation object.
template <class T>
struct SceneCoreOwner {
    explicit SceneCoreOwner(T * input = nullptr) : value(input) {}
    ~SceneCoreOwner() { delete value; }
    T * value;
};


struct SceneTransitionOwnerTransfer
{
    void * & source;
    SceneTransition * value;

    SceneTransitionOwnerTransfer(void * & owner, SceneTransition * transition)
        : source(owner), value(transition) {}
    SceneTransition * release() const;
};

// Each owner stores one erased pointer word and exposes a typed interface.
// The transfer record refers to this word, not to the surrounding owner.
struct SceneOwner
{
    void * value;

    // Define the helper before its use by the transfer-copy constructor so
    // the old compiler can inline that constructor without an outlined call.
    AScene * release()
    {
        AScene * scene = static_cast<AScene *>(value);
        value = nullptr;
        return scene;
    }

    explicit SceneOwner(AScene * scene = nullptr) : value(scene) {}
    SceneOwner(SceneOwner & other) : value(other.release()) {}
    SceneOwner(SceneOwnerTransfer transfer);
    ~SceneOwner();

    SceneOwner & operator=(SceneOwner & other);
    SceneOwner & operator=(AScene * scene);
    AScene * get() const { return static_cast<AScene *>(value); }
    AScene * operator->() const { return static_cast<AScene *>(value); }
    void reset(AScene * scene = nullptr);
    operator SceneOwnerTransfer()
    {
        return SceneOwnerTransfer(value, static_cast<AScene *>(value));
    }
};

struct SceneTransitionOwner
{
private:
    friend SceneTransitionOwner RunGameSceneState(GameSceneState *);
    friend SceneTransitionOwner RunFestivalAnimalSelectionCore(FestivalAnimalSelectionCore *);
    // These handoffs reserve the return slot before the next scene is known.
    // Each installs the pointer before returning.
    enum Construction { Pending };
    explicit SceneTransitionOwner(Construction) {}

public:
    void * value;

    // As with SceneOwner, define the release helper before the transfer-copy
    // constructor so the old compiler can inline that ordinary copy.
    SceneTransition * release()
    {
        SceneTransition * transition = static_cast<SceneTransition *>(value);
        value = nullptr;
        return transition;
    }

    explicit SceneTransitionOwner(SceneTransition * transition = nullptr) : value(transition) {}
    SceneTransitionOwner(SceneTransitionOwner & other) : value(other.release()) {}
    SceneTransitionOwner(SceneTransitionOwnerTransfer transfer);
    ~SceneTransitionOwner();

    SceneTransitionOwner & operator=(SceneTransition * transition);
    SceneTransition * get() const { return static_cast<SceneTransition *>(value); }
    SceneTransition * operator->() const { return static_cast<SceneTransition *>(value); }
    operator SceneTransitionOwnerTransfer()
    {
        return SceneTransitionOwnerTransfer(value, static_cast<SceneTransition *>(value));
    }
};

// The second-stage object chooses the next scene through virtual slot +0x0C.
struct SceneTransition
{
    virtual ~SceneTransition();
    virtual SceneOwner CreateScene() = 0;
};

struct AScene
{
    virtual ~AScene();
    virtual SceneTransitionOwner Run() = 0;
};

inline SceneOwner::~SceneOwner() { delete static_cast<AScene *>(value); }

inline AScene * SceneOwnerTransfer::release() const
{
    source = nullptr;
    return value;
}

inline SceneOwner::SceneOwner(SceneOwnerTransfer transfer)
    : value(transfer.release()) {}

inline SceneOwner & SceneOwner::operator=(SceneOwner & other)
{
    AScene * scene = other.release();
    if (scene != value)
        delete static_cast<AScene *>(value);
    value = scene;
    return *this;
}

inline SceneOwner & SceneOwner::operator=(AScene * scene)
{
    if (scene != value)
        delete static_cast<AScene *>(value);
    value = scene;
    return *this;
}

inline void SceneOwner::reset(AScene * scene)
{
    if (value != scene)
    {
        delete static_cast<AScene *>(value);
        value = scene;
    }
}

inline SceneTransitionOwner::~SceneTransitionOwner() { delete static_cast<SceneTransition *>(value); }

inline SceneTransition * SceneTransitionOwnerTransfer::release() const
{
    source = nullptr;
    return value;
}

inline SceneTransitionOwner::SceneTransitionOwner(SceneTransitionOwnerTransfer transfer)
    : value(transfer.release()) {}


extern "C" void SceneMain(SceneOwner scene);

// Direct ABI declaration of the compiler-generated base destructor. The
// ABI-compatible derived destroyer forwards its original flags here.
extern "C" void DestroySceneBase(AScene * scene, int flags) asm("_._6AScene");

// Direct declaration of the existing transition-base destructor ABI. Native
// transition callbacks forward the caller's original destruction flags here.
extern "C" void DestroySceneTransitionBase(SceneTransition * transition, int flags)
    asm("_._15SceneTransition");


inline SceneTransitionOwner & SceneTransitionOwner::operator=(SceneTransition * transition)
{
    if (transition != value)
        delete static_cast<SceneTransition *>(value);
    value = transition;
    return *this;
}
#endif // SCENE_HH
