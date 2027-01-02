#pragma once

#include "CoreMinimal.h"
#include "BattleTypes.generated.h"

class UAttunement;
class UWeapon;
class USkill;

UENUM(BlueprintType)
enum class EBattleTeam : uint8
{
    Ally,
    Enemy
};

UENUM(BlueprintType)
enum class EBattleResult : uint8
{
    Ongoing,
    Victory,
    Defeat
};

UENUM(BlueprintType)
enum class EUnitClass : uint8
{
    Wizard,
    Ranger,
    Warrior,
    Paladin,
    Cleric,
    // Enemies only
    GoblinWarrior,
    GoblinAxeThrower,
    VoodooGoblin,
    GoblinKing          // the boss
};

// The type of a skill's or weapon's damage. It only matters for bonuses, such
// as +2 Fire damage: those need something that already does that damage.
UENUM(BlueprintType)
enum class EElement : uint8
{
    None,
    Fire,
    Ice,
    Lightning
};

// A number that buffs and debuffs can change.
UENUM(BlueprintType)
enum class EUnitStat : uint8
{
    Attack,
    Defense,
    MoveRange,
    Reach,
    TempHealth,         // lost before the unit's own health
    CooldownReduction,  // turns less for each skill used, but a cooldown stays at least 1
    Thorns,             // damage to whoever hits the unit with a melee attack
    IceThorns,          // the same as Ice damage: bonuses to Ice damage are added
    ExtraAttacks,       // weapon attacks per turn, on top of the one action
    Immunity,           // this many hits do no damage
    FireDamage,         // for skills and weapons that already do Fire damage
    IceDamage,
    LightningDamage,
    Spread,             // a weapon hit also takes this much health from the enemies next to its target
    // From here on, the strength is always the same (see GetFixedAmount) and
    // only the turns matter.
    Fortify,            // hits do 50% less damage
    Vulnerability,      // hits do 50% more damage
    Poison,             // 5 damage at the start of each turn, and no healing
    Bleed,              // at the start of each turn, 2% of the maximum health for every turn left
    Silence             // no skills
};

// Short name of a stat, e.g. "DEF", for messages and the status chips.
inline const TCHAR* GetStatLabel(EUnitStat Stat)
{
    switch (Stat)
    {
    case EUnitStat::Attack:    return TEXT("ATK");
    case EUnitStat::Defense:   return TEXT("DEF");
    case EUnitStat::MoveRange: return TEXT("MOVE");
    case EUnitStat::Reach:     return TEXT("REACH");
    case EUnitStat::TempHealth:        return TEXT("TEMP HP");
    case EUnitStat::CooldownReduction: return TEXT("COOLDOWN");
    case EUnitStat::Thorns:            return TEXT("THORNS");
    case EUnitStat::IceThorns:         return TEXT("ICE THORNS");
    case EUnitStat::ExtraAttacks:      return TEXT("ATTACKS");
    case EUnitStat::Immunity:          return TEXT("IMMUNE");
    case EUnitStat::FireDamage:        return TEXT("FIRE");
    case EUnitStat::IceDamage:         return TEXT("ICE");
    case EUnitStat::LightningDamage:   return TEXT("LIGHTNING");
    case EUnitStat::Spread:            return TEXT("SPREAD");
    case EUnitStat::Fortify:           return TEXT("FORTIFY");
    case EUnitStat::Vulnerability:     return TEXT("VULNERABLE");
    case EUnitStat::Poison:            return TEXT("POISON");
    case EUnitStat::Bleed:             return TEXT("BLEED");
    case EUnitStat::Silence:           return TEXT("SILENCE");
    }
    return TEXT("?");
}

// The strength of a buff that is always equally strong, or 0 for the others.
inline int32 GetFixedAmount(EUnitStat Stat)
{
    switch (Stat)
    {
    case EUnitStat::Fortify:       return 50; // percent
    case EUnitStat::Vulnerability: return 50; // percent
    case EUnitStat::Poison:        return 5;  // health
    case EUnitStat::Bleed:         return 2;  // percent, for every turn left
    case EUnitStat::Silence:       return 1;
    default:                       return 0;
    }
}

// True for the debuffs that do damage at the start of a turn. They count down
// right after it, and the other debuffs at the end of the turn.
inline bool DoesTurnDamage(EUnitStat Stat)
{
    return Stat == EUnitStat::Poison || Stat == EUnitStat::Bleed;
}

// What a buff does, e.g. "DEF +3". Less cooldown is shown as "COOLDOWN -1", and
// a buff with a fixed strength without its amount.
inline FString GetBuffText(EUnitStat Stat, int32 Amount)
{
    if (GetFixedAmount(Stat) != 0)
    {
        return GetStatLabel(Stat);
    }
    return FString::Printf(TEXT("%s %+d"), GetStatLabel(Stat), Stat == EUnitStat::CooldownReduction ? -Amount : Amount);
}

// A buff or debuff that an item gives.
USTRUCT(BlueprintType)
struct FStatBonus
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
    EUnitStat Stat = EUnitStat::Attack;

    // Negative for a debuff. Not used from Fortify on: their strength is fixed.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
    int32 Amount = 0;

    // How many of the unit's own turns it lasts. 0: the whole battle.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff", meta = (ClampMin = "0"))
    int32 Turns = 0;

    // It also ends when the unit has no temporary health left.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
    bool bWhileTempHealth = false;
};

// e.g. "DEF +3 for 2 turns", or "DEF +3" for the whole battle. Extra comes
// after the amount, e.g. " per spell".
inline FString GetBonusText(const FStatBonus& Bonus, const FString& Extra = FString())
{
    FString Text = GetBuffText(Bonus.Stat, Bonus.Amount) + Extra;
    if (Bonus.Turns > 0)
    {
        Text += FString::Printf(TEXT(" for %d turn%s"), Bonus.Turns, Bonus.Turns == 1 ? TEXT("") : TEXT("s"));
    }
    if (Bonus.bWhileTempHealth)
    {
        Text += TEXT(" while TEMP HP lasts");
    }
    return Text;
}

// Combat numbers of a unit's class. Attack and reach come from its weapon instead.
USTRUCT(BlueprintType)
struct FUnitStats
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
    int32 MaxHealth = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
    int32 Defense = 0;

    // In hexes.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
    int32 MoveRange = 0;

    // Decides when the unit's turn comes. The highest acts first.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
    int32 Initiative = 0;
};

// One unit to place at the start of a battle.
USTRUCT(BlueprintType)
struct FBattleUnitSpawn
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
    EBattleTeam Team = EBattleTeam::Ally;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
    EUnitClass UnitClass = EUnitClass::Warrior;

    // Starting hex. Column 0 is the left edge, row 0 the top. Allies must start
    // in the left half of the grid, enemies in the right half.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle", meta = (ClampMin = "0"))
    int32 Column = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle", meta = (ClampMin = "0"))
    int32 Row = 0;

    // Leave empty for an unarmed unit.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
    TObjectPtr<UWeapon> Weapon;

    // Skills the unit can use. Skills its class cannot use are left out.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
    TArray<TObjectPtr<USkill>> Skills;

    // What it wears, 3 at most. On the campaign map the player can change it.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
    TArray<TObjectPtr<UAttunement>> Attunements;

    // Only for enemies. On: it plays smarter: it looks for a kill, heals, or
    // hits from a distance and backs off. Off: it is a monster, which only gets close and attacks.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle",
              meta = (EditCondition = "Team == EBattleTeam::Enemy"))
    bool bSmart = false;

    // Health left from the campaign's earlier battles. -1: full health. With 0
    // the unit has fallen, and is not placed until it gets health back.
    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Battle")
    int32 Health = -1;
};

// A skill a unit has, and what is left of it in this battle.
USTRUCT(BlueprintType)
struct FUnitSkill
{
    GENERATED_BODY()

    UPROPERTY(VisibleInstanceOnly, Category = "Skill")
    TObjectPtr<USkill> Skill;

    // Turns until it can be used again, counting the current one. 0: ready.
    UPROPERTY(VisibleInstanceOnly, Category = "Skill")
    int32 CooldownLeft = 0;

    // Uses left in this battle. -1: no limit.
    UPROPERTY(VisibleInstanceOnly, Category = "Skill")
    int32 UsesLeft = -1;
};

// A buff or debuff on a unit. The ones with a fixed strength add up their
// turns, and the others their amounts.
USTRUCT(BlueprintType)
struct FUnitBuff
{
    GENERATED_BODY()

    // The skill that gave it. Null if it comes with an item.
    UPROPERTY(VisibleInstanceOnly, Category = "Buff")
    TObjectPtr<USkill> Source;

    UPROPERTY(VisibleInstanceOnly, Category = "Buff")
    EUnitStat Stat = EUnitStat::Defense;

    UPROPERTY(VisibleInstanceOnly, Category = "Buff")
    int32 Amount = 0;

    // The unit's own turns left. A buff counts down at the start of each of
    // its turns, and a debuff at the end, so that it counts for whole turns.
    // Poison and bleed count down when they do their damage, at the start. It ends when
    // this reaches 0. -1: the whole battle.
    UPROPERTY(VisibleInstanceOnly, Category = "Buff")
    int32 TurnsLeft = 0;

    // It also ends when the unit has no temporary health left.
    UPROPERTY(VisibleInstanceOnly, Category = "Buff")
    bool bWhileTempHealth = false;

    // True if it is bad for the unit.
    bool IsDebuff() const { return Amount < 0 || Stat >= EUnitStat::Vulnerability; }
};
