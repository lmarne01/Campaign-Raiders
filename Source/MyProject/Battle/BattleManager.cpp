#include "Battle/BattleManager.h"
#include "Battle/BattleAnimator.h"
#include "Battle/BattleUnit.h"
#include "Battle/ButtonIcon.h"
#include "Battle/ObstacleTooltipWidget.h"
#include "Battle/RaiderParts.h"
#include "Battle/RaiderRig.h"
#include "Battle/SkillButtonWidget.h"
#include "Algo/Reverse.h"
#include "Algo/StableSort.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Campaign/CampaignEvent.h"
#include "Campaign/CampaignSettings.h"
#include "Campaign/CampaignEventWidget.h"
#include "Campaign/AttunementWidget.h"
#include "Campaign/CampaignMapWidget.h"
#include "Components/Button.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/InputComponent.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Grid/HexGridActor.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"
#include "Items/Attunement.h"
#include "Items/Weapon.h"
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

    // How long VICTORY is shown before the campaign map comes back.
    constexpr float VictorySeconds = 3.f;

    // All the health a unit can lose, to see how much thorns took.
    int32 GetTotalHealth(const ABattleUnit& Unit)
    {
        return Unit.GetHealth() + Unit.GetTempHealth();
    }

    // What a hit gave the unit it hurt, e.g. " (POISON)".
    FString GetHitDebuffText(const TArray<FStatBonus>& Debuffs, int32 Damage)
    {
        TArray<FString> Names;
        if (Damage > 0)
        {
            for (const FStatBonus& Debuff : Debuffs)
            {
                Names.Add(GetBuffText(Debuff.Stat, Debuff.Amount));
            }
        }
        return Names.IsEmpty() ? FString() : FString::Printf(TEXT(" (%s)"), *FString::Join(Names, TEXT(", ")));
    }

    // The health of a character between battles. -1 in the lineup is full health.
    int32 GetEntryHealth(const FBattleUnitSpawn& Entry)
    {
        return Entry.Health < 0 ? ABattleUnit::GetClassStats(Entry.UnitClass).MaxHealth : Entry.Health;
    }

    // Heals a character between battles, also a fallen one.
    void HealEntry(FBattleUnitSpawn& Entry, int32 Percent)
    {
        const int32 MaxHealth = ABattleUnit::GetClassStats(Entry.UnitClass).MaxHealth;
        Entry.Health = FMath::Min(MaxHealth, GetEntryHealth(Entry) + MaxHealth * Percent / 100);
    }
}

ABattleManager::ABattleManager()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false; // turned on while aiming
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    Animator = CreateDefaultSubobject<UBattleAnimator>(TEXT("Animator"));
}

void ABattleManager::BeginPlay()
{
    Super::BeginPlay();
    SetupAnimator();
    SetupMouseInput();
    if (bStartOnCampaignMap)
    {
        const int32 Seed = FMath::Rand();
        UE_LOG(LogTemp, Log, TEXT("BattleManager: new campaign, seed %d"), Seed);
        FRandomStream Random(Seed);
        Campaign = FCampaign::Generate(Random);
        if (ShowCampaignMap())
        {
            return; // the battles start from the map
        }
    }
    SpawnLineup();
    StartNextTurn();
}

bool ABattleManager::ShowCampaignMap()
{
    APlayerController* Player = GetWorld()->GetFirstPlayerController();
    CampaignMap = Player ? CreateWidget<UCampaignMapWidget>(Player) : nullptr;
    if (!CampaignMap)
    {
        return false;
    }

    CampaignMap->Setup(CampaignMapTexture, BattleIcon, RestIcon, EventIcon, PotionIcon, BossIcon);
    UpdateCampaignMap();
    CampaignMap->OnPlaceChosen.BindUObject(this, &ABattleManager::GoToPlace);
    CampaignMap->OnCharacterChosen.BindUObject(this, &ABattleManager::GivePotion);
    CampaignMap->OnAttunements.BindUObject(this, &ABattleManager::OpenAttunements);
    CampaignMap->OnFolded.BindUObject(this, &ABattleManager::StartNextTurn);
    CampaignMap->AddToViewport(/*ZOrder*/ 10); // above the action menu
    return true;
}

void ABattleManager::GoToPlace(int32 Place)
{
    if (CurrentEvent || !Campaign.GoTo(Place))
    {
        return;
    }

    if (Campaign.Places[Place].Type == ECampaignPlace::Rest)
    {
        // The map stays open, and shows the party's new health and place.
        HealParty(RestHealPercent);
        UpdateCampaignMap();
        return;
    }
    if (Campaign.Places[Place].Type == ECampaignPlace::Event)
    {
        MeetUnknown();
        return;
    }
    StartMapBattle();
}

void ABattleManager::StartMapBattle()
{
    // The battlefield is made behind the map, and the first turn waits until
    // the map is gone.
    if (CampaignMap)
    {
        CampaignMap->FoldUp();
    }
    SetupRandomBattle(FMath::Rand());
}

void ABattleManager::MeetUnknown()
{
    const FName Rarity = UCampaignSettings::RollRarity(GetDefault<UCampaignSettings>()->EventRarities);
    TArray<UCampaignEvent*> Known;
    TArray<UCampaignEvent*> Fitting;
    for (UCampaignEvent* Event : Events)
    {
        // An entry can be left empty in the editor.
        if (Event && Event->CanHappen(*this))
        {
            Known.Add(Event);
            if (Event->Rarity == Rarity)
            {
                Fitting.Add(Event);
            }
        }
    }

    // If there is no event of this rarity yet, any other will do.
    const TArray<UCampaignEvent*>& Pool = Fitting.IsEmpty() ? Known : Fitting;
    UE_LOG(LogTemp, Log, TEXT("BattleManager: the question mark is a %s event"),
           *Rarity.ToString());
    StartEvent(Pool.IsEmpty() ? nullptr : Pool[FMath::RandRange(0, Pool.Num() - 1)]);
}

void ABattleManager::StartEvent(UCampaignEvent* Event)
{
    // The map stays open under the event, and shows the party's new place and health.
    if (Event)
    {
        Event->Start(*this);
    }
    UpdateCampaignMap();
    if (!Event)
    {
        UE_LOG(LogTemp, Warning, TEXT("BattleManager: no event assigned, so nothing happens."));
        return;
    }

    CurrentEvent = Event;
    APlayerController* Player = GetWorld()->GetFirstPlayerController();
    EventScreen = Player ? CreateWidget<UCampaignEventWidget>(Player) : nullptr;
    if (EventScreen)
    {
        EventScreen->Setup(Event);
        EventScreen->OnChosen.BindUObject(this, &ABattleManager::FinishEvent);
        EventScreen->AddToViewport(/*ZOrder*/ 20); // above the map
    }
}

void ABattleManager::FinishEvent(int32 Choice)
{
    if (!CurrentEvent)
    {
        return;
    }
    const UCampaignEvent* Event = CurrentEvent;
    CurrentEvent = nullptr;
    EventScreen = nullptr;
    Event->Choose(Choice, *this);
    UpdateCampaignMap();
    // If the choice exists and has a Next, start that event.
    if (Event->Choices.IsValidIndex(Choice) && Event->Choices[Choice].Next)
    {
        if (Event->Choices[Choice].StartsBattle())
        {
            PageAfterBattle = Event->Choices[Choice].Next; // see ReturnToMap
        }
        else
        {
            StartEvent(Event->Choices[Choice].Next);
        }
    }
}

void ABattleManager::ReturnToMap()
{
    ShowCampaignMap();
    if (PageAfterBattle)
    {
        // Forgotten first, so that it does not open again after the next battle.
        UCampaignEvent* Page = PageAfterBattle;
        PageAfterBattle = nullptr;
        StartEvent(Page);
    }
}

void ABattleManager::HealParty(int32 Percent)
{
    for (FBattleUnitSpawn& Entry : Lineup)
    {
        if (Entry.Team == EBattleTeam::Ally)
        {
            HealEntry(Entry, Percent);
        }
    }
}

void ABattleManager::DamageParty(int32 Damage)
{
    for (FBattleUnitSpawn& Entry : Lineup)
    {
        if (Entry.Team == EBattleTeam::Ally && Entry.Health != 0)
        {
            Entry.Health = FMath::Max(1, GetEntryHealth(Entry) - Damage);
        }
    }
}

void ABattleManager::HealMostDamaged()
{
    FBattleUnitSpawn* Worst = nullptr;
    int32 MostLost = 0;
    for (FBattleUnitSpawn& Entry : Lineup)
    {
        const int32 Lost = ABattleUnit::GetClassStats(Entry.UnitClass).MaxHealth - GetEntryHealth(Entry);
        if (Entry.Team == EBattleTeam::Ally && Lost > MostLost)
        {
            Worst = &Entry;
            MostLost = Lost;
        }
    }
    if (Worst) // nobody if everyone is healthy
    {
        HealEntry(*Worst, 100);
    }
}

int32 ABattleManager::FindLearner(const USkill* Skill) const
{
    return Skill ? Lineup.IndexOfByPredicate([Skill](const FBattleUnitSpawn& Entry)
    {
        const bool bKnown = Entry.Skills.Contains(Skill) || (Entry.Weapon && Entry.Weapon->Skills.Contains(Skill));
        return Entry.Team == EBattleTeam::Ally && Skill->CanBeUsedBy(Entry.UnitClass) && !bKnown;
    }) : INDEX_NONE;
}

void ABattleManager::LearnSkill(USkill* Skill)
{
    const int32 Entry = FindLearner(Skill);
    if (Entry != INDEX_NONE)
    {
        Lineup[Entry].Skills.Add(Skill);
    }
}

void ABattleManager::HurtParty(int32 Percent)
{
    for (FBattleUnitSpawn& Entry : Lineup)
    {
        if (Entry.Team == EBattleTeam::Ally && Entry.Health != 0)
        {
            const int32 MaxHealth = ABattleUnit::GetClassStats(Entry.UnitClass).MaxHealth;
            Entry.Health = FMath::Max(1, GetEntryHealth(Entry) - MaxHealth * Percent / 100);
        }
    }
}

TArray<FMapCharacter> ABattleManager::GetPartyOnMap() const
{
    TArray<FMapCharacter> Result;
    for (int32 Index = 0; Index < Lineup.Num(); ++Index)
    {
        const FBattleUnitSpawn& Entry = Lineup[Index];
        if (Entry.Team == EBattleTeam::Ally)
        {
            const int32 MaxHealth = ABattleUnit::GetClassStats(Entry.UnitClass).MaxHealth;
            const int32 Health = GetEntryHealth(Entry);
            FMapCharacter& Character = Result.AddDefaulted_GetRef();
            Character.Entry = Index;
            Character.Text = FString::Printf(TEXT("%s %d/%d%s"),
                *UEnum::GetDisplayValueAsText(Entry.UnitClass).ToString(), Health, MaxHealth,
                Health == 0 ? TEXT(" (fallen)") : TEXT(""));
            Character.bCanDrink = Potions > 0 && Health < MaxHealth;
        }
    }
    return Result;
}

void ABattleManager::UpdateCampaignMap()
{
    if (CampaignMap)
    {
        CampaignMap->ShowCampaign(Campaign, GetPartyOnMap(), Potions, CleanseFlasks);
    }
}

void ABattleManager::GivePotion(int32 Entry)
{
    const TArray<FMapCharacter> Party = GetPartyOnMap();
    const FMapCharacter* Character = Party.FindByPredicate([Entry](const FMapCharacter& Other) { return Other.Entry == Entry; });
    if (CurrentEvent || !Character || !Character->bCanDrink)
    {
        return;
    }
    --Potions;
    HealEntry(Lineup[Entry], PotionHealPercent);
    UpdateCampaignMap();
}

void ABattleManager::OpenAttunements()
{
    APlayerController* Player = GetWorld()->GetFirstPlayerController();
    if (!Player || !CanChangeAttunements() || (AttunementScreen && AttunementScreen->IsInViewport()))
    {
        return;
    }
    AttunementScreen = CreateWidget<UAttunementWidget>(Player);
    if (AttunementScreen)
    {
        UpdateAttunements();
        AttunementScreen->OnPutOn.BindWeakLambda(this, [this](int32 Entry, int32 Index) { PutOnAttunement(Entry, Index); });
        AttunementScreen->OnTakeOff.BindWeakLambda(this, [this](int32 Entry, int32 Slot) { TakeOffAttunement(Entry, Slot); });
        AttunementScreen->OnSwapWeapon.BindWeakLambda(this, [this](int32 Entry, int32 Index) { SwapWeapon(Entry, Index); });
        AttunementScreen->AddToViewport(/*ZOrder*/ 15); // above the map
    }
}

TArray<FAttunementCharacter> ABattleManager::GetPartyAttunements() const
{
    TArray<FAttunementCharacter> Result;
    for (const FMapCharacter& Character : GetPartyOnMap())
    {
        const FBattleUnitSpawn& Entry = Lineup[Character.Entry];
        Result.Add({ Character.Entry, Entry.UnitClass, Character.Text, Entry.Weapon, Entry.Attunements });
    }
    return Result;
}

void ABattleManager::UpdateAttunements()
{
    if (AttunementScreen)
    {
        AttunementScreen->Show(GetPartyAttunements(), AttunementBag, WeaponBag);
    }
}

bool ABattleManager::CanChangeAttunements() const
{
    return !CurrentEvent && !ActiveUnit;
}

bool ABattleManager::PutOnAttunement(int32 Entry, int32 BagIndex)
{
    if (!CanChangeAttunements() || !Lineup.IsValidIndex(Entry) || Lineup[Entry].Team != EBattleTeam::Ally
        || !AttunementBag.IsValidIndex(BagIndex) || !AttunementBag[BagIndex])
    {
        return false;
    }
    UAttunement* Attunement = AttunementBag[BagIndex];
    FBattleUnitSpawn& Character = Lineup[Entry];
    if (!Attunement->GetProblem(Character.UnitClass, Character.Attunements).IsEmpty())
    {
        return false;
    }
    AttunementBag.RemoveAt(BagIndex);
    Character.Attunements.Add(Attunement);
    UpdateAttunements();
    return true;
}

bool ABattleManager::TakeOffAttunement(int32 Entry, int32 Slot)
{
    if (!CanChangeAttunements() || !Lineup.IsValidIndex(Entry) || Lineup[Entry].Team != EBattleTeam::Ally
        || !Lineup[Entry].Attunements.IsValidIndex(Slot))
    {
        return false;
    }
    TArray<TObjectPtr<UAttunement>>& Worn = Lineup[Entry].Attunements;
    if (UAttunement* Attunement = Worn[Slot]) // can be left empty in the editor
    {
        AttunementBag.Add(Attunement);
    }
    Worn.RemoveAt(Slot);

    // Without the extra slots of what was taken off, the last ones may not fit.
    while (Worn.Num() > UAttunement::GetNumSlots(Worn))
    {
        if (UAttunement* Attunement = Worn.Pop())
        {
            AttunementBag.Add(Attunement);
        }
    }
    UpdateAttunements();
    return true;
}

bool ABattleManager::SwapWeapon(int32 Entry, int32 BagIndex)
{
    if (!CanChangeAttunements() || !Lineup.IsValidIndex(Entry) || Lineup[Entry].Team != EBattleTeam::Ally
        || !WeaponBag.IsValidIndex(BagIndex) || !WeaponBag[BagIndex]
        || !WeaponBag[BagIndex]->GetClassProblem(Lineup[Entry].UnitClass).IsEmpty())
    {
        return false;
    }
    Swap(Lineup[Entry].Weapon, WeaponBag[BagIndex]);
    if (!WeaponBag[BagIndex]) // it was unarmed
    {
        WeaponBag.RemoveAt(BagIndex);
    }
    UpdateAttunements();
    return true;
}

FString ABattleManager::FindPotion()
{
    const UCampaignSettings* Settings = GetDefault<UCampaignSettings>();
    if (FMath::RandRange(0, 99) >= Settings->PotionChancePercent)
    {
        return FString();
    }

    // Something was found. A second roll decides which of the two.
    if (FMath::RandRange(0, 99) < Settings->CleanseSharePercent)
    {
        ++CleanseFlasks;
        UE_LOG(LogTemp, Log, TEXT("BattleManager: found a cleanse flask, the party has %d"), CleanseFlasks);
        return TEXT("Found a cleanse flask");
    }
    ++Potions;
    UE_LOG(LogTemp, Log, TEXT("BattleManager: found a potion, the party has %d"), Potions);
    return TEXT("Found a potion");
}

bool ABattleManager::HasEquipment(const UEquipment* Equipment) const
{
    const UAttunement* Attunement = Cast<UAttunement>(Equipment);
    const UWeapon* Weapon = Cast<UWeapon>(Equipment);
    return (Attunement && AttunementBag.Contains(Attunement)) || (Weapon && WeaponBag.Contains(Weapon))
        || Lineup.ContainsByPredicate([Attunement, Weapon](const FBattleUnitSpawn& Entry)
    {
        return Entry.Team == EBattleTeam::Ally
            && ((Attunement && Entry.Attunements.Contains(Attunement)) || (Weapon && Entry.Weapon == Weapon));
    });
}

FString ABattleManager::FindEquipment()
{
    const UCampaignSettings* Settings = GetDefault<UCampaignSettings>();
    if (FMath::RandRange(0, 99) >= Settings->EquipmentChancePercent)
    {
        return FString();
    }

    // Something was found. Like for events, the rarity is decided first.
    const FName Rarity = UCampaignSettings::RollRarity(Settings->EquipmentRarities);
    TArray<UEquipment*> Useful;
    TArray<UEquipment*> Fitting;
    for (UEquipment* Equipment : EquipmentFinds)
    {
        if (!Equipment || HasEquipment(Equipment)) // an entry can be left empty in the editor
        {
            continue;
        }
        const bool bUsable = Lineup.ContainsByPredicate([Equipment](const FBattleUnitSpawn& Entry)
        {
            // Full slots do not count: something can be taken off for it.
            return Entry.Team == EBattleTeam::Ally && Equipment->GetClassProblem(Entry.UnitClass).IsEmpty();
        });
        if (bUsable)
        {
            Useful.Add(Equipment);
            if (Equipment->Rarity == Rarity)
            {
                Fitting.Add(Equipment);
            }
        }
    }

    // If there is nothing left of this rarity, any other will do.
    const TArray<UEquipment*>& Pool = Fitting.IsEmpty() ? Useful : Fitting;
    if (Pool.IsEmpty())
    {
        UE_LOG(LogTemp, Log, TEXT("BattleManager: there is no equipment left to find"));
        return FString();
    }
    UEquipment* Found = Pool[FMath::RandRange(0, Pool.Num() - 1)];
    if (UWeapon* Weapon = Cast<UWeapon>(Found))
    {
        WeaponBag.Add(Weapon);
    }
    else if (UAttunement* Attunement = Cast<UAttunement>(Found))
    {
        AttunementBag.Add(Attunement);
    }
    UE_LOG(LogTemp, Log, TEXT("BattleManager: found %s (%s)"), *Found->GetLabel(), *Found->Rarity.ToString());
    return FString::Printf(TEXT("Found: %s (%s)"), *Found->GetLabel(), *Found->Rarity.ToString());
}

void ABattleManager::ClearBattle()
{
    for (ABattleUnit* Unit : Units)
    {
        if (Unit)
        {
            Unit->Destroy();
        }
    }
    Units.Reset();
    LineupUnits.Reset();
    Animator->RemoveUnits();
    Boss = nullptr;
    BossCalls.Reset();
    bBossAngry = false;

    ActiveUnit = nullptr;
    WaitingUnits.Reset();
    Round = 0;
    BattleResult = EBattleResult::Ongoing;
    SelectUnit(nullptr);
    UpdateTurnHex();
}

void ABattleManager::KeepWounds()
{
    for (int32 Index = 0; Index < LineupUnits.Num(); ++Index)
    {
        const ABattleUnit* Unit = LineupUnits[Index];
        if (Unit && Unit->GetTeam() == EBattleTeam::Ally)
        {
            Lineup[Index].Health = Unit->GetHealth();
        }
    }
}

int32 ABattleManager::GetNumEarlyEnemies(int32 NumEnemies) const
{
    if (Campaign.Visited.IsEmpty() || EarlyEnemies.IsEmpty())
    {
        return 0;
    }
    const int32 Step = Campaign.Places[Campaign.Visited.Last()].Step; // the first is 0
    if (Step < EarlySteps)
    {
        return NumEnemies;
    }
    return Step < EarlySteps + MixedSteps ? NumEnemies - NumEnemies / 2 : 0;
}

void ABattleManager::SetupRandomBattle(int32 Seed)
{
    if (!Grid)
    {
        UE_LOG(LogTemp, Warning, TEXT("BattleManager: no Grid assigned."));
        return;
    }
    UE_LOG(LogTemp, Log, TEXT("BattleManager: random battle, seed %d"), Seed);
    ClearBattle();
    FRandomStream Random(Seed);

    // Who fights: the party from the lineup, and as many enemies.
    TArray<FBattleUnitSpawn> Allies = Lineup.FilterByPredicate(
        [](const FBattleUnitSpawn& Entry) { return Entry.Team == EBattleTeam::Ally; });
    TArray<FBattleUnitSpawn> Enemies;
    const int32 NumEarly = GetNumEarlyEnemies(Allies.Num());
    const bool bBossBattle = Campaign.IsAtEnd() && !Bosses.IsEmpty();
    if (bBossBattle)
    {
        Enemies.Add(Bosses[Random.RandRange(0, Bosses.Num() - 1)]);
        Enemies.Last().Team = EBattleTeam::Enemy;

        // Decided now, so that the same seed gives the same helpers.
        for (int32 Index = 0; Index < BossHelpers && !EarlyEnemies.IsEmpty(); ++Index)
        {
            BossCalls.Add(EarlyEnemies[Random.RandRange(0, EarlyEnemies.Num() - 1)]);
            BossCalls.Last().Team = EBattleTeam::Enemy;
        }
    }
    else if (RandomEnemies.IsEmpty() && NumEarly < Allies.Num())
    {
        Enemies = Lineup.FilterByPredicate(
            [](const FBattleUnitSpawn& Entry) { return Entry.Team == EBattleTeam::Enemy; });
    }
    else
    {
        for (int32 Index = 0; Index < Allies.Num(); ++Index)
        {
            const TArray<FBattleUnitSpawn>& Pool = Index < NumEarly ? EarlyEnemies : RandomEnemies;
            Enemies.Add(Pool[Random.RandRange(0, Pool.Num() - 1)]);
            Enemies.Last().Team = EBattleTeam::Enemy;
        }
    }

    // Where they fight.
    const FBattlefield Battlefield = BattlefieldGenerator::Generate(
        RandomBattlefield, Allies.Num(), Enemies.Num(), Random);
    auto Place = [](TArray<FBattleUnitSpawn>& Side, const TArray<FIntPoint>& Starts)
    {
        for (int32 Index = 0; Index < Side.Num(); ++Index)
        {
            Side[Index].Column = Starts[Index].X;
            Side[Index].Row = Starts[Index].Y;
        }
    };
    Place(Allies, Battlefield.AllyStarts);
    Place(Enemies, Battlefield.EnemyStarts);

    Grid->SetLayout(Battlefield.Columns, Battlefield.Rows, Battlefield.Blocked);
    Lineup = Allies;
    Lineup.Append(Enemies);
    SpawnLineup();
    Boss = bBossBattle ? LineupUnits.Last() : nullptr; // the only enemy, so the last one

    // The engine gives the player a body, a grey ball in the middle of the
    // level. It would look like one of the obstacles.
    const APlayerController* Player = GetWorld()->GetFirstPlayerController();
    if (APawn* Body = Player ? Player->GetPawn() : nullptr)
    {
        Body->SetActorHiddenInGame(true);
    }
}

void ABattleManager::SetupAnimator()
{
    Animator->SetEnabled(true);
    Animator->OnFinished.BindUObject(this, &ABattleManager::HandleAnimationsFinished);
    if (Grid)
    {
        Animator->OnShake.BindUObject(Grid.Get(), &AHexGridActor::SetCameraOffset);
    }
}

void ABattleManager::HandleAnimationsFinished()
{
    if (bTurnsWaiting)
    {
        StartNextTurn();
    }
    else
    {
        UpdateActionMenu(); // the buttons can be used again
    }
}

void ABattleManager::ShowMove(ABattleUnit& Unit, const TArray<FHexCoord>& Path)
{
    TArray<FVector> Points;
    for (const FHexCoord& Coord : Path)
    {
        Points.Add(Grid->HexToWorld(Coord));
    }
    Animator->Move(Unit, Points);
}

void ABattleManager::HoldVisuals(const TArray<ABattleUnit*>& Targets) const
{
    if (Animator->IsEnabled())
    {
        for (ABattleUnit* Target : Targets)
        {
            Target->HoldVisuals();
        }
    }
}

void ABattleManager::ShowAction(ABattleUnit& User, const USkill* Skill, const FHexCoord& Hex,
                                const TArray<ABattleUnit*>& Targets, const TArray<FString>& Messages, int32 Thorns,
                                const TArray<FHexCoord>& HitAt)
{
    const bool bDamage = !Skill || Skill->Effect == ESkillEffect::Damage;
    const FActionVisuals Visuals = Skill ? Skill->Visuals
        : User.GetWeapon() ? User.GetWeapon()->Visuals : FActionVisuals();

    // The pose. A bow also shoots at a unit next to it, so the projectile
    // decides, not the distance.
    ERaiderClip Clip = ERaiderClip::Cast;
    if (!bDamage)
    {
        Clip = ERaiderClip::Raise;
    }
    else if (!Skill || !Skill->bIsSpell)
    {
        const bool bNear = FHexCoord::Distance(User.GetCoord(), Hex) <= 1;
        Clip = !Visuals.bThrown && (Visuals.Projectile || !bNear) ? ERaiderClip::Shoot : ERaiderClip::Strike;
    }

    // From the hexes, because the user may still be walking on screen.
    FVector Aim = Grid ? Grid->HexToWorld(Hex) : User.GetActorLocation();
    const FVector From = Grid ? Grid->HexToWorld(User.GetCoord()) : User.GetActorLocation();

    // An area skill lands once, in the middle of its area. Its model reaches
    // 60 cm, and is scaled to go past the middle of the outer hexes.
    TArray<FVector> ImpactAt;
    float ImpactScale = 1.f;
    const bool bLine = Skill && Skill->IsLine();
    if (Skill && Skill->bCone && Grid)
    {
        // A cone lands on each of its hexes.
        for (const FHexCoord& ConeHex : GetShapeHexes(User, *Skill, Hex))
        {
            ImpactAt.Add(Grid->HexToWorld(ConeHex));
        }
    }
    else if (Skill && Skill->IsArea() && !bLine && Grid)
    {
        const double HexDistance = FVector::Dist(Grid->HexToWorld(Hex), Grid->HexToWorld(Hex.Neighbor(0)));
        ImpactAt.Add(Skill->IsAroundUser() ? From : Aim);
        ImpactScale = ((Skill->IsAroundUser() ? Skill->Range : Skill->Radius) * HexDistance + 40.0) / 60.0;
    }
    else
    {
        for (int32 Index = 0; Index < Targets.Num(); ++Index)
        {
            const FHexCoord At = HitAt.IsValidIndex(Index) ? HitAt[Index] : Targets[Index]->GetCoord();
            ImpactAt.Add(Grid ? Grid->HexToWorld(At) : Targets[Index]->GetActorLocation());
        }
        if (bLine && Grid)
        {
            // Its beam goes on to the end of the line.
            const TArray<FHexCoord> Line = GetShapeHexes(User, *Skill, Hex);
            Aim = Grid->HexToWorld(Line.IsEmpty() ? Hex : Line.Last());
        }
    }

    // Remembered now, because an enemy's next attack can already be carried out
    // before this one is shown.
    TArray<bool> Alive;
    for (const ABattleUnit* Target : Targets)
    {
        Alive.Add(Target->IsAlive());
    }
    TArray<TPair<ABattleUnit*, FVector>> Pushed; // and where to
    for (int32 Index = 0; Grid && Index < HitAt.Num(); ++Index)
    {
        if (Targets[Index]->GetCoord() != HitAt[Index])
        {
            Pushed.Emplace(Targets[Index], Grid->HexToWorld(Targets[Index]->GetCoord()));
        }
    }
    TArray<FString> AllMessages = Messages;
    if (Thorns > 0)
    {
        AllMessages.Add(FString::Printf(TEXT("Thorns hurt %s for %d, health: %d/%d%s"),
                                        *UEnum::GetDisplayValueAsText(User.GetUnitClass()).ToString(), Thorns,
                                        User.GetHealth(), User.GetStats().MaxHealth,
                                        User.IsAlive() ? TEXT("") : TEXT(" (defeated)")));
    }

    Animator->Act(User, Clip, Aim,
        [this, From, Targets, Alive, Pushed, AllMessages, bDamage, Thorns, Attacker = &User, bAttackerAlive = User.IsAlive()]()
        {
            for (const FString& Message : AllMessages)
            {
                ShowMessage(Message);
            }
            for (const TPair<ABattleUnit*, FVector>& Push : Pushed)
            {
                Animator->Slide(*Push.Key, Push.Value);
            }
            if (!Animator->IsEnabled())
            {
                return; // nothing was held back
            }
            Attacker->ReleaseVisuals();
            if (Thorns > 0)
            {
                Attacker->GetRig()->Play(bAttackerAlive ? ERaiderClip::Hit : ERaiderClip::Defeat);
            }
            for (int32 Index = 0; Index < Targets.Num(); ++Index)
            {
                ABattleUnit* Target = Targets[Index];
                Target->ReleaseVisuals();
                if (bDamage)
                {
                    // Turned to the attacker, so that it is knocked away from it.
                    Target->GetRig()->FaceTowards(From, /*bAtOnce*/ true);
                    Target->GetRig()->Play(Alive[Index] ? ERaiderClip::Hit : ERaiderClip::Defeat);
                }
            }
            if (bDamage)
            {
                Animator->Shake();
            }
        }, Visuals, ImpactAt, ImpactScale, bLine);
}

void ABattleManager::SetupButtonIcons()
{
    const TPair<const TCHAR*, UTexture2D*> Icons[] = {
        { MoveButtonName, MoveIcon }, { AttackButtonName, AttackIcon },
        { SkillsButtonName, SkillsIcon }, { EndTurnButtonName, EndTurnIcon } };
    for (const TPair<const TCHAR*, UTexture2D*>& Entry : Icons)
    {
        UButton* Button = Cast<UButton>(GetMenuWidget(Entry.Key));
        if (Button && Entry.Value && ActionMenu->WidgetTree)
        {
            // The Move button keeps its text, for the steps left.
            UTextBlock* Badge = Entry.Key == MoveButtonName
                ? Cast<UTextBlock>(GetMenuWidget(MoveTextName)) : nullptr;
            ButtonIcon::Set(*ActionMenu->WidgetTree, *Button, *Entry.Value, Badge);
        }
    }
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

    ObstacleTooltip = CreateWidget<UObstacleTooltipWidget>(Player);
    if (ObstacleTooltip)
    {
        ObstacleTooltip->Setup(this);
        ObstacleTooltip->SetVisibility(ESlateVisibility::HitTestInvisible); // clicks go through it
        ObstacleTooltip->AddToViewport(/*ZOrder*/ 5); // above the menu, below the campaign map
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
        if (Skill && Skill->IsArea())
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
    if (!Grid || !SelectedUnit || Animator->IsPlaying())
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
    AimHexes.Reset();
    AimPreview.Reset();
    SetActorTickEnabled(false);
    if (Grid)
    {
        Grid->ClearAimArrow();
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
                if (Grid->Contains(Next) && !Grid->IsBlocked(Next) && !FindUnitAt(Next) && !Result.Contains(Next))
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

TArray<FHexCoord> ABattleManager::TracePath(const TMap<FHexCoord, int32>& Paths, const FHexCoord& End)
{
    TArray<FHexCoord> Result;
    const int32* EndSteps = Paths.Find(End);
    if (!EndSteps)
    {
        return Result;
    }

    // Back from the end: next to every hex there is one that is a step closer.
    Result.Add(End);
    for (int32 Steps = *EndSteps - 1; Steps > 0; --Steps)
    {
        for (int32 Direction = 0; Direction < 6; ++Direction)
        {
            const FHexCoord Previous = Result.Last().Neighbor(Direction);
            const int32* PreviousSteps = Paths.Find(Previous);
            if (PreviousSteps && *PreviousSteps == Steps)
            {
                Result.Add(Previous);
                break;
            }
        }
    }
    Algo::Reverse(Result);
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
    ShowMove(*SelectedUnit, TracePath(Reachable, Coord));     // presentation
    UpdateActionMenu();                                       // presentation
    Animator->Then([this]() { UpdateTurnHex(); });            // presentation
    ShowMessage(FString::Printf(TEXT("Moved to (%d, %d), steps left: %d"),
                                Coord.Q, Coord.R, SelectedUnit->GetStepsLeft()));
    CheckBattleEnd(); // last, because it can clear the selected unit
    return true;
}

void ABattleManager::StartAttack()
{
    if (!Grid || !SelectedUnit || Animator->IsPlaying())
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
    StartAiming(TargetHexes, FColor::Red, SelectedUnit->GetReach() > 1);
}

TArray<ABattleUnit*> ABattleManager::GetAttackTargets() const
{
    TArray<ABattleUnit*> Result;
    if (!SelectedUnit || !SelectedUnit->CanAttack())
    {
        return Result;
    }

    for (ABattleUnit* Enemy : GetUnits(EBattleTeam::Enemy))
    {
        if (FHexCoord::Distance(SelectedUnit->GetCoord(), Enemy->GetCoord()) <= SelectedUnit->GetReach()
            && HasClearShot(SelectedUnit->GetCoord(), Enemy->GetCoord()))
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

    HoldVisuals({ Target, SelectedUnit });
    const int32 Before = GetTotalHealth(*SelectedUnit);
    const int32 Damage = SelectedUnit->AttackUnit(*Target);
    const FString Message = FString::Printf(TEXT("Hit for %d, enemy health: %d/%d%s"),
                                            Damage, Target->GetHealth(), Target->GetStats().MaxHealth,
                                            Target->IsAlive() ? *GetHitDebuffText(SelectedUnit->GetHitDebuffs(), Damage) : TEXT(" (defeated)"));
    TArray<ABattleUnit*> Hit = { Target };
    TArray<FString> Messages = { Message };
    SpreadHit(*SelectedUnit, /*Skill*/ nullptr, Target->GetCoord(), Damage, Hit, Messages);
    ShowAction(*SelectedUnit, /*Skill*/ nullptr, Target->GetCoord(), Hit, Messages,
               Before - GetTotalHealth(*SelectedUnit));
    FinishPlayerAction();
    return true;
}

void ABattleManager::FinishPlayerAction()
{
    UpdateActionMenu();
    CheckBattleEnd();
    if (BattleResult != EBattleResult::Ongoing || !ActiveUnit || ActiveUnit->IsAlive())
    {
        return;
    }

    // Thorns defeated it, so its turn is over.
    ActiveUnit = nullptr;
    SelectUnit(nullptr);
    UpdateTurnHex();
    if (Animator->IsPlaying())
    {
        bTurnsWaiting = true; // HandleAnimationsFinished goes on from here
    }
    else
    {
        StartNextTurn();
    }
}

void ABattleManager::ToggleSkillList()
{
    if (!SelectedUnit || Animator->IsPlaying())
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
    if (!Grid || !SelectedUnit || Animator->IsPlaying())
    {
        return;
    }

    StopChoosing();
    CloseSkillList();

    TArray<FHexCoord> TargetHexes = GetSkillHexes(Index);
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

    if (Skill->HasDirection())
    {
        // A cone or line can be aimed anywhere on that side, so show who can be
        // hit instead. AimAt shows its hexes.
        TargetHexes.Reset();
        for (const ABattleUnit* Target : GetSkillTargets(Index))
        {
            TargetHexes.Add(Target->GetCoord());
        }
    }

    bChoosingSkill = true;
    ChosenSkill = Index;
    const bool bAtEnemies = Skill->Target == ESkillTarget::Enemy;
    StartAiming(TargetHexes, bAtEnemies ? FColor::Red : FColor::Green,
                !Skill->IsAroundUser() && (Skill->IsArea() || Skill->DoesJump() || (bAtEnemies && Skill->Range > 1)));
}

void ABattleManager::StartAiming(const TArray<FHexCoord>& Hexes, const FColor& Highlight, bool bFollowMouse)
{
    AimHexes = Hexes;
    AimHighlight = Highlight;
    Grid->DrawGrid(AimHexes, AimHighlight);
    SetActorTickEnabled(bFollowMouse); // Tick moves the arrow, or turns the cone or line
}

void ABattleManager::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    FHexCoord Hex;
    bool bOnGrid = !IsMouseOnButton() && GetHexUnderMouse(Hex);

    // An area skill is aimed at a hex. Everything else at a unit, which can
    // also be clicked on its body, so the arrow must point at that unit.
    const bool bArea = bChoosingSkill && SelectedUnit && SelectedUnit->GetSkills()[ChosenSkill].Skill->IsArea();
    const ABattleUnit* Unit = bArea || IsMouseOnButton() ? nullptr : GetUnitUnderMouse();
    if (Unit)
    {
        Hex = Unit->GetCoord();
        bOnGrid = true;
    }
    AimAt(bOnGrid ? &Hex : nullptr);
}

void ABattleManager::AimAt(const FHexCoord* Hex)
{
    if (!Grid || !(bChoosingSkill || bChoosingAttack) || !SelectedUnit)
    {
        return;
    }

    // A cone or line has no arrow: its own hexes show where it goes.
    const USkill* Skill = bChoosingSkill ? SelectedUnit->GetSkills()[ChosenSkill].Skill.Get() : nullptr;
    if (Skill && Skill->HasDirection())
    {
        const TArray<FHexCoord> Shape = Hex ? GetShapeHexes(*SelectedUnit, *Skill, *Hex) : TArray<FHexCoord>();
        if (Shape != AimPreview)
        {
            AimPreview = Shape;
            const bool bHitsSomeone = Shape.IsEmpty() || !GetUnitsHitAt(ChosenSkill, *Hex).IsEmpty();
            Grid->DrawGrid(Shape.IsEmpty() ? AimHexes : Shape, bHitsSomeone ? AimHighlight : FColor(110, 110, 110));
        }
        return;
    }

    if (Skill && Skill->IsAroundUser())
    {
        return; // the same wherever the mouse is
    }

    // Drawing the grid is slow, so only when the arrow changes.
    FHexCoord OldHex;
    FColor Color;
    const bool bHadArrow = Grid->GetAimArrow(OldHex, Color);
    const bool bHasArrow = Hex && *Hex != SelectedUnit->GetCoord();
    if (bHadArrow == bHasArrow && (!bHasArrow || OldHex == *Hex))
    {
        return;
    }

    AimPreview.Reset();
    if (bHasArrow)
    {
        if (Skill && Skill->DoesJump())
        {
            // Who else it would hit.
            for (const ABattleUnit* Unit : GetUnitsHitAt(ChosenSkill, *Hex))
            {
                AimPreview.Add(Unit->GetCoord());
            }
        }
        Grid->SetAimArrow(SelectedUnit->GetCoord(), *Hex,
                          AimHexes.Contains(*Hex) ? FColor(255, 110, 20) : FColor(110, 110, 110));
    }
    else
    {
        Grid->ClearAimArrow();
    }
    Grid->DrawGrid(AimPreview.IsEmpty() ? AimHexes : AimPreview, AimHighlight);
}

TArray<ABattleUnit*> ABattleManager::GetSkillTargets(int32 Index) const
{
    TArray<ABattleUnit*> Result;
    if (!SelectedUnit || !SelectedUnit->CanUseSkill(Index))
    {
        return Result;
    }

    // Poison prevents healing, so a heal is not wasted on a poisoned unit.
    const USkill* Skill = SelectedUnit->GetSkills()[Index].Skill;
    auto CanGain = [Skill](const ABattleUnit& Unit)
    {
        return Skill->Effect != ESkillEffect::Heal || !Unit.IsPoisoned();
    };
    if (Skill->Target == ESkillTarget::Self)
    {
        if (CanGain(*SelectedUnit))
        {
            Result.Add(SelectedUnit);
        }
        return Result;
    }

    const EBattleTeam OwnTeam = SelectedUnit->GetTeam();
    const EBattleTeam OtherTeam = (OwnTeam == EBattleTeam::Ally) ? EBattleTeam::Enemy : EBattleTeam::Ally;
    for (ABattleUnit* Unit : GetUnits(Skill->Target == ESkillTarget::Ally ? OwnTeam : OtherTeam))
    {
        // Skills on allies are not shots. An area skill is a shot at a hex, not
        // at a unit, so GetUnitsHitAt checks its way.
        // One that starts at the user, like a cone, does need a clear way to each unit.
        const bool bShot = Skill->Target == ESkillTarget::Enemy && (Skill->StartsAtUser() || Skill->Radius == 0);
        const int32 Reach = Skill->Range + (Skill->StartsAtUser() ? 0 : Skill->Radius);
        // A line does not reach every hex that is near enough.
        const bool bInLine = !Skill->IsLine()
            || GetShapeHexes(*SelectedUnit, *Skill, Unit->GetCoord()).Contains(Unit->GetCoord());
        if (bInLine && FHexCoord::Distance(SelectedUnit->GetCoord(), Unit->GetCoord()) <= Reach
            && (!bShot || HasClearShot(SelectedUnit->GetCoord(), Unit->GetCoord())) && CanGain(*Unit))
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
    if (!Skill->IsArea())
    {
        for (const ABattleUnit* Target : Targets)
        {
            Result.Add(Target->GetCoord());
        }
        return Result;
    }

    // An area skill: any hex in range, even an empty one, if its area hits
    // someone. A cone or line only needs a direction, so any hex is in range.
    for (const FHexCoord& Hex : Grid->GetCells())
    {
        if ((Skill->HasDirection() || FHexCoord::Distance(SelectedUnit->GetCoord(), Hex) <= Skill->Range)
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
    if (!Skill->IsArea())
    {
        // One unit: the one on the hex, if it is a target. Then those it jumps to.
        for (ABattleUnit* Target : Targets)
        {
            if (Target->GetCoord() == Hex)
            {
                Result.Add(Target);
                Result.Append(GetJumpTargets(*Skill, *Target));
            }
        }
        return Result;
    }

    if (Skill->HasDirection())
    {
        const TArray<FHexCoord> Shape = GetShapeHexes(*SelectedUnit, *Skill, Hex);
        for (ABattleUnit* Target : Targets)
        {
            if (Shape.Contains(Target->GetCoord()))
            {
                Result.Add(Target);
            }
        }
        return Result;
    }

    if (Skill->IsAroundUser())
    {
        // Any hex around the user will do: it hits everyone there.
        const int32 Distance = FHexCoord::Distance(SelectedUnit->GetCoord(), Hex);
        return Distance > 0 && Distance <= Skill->Range ? Targets : Result;
    }

    // An area: the hex must be in range with nothing in the way, and every
    // target near it is hit, also behind an obstacle.
    if (FHexCoord::Distance(SelectedUnit->GetCoord(), Hex) > Skill->Range
        || (Skill->Target == ESkillTarget::Enemy && !HasClearShot(SelectedUnit->GetCoord(), Hex)))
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

TArray<FHexCoord> ABattleManager::GetShapeHexes(const ABattleUnit& User, const USkill& Skill, const FHexCoord& Towards) const
{
    TArray<FHexCoord> Result;
    const FHexCoord From = User.GetCoord();
    if (Towards == From)
    {
        return Result; // no direction
    }
    const int32 Direction = FHexCoord::GetDirection(From, Towards);
    for (const FHexCoord& Hex : Skill.IsLine() ? FHexCoord::GetLine(From, Direction, Skill.Range)
                                               : FHexCoord::GetCone(From, Direction, Skill.Range))
    {
        // Skills on allies are not shots, so obstacles do not stop those.
        const bool bFree = !Grid || (Grid->Contains(Hex) && !Grid->IsBlocked(Hex));
        if (bFree && (Skill.Target != ESkillTarget::Enemy || HasClearShot(From, Hex)))
        {
            Result.Add(Hex);
        }
    }
    return Result;
}

TArray<ABattleUnit*> ABattleManager::GetJumpTargets(const USkill& Skill, const ABattleUnit& First) const
{
    TArray<ABattleUnit*> Result;
    if (!Skill.DoesJump())
    {
        return Result;
    }

    const FHexCoord From = First.GetCoord();
    for (ABattleUnit* Unit : GetUnits(First.GetTeam()))
    {
        // The same rules as for the first unit, but seen from there.
        const bool bClear = Skill.Target != ESkillTarget::Enemy || HasClearShot(From, Unit->GetCoord());
        const bool bCanGain = Skill.Effect != ESkillEffect::Heal || !Unit->IsPoisoned();
        if (Unit != &First && FHexCoord::Distance(From, Unit->GetCoord()) <= Skill.JumpRange && bClear && bCanGain)
        {
            Result.Add(Unit);
        }
    }

    // The nearest first, and of those equally near the one with the least health.
    Algo::StableSort(Result, [&From](const ABattleUnit* A, const ABattleUnit* B)
    {
        const int32 DistanceA = FHexCoord::Distance(From, A->GetCoord());
        const int32 DistanceB = FHexCoord::Distance(From, B->GetCoord());
        return DistanceA != DistanceB ? DistanceA < DistanceB : A->GetHealth() < B->GetHealth();
    });
    Result.SetNum(FMath::Min(Result.Num(), Skill.Jumps));
    return Result;
}

void ABattleManager::PushTargets(const ABattleUnit& User, const USkill& Skill, const TArray<ABattleUnit*>& Hit,
                                 const TArray<int32>& Amounts) const
{
    if (!Grid || Skill.Effect != ESkillEffect::Damage || Skill.Push <= 0)
    {
        return;
    }

    // Like a debuff: only who was hurt and is still standing.
    TArray<ABattleUnit*> Pushed;
    for (int32 Index = 0; Index < Hit.Num(); ++Index)
    {
        if (Amounts[Index] > 0 && Hit[Index]->IsAlive() && Hit[Index] != &User)
        {
            Pushed.Add(Hit[Index]);
        }
    }

    // The furthest first, so that they make room for those in front of them.
    const FHexCoord From = User.GetCoord();
    Algo::StableSort(Pushed, [&From](const ABattleUnit* A, const ABattleUnit* B)
    {
        return FHexCoord::Distance(From, A->GetCoord()) > FHexCoord::Distance(From, B->GetCoord());
    });
    for (ABattleUnit* Unit : Pushed)
    {
        const int32 Direction = FHexCoord::GetDirection(From, Unit->GetCoord());
        for (int32 Step = 0; Step < Skill.Push; ++Step)
        {
            const FHexCoord Next = Unit->GetCoord().Neighbor(Direction);
            if (!Grid->Contains(Next) || Grid->IsBlocked(Next) || FindUnitAt(Next))
            {
                break; // something is in the way, so it stays here
            }
            Unit->MoveTo(Next, 0); // costs none of its own steps
        }
    }
}

void ABattleManager::SpreadHit(const ABattleUnit& User, const USkill* Skill, const FHexCoord& At, int32 Damage,
                               TArray<ABattleUnit*>& Hit, TArray<FString>& Messages) const
{
    // An area skill already hits everyone around, and a spell does not use the weapon.
    const bool bWeaponHit = !Skill || (Skill->Effect == ESkillEffect::Damage && !Skill->bIsSpell && !Skill->IsArea());
    const int32 Spread = User.GetBuffTotal(EUnitStat::Spread);
    if (!bWeaponHit || Spread <= 0 || Damage <= 0)
    {
        return; // like a debuff, it needs a hit that hurt
    }

    for (ABattleUnit* Unit : GetUnits(Hit[0]->GetTeam()))
    {
        if (Hit.Contains(Unit) || FHexCoord::Distance(At, Unit->GetCoord()) != 1)
        {
            continue;
        }

        // Not a hit of its own, like thorns: defense and immunity do not count, and it does not spread on.
        HoldVisuals({ Unit });
        Unit->LoseHealth(Spread);
        Hit.Add(Unit);
        Messages.Add(FString::Printf(TEXT("Lightning spreads to %s for %d, health: %d/%d%s"),
                                     *UEnum::GetDisplayValueAsText(Unit->GetUnitClass()).ToString(), Spread,
                                     Unit->GetHealth(), Unit->GetStats().MaxHealth,
                                     Unit->IsAlive() ? TEXT("") : TEXT(" (defeated)")));
    }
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
    TArray<ABattleUnit*> Changed = Hit;
    Changed.AddUnique(SelectedUnit);
    HoldVisuals(Changed);
    const int32 Before = GetTotalHealth(*SelectedUnit);
    TArray<FHexCoord> HitAt; // before anyone is pushed
    for (const ABattleUnit* Target : Hit)
    {
        HitAt.Add(Target->GetCoord());
    }
    const TArray<int32> Amounts = SelectedUnit->UseSkillOnAll(Index, Hit);
    PushTargets(*SelectedUnit, *Skill, Hit, Amounts);
    TArray<FString> Messages;
    for (int32 i = 0; i < Hit.Num(); ++i)
    {
        const ABattleUnit* Target = Hit[i];
        const FString Name = UEnum::GetDisplayValueAsText(Target->GetUnitClass()).ToString();
        if (Skill->Effect == ESkillEffect::Damage)
        {
            Messages.Add(FString::Printf(TEXT("%s hits %s for %d, health: %d/%d%s%s"),
                                         *Skill->GetLabel(), *Name, Amounts[i], Target->GetHealth(),
                                         Target->GetStats().MaxHealth,
                                         Target->IsAlive() ? *GetHitDebuffText(Skill->HitDebuffs, Amounts[i]) : TEXT(" (defeated)"),
                                         Target->GetCoord() != HitAt[i] ? TEXT(" (pushed)") : TEXT("")));
        }
        else if (Skill->Effect == ESkillEffect::Buff)
        {
            // e.g. "Shield Wall gives Paladin FORTIFY for 2 turns"
            FString Message = FString::Printf(TEXT("%s gives %s %s for %s"),
                                         *Skill->GetLabel(), *Name, *GetBuffText(Skill->BuffStat, Amounts[i]),
                                         Skill->BuffTurns > 0 ? *FString::Printf(TEXT("%d turns"), Skill->BuffTurns)
                                                              : TEXT("the whole battle"));
            for (const FStatBonus& Extra : Skill->ExtraBuffs)
            {
                Message += TEXT(", ") + GetBonusText(Extra);
            }
            Messages.Add(Message);
        }
        else
        {
            Messages.Add(FString::Printf(TEXT("%s heals %s for %d, health: %d/%d"),
                                         *Skill->GetLabel(), *Name, Amounts[i], Target->GetHealth(),
                                         Target->GetStats().MaxHealth));
        }
    }

    // A heal or temporary health on the user itself is not thorns.
    const int32 Thorns = Skill->Effect == ESkillEffect::Damage ? Before - GetTotalHealth(*SelectedUnit) : 0;
    TArray<ABattleUnit*> Shown = Hit;
    SpreadHit(*SelectedUnit, Skill, HitAt[0], Amounts[0], Shown, Messages);
    for (int32 i = Hit.Num(); i < Shown.Num(); ++i)
    {
        HitAt.Add(Shown[i]->GetCoord());
    }
    ShowAction(*SelectedUnit, Skill, Hex, Shown, Messages, Thorns, HitAt);

    FinishPlayerAction();
    return true;
}

bool ABattleManager::CanDrinkPotion() const
{
    return SelectedUnit && Potions > 0 && !SelectedUnit->IsActionUsed() && !SelectedUnit->IsPoisoned()
        && SelectedUnit->GetHealth() < SelectedUnit->GetStats().MaxHealth;
}

bool ABattleManager::DrinkPotion()
{
    if (!CanDrinkPotion() || Animator->IsPlaying())
    {
        return false;
    }

    StopChoosing();
    CloseSkillList();
    --Potions;
    ABattleUnit* Unit = SelectedUnit;
    HoldVisuals({ Unit });
    const int32 Healed = Unit->DrinkPotion(PotionHealPercent);
    const FString Message = FString::Printf(TEXT("A potion heals %s for %d, health: %d/%d"),
                                            *UEnum::GetDisplayValueAsText(Unit->GetUnitClass()).ToString(), Healed,
                                            Unit->GetHealth(), Unit->GetStats().MaxHealth);
    ShowDrink(*Unit, Message, PotionVisuals);
    return true;
}

bool ABattleManager::CanDrinkCleanseFlask() const
{
    return SelectedUnit && CleanseFlasks > 0 && !SelectedUnit->IsActionUsed() && SelectedUnit->HasDebuffs();
}

bool ABattleManager::DrinkCleanseFlask()
{
    if (!CanDrinkCleanseFlask() || Animator->IsPlaying())
    {
        return false;
    }

    StopChoosing();
    CloseSkillList();
    --CleanseFlasks;
    ABattleUnit* Unit = SelectedUnit;
    HoldVisuals({ Unit });
    const int32 Removed = Unit->DrinkCleanseFlask();
    ShowDrink(*Unit, FString::Printf(TEXT("A cleanse flask removes %d debuff%s from %s"), Removed,
                                     Removed == 1 ? TEXT("") : TEXT("s"),
                                     *UEnum::GetDisplayValueAsText(Unit->GetUnitClass()).ToString()), CleanseVisuals);
    return true;
}

void ABattleManager::ShowDrink(ABattleUnit& Unit, const FString& Message, const FActionVisuals& Visuals)
{
    // Raised like a heal. From the hex, because the unit may still be walking on screen.
    const FVector Place = Grid ? Grid->HexToWorld(Unit.GetCoord()) : Unit.GetActorLocation();
    Animator->Act(Unit, ERaiderClip::Raise, Place, [this, &Unit, Message]()
    {
        ShowMessage(Message);
        Unit.ReleaseVisuals();
    }, Visuals, { Place });
    UpdateActionMenu();
}

void ABattleManager::UpdateSkillButtons()
{
    // The Skills button opens the list, if there are any skills, potions or flasks.
    if (UWidget* SkillsButton = GetMenuWidget(SkillsButtonName))
    {
        SkillsButton->SetIsEnabled(!Animator->IsPlaying() && SelectedUnit
                                    && (Potions > 0 || CleanseFlasks > 0 || !SelectedUnit->GetSkills().IsEmpty()));
    }

    UPanelWidget* Box = Cast<UPanelWidget>(GetMenuWidget(SkillBoxName));
    if (!Box)
    {
        return;
    }
    Box->SetVisibility(bSkillListOpen && SelectedUnit ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

    // A new unit: one button for each of its skills, then one for the potions
    // and one for the cleanse flasks.
    if (SkillButtonsUnit != SelectedUnit)
    {
        Box->ClearChildren();
        SkillButtons.Reset();
        PotionButton = nullptr;
        CleanseButton = nullptr;
        SkillButtonsUnit = SelectedUnit;
        auto AddButton = [this, Box](int32 Index, UTexture2D* Icon)
        {
            USkillButtonWidget* Button = CreateWidget<USkillButtonWidget>(ActionMenu, USkillButtonWidget::StaticClass());
            Button->Setup(this, Index, Icon);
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
            return Button;
        };
        for (int32 Index = 0; SelectedUnit && Index < SelectedUnit->GetSkills().Num(); ++Index)
        {
            const USkill* Skill = SelectedUnit->GetSkills()[Index].Skill;
            SkillButtons.Add(AddButton(Index, Skill ? Skill->Icon : nullptr));
        }
        if (SelectedUnit)
        {
            PotionButton = AddButton(USkillButtonWidget::PotionIndex, PotionIcon);
            CleanseButton = AddButton(USkillButtonWidget::CleanseIndex, CleanseIcon);
        }
    }

    // Text and state, e.g. "Heavy Blow (ready in 2)" or "Second Wind (used)".
    for (int32 Index = 0; Index < SkillButtons.Num(); ++Index)
    {
        const FUnitSkill& Entry = SelectedUnit->GetSkills()[Index];
        FString Label = Entry.Skill ? Entry.Skill->GetLabel() : TEXT("?");
        FString Badge;
        FTooltipText Tooltip = Entry.Skill ? Entry.Skill->GetTooltip() : FTooltipText();
        if (SelectedUnit->IsSilenced())
        {
            Label += TEXT(" (silenced)");
            Tooltip.Text += TEXT("\n\nSilenced");
        }
        else if (Entry.UsesLeft == 0)
        {
            Label += TEXT(" (used)");
            Tooltip.Text += TEXT("\n\nUsed up in this battle");
        }
        else if (Entry.CooldownLeft > 0)
        {
            Label += FString::Printf(TEXT(" (ready in %d)"), Entry.CooldownLeft);
            Badge = FString::FromInt(Entry.CooldownLeft);
            Tooltip.Text += FString::Printf(TEXT("\n\nReady in %d turn%s"), Entry.CooldownLeft,
                                            Entry.CooldownLeft == 1 ? TEXT("") : TEXT("s"));
        }
        SkillButtons[Index]->SetLabel(Label, Badge);
        SkillButtons[Index]->SetTooltip(Tooltip);
        SkillButtons[Index]->SetIsEnabled(!Animator->IsPlaying() && !GetSkillHexes(Index).IsEmpty());
    }

    // It cannot be pressed at full health, so that no potion is wasted.
    if (PotionButton)
    {
        PotionButton->SetLabel(FString::Printf(TEXT("Potion (%d left): heals %d%%"), Potions, PotionHealPercent),
                               FString::FromInt(Potions));
        PotionButton->SetTooltip({ TEXT("Potion"), FString::Printf(TEXT("%d left"), Potions),
                                   FString::Printf(TEXT("Heals %d%% of the maximum health\nOnly on itself"), PotionHealPercent) });
        PotionButton->SetIsEnabled(!Animator->IsPlaying() && CanDrinkPotion());
    }

    // The same without a debuff.
    if (CleanseButton)
    {
        CleanseButton->SetLabel(FString::Printf(TEXT("Cleanse Flask (%d left): removes all debuffs"), CleanseFlasks),
                                FString::FromInt(CleanseFlasks));
        CleanseButton->SetTooltip({ TEXT("Cleanse Flask"), FString::Printf(TEXT("%d left"), CleanseFlasks),
                                    TEXT("Removes all debuffs\nOnly on itself") });
        CleanseButton->SetIsEnabled(!Animator->IsPlaying() && CanDrinkCleanseFlask());
    }
}

void ABattleManager::EndTurn()
{
    if (!ActiveUnit || Animator->IsPlaying())
    {
        return;
    }

    StopChoosing();
    ActiveUnit->EndTurn();
    CheckBattleEnd();
    StartNextTurn(); // does nothing if the battle has ended
}

void ABattleManager::StartNextTurn()
{
    ActiveUnit = nullptr;
    bTurnsWaiting = false;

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
        SufferDebuffs(*Next);
        if (!Next->IsAlive())
        {
            CheckBattleEnd();
            continue; // poison or bleeding defeated it
        }

        const FString ClassName = UEnum::GetDisplayValueAsText(Next->GetUnitClass()).ToString();
        if (Next->GetTeam() == EBattleTeam::Enemy)
        {
            ShowMessage(FString::Printf(TEXT("Round %d: enemy %s's turn"), Round, *ClassName));
            AngerBoss(*Next);
            if (Next->IsSmart())
            {
                TakeSmartTurn(*Next);
            }
            else
            {
                TakeMonsterTurn(*Next);
            }
            Next->EndTurn();
            CheckBattleEnd();
            if (Animator->IsPlaying())
            {
                bTurnsWaiting = true; // HandleAnimationsFinished goes on from here
                break;
            }
            continue;
        }

        ShowMessage(FString::Printf(TEXT("Round %d: your %s's turn"), Round, *ClassName));
        ActiveUnit = Next;
    }

    SelectUnit(ActiveUnit);
    UpdateTurnHex();
}

void ABattleManager::SufferDebuffs(ABattleUnit& Unit)
{
    for (const EUnitStat Stat : { EUnitStat::Poison, EUnitStat::Bleed })
    {
        const int32 Damage = Unit.IsAlive() ? Unit.GetTurnDamage(Stat) : 0;
        if (Damage <= 0)
        {
            continue;
        }

        HoldVisuals({ &Unit });
        Unit.LoseHealth(Damage);
        Unit.CountDownTurnDamage(Stat); // so its last turn is over right after the damage
        ShowMessage(FString::Printf(TEXT("%s hurts %s for %d, health: %d/%d%s"),
                                    Stat == EUnitStat::Poison ? TEXT("Poison") : TEXT("Bleeding"),
                                    *UEnum::GetDisplayValueAsText(Unit.GetUnitClass()).ToString(), Damage,
                                    Unit.GetHealth(), Unit.GetStats().MaxHealth,
                                    Unit.IsAlive() ? TEXT("") : TEXT(" (defeated)")));
        if (Animator->IsEnabled())
        {
            // Nothing else plays at the start of a turn, so it is shown at once.
            Unit.ReleaseVisuals();
            Unit.GetRig()->Play(Unit.IsAlive() ? ERaiderClip::Hit : ERaiderClip::Defeat);
        }
    }
}

void ABattleManager::TakeMonsterTurn(ABattleUnit& Monster)
{
    if (!Grid)
    {
        return;
    }

    GetClose(Monster, Monster.GetReach());
    HitAround(Monster); // uses its action, so only extra attacks are left after it

    // Once, or more with extra attacks.
    while (Monster.CanAttack() && HitNearestAlly(Monster, /*Skill*/ INDEX_NONE, Monster.GetReach()))
    {
    }
}

void ABattleManager::TakeSmartTurn(ABattleUnit& Enemy)
{
    if (!Grid)
    {
        return;
    }

    const int32 Skill = ChooseRangedSkill(Enemy);
    const int32 Reach = (Skill == INDEX_NONE) ? Enemy.GetReach() : Enemy.GetSkills()[Skill].Skill->Range;

    // 1. Defeat someone, or 2. heal, or 3. attack.
    bool bHit = false;
    FHexCoord KillHex;
    int32 KillSteps = 0;
    if (ABattleUnit* Victim = FindKill(Enemy, Skill, Reach, KillHex, KillSteps))
    {
        if (KillSteps > 0)
        {
            WalkEnemy(Enemy, KillHex, KillSteps);
        }
        HitAlly(Enemy, Skill, *Victim);
        bHit = true;
    }
    else if (Reach <= 1 && Enemy.GetHealth() * 2 <= Enemy.GetStats().MaxHealth && HealItself(Enemy))
    {
        return; // its action is used, so it does not walk up to anyone
    }
    else
    {
        GetClose(Enemy, Reach);
        bHit = HitNearestAlly(Enemy, Skill, Reach);
    }

    // Extra attacks are always with the weapon.
    while (bHit && Enemy.CanAttack() && HitNearestAlly(Enemy, INDEX_NONE, Enemy.GetReach()))
    {
    }

    if (bHit && Reach > 1 && Enemy.IsAlive()) // thorns can defeat it
    {
        BackOff(Enemy, Enemy.GetStepsLeft() / 2); // whole numbers, so half of 3 is 1
    }
}

ABattleUnit* ABattleManager::FindKill(const ABattleUnit& Enemy, int32 Skill, int32 Reach,
                                      FHexCoord& OutHex, int32& OutSteps) const
{
    const int32 Attack = (Skill == INDEX_NONE) ? Enemy.GetWeaponHitAttack()
                                               : Enemy.GetSkillAttack(*Enemy.GetSkills()[Skill].Skill);

    // Every hex it can attack from this turn, its own included.
    TMap<FHexCoord, int32> Hexes = FindPaths(Enemy, Enemy.GetStepsLeft());
    Hexes.Add(Enemy.GetCoord(), 0);

    ABattleUnit* Victim = nullptr;
    for (ABattleUnit* Ally : GetUnits(EBattleTeam::Ally))
    {
        if (Ally->IsImmune() || Ally->GetHitDamage(Attack) < GetTotalHealth(*Ally))
        {
            continue; // it would survive
        }
        for (const TPair<FHexCoord, int32>& Hex : Hexes)
        {
            if ((!Victim || Hex.Value < OutSteps)
                && FHexCoord::Distance(Hex.Key, Ally->GetCoord()) <= Reach
                && HasClearShot(Hex.Key, Ally->GetCoord()))
            {
                Victim = Ally;
                OutHex = Hex.Key;
                OutSteps = Hex.Value;
            }
        }
    }
    return Victim;
}

bool ABattleManager::HealItself(ABattleUnit& Enemy)
{
    if (Enemy.IsPoisoned())
    {
        return false; // nothing heals it now
    }

    const TArray<FUnitSkill>& Skills = Enemy.GetSkills();
    for (int32 Index = 0; Index < Skills.Num(); ++Index)
    {
        const USkill* Skill = Skills[Index].Skill;
        // A skill for allies can also be used on the user.
        if (Enemy.CanUseSkill(Index) && Skill->Effect == ESkillEffect::Heal
            && Skill->Target != ESkillTarget::Enemy && !Skill->IsArea())
        {
            HoldVisuals({ &Enemy });
            const int32 Healed = Enemy.UseSkill(Index, Enemy);
            const FString Message = FString::Printf(TEXT("Enemy's %s heals it for %d, health: %d/%d"),
                                                    *Skill->GetLabel(), Healed, Enemy.GetHealth(),
                                                    Enemy.GetStats().MaxHealth);
            ShowAction(Enemy, Skill, Enemy.GetCoord(), { &Enemy }, { Message }, /*Thorns*/ 0);
            return true;
        }
    }
    return false;
}

int32 ABattleManager::ChooseRangedSkill(const ABattleUnit& Enemy) const
{
    int32 Best = INDEX_NONE;
    int32 BestRange = Enemy.GetReach();
    const TArray<FUnitSkill>& Skills = Enemy.GetSkills();
    for (int32 Index = 0; Index < Skills.Num(); ++Index)
    {
        const USkill* Skill = Skills[Index].Skill;
        if (Enemy.CanUseSkill(Index) && Enemy.GetWeapon() && Enemy.GetWeapon()->Skills.Contains(Skill)
            && Skill->Target == ESkillTarget::Enemy && Skill->Effect == ESkillEffect::Damage
            && !Skill->IsArea() && Skill->Range > BestRange)
        {
            Best = Index;
            BestRange = Skill->Range;
        }
    }
    return Best;
}

void ABattleManager::GetClose(ABattleUnit& Enemy, int32 Reach)
{
    int32 Steps = 0;
    const FHexCoord Destination = ChooseMonsterHex(Enemy, Reach, Steps);
    if (Steps > 0)
    {
        WalkEnemy(Enemy, Destination, Steps);
    }
}

bool ABattleManager::HitNearestAlly(ABattleUnit& Enemy, int32 Skill, int32 Reach)
{
    // Only if it reaches and no tall obstacle is in the way.
    ABattleUnit* Target = nullptr;
    if (GetAttackGap(Reach, Enemy.GetCoord(), Target) != 0 || !Target)
    {
        return false;
    }

    HitAlly(Enemy, Skill, *Target);
    return true;
}

void ABattleManager::HitAlly(ABattleUnit& Enemy, int32 Skill, ABattleUnit& Target)
{
    const USkill* Used = (Skill == INDEX_NONE) ? nullptr : Enemy.GetSkills()[Skill].Skill.Get();
    HoldVisuals({ &Target, &Enemy });
    const int32 Before = GetTotalHealth(Enemy);
    const int32 Damage = Used ? Enemy.UseSkill(Skill, Target) : Enemy.AttackUnit(Target);
    const FHexCoord HitAt = Target.GetCoord();
    if (Used)
    {
        PushTargets(Enemy, *Used, { &Target }, { Damage });
    }
    const FString Attack = Used ? FString::Printf(TEXT("Enemy's %s"), *Used->GetLabel()) : FString(TEXT("Enemy"));
    const FString Message = FString::Printf(TEXT("%s hits you for %d, your health: %d/%d%s"),
                                            *Attack, Damage, Target.GetHealth(), Target.GetStats().MaxHealth,
                                            !Target.IsAlive() ? TEXT(" (defeated)")
                                            : *GetHitDebuffText(Used ? Used->HitDebuffs : Enemy.GetHitDebuffs(), Damage));
    TArray<ABattleUnit*> Hit = { &Target };
    TArray<FString> Messages = { Message };
    SpreadHit(Enemy, Used, HitAt, Damage, Hit, Messages);
    TArray<FHexCoord> HitHexes = { HitAt };
    for (int32 Index = 1; Index < Hit.Num(); ++Index)
    {
        HitHexes.Add(Hit[Index]->GetCoord());
    }
    ShowAction(Enemy, Used, HitAt, Hit, Messages, Before - GetTotalHealth(Enemy), HitHexes);
}

bool ABattleManager::HitAround(ABattleUnit& Enemy)
{
    const FHexCoord From = Enemy.GetCoord();
    for (int32 Index = 0; Index < Enemy.GetSkills().Num(); ++Index)
    {
        const USkill* Skill = Enemy.GetSkills()[Index].Skill;
        if (!Enemy.CanUseSkill(Index) || !Skill->IsAroundUser() || Skill->Target != ESkillTarget::Enemy
            || Skill->Effect != ESkillEffect::Damage)
        {
            continue;
        }

        TArray<ABattleUnit*> Hit;
        TArray<FHexCoord> HitAt; // before anyone is pushed
        for (ABattleUnit* Ally : GetUnits(EBattleTeam::Ally))
        {
            if (FHexCoord::Distance(From, Ally->GetCoord()) <= Skill->Range && HasClearShot(From, Ally->GetCoord()))
            {
                Hit.Add(Ally);
                HitAt.Add(Ally->GetCoord());
            }
        }
        if (Hit.Num() < 2)
        {
            continue; // a normal attack hurts one unit more
        }

        TArray<ABattleUnit*> Changed = Hit;
        Changed.Add(&Enemy);
        HoldVisuals(Changed);
        const int32 Before = GetTotalHealth(Enemy);
        const TArray<int32> Amounts = Enemy.UseSkillOnAll(Index, Hit);
        PushTargets(Enemy, *Skill, Hit, Amounts);
        TArray<FString> Messages;
        for (int32 i = 0; i < Hit.Num(); ++i)
        {
            Messages.Add(FString::Printf(TEXT("Enemy's %s hits your %s for %d, health: %d/%d%s%s"), *Skill->GetLabel(),
                                         *UEnum::GetDisplayValueAsText(Hit[i]->GetUnitClass()).ToString(), Amounts[i],
                                         Hit[i]->GetHealth(), Hit[i]->GetStats().MaxHealth,
                                         Hit[i]->IsAlive() ? *GetHitDebuffText(Skill->HitDebuffs, Amounts[i]) : TEXT(" (defeated)"),
                                         Hit[i]->GetCoord() != HitAt[i] ? TEXT(" (pushed)") : TEXT("")));
        }
        ShowAction(Enemy, Skill, HitAt[0], Hit, Messages, Before - GetTotalHealth(Enemy), HitAt);
        return true;
    }
    return false;
}

void ABattleManager::AngerBoss(ABattleUnit& Unit)
{
    if (&Unit != Boss || bBossAngry || !Grid || Unit.GetHealth() * 2 > Unit.GetStats().MaxHealth)
    {
        return;
    }
    bBossAngry = true;

    HoldVisuals({ &Unit });
    FString Message = FString::Printf(TEXT("The %s is angry!"), *UEnum::GetDisplayValueAsText(Unit.GetUnitClass()).ToString());
    for (const FStatBonus& Bonus : BossAnger)
    {
        Unit.AddBonus(Bonus);
        Message += TEXT(" ") + GetBonusText(Bonus);
    }

    // The helpers, on the nearest free hexes it could walk to. Of those, the
    // ones furthest from the player's units. They act from the next round on.
    TArray<ABattleUnit*> Called;
    for (const FBattleUnitSpawn& Entry : BossCalls)
    {
        const TMap<FHexCoord, int32> Free = FindPaths(Unit, MAX_int32);
        const FHexCoord* Best = nullptr;
        int32 BestSteps = 0;
        int32 BestDistance = 0;
        for (const TPair<FHexCoord, int32>& Path : Free)
        {
            const ABattleUnit* Nearest = FindNearestAlly(Path.Key);
            const int32 Distance = Nearest ? FHexCoord::Distance(Path.Key, Nearest->GetCoord()) : 0;
            if (Path.Value > 0 && (!Best || Path.Value < BestSteps || (Path.Value == BestSteps && Distance > BestDistance)))
            {
                Best = &Path.Key;
                BestSteps = Path.Value;
                BestDistance = Distance;
            }
        }
        if (ABattleUnit* Helper = Best ? SpawnUnit(Entry, *Best) : nullptr)
        {
            Helper->SetActorHiddenInGame(Animator->IsEnabled()); // until the call is shown
            Called.Add(Helper);
        }
    }
    BossCalls.Reset();
    if (!Called.IsEmpty())
    {
        Message += TEXT(" Goblins come to help.");
    }

    Animator->Act(Unit, ERaiderClip::Raise, Grid->HexToWorld(Unit.GetCoord()), [this, &Unit, Called, Message]()
    {
        ShowMessage(Message);
        Unit.ReleaseVisuals();
        for (ABattleUnit* Helper : Called)
        {
            Helper->SetActorHiddenInGame(false);
            if (Animator->IsEnabled())
            {
                Helper->GetRig()->Play(ERaiderClip::Hop); // jumps up where it stands
            }
        }
    });
}

void ABattleManager::BackOff(ABattleUnit& Enemy, int32 MaxSteps)
{
    auto GetDistance = [this](const FHexCoord& Coord)
    {
        const ABattleUnit* Nearest = FindNearestAlly(Coord);
        return Nearest ? FHexCoord::Distance(Coord, Nearest->GetCoord()) : 0;
    };

    // The hex furthest from the player's nearest unit, then the fewest steps.
    // It stays if no hex is further than its own.
    FHexCoord Best = Enemy.GetCoord();
    int32 BestSteps = 0;
    int32 BestDistance = GetDistance(Best);
    for (const TPair<FHexCoord, int32>& Path : FindPaths(Enemy, MaxSteps))
    {
        const int32 Distance = GetDistance(Path.Key);
        if (Distance > BestDistance || (Distance == BestDistance && Path.Value < BestSteps))
        {
            Best = Path.Key;
            BestSteps = Path.Value;
            BestDistance = Distance;
        }
    }

    if (BestSteps > 0)
    {
        WalkEnemy(Enemy, Best, BestSteps);
    }
}

void ABattleManager::WalkEnemy(ABattleUnit& Enemy, const FHexCoord& Destination, int32 Steps)
{
    // Found before the move, because the paths start where it stands.
    const TArray<FHexCoord> Path = TracePath(FindPaths(Enemy, Steps), Destination);
    Enemy.MoveTo(Destination, Steps);                               // rules
    ShowMove(Enemy, Path);                                          // presentation
    ShowMessage(FString::Printf(TEXT("Enemy moved to (%d, %d)"), Destination.Q, Destination.R));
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
        KeepWounds();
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

    // Placeholder presentation: large text, once the last hit has been shown.
    // After a victory the campaign map comes back. A defeat or a victory in the
    // last place ends the campaign, so the text stays.
    const bool bVictory = BattleResult == EBattleResult::Victory;
    const bool bWonCampaign = bVictory && Campaign.IsAtEnd();
    const bool bBackToMap = bVictory && bStartOnCampaignMap && !bWonCampaign;
    const TCHAR* const Text = bWonCampaign ? TEXT("CAMPAIGN COMPLETE") : bVictory ? TEXT("VICTORY") : TEXT("DEFEAT");
    TArray<FString> Found;
    if (bBackToMap)
    {
        Found = { FindPotion(), FindEquipment() };
        Found.Remove(FString()); // nothing was found
    }
    UE_LOG(LogTemp, Log, TEXT("BattleManager: %s"), Text);
    Animator->Then([this, bVictory, bBackToMap, Found, Text]()
    {
        if (bBackToMap)
        {
            GetWorldTimerManager().SetTimer(MapTimer,
                FTimerDelegate::CreateWeakLambda(this, [this]() { ReturnToMap(); }), VictorySeconds, /*bLoop*/ false);
        }
        if (GEngine)
        {
            for (const FString& Line : Found) // added first, so that they are below VICTORY
            {
                GEngine->AddOnScreenDebugMessage(INDEX_NONE, VictorySeconds, FColor::White, Line,
                                                 /*bNewerOnTop*/ true, FVector2D(2.5f, 2.5f));
            }
            GEngine->AddOnScreenDebugMessage(INDEX_NONE, bBackToMap ? VictorySeconds : 60.f, bVictory ? FColor::Green : FColor::Red,
                                             Text, /*bNewerOnTop*/ true, FVector2D(4.f, 4.f));
        }
    });
}

FHexCoord ABattleManager::ChooseMonsterHex(const ABattleUnit& Monster, int32 Reach, int32& OutSteps) const
{
    auto GetGap = [this, Reach](const FHexCoord& Coord)
    {
        ABattleUnit* Target = nullptr;
        return GetAttackGap(Reach, Coord, Target);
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

bool ABattleManager::HasClearShot(const FHexCoord& From, const FHexCoord& To) const
{
    return !Grid || Grid->HasClearShot(From, To);
}

int32 ABattleManager::GetAttackGap(int32 Reach, const FHexCoord& Coord, ABattleUnit*& OutTarget) const
{
    OutTarget = FindNearestAlly(Coord);
    if (!OutTarget)
    {
        return 0;
    }

    const int32 Gap = FHexCoord::Distance(Coord, OutTarget->GetCoord()) - Reach;
    if (Gap > 0)
    {
        return Gap; // the nearest is out of reach, so everyone is
    }

    // The nearest one that can be hit. Someone further away may be in the open.
    OutTarget = nullptr;
    int32 Nearest = Reach + 1;
    for (ABattleUnit* Ally : GetUnits(EBattleTeam::Ally))
    {
        const int32 Distance = FHexCoord::Distance(Coord, Ally->GetCoord());
        if (Distance < Nearest && HasClearShot(Coord, Ally->GetCoord()))
        {
            OutTarget = Ally;
            Nearest = Distance;
        }
    }
    return OutTarget ? 0 : 1;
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
            SetupButtonIcons();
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

    // Nothing can be pressed until the animations have ended.
    const bool bReady = !Animator->IsPlaying();
    if (UWidget* MoveButton = GetMenuWidget(MoveButtonName))
    {
        MoveButton->SetIsEnabled(bReady && !GetReachableHexes().IsEmpty());
    }
    if (UWidget* AttackButton = GetMenuWidget(AttackButtonName))
    {
        AttackButton->SetIsEnabled(bReady && !GetAttackTargets().IsEmpty());
    }
    if (UWidget* EndTurnButton = GetMenuWidget(EndTurnButtonName))
    {
        EndTurnButton->SetIsEnabled(bReady);
    }
    UpdateSkillButtons();

    // Steps left out of the steps per turn, e.g. "Move 2/3", or "2/3" on the icon.
    UTextBlock* MoveText = Cast<UTextBlock>(GetMenuWidget(MoveTextName));
    if (MoveText && SelectedUnit)
    {
        MoveText->SetText(FText::FromString(FString::Printf(TEXT("%s%d/%d"), MoveIcon ? TEXT("") : TEXT("Move "),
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
    for (const USkillButtonWidget* Button : { PotionButton.Get(), CleanseButton.Get() })
    {
        if (Button && Button->GetCachedGeometry().IsUnderLocation(Mouse))
        {
            return true;
        }
    }
    return false;
}

bool ABattleManager::GetObstacleUnderMouse(EObstacleType& OutType) const
{
    const APlayerController* Player = GetWorld()->GetFirstPlayerController();
    FVector Start;
    FVector Direction;
    FHexCoord Coord;
    return Grid && Player && !IsMouseOnButton()
        && Player->DeprojectMousePositionToWorld(Start, Direction)
        && Grid->FindObstacleOnLine(Start, Direction, Coord)
        && Grid->GetObstacle(Coord, OutType);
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

    LineupUnits.Init(nullptr, Lineup.Num());
    for (int32 Index = 0; Index < Lineup.Num(); ++Index)
    {
        const FBattleUnitSpawn& Entry = Lineup[Index];
        if (Entry.Health == 0)
        {
            UE_LOG(LogTemp, Log, TEXT("BattleManager: the %s has fallen and does not take part."),
                   *UEnum::GetDisplayValueAsText(Entry.UnitClass).ToString());
            continue;
        }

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

        if (Grid->IsBlocked(Coord))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: hex (%d, %d) is blocked by an obstacle."),
                   Coord.Q, Coord.R);
            continue;
        }

        if (FindUnitAt(Coord))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: hex (%d, %d) is already occupied."),
                   Coord.Q, Coord.R);
            continue;
        }

        LineupUnits[Index] = SpawnUnit(Entry, Coord);
    }
}

ABattleUnit* ABattleManager::SpawnUnit(const FBattleUnitSpawn& Entry, const FHexCoord& Coord)
{
    FActorSpawnParameters Params;
    Params.Owner = this;

    ABattleUnit* Unit = GetWorld()->SpawnActor<ABattleUnit>(
        ABattleUnit::StaticClass(), Grid->HexToWorld(Coord), FRotator::ZeroRotator, Params);

    if (Unit)
    {
        UWeapon* Weapon = Entry.Weapon;
        if (Weapon && !Weapon->GetClassProblem(Entry.UnitClass).IsEmpty())
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: %s left out, because a %s cannot use it."),
                   *Weapon->GetLabel(), *UEnum::GetDisplayValueAsText(Entry.UnitClass).ToString());
            Weapon = nullptr;
        }
        Unit->InitUnit(Entry.Team, Entry.UnitClass, Coord, Weapon);
        Unit->SetSmart(Entry.bSmart);
        if (Entry.Health > 0)
        {
            Unit->LoseHealth(Unit->GetHealth() - Entry.Health); // wounds from earlier battles
        }
        if (const int32 LeftOut = Unit->SetAttunements(Entry.Attunements))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: %d attunement(s) left out, because a %s cannot wear them."),
                   LeftOut, *UEnum::GetDisplayValueAsText(Entry.UnitClass).ToString());
        }
        if (const int32 LeftOut = Unit->SetSkills(Entry.Skills))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: %d skill(s) left out, because a %s cannot use them."),
                   LeftOut, *UEnum::GetDisplayValueAsText(Entry.UnitClass).ToString());
        }
        // After the wounds, which would use up temporary health, and after the
        // skills, which some buffs count.
        Unit->AddItemBuffs();
        if (const URaiderParts* Parts = ClassParts.FindRef(Entry.UnitClass))
        {
            Unit->SetParts(Parts);  // presentation
        }
        else
        {
            Unit->SetModel(ClassModels.FindRef(Entry.UnitClass));  // presentation
        }
        Units.Add(Unit);
        Animator->AddUnit(Unit);
    }
    return Unit;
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
