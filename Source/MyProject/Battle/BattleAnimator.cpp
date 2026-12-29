#include "Battle/BattleAnimator.h"
#include "Battle/BattleUnit.h"
#include "Battle/RaiderRig.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
    constexpr float ProjectileHeight = 78.f;    // of a raider's chest, in cm
    constexpr float ProjectileReach = 45.f;     // starts this far in front of the user
    constexpr float ProjectileSpeed = 115.f;    // cm per frame

    constexpr int32 BurstLength = 6;
    constexpr int32 RiseLength = 9;
    constexpr int32 BeamLength = 6;
    constexpr float BeamModelLength = 100.f;    // in cm
}

UBattleAnimator::UBattleAnimator()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UBattleAnimator::AddUnit(ABattleUnit* Unit)
{
    if (Unit)
    {
        Units.AddUnique(Unit);
    }
}

void UBattleAnimator::Move(ABattleUnit& Unit, const TArray<FVector>& Points)
{
    if (!bEnabled)
    {
        if (!Points.IsEmpty())
        {
            Unit.SetActorLocation(Points.Last());
        }
        return;
    }

    for (const FVector& Point : Points)
    {
        FStep Step;
        Step.Unit = &Unit;
        Step.Clip = ERaiderClip::Hop;
        Step.Target = Point;
        AddStep(MoveTemp(Step));
    }
}

void UBattleAnimator::Act(ABattleUnit& Unit, ERaiderClip Clip, const FVector& Towards, TFunction<void()> OnImpact,
                          const FActionVisuals& Visuals, const TArray<FVector>& ImpactAt, float ImpactScale,
                          bool bThrough)
{
    if (!bEnabled)
    {
        OnImpact();
        return;
    }

    FStep Step;
    Step.Unit = &Unit;
    Step.Clip = Clip;
    Step.Target = Towards;
    Step.Function = MoveTemp(OnImpact);
    Step.Visuals = Visuals;
    Step.ImpactAt = ImpactAt;
    Step.ImpactScale = ImpactScale;
    Step.bThrough = bThrough;
    AddStep(MoveTemp(Step));
}

void UBattleAnimator::Slide(ABattleUnit& Unit, const FVector& To)
{
    if (!bEnabled)
    {
        Unit.SetActorLocation(To);
        return;
    }
    Slides.Add({ &Unit, Unit.GetActorLocation(), To, 0 });
}

void UBattleAnimator::AdvanceSlides()
{
    // Fast at first, then slower. The last one is exactly at the end.
    static const float Way[] = { 0.4f, 0.7f, 0.88f, 0.97f, 1.f };
    for (int32 Index = Slides.Num() - 1; Index >= 0; --Index)
    {
        FSlide& Slide = Slides[Index];
        if (ABattleUnit* Unit = Slide.Unit.Get())
        {
            Unit->SetActorLocation(FMath::Lerp(Slide.From, Slide.To, Way[Slide.Frame]));
        }
        if (++Slide.Frame >= static_cast<int32>(UE_ARRAY_COUNT(Way)))
        {
            Slides.RemoveAt(Index);
        }
    }
}

void UBattleAnimator::Then(TFunction<void()> Function)
{
    if (!bPlaying)
    {
        Function();
        return;
    }

    FStep Step;
    Step.Function = MoveTemp(Function);
    AddStep(MoveTemp(Step));
}

void UBattleAnimator::AddStep(FStep&& Step)
{
    // The step starts with the next frame.
    Steps.Add(MoveTemp(Step));
    bPlaying = true;
}

void UBattleAnimator::TickComponent(float DeltaTime, ELevelTick TickType,
                                    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (!bEnabled)
    {
        return;
    }

    // One frame at most per tick: after a hitch the animation goes on from
    // where it was, instead of skipping poses.
    constexpr float FrameTime = 1.f / RaiderPose::FramesPerSecond;
    TimeLeftOver += DeltaTime;
    if (TimeLeftOver >= FrameTime)
    {
        TimeLeftOver = FMath::Min(TimeLeftOver - FrameTime, FrameTime);
        AdvanceFrame();
    }
}

void UBattleAnimator::AdvanceFrame()
{
    for (ABattleUnit* Unit : Units)
    {
        if (!Unit)
        {
            continue;
        }
        URaiderRig* Rig = Unit->GetRig();
        const bool bWasFalling = Rig->GetClip() == ERaiderClip::Defeat;
        Rig->AdvanceFrame();
        if (bWasFalling && Rig->GetClip() != ERaiderClip::Defeat)
        {
            Unit->SetActorHiddenInGame(true); // it has fallen over
        }
    }

    AdvanceShake();
    AdvanceEffects();
    AdvanceSlides();
    if (!bPlaying)
    {
        return;
    }

    AdvanceProjectile();
    AdvanceStep();
    if (IsAnyRigBusy() || IsProjectileFlying() || !Effects.IsEmpty() || !Slides.IsEmpty())
    {
        return;
    }

    StartNextStep();
    if (Steps.IsEmpty() && !IsAnyRigBusy())
    {
        bPlaying = false;
        OnFinished.ExecuteIfBound(); // last, because it may add steps
    }
}

void UBattleAnimator::AdvanceStep()
{
    ABattleUnit* Unit = Current.Unit.Get();
    if (!Unit)
    {
        return;
    }

    const URaiderRig* Rig = Unit->GetRig();
    if (Current.Clip == ERaiderClip::Hop)
    {
        // The last frames of a hop are at the target, so it ends exactly there.
        const float Travel = Rig->GetClip() == ERaiderClip::Hop ? Rig->GetPose().Travel : 1.f;
        Unit->SetActorLocation(FMath::Lerp(HopStart, Current.Target, Travel));
    }
    else if (Current.Function && !IsProjectileFlying() && Rig->GetClip() == Current.Clip
             && Rig->GetFrame() == RaiderPose::GetImpactFrame(Current.Clip))
    {
        if (Current.Visuals.Projectile)
        {
            LaunchProjectile();
        }
        else
        {
            Land();
        }
    }
}

UStaticMeshComponent* UBattleAnimator::AddModel(UStaticMesh* Mesh)
{
    UStaticMeshComponent* Model = NewObject<UStaticMeshComponent>(GetOwner());
    Model->SetMobility(EComponentMobility::Movable);
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Model->SetCastShadow(false);
    Model->SetStaticMesh(Mesh);
    Model->RegisterComponent(); // not attached, so its location is in the level
    return Model;
}

void UBattleAnimator::PlaceModel(UStaticMeshComponent& Model, const FTransform& Place)
{
    Model.SetWorldTransform(Place);
    Model.ResetSceneVelocity();
}

void UBattleAnimator::LaunchProjectile()
{
    const FVector Up(0.0, 0.0, ProjectileHeight);
    const FVector From = Current.Unit->GetActorLocation();
    ProjectileStart = From + (Current.Target - From).GetSafeNormal2D() * ProjectileReach + Up;
    ProjectileFrames = FMath::Max(2, FMath::CeilToInt32(
        FVector::Dist(ProjectileStart, Current.Target + Up) / ProjectileSpeed));
    ProjectileFrame = 0;
    Projectile = AddModel(Current.Visuals.Projectile);
    AdvanceProjectile(); // to its first position in the air
}

void UBattleAnimator::AdvanceProjectile()
{
    if (!IsProjectileFlying())
    {
        return;
    }

    if (++ProjectileFrame > ProjectileFrames)
    {
        ProjectileFrame = INDEX_NONE;
        if (Projectile.IsValid())
        {
            Projectile->DestroyComponent();
        }
        Land();
        return;
    }

    // A straight line, raised in the middle by the arc.
    const FVector End = Current.Target + FVector(0.0, 0.0, ProjectileHeight);
    auto GetPoint = [this, &End](float Alpha)
    {
        return FMath::Lerp(ProjectileStart, End, Alpha)
            + FVector(0.0, 0.0, 4.f * Current.Visuals.ProjectileArc * Alpha * (1.f - Alpha));
    };

    // Shown half a step before the end of each frame's way, so that the last
    // frame is just short of the target. It points along its path.
    const float Alpha = (ProjectileFrame - 0.5f) / ProjectileFrames;
    if (Projectile.IsValid())
    {
        const FVector Direction = GetPoint(Alpha + 0.01f) - GetPoint(Alpha - 0.01f);
        FQuat Turn = Direction.ToOrientationQuat();
        if (Current.Visuals.bThrown)
        {
            Turn *= FQuat(FVector::RightVector, FMath::DegreesToRadians(75.0 * ProjectileFrame));
        }
        PlaceModel(*Projectile, FTransform(Turn, GetPoint(Alpha)));
    }
}

void UBattleAnimator::Land()
{
    const TFunction<void()> OnImpact = MoveTemp(Current.Function);
    Current.Function = nullptr;
    if (OnImpact)
    {
        OnImpact();
    }

    if (Current.Visuals.Impact)
    {
        for (const FVector& Point : Current.ImpactAt)
        {
            FEffect& Effect = Effects.AddDefaulted_GetRef();
            Effect.Model = AddModel(Current.Visuals.Impact);
            Effect.Motion = Current.Visuals.ImpactMotion;
            Effect.Location = Point;
            Effect.Scale = Current.ImpactScale;
            Effect.Frame = INDEX_NONE;
        }
    }
    AddBeams();
    AdvanceEffects();
}

void UBattleAnimator::AddBeams()
{
    if (!Current.Visuals.Beam || !Current.Unit.IsValid())
    {
        return;
    }

    const FVector Up(0.0, 0.0, ProjectileHeight);
    const TArray<FVector> Ends = Current.bThrough ? TArray<FVector>{ Current.Target } : Current.ImpactAt;
    for (int32 Index = 0; Index < Ends.Num(); ++Index)
    {
        const FVector User = Current.Unit->GetActorLocation();
        FEffect& Effect = Effects.AddDefaulted_GetRef();
        Effect.Model = AddModel(Current.Visuals.Beam);
        Effect.bBeam = true;
        Effect.Location = Up + (Index > 0 ? Ends[0]
            : User + (Ends[0] - User).GetSafeNormal2D() * ProjectileReach);
        Effect.BeamTo = Up + Ends[Index];
        Effect.Frame = INDEX_NONE;
    }
}

bool UBattleAnimator::AdvanceBeam(FEffect& Beam)
{
    // It flickers: thick and thin, and turned around its length every frame.
    static const float Thickness[BeamLength] = { 0.7f, 1.3f, 0.6f, 1.1f, 0.5f, 0.25f };
    if (++Beam.Frame >= BeamLength || !Beam.Model.IsValid())
    {
        return false;
    }
    const FVector Way = Beam.BeamTo - Beam.Location;
    const FQuat Turn = Way.ToOrientationQuat() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(130.0 * Beam.Frame));
    const float Thick = Thickness[Beam.Frame];
    PlaceModel(*Beam.Model, FTransform(Turn, Beam.Location, FVector(Way.Size() / BeamModelLength, Thick, Thick)));
    return true;
}

void UBattleAnimator::AdvanceEffects()
{
    static const float BurstSize[BurstLength] = { 0.55f, 1.f, 1.12f, 1.f, 0.6f, 0.25f };
    static const float RiseSize[RiseLength] = { 0.5f, 0.85f, 1.f, 1.f, 1.f, 1.f, 1.f, 0.8f, 0.4f };
    static const float RiseHeight[RiseLength] = { 0.f, 8.f, 18.f, 26.f, 32.f, 36.f, 38.f, 42.f, 50.f };

    for (int32 Index = Effects.Num() - 1; Index >= 0; --Index)
    {
        FEffect& Effect = Effects[Index];
        if (Effect.bBeam)
        {
            if (!AdvanceBeam(Effect))
            {
                if (Effect.Model.IsValid())
                {
                    Effect.Model->DestroyComponent();
                }
                Effects.RemoveAt(Index);
            }
            continue;
        }
        const bool bBurst = Effect.Motion == EImpactMotion::Burst;
        ++Effect.Frame;
        if (Effect.Frame >= (bBurst ? BurstLength : RiseLength) || !Effect.Model.IsValid())
        {
            if (Effect.Model.IsValid())
            {
                Effect.Model->DestroyComponent();
            }
            Effects.RemoveAt(Index);
            continue;
        }

        const float Size = bBurst ? BurstSize[Effect.Frame] : RiseSize[Effect.Frame];
        const float Height = bBurst ? 0.f : RiseHeight[Effect.Frame];
        // An area is wide but stays low, so that it does not hide the units.
        const float Width = Effect.Scale * Size;
        // Bursts turn a little every frame, so that no two look the same.
        const FRotator Turn(0.f, bBurst ? 25.f * Effect.Frame : 0.f, 0.f);
        PlaceModel(*Effect.Model, FTransform(Turn, Effect.Location + FVector(0.0, 0.0, Height),
                                             FVector(Width, Width, FMath::Sqrt(Effect.Scale) * Size)));
    }
}

void UBattleAnimator::StartNextStep()
{
    Current = FStep();
    while (!Steps.IsEmpty())
    {
        Current = MoveTemp(Steps[0]);
        Steps.RemoveAt(0);

        if (ABattleUnit* Unit = Current.Unit.Get())
        {
            HopStart = Unit->GetActorLocation();
            Unit->GetRig()->FaceTowards(Current.Target);
            Unit->GetRig()->Play(Current.Clip);
            return;
        }
        if (Current.Function)
        {
            Current.Function();
        }
        Current = FStep();
    }

    // Nothing left: everyone turns back to the camera.
    for (ABattleUnit* Unit : Units)
    {
        if (Unit)
        {
            Unit->GetRig()->FaceHome();
        }
    }
}

void UBattleAnimator::AdvanceShake()
{
    // Small jumps, weaker every frame. The last one puts the camera back.
    static const FVector Offsets[] = {
        FVector(9.f, 0.f, 6.f), FVector(-7.f, 0.f, -5.f), FVector(4.f, 0.f, 3.f), FVector::ZeroVector };

    if (ShakeFrame == INDEX_NONE)
    {
        return;
    }
    OnShake.ExecuteIfBound(Offsets[ShakeFrame]);
    ShakeFrame = ShakeFrame + 1 < static_cast<int32>(UE_ARRAY_COUNT(Offsets)) ? ShakeFrame + 1 : INDEX_NONE;
}

bool UBattleAnimator::IsAnyRigBusy() const
{
    for (const ABattleUnit* Unit : Units)
    {
        if (Unit && Unit->GetRig()->GetClip() != ERaiderClip::Idle)
        {
            return true;
        }
    }
    return false;
}
