#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/BattleTypes.h"
#include "Grid/HexCoord.h"
#include "BattleUnit.generated.h"

class UStaticMeshComponent;
class UWidgetComponent;
class UStaticMesh;
class UAttunement;
enum class ESkillGroup : uint8;
class UWeapon;
class URaiderParts;
class URaiderRig;

// A unit on the battlefield. Placeholder visuals for now.
UCLASS()
class MYPROJECT_API ABattleUnit : public AActor
{
    GENERATED_BODY()

public:
    ABattleUnit();

    void InitUnit(EBattleTeam InTeam, EUnitClass InClass, const FHexCoord& InCoord,
                  UWeapon* InWeapon = nullptr);

    EBattleTeam GetTeam() const { return Team; }
    EUnitClass GetUnitClass() const { return UnitClass; }
    const FUnitStats& GetStats() const { return Stats; }
    const FHexCoord& GetCoord() const { return Coord; }
    bool IsAlive() const { return bAlive; }
    int32 GetStepsLeft() const { return StepsLeft; }

    // Puts the unit on another hex and uses up the given steps.
    // Does not check if the move is allowed: ABattleManager does that.
    void MoveTo(const FHexCoord& NewCoord, int32 Steps);

    // Gives the unit its steps and its action back.
    void StartTurn();

    // Starting stats of each class.
    static FUnitStats GetClassStats(EUnitClass InClass);

    // From the class. Equipment and effects will be added here.
    int32 GetInitiative() const { return Stats.Initiative; }

    int32 GetHealth() const { return Health; }
    bool IsActionUsed() const { return bActionUsed; }

    // Null if the unit is unarmed.
    const UWeapon* GetWeapon() const { return Weapon; }

    // Attack value and reach, from the weapon or unarmed, with buffs.
    int32 GetAttack() const;
    int32 GetReach() const;

    // The attack of a hit with the weapon: GetAttack() and its elemental damage.
    int32 GetWeaponHitAttack() const;

    // Defense and steps per turn, from the class, with buffs.
    int32 GetDefense() const;
    int32 GetMoveRange() const;

    // Only for enemies: true if it plays smarter than a monster.
    bool IsSmart() const { return bSmart; }
    void SetSmart(bool bInSmart) { bSmart = bInSmart; }

    // Active buffs and debuffs.
    const TArray<FUnitBuff>& GetBuffs() const { return Buffs; }
    void AddBuff(const FUnitBuff& Buff);

    // What all active buffs add to a stat. Negative if debuffs outweigh them.
    int32 GetBuffTotal(EUnitStat Stat) const;

    // Gives the unit a buff or debuff of an item.
    void AddBonus(const FStatBonus& Bonus);

    // Puts on the unit's attunements. Those it cannot wear are left out: the wrong
    // class, the same one twice, or more than 3. Call before SetSkills and AddItemBuffs.
    // Returns how many were left out.
    int32 SetAttunements(const TArray<TObjectPtr<UAttunement>>& InAttunements);

    // How many of its attunements have this element. None: all of them.
    int32 CountAttunements(EElement Element) const;

    // Gives the unit the buffs of its weapon and its attunements. Call after
    // SetSkills, because some buffs count the unit's skills.
    void AddItemBuffs();

    // What its weapon attacks give to whoever they hurt, from its weapon and its attunements.
    TArray<FStatBonus> GetHitDebuffs() const;

    // The damage a hit with this attack does to the unit now: minus its defense,
    // then less if it has Fortify, and at least 1. Immunity is not counted.
    int32 GetHitDamage(int32 Attack) const;

    // Health from buffs. It is lost before the unit's own.
    int32 GetTempHealth() const { return FMath::Max(0, GetBuffTotal(EUnitStat::TempHealth)); }

    // True if the next hit does no damage.
    bool IsImmune() const { return GetBuffTotal(EUnitStat::Immunity) > 0; }

    // Weapon attacks it can still do this turn besides its action.
    int32 GetExtraAttacksLeft() const;

    // True if it can attack with its weapon this turn, with an extra attack or its action.
    bool CanAttack() const { return bAlive && (!bActionUsed || GetExtraAttacksLeft() > 0); }

    // The turns left of a buff, or 0 if the unit does not have it. For those
    // with a fixed strength, of which a unit has one at most.
    int32 GetBuffTurns(EUnitStat Stat) const;

    bool IsPoisoned() const { return GetBuffTotal(EUnitStat::Poison) > 0; }
    bool IsSilenced() const { return GetBuffTotal(EUnitStat::Silence) > 0; }

    // The damage that poison or bleed does at the start of the unit's turn now.
    int32 GetTurnDamage(EUnitStat Stat) const;

    // Call when poison or bleed has done its damage: it has one turn less.
    void CountDownTurnDamage(EUnitStat Stat);

    // Call when the unit's turn is over: its debuffs have one turn less. Not
    // poison and bleed, which count down when they do their damage.
    void EndTurn();

    // Attack minus the target's defense, at least 1.
    static int32 GetDamage(int32 Attack, int32 Defense);

    // Hits the target, gives it the debuffs of its items, and uses up an
    // extra attack, or the action if there is none. Returns the damage dealt.
    // Does not check if the attack is allowed: ABattleManager does that.
    int32 AttackUnit(ABattleUnit& Target);

    // Temporary health goes first. At 0 health the unit is defeated and disappears from the battlefield.
    void LoseHealth(int32 Amount);

    // Gives health back, up to the maximum. Nothing while it is poisoned. Returns how much was given.
    int32 Heal(int32 Amount);

    // Drinks a potion, which heals this much of the maximum health in percent,
    // and uses up the action. Returns how much was healed.
    int32 DrinkPotion(int32 Percent);

    // True if it has a debuff, which a cleanse flask can remove.
    bool HasDebuffs() const;

    // Drinks a cleanse flask, which removes every debuff and keeps the buffs,
    // and uses up the action. Returns how many debuffs were removed.
    int32 DrinkCleanseFlask();

    // Gives the unit the skills of its weapon and attunements, then InSkills, with all their uses.
    // Skills its class cannot use are left out, and so are repeats.
    // Returns how many were left out because of the class.
    int32 SetSkills(const TArray<TObjectPtr<USkill>>& InSkills);
    const TArray<FUnitSkill>& GetSkills() const { return Skills; }

    // How many of its skills are in this group, e.g. how many spells it has.
    int32 CountSkills(ESkillGroup Group) const;

    // True if the unit has this skill, it is ready, has uses left, and the
    // unit has not used its action this turn.
    bool CanUseSkill(int32 Index) const;

    // A damage skill's attack: its percentage of the weapon's attack, rounded
    // down, and the weapon's elemental damage. A spell's is its Power. With an
    // element, bonuses to that element are added.
    int32 GetSkillAttack(const USkill& Skill) const;

    // Uses a skill on the target and uses up the action. Returns the damage or
    // healing done. Does not check range or target: ABattleManager does that.
    int32 UseSkill(int32 Index, ABattleUnit& Target);

    // The same for an area skill: every target is hit, but the skill is used
    // once. Returns the damage or healing done to each target, in order.
    TArray<int32> UseSkillOnAll(int32 Index, const TArray<ABattleUnit*>& Targets);

    // Shows a model in place of the cylinder. Does nothing if Mesh is null.
    void SetModel(UStaticMesh* Mesh);

    // Shows a model made of parts, which can be animated, in place of the
    // cylinder. The weapon is the one it holds, so call InitUnit first. Does
    // nothing if Parts is null.
    void SetParts(const URaiderParts* Parts);
    URaiderRig* GetRig() const { return Rig; }

    // Between these two, the health bar and chips do not change, and a defeated
    // unit stays visible. An animation uses this to show a hit when it lands,
    // although the rules have already carried it out.
    void HoldVisuals() { bHoldVisuals = true; }
    void ReleaseVisuals();

protected:
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UStaticMeshComponent> Body;

    // The class's model. Empty until SetModel is called.
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UStaticMeshComponent> Model;

    // Moves the parts of the class's model. Empty until SetParts is called.
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<URaiderRig> Rig;

    // A flat disc under the unit, in its team's colour.
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UStaticMeshComponent> TeamMarker;

    // Shows how much health is left, above the body.
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UWidgetComponent> HealthBar;

    // A chip for each buff or debuff, below the model.
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UWidgetComponent> StatusChips;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    EBattleTeam Team = EBattleTeam::Ally;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    EUnitClass UnitClass = EUnitClass::Warrior;

    // Filled in from the unit's class when it is spawned.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    FUnitStats Stats;

    // Null if the unit is unarmed.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    TObjectPtr<UWeapon> Weapon;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    TArray<TObjectPtr<UAttunement>> Attunements;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    FHexCoord Coord;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    bool bAlive = true;

    // How many hexes the unit can still move this turn.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    int32 StepsLeft = 0;

    // Current health. Starts at the class's maximum.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    int32 Health = 0;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    TArray<FUnitSkill> Skills;

    // True once the unit has done its one action this turn.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    bool bActionUsed = false;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    TArray<FUnitBuff> Buffs;

    // Set from the lineup.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    bool bSmart = false;

private:
    // Hit by an attack or a damage skill: immunity, damage, and thorns if it is
    // a melee one. Returns the damage.
    // The elemental damage of the weapon, without bonuses.
    int32 GetWeaponElementalDamage() const;

    // What the unit's bonuses add to a hit with these elements. Each element
    // counts once, also when the skill and the weapon have the same one.
    int32 GetElementBonus(const TSet<EElement>& Elements) const;

    int32 TakeHit(int32 Attack, ABattleUnit& Attacker, bool bMelee);

    // What a melee attacker loses: thorns, and ice thorns with the unit's Ice bonuses.
    int32 GetThornsDamage() const;

    // Removes the buffs that only last while there is temporary health, once it is gone.
    void EndTempHealthBuffs();

    // Takes up to this much from the unit's buffs of a kind, oldest first, and
    // removes those with nothing left. Returns how much was taken.
    int32 UseUpBuff(EUnitStat Stat, int32 Amount);

    int32 ExtraAttacksUsed = 0; // this turn

    // One turn less for the buffs and debuffs that Which picks. Those that end are removed.
    void CountDownBuffs(TFunctionRef<bool(const FUnitBuff&)> Which);

    // The skill's effect on one target. Returns the damage or healing done.
    int32 ApplySkill(const USkill& Skill, ABattleUnit& Target);

    // Where the unit faces when nothing happens, turned 45 degrees to the camera.
    float GetHomeYaw() const { return Team == EBattleTeam::Ally ? 45.f : 135.f; }

    bool bHoldVisuals = false;

    void ApplyTeamColor();
    void UpdateHealthBar();
    void UpdateStatusChips();
};
