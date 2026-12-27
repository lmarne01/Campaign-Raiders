#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Battle/SkillButtonWidget.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/InputComponent.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Grid/HexGridActor.h"
#include "InputCoreTypes.h"
#include "Skills/Skill.h"

namespace
{
    // Names the action menu widget must use for its parts.
    const TCHAR* const MoveButtonName = TEXT("Move_Button");
    const TCHAR* const MoveTextName = TEXT("MoveButtonText");
    const TCHAR* const AttackButtonName = TEXT("Attack_Button");
    const TCHAR* const EndTurnButtonName = TEXT("End_Turn_Button");
    const TCHAR* const SkillBoxName = TEXT("Skill_Box");
    const TCHAR* const SkillsButtonName = TEXT("Skills_Button");
}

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
    StartNextTurn();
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
    // The battlefield can only be clicked after choosing an action.
    if (!bChoosingMove && !bChoosingAttack && !bChoosingSkill)
    {
        return;
    }

    // A disabled button lets clicks through to the battlefield. Ignore them,
    // so that clicking it does not cancel the action.
    if (IsMouseOnButton())
    {
        return;
    }

    FHexCoord Coord;
    const bool bOnGrid = GetHexUnderMouse(Coord);

    // After the Move button, a click on a green hex moves the unit.
    // Any other click cancels the move.
    if (bChoosingMove)
    {
        StopChoosing();
        if (bOnGrid)
        {
            MoveSelectedUnit(Coord);
        }
        return;
    }

    // After a skill button, a click on a highlighted unit uses the skill.
    if (bChoosingSkill)
    {
        const int32 Index = ChosenSkill;  // StopChoosing clears it
        StopChoosing();

        // An area skill is aimed at a hex. Other skills at a unit, which may
        // be clicked on its body.
        const USkill* Skill = SelectedUnit && SelectedUnit->GetSkills().IsValidIndex(Index)
            ? SelectedUnit->GetSkills()[Index].Skill.Get() : nullptr;
        if (Skill && Skill->Radius > 0)
        {
            if (bOnGrid)
            {
                UseSkillAt(Index, Coord);
            }
        }
        else
        {
            UseSkillWithSelectedUnit(Index, GetUnitUnderMouse());
        }
        return;
    }

    // The same for the Attack button, with a click on an enemy in range.
    StopChoosing();
    AttackWithSelectedUnit(GetUnitUnderMouse());
}

void ABattleManager::StartMove()
{
    if (!Grid || !SelectedUnit)
    {
        return;
    }

    StopChoosing();
    CloseSkillList();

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

void ABattleManager::StopChoosing()
{
    bChoosingMove = false;
    bChoosingAttack = false;
    bChoosingSkill = false;
    ChosenSkill = INDEX_NONE;
    if (Grid)
    {
        Grid->DrawGrid();
    }
}

TMap<FHexCoord, int32> ABattleManager::GetReachableHexes() const
{
    return SelectedUnit ? FindPaths(*SelectedUnit, SelectedUnit->GetStepsLeft())
                        : TMap<FHexCoord, int32>();
}

TMap<FHexCoord, int32> ABattleManager::FindPaths(const ABattleUnit& Unit, int32 MaxSteps) const
{
    TMap<FHexCoord, int32> Result;
    if (!Grid)
    {
        return Result;
    }

    // Spread out from the unit one step at a time. Each hex is found by the
    // shortest way first, so its number of steps never has to be corrected.
    TArray<FHexCoord> Edge = { Unit.GetCoord() };
    for (int32 Step = 1; Step <= MaxSteps && !Edge.IsEmpty(); ++Step)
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
    UpdateTurnHex();                                          // presentation
    ShowMessage(FString::Printf(TEXT("Moved to (%d, %d), steps left: %d"),
                                Coord.Q, Coord.R, SelectedUnit->GetStepsLeft()));
    CheckBattleEnd(); // last, because it can clear the selected unit
    return true;
}

void ABattleManager::StartAttack()
{
    if (!Grid || !SelectedUnit)
    {
        return;
    }

    StopChoosing();
    CloseSkillList();

    TArray<FHexCoord> TargetHexes;
    for (const ABattleUnit* Target : GetAttackTargets())
    {
        TargetHexes.Add(Target->GetCoord());
    }

    if (TargetHexes.IsEmpty())
    {
        ShowMessage(TEXT("Nobody to attack"));
        return;
    }

    bChoosingAttack = true;
    Grid->DrawGrid(TargetHexes, FColor::Red);
}

TArray<ABattleUnit*> ABattleManager::GetAttackTargets() const
{
    TArray<ABattleUnit*> Result;
    if (!SelectedUnit || SelectedUnit->IsActionUsed())
    {
        return Result;
    }

    for (ABattleUnit* Enemy : GetUnits(EBattleTeam::Enemy))
    {
        if (FHexCoord::Distance(SelectedUnit->GetCoord(), Enemy->GetCoord()) <= SelectedUnit->GetReach())
        {
            Result.Add(Enemy);
        }
    }
    return Result;
}

bool ABattleManager::AttackWithSelectedUnit(ABattleUnit* Target)
{
    if (!Target || !GetAttackTargets().Contains(Target))
    {
        return false;
    }

    const int32 Damage = SelectedUnit->AttackUnit(*Target);
    ShowMessage(FString::Printf(TEXT("Hit for %d, enemy health: %d/%d%s"),
                                Damage, Target->GetHealth(), Target->GetStats().MaxHealth,
                                Target->IsAlive() ? TEXT("") : TEXT(" (defeated)")));
    UpdateActionMenu();
    CheckBattleEnd();
    return true;
}

void ABattleManager::ToggleSkillList()
{
    if (!SelectedUnit)
    {
        return;
    }

    StopChoosing();
    bSkillListOpen = !bSkillListOpen;
    UpdateSkillButtons();
}

void ABattleManager::CloseSkillList()
{
    bSkillListOpen = false;
    UpdateSkillButtons();
}

void ABattleManager::StartSkill(int32 Index)
{
    if (!Grid || !SelectedUnit)
    {
        return;
    }

    StopChoosing();
    CloseSkillList();

    const TArray<FHexCoord> TargetHexes = GetSkillHexes(Index);
    if (TargetHexes.IsEmpty())
    {
        ShowMessage(TEXT("Nobody to use it on"));
        return;
    }

    const USkill* Skill = SelectedUnit->GetSkills()[Index].Skill;
    if (Skill->Target == ESkillTarget::Self)
    {
        UseSkillWithSelectedUnit(Index, SelectedUnit);
        return;
    }

    bChoosingSkill = true;
    ChosenSkill = Index;
    Grid->DrawGrid(TargetHexes, Skill->Target == ESkillTarget::Enemy ? FColor::Red : FColor::Green);
}

TArray<ABattleUnit*> ABattleManager::GetSkillTargets(int32 Index) const
{
    TArray<ABattleUnit*> Result;
    if (!SelectedUnit || !SelectedUnit->CanUseSkill(Index))
    {
        return Result;
    }

    const USkill* Skill = SelectedUnit->GetSkills()[Index].Skill;
    if (Skill->Target == ESkillTarget::Self)
    {
        Result.Add(SelectedUnit);
        return Result;
    }

    const EBattleTeam OwnTeam = SelectedUnit->GetTeam();
    const EBattleTeam OtherTeam = (OwnTeam == EBattleTeam::Ally) ? EBattleTeam::Enemy : EBattleTeam::Ally;
    for (ABattleUnit* Unit : GetUnits(Skill->Target == ESkillTarget::Ally ? OwnTeam : OtherTeam))
    {
        if (FHexCoord::Distance(SelectedUnit->GetCoord(), Unit->GetCoord()) <= Skill->Range + Skill->Radius)
        {
            Result.Add(Unit);
        }
    }
    return Result;
}

TArray<FHexCoord> ABattleManager::GetSkillHexes(int32 Index) const
{
    TArray<FHexCoord> Result;
    const TArray<ABattleUnit*> Targets = GetSkillTargets(Index);
    if (Targets.IsEmpty() || !Grid)
    {
        return Result;
    }

    const USkill* Skill = SelectedUnit->GetSkills()[Index].Skill;
    if (Skill->Target == ESkillTarget::Self || Skill->Radius == 0)
    {
        for (const ABattleUnit* Target : Targets)
        {
            Result.Add(Target->GetCoord());
        }
        return Result;
    }

    // An area skill: any hex in range, even an empty one, if its area hits someone.
    for (const FHexCoord& Hex : Grid->GetCells())
    {
        if (FHexCoord::Distance(SelectedUnit->GetCoord(), Hex) <= Skill->Range
            && !GetUnitsHitAt(Index, Hex).IsEmpty())
        {
            Result.Add(Hex);
        }
    }
    return Result;
}

TArray<ABattleUnit*> ABattleManager::GetUnitsHitAt(int32 Index, const FHexCoord& Hex) const
{
    TArray<ABattleUnit*> Result;
    const TArray<ABattleUnit*> Targets = GetSkillTargets(Index);
    if (Targets.IsEmpty())
    {
        return Result;
    }

    const USkill* Skill = SelectedUnit->GetSkills()[Index].Skill;
    if (Skill->Target == ESkillTarget::Self || Skill->Radius == 0)
    {
        // One unit: the one on the hex, if it is a target.
        for (ABattleUnit* Target : Targets)
        {
            if (Target->GetCoord() == Hex)
            {
                Result.Add(Target);
            }
        }
        return Result;
    }

    // An area: the hex must be in range, and every target near it is hit.
    if (FHexCoord::Distance(SelectedUnit->GetCoord(), Hex) > Skill->Range)
    {
        return Result;
    }
    for (ABattleUnit* Target : Targets)
    {
        if (FHexCoord::Distance(Hex, Target->GetCoord()) <= Skill->Radius)
        {
            Result.Add(Target);
        }
    }
    return Result;
}

bool ABattleManager::UseSkillWithSelectedUnit(int32 Index, ABattleUnit* Target)
{
    return Target && UseSkillAt(Index, Target->GetCoord());
}

bool ABattleManager::UseSkillAt(int32 Index, const FHexCoord& Hex)
{
    const TArray<ABattleUnit*> Hit = GetUnitsHitAt(Index, Hex);
    if (Hit.IsEmpty())
    {
        return false;
    }

    const USkill* Skill = SelectedUnit->GetSkills()[Index].Skill;
    const TArray<int32> Amounts = SelectedUnit->UseSkillOnAll(Index, Hit);
    for (int32 i = 0; i < Hit.Num(); ++i)
    {
        const ABattleUnit* Target = Hit[i];
        const FString Name = UEnum::GetDisplayValueAsText(Target->GetUnitClass()).ToString();
        if (Skill->Effect == ESkillEffect::Damage)
        {
            ShowMessage(FString::Printf(TEXT("%s hits %s for %d, health: %d/%d%s"),
                                        *Skill->GetLabel(), *Name, Amounts[i], Target->GetHealth(),
                                        Target->GetStats().MaxHealth, Target->IsAlive() ? TEXT("") : TEXT(" (defeated)")));
        }
        else if (Skill->Effect == ESkillEffect::Buff)
        {
            // e.g. "Shield Wall gives Paladin DEF +3 for 2 turns"
            ShowMessage(FString::Printf(TEXT("%s gives %s %s %+d for %d turns"),
                                        *Skill->GetLabel(), *Name, GetStatLabel(Skill->BuffStat),
                                        Amounts[i], Skill->BuffTurns));
        }
        else
        {
            ShowMessage(FString::Printf(TEXT("%s heals %s for %d, health: %d/%d"),
                                        *Skill->GetLabel(), *Name, Amounts[i], Target->GetHealth(),
                                        Target->GetStats().MaxHealth));
        }
    }

    UpdateActionMenu();
    CheckBattleEnd();
    return true;
}

void ABattleManager::UpdateSkillButtons()
{
    // The Skills button opens the list, if the unit has any skills.
    if (UWidget* SkillsButton = GetMenuWidget(SkillsButtonName))
    {
        SkillsButton->SetIsEnabled(SelectedUnit && !SelectedUnit->GetSkills().IsEmpty());
    }

    UPanelWidget* Box = Cast<UPanelWidget>(GetMenuWidget(SkillBoxName));
    if (!Box)
    {
        return;
    }
    Box->SetVisibility(bSkillListOpen && SelectedUnit ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

    // A new unit: one button for each of its skills.
    if (SkillButtonsUnit != SelectedUnit)
    {
        Box->ClearChildren();
        SkillButtons.Reset();
        SkillButtonsUnit = SelectedUnit;
        for (int32 Index = 0; SelectedUnit && Index < SelectedUnit->GetSkills().Num(); ++Index)
        {
            USkillButtonWidget* Button = CreateWidget<USkillButtonWidget>(ActionMenu, USkillButtonWidget::StaticClass());
            Button->Setup(this, Index);
            // A little space between the buttons, in a vertical or horizontal box.
            UPanelSlot* Slot = Box->AddChild(Button);
            if (UVerticalBoxSlot* VerticalSlot = Cast<UVerticalBoxSlot>(Slot))
            {
                VerticalSlot->SetPadding(FMargin(0.f, 2.f));
            }
            else if (UHorizontalBoxSlot* HorizontalSlot = Cast<UHorizontalBoxSlot>(Slot))
            {
                HorizontalSlot->SetPadding(FMargin(4.f, 0.f));
            }
            SkillButtons.Add(Button);
        }
    }

    // Text and state, e.g. "Heavy Blow (ready in 2)" or "Second Wind (used)".
    for (int32 Index = 0; Index < SkillButtons.Num(); ++Index)
    {
        const FUnitSkill& Entry = SelectedUnit->GetSkills()[Index];
        FString Label = Entry.Skill ? Entry.Skill->GetLabel() : TEXT("?");
        if (Entry.UsesLeft == 0)
        {
            Label += TEXT(" (used)");
        }
        else if (Entry.CooldownLeft > 0)
        {
            Label += FString::Printf(TEXT(" (ready in %d)"), Entry.CooldownLeft);
        }
        SkillButtons[Index]->SetLabel(Label);
        SkillButtons[Index]->SetIsEnabled(!GetSkillTargets(Index).IsEmpty());
    }
}

void ABattleManager::EndTurn()
{
    if (!ActiveUnit)
    {
        return;
    }

    StopChoosing();
    CheckBattleEnd();
    StartNextTurn(); // does nothing if the battle has ended
}

void ABattleManager::StartNextTurn()
{
    ActiveUnit = nullptr;

    // Stops at a living ally. Enemies can defeat the last one on the way, so
    // this is checked again before every turn.
    while (!ActiveUnit && BattleResult == EBattleResult::Ongoing && !GetUnits(EBattleTeam::Ally).IsEmpty())
    {
        if (WaitingUnits.IsEmpty())
        {
            ++Round;
            WaitingUnits.Append(GetTurnOrder());
        }

        ABattleUnit* Next = WaitingUnits[0];
        WaitingUnits.RemoveAt(0);
        if (!Next || !Next->IsAlive())
        {
            continue; // defeated while waiting for its turn
        }

        Next->StartTurn();

        const FString ClassName = UEnum::GetDisplayValueAsText(Next->GetUnitClass()).ToString();
        if (Next->GetTeam() == EBattleTeam::Enemy)
        {
            // Every enemy is a monster for now. Non-monsters will play smarter.
            ShowMessage(FString::Printf(TEXT("Round %d: enemy %s's turn"), Round, *ClassName));
            TakeMonsterTurn(*Next);
            CheckBattleEnd();
            continue;
        }

        ShowMessage(FString::Printf(TEXT("Round %d: your %s's turn"), Round, *ClassName));
        ActiveUnit = Next;
    }

    SelectUnit(ActiveUnit);
    UpdateTurnHex();
}

void ABattleManager::TakeMonsterTurn(ABattleUnit& Monster)
{
    if (!Grid)
    {
        return;
    }

    // 1. Get close.
    int32 Steps = 0;
    const FHexCoord Destination = ChooseMonsterHex(Monster, Steps);
    if (Steps > 0)
    {
        Monster.MoveTo(Destination, Steps);                         // rules
        Monster.SetActorLocation(Grid->HexToWorld(Destination));    // presentation
        ShowMessage(FString::Printf(TEXT("Enemy moved to (%d, %d)"), Destination.Q, Destination.R));
    }

    // 2. Attack, if the weapon reaches.
    ABattleUnit* Target = FindNearestAlly(Monster.GetCoord());
    if (Target && FHexCoord::Distance(Monster.GetCoord(), Target->GetCoord()) <= Monster.GetReach())
    {
        const int32 Damage = Monster.AttackUnit(*Target);
        ShowMessage(FString::Printf(TEXT("Enemy hits you for %d, your health: %d/%d%s"),
                                    Damage, Target->GetHealth(), Target->GetStats().MaxHealth,
                                    Target->IsAlive() ? TEXT("") : TEXT(" (defeated)")));
    }
}

void ABattleManager::UpdateTurnHex() const
{
    if (!Grid)
    {
        return;
    }

    if (ActiveUnit)
    {
        Grid->SetFilledHex(ActiveUnit->GetCoord(), FColor(255, 190, 30)); // gold
    }
    else
    {
        Grid->ClearFilledHex();
    }
}

void ABattleManager::CheckBattleEnd()
{
    if (BattleResult != EBattleResult::Ongoing)
    {
        return; // already ended
    }

    if (GetUnits(EBattleTeam::Enemy).IsEmpty())
    {
        BattleResult = EBattleResult::Victory;
    }
    else if (GetUnits(EBattleTeam::Ally).IsEmpty())
    {
        BattleResult = EBattleResult::Defeat;
    }
    else
    {
        return; // both sides can still fight
    }

    // Nobody has a turn any more, which also hides the action menu.
    ActiveUnit = nullptr;
    WaitingUnits.Reset();
    SelectUnit(nullptr);
    UpdateTurnHex();

    // Placeholder presentation: large text that stays on screen.
    const bool bVictory = BattleResult == EBattleResult::Victory;
    const TCHAR* const Text = bVictory ? TEXT("VICTORY") : TEXT("DEFEAT");
    UE_LOG(LogTemp, Log, TEXT("BattleManager: %s"), Text);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(INDEX_NONE, 60.f, bVictory ? FColor::Green : FColor::Red,
                                         Text, /*bNewerOnTop*/ true, FVector2D(4.f, 4.f));
    }
}

FHexCoord ABattleManager::ChooseMonsterHex(const ABattleUnit& Monster, int32& OutSteps) const
{
    // How many hexes the monster would still be out of reach on this hex.
    auto GetGap = [this, &Monster](const FHexCoord& Coord)
    {
        const ABattleUnit* Ally = FindNearestAlly(Coord);
        return Ally ? FMath::Max(0, FHexCoord::Distance(Coord, Ally->GetCoord()) - Monster.GetReach()) : 0;
    };

    // Look at every hex it could ever walk to, not only this turn, so that it
    // does not walk into a dead end. The smallest gap wins, then the fewest steps.
    const TMap<FHexCoord, int32> Paths = FindPaths(Monster, MAX_int32);
    FHexCoord Best = Monster.GetCoord();
    int32 BestSteps = 0;
    int32 BestGap = GetGap(Best);
    for (const TPair<FHexCoord, int32>& Path : Paths)
    {
        const int32 Gap = GetGap(Path.Key);
        if (Gap < BestGap || (Gap == BestGap && Path.Value < BestSteps))
        {
            Best = Path.Key;
            BestSteps = Path.Value;
            BestGap = Gap;
        }
    }

    // Too far for one turn: follow the path back until the steps are enough.
    while (BestSteps > Monster.GetStepsLeft())
    {
        --BestSteps;
        if (BestSteps == 0)
        {
            Best = Monster.GetCoord();
            break;
        }
        for (int32 Direction = 0; Direction < 6; ++Direction)
        {
            const FHexCoord Previous = Best.Neighbor(Direction);
            const int32* Steps = Paths.Find(Previous);
            if (Steps && *Steps == BestSteps)
            {
                Best = Previous;
                break;
            }
        }
    }

    OutSteps = BestSteps;
    return Best;
}

ABattleUnit* ABattleManager::FindNearestAlly(const FHexCoord& Coord) const
{
    ABattleUnit* Nearest = nullptr;
    for (ABattleUnit* Ally : GetUnits(EBattleTeam::Ally))
    {
        if (!Nearest || FHexCoord::Distance(Coord, Ally->GetCoord()) < FHexCoord::Distance(Coord, Nearest->GetCoord()))
        {
            Nearest = Ally;
        }
    }
    return Nearest;
}

TArray<ABattleUnit*> ABattleManager::GetTurnOrder() const
{
    TArray<ABattleUnit*> Result = GetUnits(EBattleTeam::Ally);
    Result.Append(GetUnits(EBattleTeam::Enemy));

    // A stable sort keeps units with the same initiative in the order they
    // already have, so allies stay before enemies.
    Result.StableSort([](const ABattleUnit& A, const ABattleUnit& B)
    {
        return A.GetInitiative() > B.GetInitiative();
    });
    return Result;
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
    // The active unit is always a living ally.
    const bool bCanSelect = Unit && Unit == ActiveUnit;
    // A new unit: its skill list starts closed.
    if (SelectedUnit != (bCanSelect ? Unit : nullptr))
    {
        bSkillListOpen = false;
    }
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
            for (const TCHAR* Name : { MoveButtonName, MoveTextName, AttackButtonName, EndTurnButtonName, SkillsButtonName, SkillBoxName })
            {
                if (!GetMenuWidget(Name))
                {
                    UE_LOG(LogTemp, Warning, TEXT("BattleManager: the action menu has nothing named %s."), Name);
                }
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

    if (UWidget* MoveButton = GetMenuWidget(MoveButtonName))
    {
        MoveButton->SetIsEnabled(!GetReachableHexes().IsEmpty());
    }
    if (UWidget* AttackButton = GetMenuWidget(AttackButtonName))
    {
        AttackButton->SetIsEnabled(!GetAttackTargets().IsEmpty());
    }
    UpdateSkillButtons();

    // Steps left out of the steps per turn, e.g. "Move 2/3".
    UTextBlock* MoveText = Cast<UTextBlock>(GetMenuWidget(MoveTextName));
    if (MoveText && SelectedUnit)
    {
        MoveText->SetText(FText::FromString(FString::Printf(TEXT("Move %d/%d"),
            SelectedUnit->GetStepsLeft(), SelectedUnit->GetMoveRange())));
    }
}

UWidget* ABattleManager::GetMenuWidget(const TCHAR* Name) const
{
    return ActionMenu ? ActionMenu->GetWidgetFromName(Name) : nullptr;
}

bool ABattleManager::IsMouseOnButton() const
{
    if (!SelectedUnit)
    {
        return false; // the menu is hidden
    }

    const FVector2D Mouse = UWidgetLayoutLibrary::GetMousePositionOnPlatform();
    for (const TCHAR* Name : { MoveButtonName, AttackButtonName, SkillsButtonName })
    {
        const UWidget* Button = GetMenuWidget(Name);
        if (Button && Button->GetCachedGeometry().IsUnderLocation(Mouse))
        {
            return true;
        }
    }
    for (const USkillButtonWidget* Button : SkillButtons)
    {
        if (Button && Button->GetCachedGeometry().IsUnderLocation(Mouse))
        {
            return true;
        }
    }
    return false;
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
        const FHexCoord Coord = AHexGridActor::ColRowToHex(Entry.Column, Entry.Row);
        if (!Grid->Contains(Coord))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: column %d, row %d is outside the grid."),
                   Entry.Column, Entry.Row);
            continue;
        }

        if (!IsInStartArea(Entry.Team, Entry.Column))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: column %d is not on the %s side of the grid."),
                   Entry.Column, Entry.Team == EBattleTeam::Ally ? TEXT("allies'") : TEXT("enemies'"));
            continue;
        }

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
            Unit->InitUnit(Entry.Team, Entry.UnitClass, Coord, Entry.Weapon);
            if (const int32 LeftOut = Unit->SetSkills(Entry.Skills))
            {
                UE_LOG(LogTemp, Warning, TEXT("BattleManager: %d skill(s) left out, because a %s cannot use them."),
                       LeftOut, *UEnum::GetDisplayValueAsText(Entry.UnitClass).ToString());
            }
            Unit->SetModel(ClassModels.FindRef(Entry.UnitClass));  // presentation
            Units.Add(Unit);
        }
    }
}

bool ABattleManager::IsInStartArea(EBattleTeam Team, int32 Column) const
{
    // Width 5: allies in columns 0-1, enemies in 3-4. Width 6: 0-2 and 3-5.
    const int32 HalfWidth = Grid->GetGridWidth() / 2;
    return (Team == EBattleTeam::Ally) ? Column < HalfWidth
                                       : Column >= Grid->GetGridWidth() - HalfWidth;
}

ABattleUnit* ABattleManager::FindUnitAt(const FHexCoord& Coord) const
{
    for (ABattleUnit* Unit : Units)
    {
        if (Unit && Unit->IsAlive() && Unit->GetCoord() == Coord)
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
