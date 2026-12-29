#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Battle/StatusChipsWidget.h"
#include "Grid/HexGridActor.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDebuffTest, "MyProject.Battle.Debuffs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleDebuffTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    auto MakeBonus = [](EUnitStat Stat, int32 Amount, int32 Turns)
    {
        FStatBonus Bonus;
        Bonus.Stat = Stat;
        Bonus.Amount = Amount;
        Bonus.Turns = Turns;
        return Bonus;
    };
    auto MakeUnit = [World]()
    {
        // A Warrior: 30 health, 3 defense, 3 steps.
        ABattleUnit* Unit = World->SpawnActor<ABattleUnit>();
        Unit->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
        return Unit;
    };

    // Common debuffs: lower numbers, for whole turns of the unit.
    {
        ABattleUnit* Unit = MakeUnit();
        Unit->AddBonus(MakeBonus(EUnitStat::Defense, -2, 1));
        Unit->AddBonus(MakeBonus(EUnitStat::MoveRange, -1, 1));
        TestTrue(TEXT("A lower number is a debuff"), Unit->GetBuffs()[0].IsDebuff());
        Unit->StartTurn();
        TestEqual(TEXT("1 turn of slowness counts in that turn"), Unit->GetStepsLeft(), 2);
        TestEqual(TEXT("Lower defense too"), Unit->GetDefense(), 1);
        Unit->EndTurn();
        TestTrue(TEXT("Then they are over"), Unit->GetBuffs().IsEmpty());
        TestEqual(TEXT("and the defense is back"), Unit->GetDefense(), 3);
    }

    // Vulnerability, alone and with Fortify.
    {
        ABattleUnit* Unit = MakeUnit();
        TestEqual(TEXT("13 attack does 10"), Unit->GetHitDamage(13), 10);
        Unit->AddBonus(MakeBonus(EUnitStat::Vulnerability, 0, 2));
        TestEqual(TEXT("50% more"), Unit->GetHitDamage(13), 15);
        TestEqual(TEXT("Halves are rounded down"), Unit->GetHitDamage(8), 7);
        Unit->AddBonus(MakeBonus(EUnitStat::Vulnerability, 0, 1));
        TestEqual(TEXT("Twice is not more"), Unit->GetHitDamage(13), 15);
        TestEqual(TEXT("but longer"), Unit->GetBuffTurns(EUnitStat::Vulnerability), 3);
        Unit->AddBonus(MakeBonus(EUnitStat::Fortify, 0, 2));
        TestEqual(TEXT("With Fortify it is normal damage"), Unit->GetHitDamage(13), 10);
        TestTrue(TEXT("Fortify is not a debuff"), !Unit->GetBuffs().Last().IsDebuff());
    }

    // Poison: 5 damage, and no healing while it lasts.
    {
        ABattleUnit* Unit = MakeUnit();
        Unit->LoseHealth(10);
        Unit->AddBonus(MakeBonus(EUnitStat::Poison, 99, 1));
        TestEqual(TEXT("Always 5"), Unit->GetTurnDamage(EUnitStat::Poison), 5);
        TestEqual(TEXT("No healing"), Unit->Heal(10), 0);
        Unit->EndTurn();
        TestEqual(TEXT("The end of a turn does not count"), Unit->GetBuffTurns(EUnitStat::Poison), 1);
        Unit->CountDownTurnDamage(EUnitStat::Poison);
        TestEqual(TEXT("Afterwards it works again"), Unit->Heal(10), 10);
        TestEqual(TEXT("and there is no more damage"), Unit->GetTurnDamage(EUnitStat::Poison), 0);
    }

    // Bleed: 2% for every turn left.
    {
        ABattleUnit* Unit = MakeUnit();
        Unit->AddBonus(MakeBonus(EUnitStat::Bleed, 0, 10));
        TestEqual(TEXT("10 turns are 20% of 30"), Unit->GetTurnDamage(EUnitStat::Bleed), 6);
        Unit->EndTurn();
        TestEqual(TEXT("The end of a turn does not count"), Unit->GetBuffTurns(EUnitStat::Bleed), 10);
        Unit->CountDownTurnDamage(EUnitStat::Bleed);
        TestEqual(TEXT("9 turns are 18%, rounded down"), Unit->GetTurnDamage(EUnitStat::Bleed), 5);
        Unit->AddBonus(MakeBonus(EUnitStat::Bleed, 0, 11));
        TestEqual(TEXT("A new one adds its turns: 20 are 40%"), Unit->GetTurnDamage(EUnitStat::Bleed), 12);
        ABattleUnit* Other = MakeUnit();
        Other->AddBonus(MakeBonus(EUnitStat::Bleed, 0, 1));
        TestEqual(TEXT("At least 1"), Other->GetTurnDamage(EUnitStat::Bleed), 1);
    }

    // Silence: no skills, but attacks.
    {
        ABattleUnit* Unit = MakeUnit();
        Unit->SetSkills({ NewObject<USkill>() });
        TestTrue(TEXT("It can use its skill"), Unit->CanUseSkill(0));
        Unit->AddBonus(MakeBonus(EUnitStat::Silence, 0, 1));
        Unit->StartTurn();
        TestFalse(TEXT("Not while it is silenced"), Unit->CanUseSkill(0));
        TestTrue(TEXT("It can attack"), Unit->CanAttack());
        Unit->EndTurn();
        TestTrue(TEXT("1 turn later it can again"), Unit->CanUseSkill(0));
    }

    // The chips.
    {
        ABattleUnit* Unit = MakeUnit();
        Unit->AddBonus(MakeBonus(EUnitStat::Poison, 0, 2));
        Unit->AddBonus(MakeBonus(EUnitStat::Attack, -2, 1));
        UStatusChipsWidget* Chips = NewObject<UStatusChipsWidget>();
        Chips->SetBuffs(Unit->GetBuffs());
        TestTrue(TEXT("Poison only shows its turns"),
                 Chips->GetLabels() == TArray<FString>({ TEXT("POISON (2)"), TEXT("ATK -2 (1)") }));
    }

    // In a battle: a goblin with poison flasks.
    UWeapon* Flasks = NewObject<UWeapon>();
    Flasks->Attack = 1;
    Flasks->Reach = 3;
    Flasks->HitDebuffs = { MakeBonus(EUnitStat::Poison, 0, 1) };
    USkill* SecondWind = NewObject<USkill>();
    SecondWind->Target = ESkillTarget::Self;
    SecondWind->Effect = ESkillEffect::Heal;
    SecondWind->Power = 6;

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        // The Warrior acts first, then the goblin, which starts 3 hexes away.
        FBattleUnitSpawn Ally;
        Ally.Column = 1;
        Ally.Skills = { SecondWind };
        FBattleUnitSpawn Goblin;
        Goblin.Team = EBattleTeam::Enemy;
        Goblin.UnitClass = EUnitClass::VoodooGoblin;
        Goblin.Column = 4;
        Goblin.Weapon = Flasks;
        Manager->Grid = Grid;
        Manager->Potions = 1;
        Grid->SetLayout(6, 1, {});
        Manager->Lineup = { Ally, Goblin };
        Manager->SpawnLineup();
        if (TestEqual(TEXT("Both were placed"), Manager->Units.Num(), 2))
        {
            ABattleUnit* Hero = Manager->Units[0];
            Manager->StartNextTurn();
            Hero->LoseHealth(1);
            TestTrue(TEXT("At first it can heal"), Manager->CanDrinkPotion() && !Manager->GetSkillTargets(0).IsEmpty());

            // The goblin throws, and the next turn starts with the poison.
            Manager->EndTurn();
            TestEqual(TEXT("1 for the throw, 5 for the poison"), Hero->GetHealth(), 30 - 1 - 1 - 5);
            TestTrue(TEXT("It is still the Warrior's turn"), Manager->GetActiveUnit() == Hero);
            TestFalse(TEXT("The poison is gone after its damage"), Hero->IsPoisoned());
            TestTrue(TEXT("so it can heal"), Manager->CanDrinkPotion() && !Manager->GetSkillTargets(0).IsEmpty());

            // With 1 turn more, 1 is left after the damage.
            Hero->AddBonus(MakeBonus(EUnitStat::Poison, 0, 1));
            Manager->EndTurn();
            TestEqual(TEXT("The same damage again"), Hero->GetHealth(), 30 - 1 - 2 * 6);
            TestEqual(TEXT("1 turn is left"), Hero->GetBuffTurns(EUnitStat::Poison), 1);
            TestFalse(TEXT("No potion while poisoned"), Manager->DrinkPotion());
            TestTrue(TEXT("and no heal"), Manager->GetSkillTargets(0).IsEmpty());

            // Both kinds of damage in one turn.
            Hero->AddBonus(MakeBonus(EUnitStat::Bleed, 0, 6));
            Manager->EndTurn(); // 6 turns of bleed: 12% of 30, rounded down
            TestEqual(TEXT("Throw, poison and bleed"), Hero->GetHealth(), 17 - 1 - 5 - 3);
            TestEqual(TEXT("The bleed has counted down too"), Hero->GetBuffTurns(EUnitStat::Bleed), 5);

            // It can defeat a unit at the start of its turn.
            Hero->LoseHealth(Hero->GetHealth() - 3);
            Manager->EndTurn();
            TestFalse(TEXT("Poison can defeat"), Hero->IsAlive());
            TestTrue(TEXT("which ends the battle"), Manager->GetResult() == EBattleResult::Defeat);
            TestNull(TEXT("Nobody has a turn"), Manager->GetActiveUnit());
        }
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
