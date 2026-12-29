#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleLineSkillTest, "MyProject.Battle.LineSkill",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleLineSkillTest::RunTest(const FString& Parameters)
{
    // Like Lightning Bolt in Docs/Skills.md.
    USkill* Bolt = NewObject<USkill>();
    Bolt->bIsSpell = true;
    Bolt->Element = EElement::Lightning;
    Bolt->Power = 8;
    Bolt->Range = 5;
    Bolt->bLine = true;
    Bolt->Cooldown = 3;
    TestTrue(TEXT("The tooltip says that it is a line"),
             Bolt->GetTooltip().Text.StartsWith(TEXT("Lightning damage 8, in a line\nLength 5")));

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Wizard = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Friend = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Near = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Far = World->SpawnActor<ABattleUnit>();
    ABattleUnit* TooFar = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Beside = World->SpawnActor<ABattleUnit>();
    if (TestTrue(TEXT("Everything was created"),
                 Grid && Manager && Wizard && Friend && Near && Far && TooFar && Beside))
    {
        // To the right of the Wizard, in a line: a friend, and enemies 2, 5 and
        // 6 hexes away. One more is near, but not in line in any direction.
        const FHexCoord Start(1, 3);
        const FHexCoord Right(3, 3);
        const FHexCoord Blocked(4, 3);
        const FHexCoord Last(6, 3);
        Grid->SetLayout(10, 7, {});
        Wizard->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, Start);
        Friend->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(2, 3));
        Near->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, Right);
        Far->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, Last);
        TooFar->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(7, 3));
        Beside->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 2));
        Wizard->SetSkills({ Bolt });
        Manager->Grid = Grid;
        Manager->Units = { Wizard, Friend, Near, Far, TooFar, Beside };
        Manager->ActiveUnit = Wizard;
        Manager->SelectUnit(Wizard);

        // Who it hits.
        const TArray<ABattleUnit*> Both = { Near, Far };
        TestTrue(TEXT("It hits the two enemies in the line"), Manager->GetUnitsHitAt(0, Right) == Both);
        TestTrue(TEXT("also when aimed past its end"), Manager->GetUnitsHitAt(0, FHexCoord(8, 3)) == Both);
        TestTrue(TEXT("It needs a direction"), Manager->GetUnitsHitAt(0, Start).IsEmpty());
        TestTrue(TEXT("Only those two can be hit from here"), Manager->GetSkillTargets(0) == Both);

        // Obstacles.
        Grid->SetLayout(10, 7, { { Blocked, EObstacleType::Low } });
        TestTrue(TEXT("A low obstacle does not protect"), Manager->GetUnitsHitAt(0, Right) == Both);
        Grid->SetLayout(10, 7, { { Blocked, EObstacleType::Tall } });
        TestTrue(TEXT("A tall one does"), Manager->GetUnitsHitAt(0, Right) == TArray<ABattleUnit*>{ Near });
        TestTrue(TEXT("The line stops in front of it"), Manager->GetShapeHexes(*Wizard, *Bolt, Right)
                 == TArray<FHexCoord>{ FHexCoord(2, 3), Right });
        Grid->SetLayout(10, 7, {});

        // Aiming.
        Manager->StartSkill(0);
        TestTrue(TEXT("It follows the mouse"), Manager->IsActorTickEnabled());
        TestEqual(TEXT("First it shows who can be hit"), Manager->AimHexes.Num(), 2);
        Manager->AimAt(&Right);
        TestEqual(TEXT("Then the 5 hexes of the line"), Manager->AimPreview.Num(), 5);
        TestTrue(TEXT("up to the last"), Manager->AimPreview.Contains(Last));
        FHexCoord To;
        FColor Color;
        TestFalse(TEXT("It has no arrow"), Grid->GetAimArrow(To, Color));
        Manager->StopChoosing();

        // Using it: 8 - 3 defense = 5 damage each.
        TestTrue(TEXT("It is used"), Manager->UseSkillAt(0, Right));
        TestEqual(TEXT("The near enemy takes 5"), Near->GetHealth(), 25);
        TestEqual(TEXT("So does the far one"), Far->GetHealth(), 25);
        TestEqual(TEXT("Not the one past the end"), TooFar->GetHealth(), 30);
        TestEqual(TEXT("nor the one beside the line"), Beside->GetHealth(), 30);
        TestEqual(TEXT("nor the friend in it"), Friend->GetHealth(), 30);
        TestFalse(TEXT("It has to cool down"), Wizard->CanUseSkill(0));
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
