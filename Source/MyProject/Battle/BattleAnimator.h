#pragma once

#include "CoreMinimal.h"
#include "Battle/ActionVisuals.h"
#include "Battle/RaiderPose.h"
#include "Components/ActorComponent.h"
#include "BattleAnimator.generated.h"

class ABattleUnit;
class UStaticMeshComponent;

// Plays what happens in a battle, one step after another, in stop-motion: 12
// frames per second. The rules never wait for it. ABattleManager first carries
// out an action, then adds its steps here, and lets the next action wait until
// IsPlaying() is false.
//
// While it is disabled, as in most tests, every step takes effect at once.
UCLASS()
class MYPROJECT_API UBattleAnimator : public UActorComponent
{
    GENERATED_BODY()

public:
    UBattleAnimator();

    void SetEnabled(bool bInEnabled) { bEnabled = bInEnabled; }
    bool IsEnabled() const { return bEnabled; }

    // True until the last step has ended, including the reactions to it.
    bool IsPlaying() const { return bPlaying; }

    // A unit whose rig is animated. All of them breathe while nothing happens.
    void AddUnit(ABattleUnit* Unit);

    // Forgets every unit, for when a battle is cleared away.
    void RemoveUnits() { Units.Reset(); }

    // Hops along these points in the level, one hop for each.
    void Move(ABattleUnit& Unit, const TArray<FVector>& Points);

    // An attack or skill, turned towards a point on the ground. OnImpact is
    // called when it lands: in the clip's impact frame, or later if it has a
    // projectile. The visuals' impact model appears on every point in ImpactAt.
    // bThrough: its beam goes straight to Towards, through everyone on the way,
    // instead of from one point in ImpactAt to the others.
    void Act(ABattleUnit& Unit, ERaiderClip Clip, const FVector& Towards, TFunction<void()> OnImpact,
             const FActionVisuals& Visuals = FActionVisuals(), const TArray<FVector>& ImpactAt = {},
             float ImpactScale = 1.f, bool bThrough = false);

    // Slides a unit that is pushed to a point in the level, starting now.
    void Slide(ABattleUnit& Unit, const FVector& To);

    // True while a projectile is on its way.
    bool IsProjectileFlying() const { return ProjectileFrame != INDEX_NONE; }

    // Calls a function after every step so far, or at once if nothing is playing.
    void Then(TFunction<void()> Function);

    // Shakes the camera for a few frames, starting now.
    void Shake() { ShakeFrame = 0; }

    // Called when the last step has ended. It may add new steps.
    FSimpleDelegate OnFinished;

    // Called for every frame of the shake with how far to move the camera, and
    // with zero at the end.
    TDelegate<void(const FVector&)> OnShake;

    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
                               FActorComponentTickFunction* ThisTickFunction) override;

    // Shows the next frame. Public so that tests can go frame by frame.
    void AdvanceFrame();

private:
    struct FStep
    {
        TWeakObjectPtr<ABattleUnit> Unit;           // empty for a step that only calls Function
        ERaiderClip Clip = ERaiderClip::Idle;
        FVector Target = FVector::ZeroVector;       // where to hop to, or what to face
        TFunction<void()> Function;
        FActionVisuals Visuals;                     // models kept loaded by their weapon or skill
        TArray<FVector> ImpactAt;
        float ImpactScale = 1.f;
        bool bThrough = false;
    };

    // An impact model that is being shown.
    struct FEffect
    {
        TWeakObjectPtr<UStaticMeshComponent> Model;
        EImpactMotion Motion = EImpactMotion::Burst;
        FVector Location = FVector::ZeroVector;
        float Scale = 1.f;
        int32 Frame = 0;
        FVector BeamTo = FVector::ZeroVector;       // a beam goes from Location to here
        bool bBeam = false;
    };

    // A unit that is being pushed.
    struct FSlide
    {
        TWeakObjectPtr<ABattleUnit> Unit;
        FVector From = FVector::ZeroVector;
        FVector To = FVector::ZeroVector;
        int32 Frame = 0;
    };

    // Adds a model to the level. The owner keeps it until it is destroyed.
    UStaticMeshComponent* AddModel(UStaticMesh* Mesh);

    // Puts a model in its place for this frame, without motion blur: in
    // stop-motion it jumps from pose to pose.
    static void PlaceModel(UStaticMeshComponent& Model, const FTransform& Place);

    void LaunchProjectile();
    void AdvanceProjectile();
    void AdvanceEffects();
    void AdvanceSlides();

    // Shows a beam's next frame. False if it is over.
    static bool AdvanceBeam(FEffect& Beam);

    // Calls the current step's OnImpact and shows its impact models and beams.
    void Land();
    void AddBeams();

    void AddStep(FStep&& Step);

    // Starts the next step. Steps that take no time are done on the way.
    void StartNextStep();
    void AdvanceStep();
    void AdvanceShake();
    bool IsAnyRigBusy() const;

    TArray<FStep> Steps;   // still to come
    FStep Current;
    FVector HopStart = FVector::ZeroVector;

    UPROPERTY(Transient)
    TArray<TObjectPtr<ABattleUnit>> Units;

    bool bEnabled = false;
    bool bPlaying = false;
    float TimeLeftOver = 0.f;
    int32 ShakeFrame = INDEX_NONE;

    TWeakObjectPtr<UStaticMeshComponent> Projectile;
    FVector ProjectileStart = FVector::ZeroVector;
    int32 ProjectileFrame = INDEX_NONE;
    int32 ProjectileFrames = 0;

    TArray<FEffect> Effects;
    TArray<FSlide> Slides;
};
