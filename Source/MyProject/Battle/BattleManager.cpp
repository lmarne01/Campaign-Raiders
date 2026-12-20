#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Blueprint/UserWidget.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Grid/HexGridActor.h"
#include "InputCoreTypes.h"

ABattleManager::ABattleManager()
{
    PrimaryActorTick.bCanEverTick = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABattleManager::BeginPlay()
{
    Super::BeginPlay();
    SpawnLineup();
    SetupMouseInput();
}

void ABattleManager::SetupMouseInput()
{
    APlayerController* Player = GetWorld()->GetFirstPlayerController();
    if (!Player)
    {
        UE_LOG(LogTemp, Warning, TEXT("BattleManager: no player, so clicks will not work."));
        return;
    }

    Player->bShowMouseCursor = true;

    // Keep the cursor visible while a mouse button is held down.
    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    Player->SetInputMode(InputMode);

    // Let this actor receive input, then call HandleClick on every left click.
    EnableInput(Player);
    if (InputComponent)
    {
        InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ABattleManager::HandleClick);
    }
}

void ABattleManager::HandleClick()
{
    SelectUnit(GetUnitUnderMouse());

    FHexCoord Coord;
    if (!GetHexUnderMouse(Coord))
    {
        return;
    }

    const FString Message = FString::Printf(TEXT("Clicked hex (%d, %d)"), Coord.Q, Coord.R);
    UE_LOG(LogTemp, Log, TEXT("BattleManager: %s"), *Message);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(INDEX_NONE, 3.f, FColor::White, Message);
    }
}

ABattleUnit* ABattleManager::GetUnitUnderMouse() const
{
    const APlayerController* Player = GetWorld()->GetFirstPlayerController();
    if (!Player)
    {
        return nullptr;
    }

    // First check if the mouse is on a unit's body. A tall body covers the hex
    // behind it, so the hex alone is not enough.
    FHitResult Hit;
    if (Player->GetHitResultUnderCursor(ECC_Visibility, /*bTraceComplex*/ false, Hit))
    {
        if (ABattleUnit* Unit = Cast<ABattleUnit>(Hit.GetActor()))
        {
            return Unit;
        }
    }

    // Otherwise use the unit standing on the clicked hex, if any.
    FHexCoord Coord;
    return GetHexUnderMouse(Coord) ? FindUnitAt(Coord) : nullptr;
}

void ABattleManager::SelectUnit(ABattleUnit* Unit)
{
    const bool bCanSelect = Unit && Unit->GetTeam() == EBattleTeam::Ally && Unit->IsAlive();
    SelectedUnit = bCanSelect ? Unit : nullptr;
    UpdateActionMenu();
}

void ABattleManager::UpdateActionMenu()
{
    if (!ActionMenu && SelectedUnit)
    {
        APlayerController* Player = GetWorld()->GetFirstPlayerController();
        if (!Player)
        {
            return;
        }
        if (!ActionMenuClass)
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: no Action Menu Class assigned."));
            return;
        }

        ActionMenu = CreateWidget<UUserWidget>(Player, ActionMenuClass);
        if (ActionMenu)
        {
            ActionMenu->AddToViewport();
        }
    }

    if (ActionMenu)
    {
        // SelfHitTestInvisible: the buttons can be clicked, but the empty space
        // around them lets clicks through to the battlefield.
        ActionMenu->SetVisibility(SelectedUnit ? ESlateVisibility::SelfHitTestInvisible
                                               : ESlateVisibility::Collapsed);
    }
}

bool ABattleManager::GetHexUnderMouse(FHexCoord& OutCoord) const
{
    const APlayerController* Player = GetWorld()->GetFirstPlayerController();
    if (!Grid || !Player)
    {
        return false;
    }

    // A line from the camera through the mouse, into the level.
    FVector Start;
    FVector Direction;
    if (!Player->DeprojectMousePositionToWorld(Start, Direction) || FMath::IsNearlyZero(Direction.Z))
    {
        return false;
    }

    // How far along that line the ground is. Negative means it is behind the camera.
    const double Distance = (Grid->GetActorLocation().Z - Start.Z) / Direction.Z;
    if (Distance < 0.0)
    {
        return false;
    }

    OutCoord = Grid->WorldToHex(Start + Direction * Distance);
    return Grid->Contains(OutCoord);
}

void ABattleManager::SpawnLineup()
{
    if (!Grid)
    {
        UE_LOG(LogTemp, Warning, TEXT("BattleManager: no Grid assigned."));
        return;
    }

    // Make sure the grid's cells and positions are ready, whatever
    // order BeginPlay runs in.
    Grid->BuildGrid();

    for (const FBattleUnitSpawn& Entry : Lineup)
    {
        // Allies start in the leftmost column, enemies in the rightmost.
        const int32 Column = (Entry.Team == EBattleTeam::Ally) ? 0 : Grid->GetGridWidth() - 1;
        const TArray<FHexCoord> Slots = Grid->GetColumn(Column);

        if (!Slots.IsValidIndex(Entry.Slot))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: slot %d does not exist (column has %d)."),
                   Entry.Slot, Slots.Num());
            continue;
        }

        const FHexCoord Coord = Slots[Entry.Slot];
        if (FindUnitAt(Coord))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: hex (%d, %d) is already occupied."),
                   Coord.Q, Coord.R);
            continue;
        }

        FActorSpawnParameters Params;
        Params.Owner = this;

        ABattleUnit* Unit = GetWorld()->SpawnActor<ABattleUnit>(
            ABattleUnit::StaticClass(), Grid->HexToWorld(Coord), FRotator::ZeroRotator, Params);

        if (Unit)
        {
            Unit->InitUnit(Entry.Team, Entry.UnitClass, Coord);
            Units.Add(Unit);
        }
    }
}

ABattleUnit* ABattleManager::FindUnitAt(const FHexCoord& Coord) const
{
    for (ABattleUnit* Unit : Units)
    {
        if (Unit && Unit->GetCoord() == Coord)
        {
            return Unit;
        }
    }
    return nullptr;
}

TArray<ABattleUnit*> ABattleManager::GetUnits(EBattleTeam Team, bool bAliveOnly) const
{
    TArray<ABattleUnit*> Result;
    for (ABattleUnit* Unit : Units)
    {
        if (Unit && Unit->GetTeam() == Team && (!bAliveOnly || Unit->IsAlive()))
        {
            Result.Add(Unit);
        }
    }
    return Result;
}
