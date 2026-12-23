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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSkillTest, "MyProject.Battle.Skills",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSkillTest::RunTest(const FString& Parameters)
{
    // The same numbers as the real skills in Docs/Skills.md.
    USkill* SecondWind = NewObject<USkill>();
    SecondWind->Target = ESkillTarget::Self;
    SecondWind->Effect = ESkillEffect::Heal;
    SecondWind->Power = 6;
    SecondWind->UsesPerBattle = 1;

    USkill* HeavyBlow = NewObject<USkill>();
    HeavyBlow->AllowedClasses = { EUnitClass::Warrior };
    TestEqual(TEXT("Damage skills are 150% by default"), HeavyBlow->DamagePercent, 150);
    HeavyBlow->Range = 1;
    HeavyBlow->Cooldown = 2;

    USkill* AimedShot = NewObject<USkill>();
    AimedShot->AllowedClasses = { EUnitClass::Ranger };

    UWeapon* Greatsword = NewObject<UWeapon>();
    Greatsword->Attack = 8;
    UWeapon* Staff = NewObject<UWeapon>();
    Staff->Attack = 7;

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Warrior = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Near = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Far = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Warrior && Near && Far))
    {
        Grid->BuildGrid();
        Warrior->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0), Greatsword);
        Near->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(1, 0));
        Far->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 0));
        Manager->Grid = Grid;
        Manager->Units = { Warrior, Near, Far };
        Manager->ActiveUnit = Warrior;

        // Second Wind is for all classes, Heavy Blow for Warriors, Aimed Shot for Rangers.
        TestEqual(TEXT("The Ranger's skill is left out"), Warrior->SetSkills({ SecondWind, HeavyBlow, AimedShot }), 1);
        TestEqual(TEXT("The Warrior keeps 2 skills"), Warrior->GetSkills().Num(), 2);
        Manager->SelectUnit(Warrior);

        // The Skills button opens and closes the list.
        TestFalse(TEXT("The skill list starts closed"), Manager->IsSkillListOpen());
        Manager->ToggleSkillList();
        TestTrue(TEXT("The Skills button opens it"), Manager->IsSkillListOpen());
        Manager->ToggleSkillList();
        TestFalse(TEXT("and closes it"), Manager->IsSkillListOpen());
        Manager->ToggleSkillList();
        Manager->StartMove();
        TestFalse(TEXT("Choosing Move closes it"), Manager->IsSkillListOpen());
        Manager->ToggleSkillList();
        Manager->StartSkill(1);
        TestFalse(TEXT("Choosing a skill closes it"), Manager->IsSkillListOpen());
        Manager->StopChoosing();

        // Heavy Blow: index 1.
        TestTrue(TEXT("Only the enemy in range can be hit"),
                 Manager->GetSkillTargets(1) == TArray<ABattleUnit*>({ Near }));
        TestFalse(TEXT("Cannot hit an enemy out of range"), Manager->UseSkillWithSelectedUnit(1, Far));
        TestTrue(TEXT("Hits the enemy next to it"), Manager->UseSkillWithSelectedUnit(1, Near));
        TestEqual(TEXT("150% of the Greatsword's 8 is 12"), Warrior->GetSkillAttack(*HeavyBlow), 12);
        TestEqual(TEXT("12 - 3 defense = 9 damage"), Near->GetHealth(), 21);
        TestTrue(TEXT("It used the action"), Warrior->IsActionUsed());
        TestFalse(TEXT("No other skill this turn"), Warrior->CanUseSkill(0));
        TestFalse(TEXT("And no attack"), Manager->AttackWithSelectedUnit(Near));

        // A cooldown of 2 blocks the next 2 turns.
        Warrior->StartTurn();
        TestFalse(TEXT("Not ready 1 turn later"), Warrior->CanUseSkill(1));
        Warrior->StartTurn();
        TestFalse(TEXT("Not ready 2 turns later"), Warrior->CanUseSkill(1));
        Warrior->StartTurn();
        TestTrue(TEXT("Ready 3 turns later"), Warrior->CanUseSkill(1));

        // Second Wind: index 0, used on the Warrior itself.
        Warrior->LoseHealth(10);
        TestFalse(TEXT("A self skill cannot be used on someone else"), Manager->UseSkillWithSelectedUnit(0, Near));
        TestTrue(TEXT("Heals itself"), Manager->UseSkillWithSelectedUnit(0, Warrior));
        TestEqual(TEXT("20 + 6 health"), Warrior->GetHealth(), 26);
        Warrior->StartTurn();
        TestFalse(TEXT("Only once per battle"), Warrior->CanUseSkill(0));
        TestEqual(TEXT("No uses left"), Warrior->GetSkills()[0].UsesLeft, 0);

        // Other weapons, and no weapon.
        Far->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 0), Staff);
        TestEqual(TEXT("150% of 7 is rounded down to 10"), Far->GetSkillAttack(*HeavyBlow), 10);
        Far->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 0));
        TestEqual(TEXT("Unarmed, a damage skill has no attack"), Far->GetSkillAttack(*HeavyBlow), 0);

        TestEqual(TEXT("Healing stops at the maximum"), Warrior->Heal(100), 4);
        TestEqual(TEXT("Full health"), Warrior->GetHealth(), 30);
        Near->LoseHealth(100);
        TestEqual(TEXT("A defeated unit cannot be healed"), Near->Heal(10), 0);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
