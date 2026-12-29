#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattlePushSkillTest, "MyProject.Battle.PushSkill",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePushSkillTest::RunTest(const FString& Parameters)
{
    // Like Shockwave in Docs/Skills.md.
    USkill* Wave = NewObject<USkill>();
    Wave->bIsSpell = true;
    Wave->Power = 4;
    Wave->Range = 1;
    Wave->bAroundUser = true;
    Wave->Push = 1;
    Wave->Cooldown = 3;
    TestTrue(TEXT("The tooltip explains the area and the push"),
             Wave->GetTooltip().Text.StartsWith(TEXT("Damage 4, around the user\nPushes 1 hex away\nRange 1")));

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    TArray<ABattleUnit*> Units;
    for (int32 Index = 0; Index < 8; ++Index)
    {
        Units.Add(World->SpawnActor<ABattleUnit>());
    }
    if (TestTrue(TEXT("Everything was created"), Grid && Manager && !Units.Contains(nullptr)))
    {
        // The Wizard is surrounded. Behind one enemy the hex is free, behind
        // the others are an obstacle and another enemy. One is immune and one
        // almost defeated.
        ABattleUnit* Wizard = Units[0];
        ABattleUnit* Friend = Units[1];
        ABattleUnit* Free = Units[2];
        ABattleUnit* AtObstacle = Units[3];
        ABattleUnit* AtUnit = Units[4];
        ABattleUnit* Second = Units[5];
        ABattleUnit* Immune = Units[6];
        ABattleUnit* Dying = Units[7];
        const FHexCoord Start(3, 3);
        const FHexCoord FreeHex(4, 3);
        const FHexCoord Behind(5, 3);
        Grid->SetLayout(9, 7, { { FHexCoord(1, 3), EObstacleType::Low } });
        Wizard->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, Start);
        Friend->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(2, 4));
        Free->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FreeHex);
        AtObstacle->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(2, 3));
        AtUnit->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 4));
        Second->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 5));
        Immune->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 2));
        Dying->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 2));
        Immune->AddBonus({ EUnitStat::Immunity, 1, 0 });
        Dying->LoseHealth(Dying->GetHealth() - 1);
        Wizard->SetSkills({ Wave });
        Manager->Grid = Grid;
        Manager->Units.Append(Units);
        Manager->ActiveUnit = Wizard;
        Manager->SelectUnit(Wizard);

        // Aiming: the 6 hexes around the Wizard, without an arrow.
        Manager->StartSkill(0);
        TestTrue(TEXT("It waits for a click"), Manager->bChoosingSkill && Free->GetHealth() == 30);
        TestEqual(TEXT("It shows the hexes around the user"), Manager->AimHexes.Num(), 6);
        TestFalse(TEXT("It does not follow the mouse"), Manager->IsActorTickEnabled());
        TestTrue(TEXT("It is not used on the user's hex"), Manager->GetUnitsHitAt(0, Start).IsEmpty());
        TestTrue(TEXT("or further away"), Manager->GetUnitsHitAt(0, Behind).IsEmpty());
        TestEqual(TEXT("Any hex around the user hits all 5 enemies"),
                  Manager->GetUnitsHitAt(0, Friend->GetCoord()).Num(), 5);
        Manager->StopChoosing();

        // Using it: 4 - 3 defense = 1 damage.
        const int32 Steps = Free->GetStepsLeft();
        TestTrue(TEXT("It is used"), Manager->UseSkillAt(0, FreeHex));
        TestEqual(TEXT("It does damage"), Free->GetHealth(), 29);
        TestTrue(TEXT("The enemy is pushed straight away"), Free->GetCoord() == Behind);
        TestTrue(TEXT("also on screen"), Free->GetActorLocation().Equals(Grid->HexToWorld(Behind), 0.1));
        TestEqual(TEXT("It costs none of its steps"), Free->GetStepsLeft(), Steps);
        TestTrue(TEXT("An obstacle stops the push"), AtObstacle->GetCoord() == FHexCoord(2, 3));
        TestTrue(TEXT("So does a unit"), AtUnit->GetCoord() == FHexCoord(3, 4));
        TestTrue(TEXT("but both are hurt"), AtObstacle->GetHealth() == 29 && AtUnit->GetHealth() == 29);
        TestTrue(TEXT("Who is not next to the user is left alone"),
                 Second->GetHealth() == 30 && Second->GetCoord() == FHexCoord(3, 5));
        TestTrue(TEXT("An immune enemy is not pushed"), Immune->GetCoord() == FHexCoord(3, 2));
        TestTrue(TEXT("nor a defeated one"), !Dying->IsAlive() && Dying->GetCoord() == FHexCoord(4, 2));
        TestTrue(TEXT("nor the friend"), Friend->GetCoord() == FHexCoord(2, 4) && Friend->GetHealth() == 30);

        // Several hexes: it stops at the edge, which is 2 hexes further.
        Wave->Push = 5;
        Manager->PushTargets(*Wizard, *Wave, { Free }, { 1 });
        TestTrue(TEXT("The edge stops the push"), Free->GetCoord() == FHexCoord(7, 3));

        // Two in a line: the one behind makes room.
        Wave->Push = 1;
        Second->MoveTo(FreeHex, 0);
        Free->MoveTo(Behind, 0);
        Manager->PushTargets(*Wizard, *Wave, { Second, Free }, { 1, 1 });
        TestTrue(TEXT("Both are pushed"), Second->GetCoord() == Behind && Free->GetCoord() == FHexCoord(6, 3));
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
