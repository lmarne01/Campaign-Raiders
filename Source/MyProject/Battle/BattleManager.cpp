#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/InputComponent.h"
#include "Components/TextBlock.h"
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
    // A disabled button lets clicks through to the battlefield. Ignore them,
    // so that clicking it does not clear the selection.
    if (IsMouseOnMoveButton())
    {
        return;
    }

    FHexCoord Coord;
    const bool bOnGrid = GetHexUnderMouse(Coord);

    // After the Move button, a click on a green hex moves the unit.
    // Any other click cancels the move and is handled as usual.
    if (bChoosingMove)
    {
        StopMove();
        if (bOnGrid && MoveSelectedUnit(Coord))
        {
            ShowMessage(FString::Printf(TEXT("Moved to (%d, %d), steps left: %d"),
                                        Coord.Q, Coord.R, SelectedUnit->GetStepsLeft()));
            return;
        }
    }

    SelectUnit(GetUnitUnderMouse());

    if (bOnGrid)
    {
        ShowMessage(FString::Printf(TEXT("Clicked hex (%d, %d)"), Coord.Q, Coord.R));
    }
}

void ABattleManager::StartMove()
{
    if (!Grid || !SelectedUnit)
    {
        return;
    }

    TArray<FHexCoord> Reachable;
    GetReachableHexes().GenerateKeyArray(Reachable);
    if (Reachable.IsEmpty())
    {
        ShowMessage(FString::Printf(TEXT("Nowhere to move, steps left: %d"), SelectedUnit->GetStepsLeft()));
        return;
    }

    bChoosingMove = true;
    Grid->DrawGrid(Reachable);
}

void ABattleManager::StopMove()
{
    bChoosingMove = false;
    if (Grid)
    {
        Grid->DrawGrid();
    }
}

TMap<FHexCoord, int32> ABattleManager::GetReachableHexes() const
{
    TMap<FHexCoord, int32> Result;
    if (!Grid || !SelectedUnit)
    {
        return Result;
    }

    // Spread out from the unit one step at a time. Each hex is found by the
    // shortest way first, so its number of steps never has to be corrected.
    TArray<FHexCoord> Edge = { SelectedUnit->GetCoord() };
    for (int32 Step = 1; Step <= SelectedUnit->GetStepsLeft(); ++Step)
    {
        TArray<FHexCoord> NextEdge;
        for (const FHexCoord& From : Edge)
        {
            for (int32 Direction = 0; Direction < 6; ++Direction)
            {
                const FHexCoord Next = From.Neighbor(Direction);
                if (Grid->Contains(Next) && !FindUnitAt(Next) && !Result.Contains(Next))
                {
                    Result.Add(Next, Step);
                    NextEdge.Add(Next);
                }
            }
        }
        Edge = NextEdge;
    }
    return Result;
}

bool ABattleManager::MoveSelectedUnit(const FHexCoord& Coord)
{
    const TMap<FHexCoord, int32> Reachable = GetReachableHexes();
    const int32* Steps = Reachable.Find(Coord);
    if (!Steps)
    {
        return false;
    }

    SelectedUnit->MoveTo(Coord, *Steps);                      // rules
    SelectedUnit->SetActorLocation(Grid->HexToWorld(Coord));  // presentation
    UpdateActionMenu();                                       // presentation
    return true;
}

void ABattleManager::ShowMessage(const FString& Message) const
{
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
            if (!GetMoveButton())
            {
                UE_LOG(LogTemp, Warning, TEXT("BattleManager: the action menu has no button named Move_Button."));
            }
            if (!Cast<UTextBlock>(ActionMenu->GetWidgetFromName(TEXT("MoveButtonText"))))
            {
                UE_LOG(LogTemp, Warning, TEXT("BattleManager: the action menu has no text named MoveButtonText."));
            }
        }
    }

    if (ActionMenu)
    {
        // SelfHitTestInvisible: the buttons can be clicked, but the empty space
        // around them lets clicks through to the battlefield.
        ActionMenu->SetVisibility(SelectedUnit ? ESlateVisibility::SelfHitTestInvisible
                                               : ESlateVisibility::Collapsed);
    }

    if (UWidget* MoveButton = GetMoveButton())
    {
        MoveButton->SetIsEnabled(!GetReachableHexes().IsEmpty());
    }

    // Steps left out of the steps per turn, e.g. "Move 2/3".
    UTextBlock* MoveText = ActionMenu
        ? Cast<UTextBlock>(ActionMenu->GetWidgetFromName(TEXT("MoveButtonText"))) : nullptr;
    if (MoveText && SelectedUnit)
    {
        MoveText->SetText(FText::FromString(FString::Printf(TEXT("Move %d/%d"),
            SelectedUnit->GetStepsLeft(), SelectedUnit->GetStats().MoveRange)));
    }
}

UWidget* ABattleManager::GetMoveButton() const
{
    return ActionMenu ? ActionMenu->GetWidgetFromName(TEXT("Move_Button")) : nullptr;
}

bool ABattleManager::IsMouseOnMoveButton() const
{
    const UWidget* MoveButton = GetMoveButton();
    return MoveButton && SelectedUnit
        && MoveButton->GetCachedGeometry().IsUnderLocation(UWidgetLayoutLibrary::GetMousePositionOnPlatform());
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
