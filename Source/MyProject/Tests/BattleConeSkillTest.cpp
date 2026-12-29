#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleConeSkillTest, "MyProject.Battle.ConeSkill",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleConeSkillTest::RunTest(const FString& Parameters)
{
    // Like Frost Cone in Docs/Skills.md: 2 rows, 6 Ice damage.
    USkill* Cone = NewObject<USkill>();
    Cone->bIsSpell = true;
    Cone->Element = EElement::Ice;
    Cone->Power = 6;
    Cone->Range = 2;
    Cone->bCone = true;
    Cone->Cooldown = 4;
    TestTrue(TEXT("The tooltip says that it is a cone"),
             Cone->GetTooltip().Text.StartsWith(TEXT("Ice damage 6, in a cone\nLength 2")));

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Wizard = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Friend = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Near = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Far = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Behind = World->SpawnActor<ABattleUnit>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Wizard && Friend && Near && Far && Behind))
    {
        // The Wizard is in the middle. To its right are a friend and an enemy
        // next to it, and an enemy 2 hexes away. Another enemy is on its left.
        const FHexCoord Start(3, 3);
        const FHexCoord Middle(4, 3);
        const FHexCoord FarHex(5, 3);
        const FHexCoord Right(6, 3);
        Grid->SetLayout(9, 7, {});
        Wizard->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, Start);
        Friend->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(3, 4));
        Near->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 2));
        Far->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FarHex);
        Behind->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(2, 3));
        Wizard->SetSkills({ Cone });
        Manager->Grid = Grid;
        Manager->Units = { Wizard, Friend, Near, Far, Behind };
        Manager->ActiveUnit = Wizard;
        Manager->SelectUnit(Wizard);

        // Who it hits.
        TestTrue(TEXT("It hits both enemies on the right"),
                 Manager->GetUnitsHitAt(0, Right) == TArray<ABattleUnit*>{ Near, Far });
        TestTrue(TEXT("and only the other one on the left"),
                 Manager->GetUnitsHitAt(0, FHexCoord(1, 3)) == TArray<ABattleUnit*>{ Behind });
        TestTrue(TEXT("It needs a direction"), Manager->GetUnitsHitAt(0, Start).IsEmpty());
        TestTrue(TEXT("It can be aimed at any distance"), Manager->GetSkillHexes(0).Contains(Right));

        // Obstacles.
        Grid->SetLayout(9, 7, { { Middle, EObstacleType::Low } });
        TestTrue(TEXT("A low obstacle does not protect"), Manager->GetUnitsHitAt(0, Right).Contains(Far));
        Grid->SetLayout(9, 7, { { Middle, EObstacleType::Tall } });
        TestTrue(TEXT("A tall one does"), Manager->GetUnitsHitAt(0, Right) == TArray<ABattleUnit*>{ Near });
        TestFalse(TEXT("The cone does not show the hex behind it"),
                  Manager->GetConeHexes(*Wizard, *Cone, Right).Contains(FarHex));
        Grid->SetLayout(9, 7, {});

        // Aiming.
        Manager->StartSkill(0);
        TestTrue(TEXT("It follows the mouse"), Manager->IsActorTickEnabled());
        TestEqual(TEXT("First it shows who can be hit"), Manager->AimHexes.Num(), 3);
        Manager->AimAt(&Right);
        TestEqual(TEXT("Then the cone: 3 hexes and 5 behind them"), Manager->ConePreview.Num(), 8);
        TestTrue(TEXT("on the right"), Manager->ConePreview.Contains(FarHex));
        const FHexCoord Left(0, 3);
        Manager->AimAt(&Left);
        TestFalse(TEXT("It turns with the mouse"), Manager->ConePreview.Contains(FarHex));
        FHexCoord To;
        FColor Color;
        TestFalse(TEXT("It has no arrow"), Grid->GetAimArrow(To, Color));
        Manager->AimAt(nullptr);
        TestTrue(TEXT("It is gone when the mouse leaves the grid"), Manager->ConePreview.IsEmpty());
        Manager->StopChoosing();

        // Using it: 6 - 3 defense = 3 damage.
        TestTrue(TEXT("It is used"), Manager->UseSkillAt(0, Right));
        TestEqual(TEXT("The near enemy takes 3"), Near->GetHealth(), 27);
        TestEqual(TEXT("So does the far one"), Far->GetHealth(), 27);
        TestEqual(TEXT("Not the one on the other side"), Behind->GetHealth(), 30);
        TestEqual(TEXT("nor the friend in the cone"), Friend->GetHealth(), 30);
        TestFalse(TEXT("It has to cool down"), Wizard->CanUseSkill(0));
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
