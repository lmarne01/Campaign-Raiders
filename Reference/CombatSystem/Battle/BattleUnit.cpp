#include "Battle/BattleUnit.h"
#include "Battle/BattleRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ABattleUnit::ABattleUnit()
{
    PrimaryActorTick.bCanEverTick = false;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    // Placeholder body: a cylinder 60 cm wide, 160 cm tall, standing on the hex.
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(RootComponent);
    Body->SetMobility(EComponentMobility::Movable);
    Body->SetRelativeLocation(FVector(0.f, 0.f, 80.f));
    Body->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.6f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderMesh.Succeeded())
    {
        Body->SetStaticMesh(CylinderMesh.Object);
    }

    // Health shown above the body.
    HealthLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthLabel"));
    HealthLabel->SetupAttachment(RootComponent);
    HealthLabel->SetRelativeLocation(FVector(0.f, 0.f, 190.f));
    HealthLabel->SetHorizontalAlignment(EHTA_Center);
    HealthLabel->SetWorldSize(45.f);
}

void ABattleUnit::InitUnit(EBattleTeam InTeam, EUnitClass InClass, const FUnitStats& InStats, const FHexCoord& InCoord)
{
    Team = InTeam;
    UnitClass = InClass;
    Stats = InStats;
    Coord = InCoord;
    Health = Stats.MaxHealth;
    StartTurn();
    ApplyTeamColor();
    UpdateHealthLabel();
}

void ABattleUnit::StartTurn()
{
    bHasMoved = false;
    bHasActed = false;
}

void ABattleUnit::MoveTo(const FHexCoord& NewCoord, const FVector& WorldLocation)
{
    Coord = NewCoord;
    bHasMoved = true;
    SetActorLocation(WorldLocation);
}

int32 ABattleUnit::AttackTarget(ABattleUnit& Target)
{
    const int32 Damage = BattleRules::CalculateDamage(Stats, Target.Stats);
    bHasActed = true;
    Target.TakeHit(Damage);
    return Damage;
}

void ABattleUnit::TakeHit(int32 Damage)
{
    Health = FMath::Max(0, Health - Damage);
    UpdateHealthLabel();

    if (!IsAlive())
    {
        // Out of the battle: no longer seen or clickable.
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
    }
}

void ABattleUnit::FaceLabel(const FVector& Direction)
{
    HealthLabel->SetWorldRotation(Direction.Rotation());
}

void ABattleUnit::UpdateHealthLabel()
{
    HealthLabel->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"), Health, Stats.MaxHealth)));
}

void ABattleUnit::ApplyTeamColor()
{
    UMaterialInterface* BaseMaterial = Body ? Body->GetMaterial(0) : nullptr;
    if (!BaseMaterial)
    {
        return;
    }

    // The engine's basic shape material has a "Color" parameter.
    UMaterialInstanceDynamic* MID = Body->CreateDynamicMaterialInstance(0, BaseMaterial);
    const FLinearColor Color = (Team == EBattleTeam::Ally)
        ? FLinearColor(0.10f, 0.30f, 1.00f)   // blue
        : FLinearColor(1.00f, 0.15f, 0.10f);  // red
    MID->SetVectorParameterValue(TEXT("Color"), Color);
}