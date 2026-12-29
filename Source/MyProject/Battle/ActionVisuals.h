#pragma once

#include "CoreMinimal.h"
#include "ActionVisuals.generated.h"

class UStaticMesh;

// How the model shown where an action lands moves.
UENUM(BlueprintType)
enum class EImpactMotion : uint8
{
    Burst,  // bursts open and shrinks away: explosions, heavy hits
    Rise    // rises around the unit: heals and buffs
};

// What an attack or skill looks like, besides the raiders' poses. The rules
// never read it. The models come from Tools/MakeEffectModels.py.
USTRUCT(BlueprintType)
struct FActionVisuals
{
    GENERATED_BODY()

    // Flies from the user to the target, pointing along its X axis. The action
    // lands when it arrives. Empty: it lands at once.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
    TObjectPtr<UStaticMesh> Projectile;

    // How high the projectile rises on the way, in cm. 0: a straight line.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals", meta = (ClampMin = "0"))
    float ProjectileArc = 0.f;

    // The projectile is thrown by hand: the unit swings its arm instead of
    // using a bow, and the projectile tumbles through the air.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
    bool bThrown = false;

    // Lightning or a ray: appears when the action lands, stretched from the user to the
    // first target, and from there to each other one. For a line skill it goes
    // straight to the end of the line. Its model lies along the
    // X axis, from 0 to 100 cm.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
    TObjectPtr<UStaticMesh> Beam;

    // Appears where the action lands: on each target, or once in the middle of
    // an area, scaled to cover it.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
    TObjectPtr<UStaticMesh> Impact;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
    EImpactMotion ImpactMotion = EImpactMotion::Burst;
};
