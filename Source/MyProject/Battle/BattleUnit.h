#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/BattleTypes.h"
#include "Grid/HexCoord.h"
#include "BattleUnit.generated.h"

class UStaticMeshComponent;
class UWidgetComponent;
class UStaticMesh;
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

    // Poisons the unit. If it already is, the turns are added to those left,
    // but the damage does not add up: the highest counts.
    void AddPoison(int32 Damage, int32 Turns);
    int32 GetPoisonTurns() const { return PoisonTurns; }

    // Call after StartTurn. The poison does its damage, and has one turn less.
    // Returns how much health was lost, which can defeat the unit.
    int32 SufferPoison();

    // Attack minus the target's defense, at least 1.
    static int32 GetDamage(int32 Attack, int32 Defense);

    // Hits the target, poisons it if the weapon does, and uses up this unit's action. Returns the damage dealt.
    // Does not check if the attack is allowed: ABattleManager does that.
    int32 AttackUnit(ABattleUnit& Target);

    // At 0 health the unit is defeated and disappears from the battlefield.
    void LoseHealth(int32 Amount);

    // Gives health back, up to the maximum. Returns how much was given.
    int32 Heal(int32 Amount);

    // Drinks a potion, which heals this much of the maximum health in percent,
    // and uses up the action. Returns how much was healed.
    int32 DrinkPotion(int32 Percent);

    // Gives the unit its weapon's skills, then InSkills, with all their uses.
    // Skills its class cannot use are left out, and so are repeats.
    // Returns how many were left out because of the class.
    int32 SetSkills(const TArray<TObjectPtr<USkill>>& InSkills);
    const TArray<FUnitSkill>& GetSkills() const { return Skills; }

    // True if the unit has this skill, it is ready, has uses left, and the
    // unit has not used its action this turn.
    bool CanUseSkill(int32 Index) const;

    // A damage skill's attack: its percentage of the weapon's attack, rounded down.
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
    // cylinder. Does nothing if Parts is null.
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

    // Health lost at the start of each turn, and for how many turns. 0 turns:
    // not poisoned.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    int32 PoisonDamage = 0;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    int32 PoisonTurns = 0;

    // Set from the lineup.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    bool bSmart = false;

private:
    // The skill's effect on one target. Returns the damage or healing done.
    int32 ApplySkill(const USkill& Skill, ABattleUnit& Target);

    // Where the unit faces when nothing happens, turned 45 degrees to the camera.
    float GetHomeYaw() const { return Team == EBattleTeam::Ally ? 45.f : 135.f; }

    bool bHoldVisuals = false;

    void ApplyTeamColor();
    void UpdateHealthBar();
    void UpdateStatusChips();
};
