#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSmartTurnTest, "MyProject.Battle.SmartTurn",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSmartTurnTest::RunTest(const FString& Parameters)
{
    // The weapons as in Docs/Items.md, and the Staff's Firebolt.
    UWeapon* Longbow = NewObject<UWeapon>();
    Longbow->Attack = 6;
    Longbow->Reach = 4;
    UWeapon* Mace = NewObject<UWeapon>();
    Mace->Attack = 7;
    Mace->Reach = 1;
    USkill* Firebolt = NewObject<USkill>();
    Firebolt->AllowedClasses = { EUnitClass::Wizard };
    Firebolt->bIsSpell = true;
    Firebolt->Power = 7;
    Firebolt->Range = 3;
    UWeapon* Staff = NewObject<UWeapon>();
    Staff->Attack = 5;
    Staff->Reach = 1;
    Staff->Skills = { Firebolt };

    USkill* SecondWind = NewObject<USkill>();
    SecondWind->Target = ESkillTarget::Self;
    SecondWind->Effect = ESkillEffect::Heal;
    SecondWind->Power = 6;
    SecondWind->UsesPerBattle = 1;

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Hero = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Near = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Enemy = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Hero && Near && Enemy))
    {
        // One long row, so that the only ways are towards the hero and away.
        Grid->SetLayout(12, 1, {});
        Manager->Grid = Grid;
        Manager->Units = { Hero, Enemy };

        // Places the enemy this many hexes from a hero with full health, and
        // lets it take its turn.
        auto TakeTurn = [&](EUnitClass Class, UWeapon* Weapon, int32 Distance)
        {
            Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
            Enemy->InitUnit(EBattleTeam::Enemy, Class, FHexCoord(Distance, 0), Weapon);
            Enemy->SetSkills({});
            Enemy->StartTurn();
            Manager->TakeSmartTurn(*Enemy);
        };
        auto GetDistance = [&]() { return FHexCoord::Distance(Hero->GetCoord(), Enemy->GetCoord()); };

        // In reach already: 3 steps left, half is 1. 6 attack - 3 defense = 3.
        TakeTurn(EUnitClass::Ranger, Longbow, 4);
        TestEqual(TEXT("The Ranger hits"), Hero->GetHealth(), 27);
        TestEqual(TEXT("and backs off 1 hex"), GetDistance(), 5);
        TestEqual(TEXT("with 2 steps left"), Enemy->GetStepsLeft(), 2);
        TestTrue(TEXT("Its body moved too"),
                 Enemy->GetActorLocation().Equals(Grid->HexToWorld(Enemy->GetCoord()), 0.1));

        // Walks 1, so 2 steps are left and half is 1.
        TakeTurn(EUnitClass::Ranger, Longbow, 5);
        TestEqual(TEXT("Hits after walking 1"), Hero->GetHealth(), 27);
        TestEqual(TEXT("and backs off 1 hex"), GetDistance(), 5);

        // Walks 2, so 1 step is left and half of it is rounded down to 0.
        TakeTurn(EUnitClass::Ranger, Longbow, 6);
        TestEqual(TEXT("Hits after walking 2"), Hero->GetHealth(), 27);
        TestEqual(TEXT("and stays"), GetDistance(), 4);

        // Too far to hit anyone this turn: it only gets closer.
        TakeTurn(EUnitClass::Ranger, Longbow, 9);
        TestEqual(TEXT("Too far to hit"), Hero->GetHealth(), 30);
        TestEqual(TEXT("so it gets closer"), GetDistance(), 6);

        // Firebolt reaches 3, further than the Staff. 7 - 3 = 4.
        TakeTurn(EUnitClass::Wizard, Staff, 4);
        TestEqual(TEXT("The Wizard uses Firebolt"), Hero->GetHealth(), 26);
        TestTrue(TEXT("which takes its action"), Enemy->IsActionUsed());
        TestEqual(TEXT("and backs off"), GetDistance(), 4);

        // A melee enemy does not run.
        TakeTurn(EUnitClass::Paladin, Mace, 1);
        TestEqual(TEXT("The Paladin hits"), Hero->GetHealth(), 26);
        TestEqual(TEXT("and stays next to the hero"), GetDistance(), 1);

        // The edge of the grid is behind it, so there is nowhere to go.
        Grid->SetLayout(5, 1, {});
        TakeTurn(EUnitClass::Ranger, Longbow, 4);
        TestEqual(TEXT("Hits with its back to the edge"), Hero->GetHealth(), 27);
        TestEqual(TEXT("and stays"), GetDistance(), 4);

        // Hurt, next to the hero, with Second Wind.
        Grid->SetLayout(12, 1, {});
        auto TakeHurtTurn = [&](EUnitClass Class, UWeapon* Weapon, int32 HealthLeft, int32 HeroHealth)
        {
            Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
            Hero->LoseHealth(Hero->GetHealth() - HeroHealth);
            Enemy->InitUnit(EBattleTeam::Enemy, Class, FHexCoord(1, 0), Weapon);
            Enemy->SetSkills({ SecondWind });
            Enemy->LoseHealth(Enemy->GetHealth() - HealthLeft);
            Enemy->StartTurn();
            Manager->TakeSmartTurn(*Enemy);
        };
        const int32 Half = 15; // of a Warrior's 30

        TakeHurtTurn(EUnitClass::Warrior, Mace, Half, 30);
        TestEqual(TEXT("Heals at half health"), Enemy->GetHealth(), Half + 6);
        TestEqual(TEXT("instead of attacking"), Hero->GetHealth(), 30);

        // Second Wind is used up, so it attacks, however little health it has.
        Enemy->LoseHealth(10);
        Enemy->StartTurn();
        Manager->TakeSmartTurn(*Enemy);
        TestEqual(TEXT("Attacks when it has no healing left"), Hero->GetHealth(), 26);

        // Any skill that can heal it will do, also one meant for allies.
        SecondWind->Target = ESkillTarget::Ally;
        TakeHurtTurn(EUnitClass::Warrior, Mace, Half, 30);
        TestEqual(TEXT("Heals with a skill for allies"), Enemy->GetHealth(), Half + 6);
        SecondWind->Target = ESkillTarget::Self;

        TakeHurtTurn(EUnitClass::Warrior, Mace, Half + 1, 30);
        TestEqual(TEXT("Does not heal above half health"), Enemy->GetHealth(), Half + 1);
        TestEqual(TEXT("but attacks"), Hero->GetHealth(), 26);

        // The Mace does 7 - 3 = 4 damage to a Warrior.
        TakeHurtTurn(EUnitClass::Warrior, Mace, Half, 5);
        TestEqual(TEXT("Heals if the hero would survive with 1"), Hero->GetHealth(), 5);
        TakeHurtTurn(EUnitClass::Warrior, Mace, Half, 4);
        TestFalse(TEXT("A kill goes before healing"), Hero->IsAlive());
        TestEqual(TEXT("so it does not heal"), Enemy->GetHealth(), Half);

        TakeHurtTurn(EUnitClass::Ranger, Longbow, 1, 30);
        TestEqual(TEXT("A ranged enemy does not heal"), Enemy->GetHealth(), 1);
        TestEqual(TEXT("but hits and runs"), GetDistance(), 2);

        // A healthy unit is nearest, but the weak one behind it can be defeated.
        Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
        Hero->LoseHealth(27);
        Near->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(2, 0));
        Manager->Units = { Near, Hero, Enemy };
        Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Ranger, FHexCoord(6, 0), Longbow);
        Enemy->StartTurn();
        Manager->TakeSmartTurn(*Enemy);
        TestFalse(TEXT("Walks up to defeat the weak one"), Hero->IsAlive());
        TestEqual(TEXT("and leaves the nearest alone"), Near->GetHealth(), 30);
        TestEqual(TEXT("It walked 2, so it cannot back off"), Enemy->GetCoord().Q, 4);
        Manager->Units = { Hero, Enemy };

        // In a battle: only an enemy set to smart backs off.
        Grid->SetLayout(12, 1, {});
        for (const bool bSmart : { false, true })
        {
            Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
            Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Ranger, FHexCoord(4, 0), Longbow);
            Enemy->SetSmart(bSmart);
            Manager->WaitingUnits = { Enemy, Hero };
            Manager->StartNextTurn();
            TestEqual(TEXT("Both kinds hit"), Hero->GetHealth(), 27);
            TestEqual(TEXT("Only the smart one backs off"), GetDistance(), bSmart ? 5 : 4);
        }
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
