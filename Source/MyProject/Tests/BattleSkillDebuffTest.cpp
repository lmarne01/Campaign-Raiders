#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSkillDebuffTest, "MyProject.Battle.SkillDebuff",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSkillDebuffTest::RunTest(const FString& Parameters)
{
    // Like Frost Ray in Docs/Skills.md.
    USkill* Ray = NewObject<USkill>();
    Ray->bIsSpell = true;
    Ray->Element = EElement::Ice;
    Ray->Power = 5;
    Ray->Range = 4;
    Ray->Cooldown = 1;
    Ray->HitDebuffs = { { EUnitStat::MoveRange, -1, 1 } };
    TestTrue(TEXT("The tooltip shows the damage and the debuff"),
             Ray->GetTooltip().Text.Contains(TEXT("Ice damage 5\nGives MOVE -1 for 1 turn\nRange 4")));

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Wizard = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Enemy = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Immune = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Dying = World->SpawnActor<ABattleUnit>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Wizard && Enemy && Immune && Dying))
    {
        Grid->SetLayout(9, 3, {});
        Wizard->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, FHexCoord(0, 1));
        Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 1));
        Immune->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 1));
        Dying->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 0));
        Immune->AddBonus({ EUnitStat::Immunity, 1, 0 });
        Dying->LoseHealth(Dying->GetHealth() - 1);
        Wizard->SetSkills({ Ray });
        Manager->Grid = Grid;
        Manager->Units = { Wizard, Enemy, Immune, Dying };
        Manager->ActiveUnit = Wizard;
        Manager->SelectUnit(Wizard);

        // 5 - 3 defense = 2 damage, and slowness.
        const int32 Steps = Enemy->GetMoveRange();
        TestTrue(TEXT("It is used"), Manager->UseSkillAt(0, Enemy->GetCoord()));
        TestEqual(TEXT("It does damage"), Enemy->GetHealth(), Enemy->GetStats().MaxHealth - 2);
        TestEqual(TEXT("and slows the enemy"), Enemy->GetMoveRange(), Steps - 1);

        // The slowness lasts for the enemy's whole next turn.
        Enemy->StartTurn();
        TestEqual(TEXT("It has one step less in its turn"), Enemy->GetStepsLeft(), Steps - 1);
        Enemy->EndTurn();
        TestEqual(TEXT("and all of them after it"), Enemy->GetMoveRange(), Steps);
        TestFalse(TEXT("The debuff is gone"), Enemy->HasDebuffs());

        // The cooldown of 1 blocks one turn.
        Wizard->StartTurn();
        TestFalse(TEXT("It is not ready in the next turn"), Wizard->CanUseSkill(0));
        Wizard->StartTurn();
        TestTrue(TEXT("but in the one after"), Wizard->CanUseSkill(0));

        // Only a hit that hurts gives the debuff.
        TestEqual(TEXT("An immune enemy takes no damage"), Wizard->UseSkill(0, *Immune), 0);
        TestFalse(TEXT("and no debuff"), Immune->HasDebuffs());
        Wizard->UseSkill(0, *Dying);
        TestFalse(TEXT("The last one is defeated"), Dying->IsAlive());
        TestFalse(TEXT("and gets no debuff"), Dying->HasDebuffs());
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
