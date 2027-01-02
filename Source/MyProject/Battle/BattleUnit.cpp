#include "BattleUnit.h"
#include "Battle/HealthBarWidget.h"
#include "Battle/RaiderParts.h"
#include "Battle/RaiderRig.h"
#include "Battle/StatusChipsWidget.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Items/Attunement.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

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

    Rig = CreateDefaultSubobject<URaiderRig>(TEXT("Rig"));
    Rig->SetupAttachment(RootComponent);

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

    // Also screen space. The pivot is the top middle, so the row of chips
    // hangs below the unit's feet, and it is as wide as its chips.
    StatusChips = CreateDefaultSubobject<UWidgetComponent>(TEXT("StatusChips"));
    StatusChips->SetupAttachment(RootComponent);
    StatusChips->SetWidgetSpace(EWidgetSpace::Screen);
    StatusChips->SetDrawAtDesiredSize(true);
    StatusChips->SetPivot(FVector2D(0.5f, 0.f));
    StatusChips->SetWidgetClass(UStatusChipsWidget::StaticClass());
    StatusChips->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
    Attunements.Reset();
    Buffs.Reset();
    StepsLeft = GetMoveRange();
    Health = Stats.MaxHealth;
    bActionUsed = false;
    ExtraAttacksUsed = 0;
    ApplyTeamColor();
    UpdateHealthBar();
    UpdateStatusChips();
}

void ABattleUnit::MoveTo(const FHexCoord& NewCoord, int32 Steps)
{
    StepsLeft -= Steps;
    Coord = NewCoord;
}

void ABattleUnit::StartTurn()
{
    // One turn less for each buff. Ended buffs go before the steps are
    // refilled, so an ended move buff no longer counts.
    CountDownBuffs([](const FUnitBuff& Buff) { return !Buff.IsDebuff(); });

    StepsLeft = GetMoveRange();
    bActionUsed = false;
    ExtraAttacksUsed = 0;

    // One turn closer to using each skill again.
    for (FUnitSkill& Entry : Skills)
    {
        Entry.CooldownLeft = FMath::Max(0, Entry.CooldownLeft - 1);
    }
}

int32 ABattleUnit::GetAttack() const
{
    const int32 Base = Weapon ? Weapon->Attack : UnarmedAttack;
    return FMath::Max(0, Base + GetBuffTotal(EUnitStat::Attack));
}

int32 ABattleUnit::GetWeaponElementalDamage() const
{
    return Weapon && Weapon->Element != EElement::None ? Weapon->ElementalDamage : 0;
}

int32 ABattleUnit::GetElementBonus(const TSet<EElement>& Elements) const
{
    int32 Total = 0;
    for (const EElement Element : Elements)
    {
        switch (Element)
        {
        case EElement::None:      break;
        case EElement::Fire:      Total += GetBuffTotal(EUnitStat::FireDamage); break;
        case EElement::Ice:       Total += GetBuffTotal(EUnitStat::IceDamage); break;
        case EElement::Lightning: Total += GetBuffTotal(EUnitStat::LightningDamage); break;
        }
    }
    return Total;
}

int32 ABattleUnit::GetWeaponHitAttack() const
{
    return GetAttack() + GetWeaponElementalDamage() + GetElementBonus({ Weapon ? Weapon->Element : EElement::None });
}

int32 ABattleUnit::GetReach() const
{
    // A debuff cannot take reach below 1: the unit can always hit next to it.
    const int32 Base = Weapon ? Weapon->Reach : UnarmedReach;
    return FMath::Max(1, Base + GetBuffTotal(EUnitStat::Reach));
}

int32 ABattleUnit::GetDefense() const
{
    return FMath::Max(0, Stats.Defense + GetBuffTotal(EUnitStat::Defense));
}

int32 ABattleUnit::GetMoveRange() const
{
    return FMath::Max(0, Stats.MoveRange + GetBuffTotal(EUnitStat::MoveRange));
}

void ABattleUnit::AddBuff(const FUnitBuff& Buff)
{
    // A buff with a fixed strength does not get stronger: a second one adds its turns.
    const int32 FixedAmount = GetFixedAmount(Buff.Stat);
    FUnitBuff* Same = FixedAmount == 0 ? nullptr
        : Buffs.FindByPredicate([&Buff](const FUnitBuff& Other) { return Other.Stat == Buff.Stat; });
    if (Same)
    {
        const bool bWholeBattle = Same->TurnsLeft < 0 || Buff.TurnsLeft < 0;
        Same->TurnsLeft = bWholeBattle ? -1 : Same->TurnsLeft + Buff.TurnsLeft;
    }
    else
    {
        // The others stack: the same buff twice is two entries.
        FUnitBuff& Added = Buffs.Add_GetRef(Buff);
        Added.Amount = FixedAmount != 0 ? FixedAmount : Buff.Amount;
    }
    UpdateStatusChips();
}

int32 ABattleUnit::SetAttunements(const TArray<TObjectPtr<UAttunement>>& InAttunements)
{
    Attunements.Reset();
    int32 LeftOut = 0;
    for (UAttunement* Attunement : InAttunements)
    {
        if (!Attunement)
        {
            continue;  // an empty entry in the lineup
        }
        if (Attunement->GetProblem(UnitClass, Attunements).IsEmpty())
        {
            Attunements.Add(Attunement);
        }
        else
        {
            ++LeftOut;
        }
    }
    return LeftOut;
}

int32 ABattleUnit::CountAttunements(EElement Element) const
{
    int32 Count = 0;
    for (const UAttunement* Attunement : Attunements)
    {
        if (Element == EElement::None || Attunement->Element == Element)
        {
            ++Count;
        }
    }
    return Count;
}

void ABattleUnit::AddItemBuffs()
{
    TArray<FStatBonus> Bonuses;
    TArray<FSkillBonus> SkillBonuses;
    if (Weapon)
    {
        Bonuses.Append(Weapon->Buffs);
        SkillBonuses.Append(Weapon->SkillBuffs);
    }
    for (const UAttunement* Attunement : Attunements)
    {
        Bonuses.Append(Attunement->Buffs);
        SkillBonuses.Append(Attunement->SkillBuffs);
    }

    // Synergies: one buff, as strong as all the skills that count together.
    for (const FSkillBonus& SkillBonus : SkillBonuses)
    {
        int32 Count = CountSkills(SkillBonus.Group);
        if (SkillBonus.MaxSkills > 0)
        {
            Count = FMath::Min(Count, SkillBonus.MaxSkills);
        }
        if (Count > 0)
        {
            FStatBonus Total = SkillBonus.Bonus;
            Total.Amount *= Count;
            Bonuses.Add(Total);
        }
    }

    // The same for buffs that count attunements.
    auto AddCounted = [&Bonuses](const FAttunementBonus& AttunementBonus, int32 Count)
    {
        if (Count > 0)
        {
            FStatBonus Total = AttunementBonus.Bonus;
            Total.Amount *= Count;
            Bonuses.Add(Total);
        }
    };
    if (Weapon)
    {
        for (const FAttunementBonus& AttunementBonus : Weapon->AttunementBuffs)
        {
            // A weapon counts itself too, like an attunement does.
            const bool bCountsItself = AttunementBonus.Element == EElement::None || AttunementBonus.Element == Weapon->Element;
            AddCounted(AttunementBonus, CountAttunements(AttunementBonus.Element) + (bCountsItself ? 1 : 0));
        }
    }
    for (const UAttunement* Attunement : Attunements)
    {
        for (const FAttunementBonus& AttunementBonus : Attunement->AttunementBuffs)
        {
            AddCounted(AttunementBonus, CountAttunements(AttunementBonus.Element));
        }
    }
    for (const FStatBonus& Bonus : Bonuses)
    {
        AddBonus(Bonus);
    }
}

TArray<FStatBonus> ABattleUnit::GetHitDebuffs() const
{
    TArray<FStatBonus> Result;
    if (Weapon)
    {
        Result.Append(Weapon->HitDebuffs);
    }
    for (const UAttunement* Attunement : Attunements)
    {
        Result.Append(Attunement->HitDebuffs);
    }
    return Result;
}

void ABattleUnit::AddBonus(const FStatBonus& Bonus)
{
    FUnitBuff Buff;
    Buff.Stat = Bonus.Stat;
    Buff.Amount = Bonus.Amount;
    Buff.TurnsLeft = Bonus.Turns > 0 ? Bonus.Turns : -1;
    Buff.bWhileTempHealth = Bonus.bWhileTempHealth;
    AddBuff(Buff);
}

int32 ABattleUnit::GetExtraAttacksLeft() const
{
    return FMath::Max(0, GetBuffTotal(EUnitStat::ExtraAttacks) - ExtraAttacksUsed);
}

int32 ABattleUnit::GetHitDamage(int32 Attack) const
{
    const int32 Damage = GetDamage(Attack, GetDefense());
    // Fortify and Vulnerability together cancel out.
    const int32 Percent = 100 - GetBuffTotal(EUnitStat::Fortify) + GetBuffTotal(EUnitStat::Vulnerability);
    return FMath::Max(1, Damage * Percent / 100); // rounded down
}

int32 ABattleUnit::UseUpBuff(EUnitStat Stat, int32 Amount)
{
    int32 Taken = 0;
    for (FUnitBuff& Buff : Buffs)
    {
        if (Buff.Stat == Stat && Buff.Amount > 0)
        {
            const int32 Part = FMath::Min(Buff.Amount, Amount - Taken);
            Buff.Amount -= Part;
            Taken += Part;
        }
    }
    Buffs.RemoveAll([Stat](const FUnitBuff& Buff) { return Buff.Stat == Stat && Buff.Amount == 0; });
    return Taken;
}

int32 ABattleUnit::TakeHit(int32 Attack, ABattleUnit& Attacker, bool bMelee)
{
    // Before the damage, so that they also hurt whoever breaks the last temporary health.
    const int32 Thorns = GetThornsDamage();
    int32 Damage = 0;
    if (IsImmune())
    {
        UseUpBuff(EUnitStat::Immunity, 1);
        UpdateStatusChips();
    }
    else
    {
        Damage = GetHitDamage(Attack);
        LoseHealth(Damage);
    }

    // Also when the hit did no damage or defeated the unit.
    if (bMelee && Thorns > 0)
    {
        Attacker.LoseHealth(Thorns);
    }
    return Damage;
}

int32 ABattleUnit::GetThornsDamage() const
{
    const int32 Ice = GetBuffTotal(EUnitStat::IceThorns);
    return GetBuffTotal(EUnitStat::Thorns) + (Ice > 0 ? Ice + GetElementBonus({ EElement::Ice }) : 0);
}

void ABattleUnit::EndTempHealthBuffs()
{
    if (GetTempHealth() == 0)
    {
        Buffs.RemoveAll([](const FUnitBuff& Buff) { return Buff.bWhileTempHealth; });
    }
}

int32 ABattleUnit::GetBuffTurns(EUnitStat Stat) const
{
    const FUnitBuff* Buff = Buffs.FindByPredicate([Stat](const FUnitBuff& Other) { return Other.Stat == Stat; });
    return Buff ? Buff->TurnsLeft : 0;
}

int32 ABattleUnit::GetTurnDamage(EUnitStat Stat) const
{
    const int32 Strength = GetBuffTotal(Stat);
    if (Strength <= 0)
    {
        return 0;
    }
    if (Stat == EUnitStat::Bleed)
    {
        // Worst at first, then less every turn. Rounded down, but at least 1.
        const int32 Percent = Strength * FMath::Max(1, GetBuffTurns(Stat));
        return FMath::Max(1, Stats.MaxHealth * Percent / 100);
    }
    return Strength;
}

void ABattleUnit::CountDownTurnDamage(EUnitStat Stat)
{
    CountDownBuffs([Stat](const FUnitBuff& Buff) { return Buff.Stat == Stat; });
}

void ABattleUnit::EndTurn()
{
    CountDownBuffs([](const FUnitBuff& Buff) { return Buff.IsDebuff() && !DoesTurnDamage(Buff.Stat); });
}

void ABattleUnit::CountDownBuffs(TFunctionRef<bool(const FUnitBuff&)> Which)
{
    for (FUnitBuff& Buff : Buffs)
    {
        if (Which(Buff) && Buff.TurnsLeft > 0) // -1 lasts the whole battle
        {
            --Buff.TurnsLeft;
        }
    }
    Buffs.RemoveAll([&Which](const FUnitBuff& Buff) { return Which(Buff) && Buff.TurnsLeft == 0; });
    EndTempHealthBuffs(); // temporary health can end too
    UpdateStatusChips();
}

int32 ABattleUnit::GetBuffTotal(EUnitStat Stat) const
{
    int32 Total = 0;
    for (const FUnitBuff& Buff : Buffs)
    {
        if (Buff.Stat == Stat)
        {
            Total += Buff.Amount;
        }
    }
    return Total;
}

int32 ABattleUnit::GetDamage(int32 Attack, int32 Defense)
{
    return FMath::Max(1, Attack - Defense);
}

int32 ABattleUnit::AttackUnit(ABattleUnit& Target)
{
    // A weapon made for the next hex is a melee weapon, also with a reach buff.
    const bool bMelee = (Weapon ? Weapon->Reach : UnarmedReach) <= 1;
    const int32 Damage = Target.TakeHit(GetWeaponHitAttack(), *this, bMelee);
    if (Damage > 0 && Target.IsAlive())
    {
        for (const FStatBonus& Debuff : GetHitDebuffs())
        {
            Target.AddBonus(Debuff);
        }
    }

    // Extra attacks first, so that the action is still there for a skill.
    if (GetExtraAttacksLeft() > 0)
    {
        ++ExtraAttacksUsed;
    }
    else
    {
        bActionUsed = true;
    }
    return Damage;
}

void ABattleUnit::LoseHealth(int32 Amount)
{
    Amount -= UseUpBuff(EUnitStat::TempHealth, Amount);
    EndTempHealthBuffs();
    Health = FMath::Max(0, Health - Amount);
    UpdateHealthBar();
    UpdateStatusChips();
    if (Health == 0)
    {
        bAlive = false;
        SetActorHiddenInGame(!bHoldVisuals); // presentation
        SetActorEnableCollision(false);   // the mouse no longer finds it
    }
}

int32 ABattleUnit::Heal(int32 Amount)
{
    if (!bAlive || IsPoisoned())
    {
        return 0;
    }

    const int32 Before = Health;
    Health = FMath::Min(Stats.MaxHealth, Health + FMath::Max(0, Amount));
    UpdateHealthBar();
    return Health - Before;
}

int32 ABattleUnit::DrinkPotion(int32 Percent)
{
    bActionUsed = true;
    return Heal(Stats.MaxHealth * Percent / 100);
}

bool ABattleUnit::HasDebuffs() const
{
    return Buffs.ContainsByPredicate([](const FUnitBuff& Buff) { return Buff.IsDebuff(); });
}

int32 ABattleUnit::DrinkCleanseFlask()
{
    bActionUsed = true;
    const int32 Removed = Buffs.RemoveAll([](const FUnitBuff& Buff) { return Buff.IsDebuff(); });
    UpdateStatusChips();
    return Removed;
}

int32 ABattleUnit::SetSkills(const TArray<TObjectPtr<USkill>>& InSkills)
{
    // The weapon's skills come first, then those of the attunements.
    TArray<TObjectPtr<USkill>> AllSkills;
    if (Weapon)
    {
        AllSkills.Append(Weapon->Skills);
    }
    for (const UAttunement* Attunement : Attunements)
    {
        AllSkills.Append(Attunement->Skills);
    }
    AllSkills.Append(InSkills);

    Skills.Reset();
    int32 LeftOut = 0;
    for (USkill* Skill : AllSkills)
    {
        if (!Skill)
        {
            continue;  // an empty entry in the lineup
        }
        if (Skills.ContainsByPredicate([Skill](const FUnitSkill& Entry) { return Entry.Skill == Skill; }))
        {
            continue;  // already given, e.g. by the weapon
        }
        if (!Skill->CanBeUsedBy(UnitClass))
        {
            ++LeftOut;
            continue;
        }

        FUnitSkill& Entry = Skills.AddDefaulted_GetRef();
        Entry.Skill = Skill;
        Entry.UsesLeft = Skill->UsesPerBattle > 0 ? Skill->UsesPerBattle : -1;
    }
    return LeftOut;
}

int32 ABattleUnit::CountSkills(ESkillGroup Group) const
{
    int32 Count = 0;
    for (const FUnitSkill& Entry : Skills)
    {
        if (Entry.Skill && Entry.Skill->IsInGroup(Group))
        {
            ++Count;
        }
    }
    return Count;
}

bool ABattleUnit::CanUseSkill(int32 Index) const
{
    return bAlive && !bActionUsed && !IsSilenced() && Skills.IsValidIndex(Index) && Skills[Index].Skill
        && Skills[Index].CooldownLeft == 0 && Skills[Index].UsesLeft != 0;
}

int32 ABattleUnit::GetSkillAttack(const USkill& Skill) const
{
    // A spell has its own attack, whatever the weapon.
    if (Skill.bIsSpell)
    {
        return Skill.Power + GetElementBonus({ Skill.Element });
    }
    // GetAttack() includes the weapon, so buffs to it will count too.
    // The elemental damage is added after the percentage.
    return GetAttack() * Skill.DamagePercent / 100 + GetWeaponElementalDamage()
        + GetElementBonus({ Skill.Element, Weapon ? Weapon->Element : EElement::None });
}

int32 ABattleUnit::UseSkill(int32 Index, ABattleUnit& Target)
{
    return UseSkillOnAll(Index, { &Target })[0];
}

TArray<int32> ABattleUnit::UseSkillOnAll(int32 Index, const TArray<ABattleUnit*>& Targets)
{
    FUnitSkill& Entry = Skills[Index];
    const USkill& Skill = *Entry.Skill;

    TArray<int32> Amounts;
    for (ABattleUnit* Target : Targets)
    {
        Amounts.Add(Target ? ApplySkill(Skill, *Target) : 0);
    }

    // Used once, however many it hit.
    bActionUsed = true;

    // +1 because StartTurn counts down before each of the unit's turns: a
    // cooldown of 2 then blocks the next 2 turns.
    // Buffs can make it shorter, but at least 1, so that a skill with a
    // cooldown is never ready every turn.
    const int32 Cooldown = FMath::Max(1, Skill.Cooldown - GetBuffTotal(EUnitStat::CooldownReduction));
    Entry.CooldownLeft = Skill.Cooldown > 0 ? Cooldown + 1 : 0;
    if (Entry.UsesLeft > 0)
    {
        --Entry.UsesLeft;
    }
    return Amounts;
}

int32 ABattleUnit::ApplySkill(const USkill& Skill, ABattleUnit& Target)
{
    switch (Skill.Effect)
    {
    case ESkillEffect::Damage:
    {
        const bool bMelee = !Skill.bIsSpell && Skill.Range <= 1 && !Skill.IsArea();
        const int32 Damage = Target.TakeHit(GetSkillAttack(Skill), *this, bMelee);
        // Like a weapon's debuffs: only if the hit hurt.
        if (Damage > 0 && Target.IsAlive())
        {
            for (const FStatBonus& Debuff : Skill.HitDebuffs)
            {
                Target.AddBonus(Debuff);
            }
        }
        return Damage;
    }
    case ESkillEffect::Heal:
        return Target.Heal(Skill.Power);
    case ESkillEffect::Buff:
    {
        FUnitBuff Buff;
        Buff.Source = const_cast<USkill*>(&Skill);
        Buff.Stat = Skill.BuffStat;
        Buff.Amount = Skill.BuffAmount;
        Buff.TurnsLeft = Skill.BuffTurns > 0 ? Skill.BuffTurns : -1;
        Target.AddBuff(Buff);
        for (const FStatBonus& Extra : Skill.ExtraBuffs)
        {
            Target.AddBonus(Extra);
        }
        return Skill.BuffAmount;
    }
    }
    return 0;
}

FUnitStats ABattleUnit::GetClassStats(EUnitClass InClass)
{
    FUnitStats Result;

    // Every class moves the same distance, except the boss.
    Result.MoveRange = 3;

    switch (InClass)
    {
    case EUnitClass::Warrior:
        Result.MaxHealth = 30;
        Result.Defense = 3;
        Result.Initiative = 10;
        break;

    // Placeholder numbers, to be tuned.
    case EUnitClass::Wizard:
        Result.MaxHealth = 20;
        Result.Defense = 1;
        Result.Initiative = 8;
        break;

    case EUnitClass::Ranger:
        Result.MaxHealth = 24;
        Result.Defense = 2;
        Result.Initiative = 12;
        break;

    case EUnitClass::Paladin:
        Result.MaxHealth = 34;
        Result.Defense = 4;
        Result.Initiative = 9;
        break;

    // Goblins: weaker than the raiders they resemble.
    case EUnitClass::GoblinWarrior:
        Result.MaxHealth = 14;
        Result.Defense = 2;
        Result.Initiative = 7;
        break;

    case EUnitClass::GoblinAxeThrower:
        Result.MaxHealth = 12;
        Result.Defense = 1;
        Result.Initiative = 11;
        break;

    case EUnitClass::VoodooGoblin:
        Result.MaxHealth = 10;
        Result.Defense = 0;
        Result.Initiative = 6;
        break;

    // The boss of the last battle.
    case EUnitClass::GoblinKing:
        Result.MaxHealth = 70;
        Result.Defense = 3;
        Result.Initiative = 5;
        break;

    default:
        // The other classes are not designed yet: only their move is set.
        break;
    }

    return Result;
}

void ABattleUnit::ReleaseVisuals()
{
    bHoldVisuals = false;
    UpdateHealthBar();
    UpdateStatusChips();
}

void ABattleUnit::UpdateHealthBar()
{
    if (bHoldVisuals)
    {
        return; // ReleaseVisuals updates it
    }

    HealthBar->SetVisibility(Health > 0);

    // The unit may be set up before Unreal has created the widget.
    HealthBar->InitWidget();
    if (UHealthBarWidget* Widget = Cast<UHealthBarWidget>(HealthBar->GetUserWidgetObject()))
    {
        Widget->SetVisibility(ESlateVisibility::HitTestInvisible); // clicks go through it
        Widget->SetHealth(Health, Stats.MaxHealth);
    }
}

void ABattleUnit::UpdateStatusChips()
{
    if (bHoldVisuals)
    {
        return; // ReleaseVisuals updates them
    }

    StatusChips->SetVisibility(Health > 0 && !Buffs.IsEmpty());

    // The unit may be set up before Unreal has created the widget.
    StatusChips->InitWidget();
    if (UStatusChipsWidget* Widget = Cast<UStatusChipsWidget>(StatusChips->GetUserWidgetObject()))
    {
        Widget->SetVisibility(ESlateVisibility::HitTestInvisible); // clicks go through it
        Widget->SetBuffs(Buffs);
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
    Model->SetRelativeRotation(FRotator(0.f, GetHomeYaw(), 0.f));
}

void ABattleUnit::SetParts(const URaiderParts* Parts)
{
    if (!Parts)
    {
        return;
    }

    Rig->Build(*Parts, Weapon ? Weapon->HeldModel.Get() : nullptr, GetHomeYaw());
    // Above the head of a figure that is bigger than a raider.
    HealthBar->SetRelativeLocation(FVector(0.f, 0.f, 200.f * FMath::Max(1.f, Parts->Scale)));
    Body->SetVisibility(false); // still catches mouse clicks, as in SetModel
}
