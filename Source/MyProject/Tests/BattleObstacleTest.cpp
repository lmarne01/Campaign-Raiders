#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Battle/ObstacleTooltipWidget.h"
#include "Grid/HexGridActor.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleObstacleTest, "MyProject.Battle.Obstacles",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleObstacleTest::RunTest(const FString& Parameters)
{
    UWeapon* Bow = NewObject<UWeapon>();
    Bow->Attack = 6;
    Bow->Reach = 4;

    USkill* Bolt = NewObject<USkill>();
    Bolt->Target = ESkillTarget::Enemy;
    Bolt->Effect = ESkillEffect::Damage;
    Bolt->Range = 4;
    USkill* Ball = NewObject<USkill>();
    Ball->Target = ESkillTarget::Enemy;
    Ball->Effect = ESkillEffect::Damage;
    Ball->Range = 4;
    Ball->Radius = 1;
    USkill* Mend = NewObject<USkill>();
    Mend->Target = ESkillTarget::Ally;
    Mend->Effect = ESkillEffect::Heal;
    Mend->Range = 4;

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Hero = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Friend = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Enemy = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Hero && Friend && Enemy))
    {
        // All on the middle row of an 8 x 5 grid, with an obstacle in between.
        const FHexCoord Left = AHexGridActor::ColRowToHex(0, 2);
        const FHexCoord Middle = AHexGridActor::ColRowToHex(2, 2);
        const FHexCoord Right = AHexGridActor::ColRowToHex(4, 2);

        // Shots along a row.
        Grid->SetLayout(8, 5, { { Middle, EObstacleType::Low } });
        TestTrue(TEXT("Shots go over a low obstacle"), Grid->HasClearShot(Left, Right));
        TestTrue(TEXT("but nobody can stand on it"), Grid->IsBlocked(Middle));
        Grid->SetLayout(8, 5, { { Middle, EObstacleType::Tall } });
        TestFalse(TEXT("A tall one stops them"), Grid->HasClearShot(Left, Right));
        TestFalse(TEXT("from both sides"), Grid->HasClearShot(Right, Left));
        TestTrue(TEXT("The obstacle's own hex can be hit"), Grid->HasClearShot(Left, Middle));
        TestTrue(TEXT("Next to it nothing is in the way"),
                 Grid->HasClearShot(AHexGridActor::ColRowToHex(1, 2), Middle));

        // From (0, 1) to (1, 2) a shot runs along the edge between (1, 1) and (0, 2).
        const FHexCoord Start(0, 1);
        const FHexCoord End(1, 2);
        Grid->SetLayout(8, 5, { { FHexCoord(1, 1), EObstacleType::Tall } });
        TestTrue(TEXT("Along an edge with one free side"), Grid->HasClearShot(Start, End) && Grid->HasClearShot(End, Start));
        Grid->SetLayout(8, 5, { { FHexCoord(0, 2), EObstacleType::Tall } });
        TestTrue(TEXT("or the other"), Grid->HasClearShot(Start, End) && Grid->HasClearShot(End, Start));
        Grid->SetLayout(8, 5, { { FHexCoord(1, 1), EObstacleType::Tall }, { FHexCoord(0, 2), EObstacleType::Tall } });
        TestFalse(TEXT("Both sides stop it"), Grid->HasClearShot(Start, End) || Grid->HasClearShot(End, Start));

        // The player's attacks and skills.
        Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, Left, Bow);
        Hero->SetSkills({ Bolt, Ball, Mend });
        Friend->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, AHexGridActor::ColRowToHex(3, 2));
        Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, Right, Bow);
        Hero->StartTurn();
        Manager->Grid = Grid;
        Manager->Units = { Hero, Friend, Enemy };
        Manager->ActiveUnit = Hero;
        Manager->SelectUnit(Hero);

        Grid->SetLayout(8, 5, { { Middle, EObstacleType::Low } });
        TestEqual(TEXT("Low: can attack"), Manager->GetAttackTargets().Num(), 1);
        TestEqual(TEXT("Low: can use a skill"), Manager->GetSkillTargets(0).Num(), 1);

        Grid->SetLayout(8, 5, { { Middle, EObstacleType::Tall } });
        TestEqual(TEXT("Tall: cannot attack"), Manager->GetAttackTargets().Num(), 0);
        TestFalse(TEXT("Tall: the attack does nothing"), Manager->AttackWithSelectedUnit(Enemy));
        TestEqual(TEXT("Tall: cannot use a skill"), Manager->GetSkillHexes(0).Num(), 0);
        TestTrue(TEXT("Allies can still be healed"), Manager->GetSkillTargets(2).Contains(Friend));

        // An area skill cannot be aimed at a hex behind the tall obstacle, but
        // its explosion on a hex in the open still reaches the enemy.
        const TArray<FHexCoord> Hexes = Manager->GetSkillHexes(1);
        TestFalse(TEXT("The enemy's hex is behind it"), Hexes.Contains(Right));
        TestFalse(TEXT("The skill does nothing there"), Manager->UseSkillAt(1, Right));
        for (const FHexCoord& Hex : Hexes)
        {
            TestTrue(TEXT("Every hex that can be chosen is in the open"), Grid->HasClearShot(Left, Hex));
        }
        const FHexCoord Beside = AHexGridActor::ColRowToHex(3, 1);
        TestTrue(TEXT("A hex beside the enemy can be chosen"),
                 Hexes.Contains(Beside) && Manager->GetUnitsHitAt(1, Beside).Contains(Enemy));

        // A monster behind the obstacle walks until it can shoot.
        Manager->Units = { Hero, Enemy };
        const int32 Health = Hero->GetHealth();
        Enemy->StartTurn();
        Manager->TakeMonsterTurn(*Enemy);
        TestFalse(TEXT("The monster leaves its hex"), Enemy->GetCoord() == Right);
        TestTrue(TEXT("for one with a clear shot"), Grid->HasClearShot(Enemy->GetCoord(), Left));
        TestTrue(TEXT("and shoots"), Hero->GetHealth() < Health);

        // The nearest ally is behind the obstacle, the other one is in the open.
        Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, Right, Bow);
        Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, AHexGridActor::ColRowToHex(1, 2), Bow);
        Friend->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, AHexGridActor::ColRowToHex(7, 0));
        Manager->Units = { Hero, Friend, Enemy };
        Enemy->StartTurn();
        Manager->TakeMonsterTurn(*Enemy);
        TestTrue(TEXT("The monster stays"), Enemy->GetCoord() == Right);
        TestTrue(TEXT("and shoots the one it can hit"),
                 Friend->GetHealth() < Friend->GetStats().MaxHealth && Hero->GetHealth() == Hero->GetStats().MaxHealth);
    }

    // The tooltip, and finding the obstacle under the mouse by its hex.
    UObstacleTooltipWidget* Tooltip = CreateWidget<UObstacleTooltipWidget>(World);
    if (TestTrue(TEXT("The tooltip was created"), Grid && Tooltip))
    {
        const FHexCoord Tree(1, 1);
        const FHexCoord Rock(3, 1);
        Grid->SetLayout(8, 5, { { Tree, EObstacleType::Tall }, { Rock, EObstacleType::Low } });

        EObstacleType Type = EObstacleType::Low;
        FHexCoord Found;
        const FVector Above(0.0, 0.0, 500.0);
        TestTrue(TEXT("A line down onto the tree finds it"),
                 Grid->FindObstacleOnLine(Grid->HexToWorld(Tree) + Above, FVector::DownVector, Found) && Found == Tree);
        TestTrue(TEXT("It is tall"), Grid->GetObstacle(Found, Type) && Type == EObstacleType::Tall);
        TestTrue(TEXT("The rock is low"), Grid->GetObstacle(Rock, Type) && Type == EObstacleType::Low);
        TestFalse(TEXT("A free hex has none"),
                  Grid->FindObstacleOnLine(Grid->HexToWorld(FHexCoord(2, 1)) + Above, FVector::DownVector, Found));

        Tooltip->TakeWidget(); // builds what is in it
        TestEqual(TEXT("Hidden at first"), Tooltip->GetShownText(), FString());
        Tooltip->SetAttributes(GetObstacleAttributes(EObstacleType::Tall));
        TestTrue(TEXT("Says that it is tall"), Tooltip->GetShownText().StartsWith(TEXT("Tall")));
        Tooltip->SetAttributes({ TEXT("One"), TEXT("Two") });
        TestEqual(TEXT("One line for each attribute"), Tooltip->GetShownText(), FString(TEXT("One\nTwo")));
        Tooltip->SetAttributes({});
        TestEqual(TEXT("Hidden again"), Tooltip->GetShownText(), FString());
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
