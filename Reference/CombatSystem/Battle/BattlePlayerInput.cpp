#include "Battle/BattlePlayerInput.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Grid/HexGridActor.h"
#include "InputCoreTypes.h"

namespace
{
    // Identifies the status text, so a new one replaces the old one.
    constexpr int32 StatusMessageKey = 7301;

    const TCHAR* GetStatusText(EBattlePhase Phase)
    {
        switch (Phase)
        {
        case EBattlePhase::PartyTurn:
            return TEXT("YOUR TURN - click a blue unit, then a hex to move or an enemy to attack. Space ends the turn.");
        case EBattlePhase::EnemyTurn:
            return TEXT("ENEMY TURN");
        case EBattlePhase::Victory:
            return TEXT("VICTORY");
        case EBattlePhase::Defeat:
            return TEXT("DEFEAT");
        default:
            return TEXT("Battle not started - the lineup needs at least one ally and one enemy with stats.");
        }
    }
}

void UBattlePlayerInput::BeginPlay()
{
    Super::BeginPlay();

    Manager = Cast<ABattleManager>(GetOwner());
    Controller = GetWorld()->GetFirstPlayerController();
    if (!Manager || !Controller)
    {
        UE_LOG(LogTemp, Warning, TEXT("BattlePlayerInput: needs a BattleManager and a player."));
        return;
    }

    Manager->OnBattleChanged.AddUObject(this, &UBattlePlayerInput::Refresh);

    Controller->bShowMouseCursor = true;
    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    Controller->SetInputMode(InputMode);

    Manager->EnableInput(Controller);
    if (UInputComponent* Input = Manager->InputComponent)
    {
        Input->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &UBattlePlayerInput::HandleClick);
        Input->BindKey(EKeys::SpaceBar, IE_Pressed, this, &UBattlePlayerInput::HandleEndTurn);
    }
}

void UBattlePlayerInput::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (GEngine)
    {
        GEngine->RemoveOnScreenDebugMessage(StatusMessageKey);
    }
    Super::EndPlay(EndPlayReason);
}

void UBattlePlayerInput::HandleClick()
{
    FHexCoord Coord;
    if (Manager->GetPhase() != EBattlePhase::PartyTurn || !GetHexUnderCursor(Coord))
    {
        return;
    }

    ABattleUnit* ClickedUnit = Manager->FindUnitAt(Coord);
    if (ClickedUnit && ClickedUnit->GetTeam() == EBattleTeam::Ally)
    {
        SelectedUnit = ClickedUnit;
        Refresh();
    }
    else if (SelectedUnit && ClickedUnit)
    {
        Manager->AttackUnit(SelectedUnit, ClickedUnit);
    }
    else if (SelectedUnit)
    {
        Manager->MoveUnit(SelectedUnit, Coord);
    }
}

void UBattlePlayerInput::HandleEndTurn()
{
    Manager->EndPartyTurn();
}

bool UBattlePlayerInput::GetHexUnderCursor(FHexCoord& OutCoord) const
{
    const AHexGridActor* Grid = Manager->GetGrid();
    if (!Grid)
    {
        return false;
    }

    // Units are tall, so clicking one counts as clicking the hex it stands on.
    FHitResult Hit;
    if (Controller->GetHitResultUnderCursor(ECC_Visibility, /*bTraceComplex*/ false, Hit))
    {
        if (const ABattleUnit* Unit = Cast<ABattleUnit>(Hit.GetActor()))
        {
            OutCoord = Unit->GetCoord();
            return true;
        }
    }

    // Otherwise, find where the mouse ray meets the ground.
    FVector Origin;
    FVector Direction;
    if (!Controller->DeprojectMousePositionToWorld(Origin, Direction) || FMath::IsNearlyZero(Direction.Z))
    {
        return false;
    }
    const double Distance = (Grid->GetActorLocation().Z - Origin.Z) / Direction.Z;
    if (Distance < 0.0)
    {
        return false;
    }

    OutCoord = Grid->WorldToHex(Origin + Direction * Distance);
    return Grid->Contains(OutCoord);
}

void UBattlePlayerInput::Refresh()
{
    const EBattlePhase Phase = Manager->GetPhase();
    if (Phase != EBattlePhase::PartyTurn)
    {
        SelectedUnit = nullptr;
    }

    TMap<FHexCoord, FColor> Highlights;
    if (SelectedUnit)
    {
        Highlights.Add(SelectedUnit->GetCoord(), FColor::Green);
        for (const TPair<FHexCoord, int32>& Option : Manager->GetMoveOptions(SelectedUnit))
        {
            Highlights.Add(Option.Key, FColor::Cyan);
        }
        for (const ABattleUnit* Target : Manager->GetAttackTargets(SelectedUnit))
        {
            Highlights.Add(Target->GetCoord(), FColor::Red);
        }
    }
    if (AHexGridActor* Grid = Manager->GetGrid())
    {
        Grid->SetHighlights(Highlights);
    }

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(StatusMessageKey, 100000.f, FColor::White, GetStatusText(Phase));
    }
}
