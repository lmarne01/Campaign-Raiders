#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleJumpSkillTest, "MyProject.Battle.JumpSkill",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleJumpSkillTest::RunTest(const FString& Parameters)
{
    // Like Chain Lightning in Docs/Skills.md.
    USkill* Chain = NewObject<USkill>();
    Chain->bIsSpell = true;
    Chain->Element = EElement::Lightning;
    Chain->Power = 6;
    Chain->Range = 3;
    Chain->Jumps = 2;
    Chain->JumpRange = 2;
    Chain->Cooldown = 3;
    TestTrue(TEXT("The tooltip explains the jumps"),
             Chain->GetTooltip().Text.Contains(TEXT("Range 3\nJumps to 2 others within 2 hexes")));

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Wizard = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Friend = World->SpawnActor<ABattleUnit>();
    ABattleUnit* First = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Healthy = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Wounded = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Next = World->SpawnActor<ABattleUnit>();
    if (TestTrue(TEXT("Everything was created"),
                 Grid && Manager && Wizard && Friend && First && Healthy && Wounded && Next))
    {
        // The first enemy is 2 hexes from the Wizard. Next to it is another one,
        // and two are 2 hexes from it: one healthy and one wounded.
        const FHexCoord FirstHex(3, 3);
        const FHexCoord Empty(1, 1);
        Grid->SetLayout(9, 7, {});
        Wizard->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, FHexCoord(1, 3));
        Friend->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(2, 3));
        First->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FirstHex);
        Healthy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(5, 3));
        Wounded->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 5));
        Next->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 3));
        Wounded->LoseHealth(10);
        Wizard->SetSkills({ Chain });
        Manager->Grid = Grid;
        Manager->Units = { Wizard, Friend, First, Healthy, Wounded, Next };
        Manager->ActiveUnit = Wizard;
        Manager->SelectUnit(Wizard);

        // Who it hits.
        TestTrue(TEXT("The nearest, then the one with less health"),
                 Manager->GetUnitsHitAt(0, FirstHex) == TArray<ABattleUnit*>{ First, Next, Wounded });
        TestTrue(TEXT("The first one has to be in range"), Manager->GetUnitsHitAt(0, Healthy->GetCoord()).IsEmpty());
        Grid->SetLayout(9, 7, { { FHexCoord(3, 4), EObstacleType::Low } });
        TestTrue(TEXT("A low obstacle does not stop a jump"), Manager->GetUnitsHitAt(0, FirstHex).Contains(Wounded));
        Grid->SetLayout(9, 7, { { FHexCoord(3, 4), EObstacleType::Tall } });
        TestTrue(TEXT("A tall one does, so it takes the other"),
                 Manager->GetUnitsHitAt(0, FirstHex) == TArray<ABattleUnit*>{ First, Next, Healthy });
        Grid->SetLayout(9, 7, {});

        // Aiming.
        Manager->StartSkill(0);
        TestEqual(TEXT("At first it shows who can be chosen"), Manager->AimHexes.Num(), 2);
        Manager->AimAt(&FirstHex);
        TestTrue(TEXT("With the mouse on one, everyone it would hit"), Manager->AimPreview
                 == TArray<FHexCoord>{ FirstHex, Next->GetCoord(), Wounded->GetCoord() });
        FHexCoord To;
        FColor Color;
        TestTrue(TEXT("with an arrow to the first"), Grid->GetAimArrow(To, Color) && To == FirstHex);
        Manager->AimAt(&Empty);
        TestTrue(TEXT("Nobody is shown on an empty hex"), Manager->AimPreview.IsEmpty());
        Manager->StopChoosing();

        // Using it: 6 - 3 defense = 3 damage each.
        TestTrue(TEXT("It is used"), Manager->UseSkillAt(0, FirstHex));
        TestEqual(TEXT("The first takes 3"), First->GetHealth(), 27);
        TestEqual(TEXT("The next one too"), Next->GetHealth(), 27);
        TestEqual(TEXT("and the wounded one"), Wounded->GetHealth(), 17);
        TestEqual(TEXT("Not a third one"), Healthy->GetHealth(), 30);
        TestEqual(TEXT("nor the friend"), Friend->GetHealth(), 30);
        TestFalse(TEXT("It has to cool down"), Wizard->CanUseSkill(0));
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
