#include "BattleUnit.h"
#include "Battle/HealthBarWidget.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Items/Weapon.h"

namespace
{
    // Placeholders until the unarmed attack is designed. With 0 attack,
    // an unarmed unit always does the minimum damage of 1.
    constexpr int32 UnarmedAttack = 0;
    constexpr int32 UnarmedReach = 1;
}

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

    // The cylinder's own material has no colour setting, but this one does.
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodyMaterial(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (BodyMaterial.Succeeded())
    {
        Body->SetMaterial(0, BodyMaterial.Object);
    }

    Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
    Model->SetupAttachment(RootComponent);
    Model->SetMobility(EComponentMobility::Movable);
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision); // the body catches clicks

    // The cylinder again, squashed into a disc 80 cm wide, just above the floor.
    TeamMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TeamMarker"));
    TeamMarker->SetupAttachment(RootComponent);
    TeamMarker->SetMobility(EComponentMobility::Movable);
    TeamMarker->SetRelativeLocation(FVector(0.f, 0.f, 2.f));
    TeamMarker->SetRelativeScale3D(FVector(0.8f, 0.8f, 0.02f));
    TeamMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CylinderMesh.Succeeded())
    {
        TeamMarker->SetStaticMesh(CylinderMesh.Object);
    }

    // Screen space: drawn flat on the screen, so it always faces the camera.
    HealthBar = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBar"));
    HealthBar->SetupAttachment(RootComponent);
    HealthBar->SetRelativeLocation(FVector(0.f, 0.f, 200.f)); // above the tallest model
    HealthBar->SetWidgetSpace(EWidgetSpace::Screen);
    HealthBar->SetDrawSize(FVector2D(80.f, 10.f)); // pixels
    HealthBar->SetWidgetClass(UHealthBarWidget::StaticClass());
    HealthBar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABattleUnit::InitUnit(EBattleTeam InTeam, EUnitClass InClass, const FHexCoord& InCoord,
                           UWeapon* InWeapon)
{
    Team = InTeam;
    UnitClass = InClass;
    Stats = GetClassStats(InClass);
    Weapon = InWeapon;
    Coord = InCoord;
    bAlive = true;
    StepsLeft = Stats.MoveRange;
    Health = Stats.MaxHealth;
    bActionUsed = false;
    ApplyTeamColor();
    UpdateHealthBar();
}

void ABattleUnit::MoveTo(const FHexCoord& NewCoord, int32 Steps)
{
    StepsLeft -= Steps;
    Coord = NewCoord;
}

void ABattleUnit::StartTurn()
{
    StepsLeft = Stats.MoveRange;
    bActionUsed = false;
}

int32 ABattleUnit::GetAttack() const
{
    return Weapon ? Weapon->Attack : UnarmedAttack;
}

int32 ABattleUnit::GetReach() const
{
    return Weapon ? Weapon->Reach : UnarmedReach;
}

int32 ABattleUnit::GetDamage(int32 Attack, int32 Defense)
{
    return FMath::Max(1, Attack - Defense);
}

int32 ABattleUnit::AttackUnit(ABattleUnit& Target)
{
    const int32 Damage = GetDamage(GetAttack(), Target.Stats.Defense);
    Target.LoseHealth(Damage);
    bActionUsed = true;
    return Damage;
}

void ABattleUnit::LoseHealth(int32 Amount)
{
    Health = FMath::Max(0, Health - Amount);
    UpdateHealthBar();
    if (Health == 0)
    {
        bAlive = false;
        SetActorHiddenInGame(true);       // presentation
        SetActorEnableCollision(false);   // the mouse no longer finds it
    }
}

FUnitStats ABattleUnit::GetClassStats(EUnitClass InClass)
{
    FUnitStats Result;

    switch (InClass)
    {
    case EUnitClass::Warrior:
        Result.MaxHealth = 30;
        Result.Defense = 3;
        Result.MoveRange = 3;
        Result.Initiative = 10;
        break;

    // Placeholder numbers, to be tuned.
    case EUnitClass::Wizard:
        Result.MaxHealth = 20;
        Result.Defense = 1;
        Result.MoveRange = 3;
        Result.Initiative = 8;
        break;

    case EUnitClass::Ranger:
        Result.MaxHealth = 24;
        Result.Defense = 2;
        Result.MoveRange = 4;
        Result.Initiative = 12;
        break;

    case EUnitClass::Paladin:
        Result.MaxHealth = 34;
        Result.Defense = 4;
        Result.MoveRange = 3;
        Result.Initiative = 9;
        break;

    default:
        // The other classes are not designed yet, so they keep the default values.
        break;
    }

    return Result;
}

void ABattleUnit::UpdateHealthBar()
{
    HealthBar->SetVisibility(Health > 0);

    // The unit may be set up before Unreal has created the widget.
    HealthBar->InitWidget();
    if (UHealthBarWidget* Widget = Cast<UHealthBarWidget>(HealthBar->GetUserWidgetObject()))
    {
        Widget->SetVisibility(ESlateVisibility::HitTestInvisible); // clicks go through it
        Widget->SetHealth(Health, Stats.MaxHealth);
    }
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
    TeamMarker->SetMaterial(0, MID);
}

void ABattleUnit::SetModel(UStaticMesh* Mesh)
{
    if (!Mesh)
    {
        return; // keep the cylinder
    }

    Model->SetStaticMesh(Mesh);

    // Hidden, but it still catches mouse clicks: models have no collision.
    Body->SetVisibility(false);

    // Face the other side, turned 45 degrees towards the battle camera, which
    // looks along -Y. Allies face +X (right on screen), enemies -X (left).
    Model->SetRelativeRotation(FRotator(0.f, Team == EBattleTeam::Ally ? 45.f : 135.f, 0.f));
}
