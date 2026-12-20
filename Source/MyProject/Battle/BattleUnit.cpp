#include "BattleUnit.h"
#include "Components/StaticMeshComponent.h"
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
}

void ABattleUnit::InitUnit(EBattleTeam InTeam, EUnitClass InClass, const FHexCoord& InCoord)
{
    Team = InTeam;
    UnitClass = InClass;
    Stats = GetClassStats(InClass);
    Coord = InCoord;
    bAlive = true;
    StepsLeft = Stats.MoveRange;
    ApplyTeamColor();
}

void ABattleUnit::MoveTo(const FHexCoord& NewCoord, int32 Steps)
{
    StepsLeft -= Steps;
    Coord = NewCoord;
}

FUnitStats ABattleUnit::GetClassStats(EUnitClass InClass)
{
    FUnitStats Result;

    switch (InClass)
    {
    case EUnitClass::Warrior:
        Result.MaxHealth = 30;
        Result.Attack = 8;
        Result.Defense = 3;
        Result.MoveRange = 3;
        Result.AttackRange = 1;
        break;

    default:
        // The other classes are not designed yet, so they keep the default values.
        break;
    }

    return Result;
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
