#include "Battle/RaiderRig.h"
#include "Battle/RaiderParts.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
    // The joints, measured from the feet: JOINTS in Tools/MakeRaiderModels.py.
    const FVector HipJoint(0.f, 0.f, 44.f);
    const FVector ShoulderJoint(0.f, 23.f, 99.f); // the right one
    const FVector LegJoint(0.f, 10.f, 44.f);      // the right one
    const FVector Mirror(1.f, -1.f, 1.f);

    constexpr float TurnPerFrame = 60.f; // degrees
}

void URaiderRig::Build(const URaiderParts& Parts, UStaticMesh* HeldModel, float InHomeYaw)
{
    if (HasParts())
    {
        return; // built once
    }

    FlashMaterial = Parts.FlashMaterial;
    Size = Parts.Scale;
    HomeYaw = Yaw = TargetYaw = InHomeYaw;

    // Each mesh has its joint at its own origin, so turning the component
    // turns the part around its joint.
    Body = AddPart(TEXT("RigBody"), Parts.Body, this, HipJoint);
    LegLeft = AddPart(TEXT("RigLegLeft"), Parts.LegLeft, this, LegJoint * Mirror);
    LegRight = AddPart(TEXT("RigLegRight"), Parts.LegRight, this, LegJoint);

    UStaticMeshComponent* ArmLeft =
        AddPart(TEXT("RigArmLeft"), Parts.ArmLeft, Body, ShoulderJoint * Mirror - HipJoint);
    UStaticMeshComponent* ArmRight =
        AddPart(TEXT("RigArmRight"), Parts.ArmRight, Body, ShoulderJoint - HipJoint);

    const bool bLeftHanded = Parts.WeaponHand.Y < 0.f;
    const FVector Shoulder = bLeftHanded ? ShoulderJoint * Mirror : ShoulderJoint;
    WeaponArm = bLeftHanded ? ArmLeft : ArmRight;
    OtherArm = bLeftHanded ? ArmRight : ArmLeft;
    Weapon = AddPart(TEXT("RigWeapon"), HeldModel ? HeldModel : Parts.Weapon.Get(), WeaponArm,
                     Parts.WeaponHand - Shoulder);

    Smear = AddPart(TEXT("RigSmear"), Parts.Smear, this, FVector(0.f, Parts.WeaponHand.Y, Shoulder.Z));
    Smear->SetMaterial(0, FlashMaterial);
    Smear->SetCastShadow(false);

    ApplyPose();
}

UStaticMeshComponent* URaiderRig::AddPart(const TCHAR* Name, UStaticMesh* Mesh, USceneComponent* Parent,
                                          const FVector& Location)
{
    UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner(), Name);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision); // the unit's body catches clicks
    Part->SetStaticMesh(Mesh); // null for a part the class does not have
    Part->SetupAttachment(Parent);
    Part->SetRelativeLocation(Location);
    if (GetWorld())
    {
        Part->RegisterComponent();
    }
    return Part;
}

void URaiderRig::Play(ERaiderClip NewClip)
{
    Clip = NewClip;
    Frame = 0;
    ApplyPose();
}

void URaiderRig::AdvanceFrame()
{
    ++Frame;
    if (Clip != ERaiderClip::Idle && Frame >= RaiderPose::GetLength(Clip))
    {
        Clip = ERaiderClip::Idle;
        Frame = 0;
    }

    // The shorter way round.
    Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, TargetYaw), -TurnPerFrame, TurnPerFrame);
    ApplyPose();
}

void URaiderRig::FaceTowards(const FVector& Point, bool bAtOnce)
{
    const FVector Direction = Point - (GetOwner() ? GetOwner()->GetActorLocation() : GetComponentLocation());
    if (Direction.IsNearlyZero(1.0))
    {
        return; // the point is the raider itself
    }

    TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
    if (bAtOnce)
    {
        Yaw = TargetYaw;
        ApplyPose();
    }
}

void URaiderRig::ApplyPose()
{
    Pose = RaiderPose::Get(Clip, Frame);
    if (!HasParts())
    {
        return;
    }

    // The whole figure. Squashing keeps its volume, so it also gets wider.
    const float Width = 1.f / FMath::Sqrt(Pose.Squash);
    SetRelativeRotation(FRotator(Pose.Fall, Yaw, 0.f));
    SetRelativeLocation(FRotator(0.f, Yaw, 0.f).RotateVector(FVector(Pose.Forward, 0.f, Pose.Height)));
    SetRelativeScale3D(FVector(Width, Width, Pose.Squash) * Size);

    // The parts. A positive pitch swings a hanging arm or leg forward.
    Body->SetRelativeRotation(FRotator(Pose.Lean, 0.f, 0.f));
    LegLeft->SetRelativeRotation(FRotator(Pose.LegSwing, 0.f, 0.f));
    LegRight->SetRelativeRotation(FRotator(-Pose.LegSwing, 0.f, 0.f));
    WeaponArm->SetRelativeRotation(FRotator(Pose.WeaponArm, 0.f, 0.f));
    OtherArm->SetRelativeRotation(FRotator(Pose.OtherArm, 0.f, 0.f));

    // A quaternion, because the angle can pass 90 degrees.
    Weapon->SetRelativeRotation(FQuat(FVector::RightVector, -FMath::DegreesToRadians(Pose.Weapon)));
    Smear->SetVisibility(Pose.bSmear);

    if (bFlashing != Pose.bFlash)
    {
        bFlashing = Pose.bFlash;
        for (UStaticMeshComponent* Part : { Body, WeaponArm, OtherArm, LegLeft, LegRight, Weapon })
        {
            // Null gives the mesh its own material back.
            Part->SetMaterial(0, bFlashing ? FlashMaterial.Get() : nullptr);
        }
    }
}
