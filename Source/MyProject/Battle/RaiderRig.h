#pragma once

#include "CoreMinimal.h"
#include "Battle/RaiderPose.h"
#include "Components/SceneComponent.h"
#include "RaiderRig.generated.h"

class URaiderParts;
class UStaticMesh;
class UStaticMeshComponent;

// Moves the parts of one raider. It only shows poses: UBattleAnimator decides
// what is played and advances every rig together, one frame at a time.
UCLASS()
class MYPROJECT_API URaiderRig : public USceneComponent
{
    GENERATED_BODY()

public:
    // Creates the parts. HeldModel is the weapon in the hand: null for the one
    // in Parts. HomeYaw is where the raider faces when nothing happens.
    void Build(const URaiderParts& Parts, UStaticMesh* HeldModel, float InHomeYaw);
    bool HasParts() const { return Body != nullptr; }

    // Starts a clip from its first frame.
    void Play(ERaiderClip NewClip);
    ERaiderClip GetClip() const { return Clip; }
    int32 GetFrame() const { return Frame; }

    // Goes to the next frame. A clip that ends goes back to Idle.
    void AdvanceFrame();

    // Turns towards a point in the level: over a few frames, or at once.
    void FaceTowards(const FVector& Point, bool bAtOnce = false);
    void FaceHome() { TargetYaw = HomeYaw; }

    const FRaiderPose& GetPose() const { return Pose; }

private:
    UStaticMeshComponent* AddPart(const TCHAR* Name, UStaticMesh* Mesh, USceneComponent* Parent,
                                  const FVector& Location);
    void ApplyPose();

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> WeaponArm;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> OtherArm;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> LegLeft;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> LegRight;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> Weapon;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> Smear;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> FlashMaterial;

    ERaiderClip Clip = ERaiderClip::Idle;
    int32 Frame = 0;
    FRaiderPose Pose;
    bool bFlashing = false;

    float Size = 1.f; // of the whole figure
    float HomeYaw = 0.f;
    float Yaw = 0.f;
    float TargetYaw = 0.f;
};
