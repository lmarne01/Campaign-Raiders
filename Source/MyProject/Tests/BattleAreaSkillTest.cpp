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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleAreaSkillTest, "MyProject.Battle.AreaSkill",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleAreaSkillTest::RunTest(const FString& Parameters)
{
    // Fireball, as in Docs/Skills.md.
    USkill* Fireball = NewObject<USkill>();
    Fireball->AllowedClasses = { EUnitClass::Wizard };
    Fireball->bIsSpell = true;
    Fireball->Power = 8;
    Fireball->Range = 4;
    Fireball->Radius = 1;
    Fireball->Cooldown = 3;

    UWeapon* Staff = NewObject<UWeapon>();
    Staff->Attack = 7;

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Wizard = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Friend = World->SpawnActor<ABattleUnit>();
    ABattleUnit* First = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Second = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Apart = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Wizard && Friend && First && Second && Apart))
    {
        // Top row: Wizard (0,0), its friend (2,0), enemies (3,0) and (4,0).
        // Another enemy stands apart at (3,2).
        Grid->BuildGrid();
        Wizard->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, FHexCoord(0, 0), Staff);
        Friend->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(2, 0));
        First->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 0));
        Second->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 0));
        Apart->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 2));
        Manager->Grid = Grid;
        Manager->Units = { Wizard, Friend, First, Second, Apart };
        Manager->ActiveUnit = Wizard;
        Wizard->SetSkills({ Fireball });
        Manager->SelectUnit(Wizard);

        const TArray<FHexCoord> Hexes = Manager->GetSkillHexes(0);
        TestTrue(TEXT("An enemy's hex can be chosen"), Hexes.Contains(FHexCoord(3, 0)));
        TestTrue(TEXT("So can an empty hex next to enemies"), Hexes.Contains(FHexCoord(3, 1)));
        TestFalse(TEXT("Not a hex whose area has only allies"), Hexes.Contains(FHexCoord(1, 0)));
        TestFalse(TEXT("Not a hex out of range"), Hexes.Contains(FHexCoord(3, 2)));
        TestFalse(TEXT("Cannot be aimed out of range"), Manager->UseSkillAt(0, FHexCoord(3, 2)));

        const TArray<ABattleUnit*> Hit = Manager->GetUnitsHitAt(0, FHexCoord(3, 0));
        TestEqual(TEXT("Hits the 2 enemies around (3, 0)"), Hit.Num(), 2);
        TestFalse(TEXT("Not the ally next to them"), Hit.Contains(Friend));
        TestFalse(TEXT("Not the enemy further away"), Hit.Contains(Apart));

        // A spell ignores the weapon: Power 8, minus 3 defense = 5 damage.
        TestEqual(TEXT("A spell's attack is its Power, not the Staff's"), Wizard->GetSkillAttack(*Fireball), 8);
        TestTrue(TEXT("Casts it"), Manager->UseSkillAt(0, FHexCoord(3, 0)));
        TestEqual(TEXT("The first enemy takes 5"), First->GetHealth(), 25);
        TestEqual(TEXT("The second enemy takes 5"), Second->GetHealth(), 25);
        TestEqual(TEXT("The ally is not hurt"), Friend->GetHealth(), 30);
        TestEqual(TEXT("The enemy apart is not hurt"), Apart->GetHealth(), 30);
        TestTrue(TEXT("It used the action once"), Wizard->IsActionUsed());
        TestEqual(TEXT("The cooldown started once"), Wizard->GetSkills()[0].CooldownLeft, 4);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleAimArrowTest, "MyProject.Battle.AimArrow",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleAimArrowTest::RunTest(const FString& Parameters)
{
    USkill* Ball = NewObject<USkill>();
    Ball->Target = ESkillTarget::Enemy;
    Ball->Effect = ESkillEffect::Damage;
    Ball->Range = 3;
    Ball->Radius = 1;
    USkill* Bolt = NewObject<USkill>();
    Bolt->Target = ESkillTarget::Enemy;
    Bolt->Effect = ESkillEffect::Damage;
    Bolt->Range = 3;

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Hero = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Enemy = World->SpawnActor<ABattleUnit>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Hero && Enemy))
    {
        const FHexCoord Start(0, 0);
        const FHexCoord Good(3, 0);
        const FHexCoord Bad(0, 1); // nobody near it
        Grid->BuildGrid();
        Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, Start);
        Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, Good);
        Hero->SetSkills({ Ball, Bolt });
        Manager->Grid = Grid;
        Manager->Units = { Hero, Enemy };
        Manager->ActiveUnit = Hero;
        Manager->SelectUnit(Hero);

        FHexCoord To;
        FColor GoodColor;
        FColor BadColor;
        Manager->AimAt(&Good);
        TestFalse(TEXT("No arrow before a skill is chosen"), Grid->GetAimArrow(To, GoodColor));

        Manager->StartSkill(0);
        TestTrue(TEXT("The arrow follows the mouse"), Manager->IsActorTickEnabled());
        Manager->AimAt(&Good);
        TestTrue(TEXT("The arrow points at the hex"), Grid->GetAimArrow(To, GoodColor) && To == Good);
        Manager->AimAt(&Bad);
        TestTrue(TEXT("It follows to another hex"), Grid->GetAimArrow(To, BadColor) && To == Bad);
        TestFalse(TEXT("in another colour where the skill cannot be used"), GoodColor == BadColor);
        Manager->AimAt(&Start);
        TestFalse(TEXT("No arrow on the user's own hex"), Grid->GetAimArrow(To, BadColor));
        Manager->AimAt(&Good);
        Manager->AimAt(nullptr);
        TestFalse(TEXT("No arrow outside the grid"), Grid->GetAimArrow(To, BadColor));

        Manager->AimAt(&Good);
        Manager->StopChoosing();
        TestFalse(TEXT("The arrow goes away afterwards"), Grid->GetAimArrow(To, BadColor));
        TestFalse(TEXT("and stops following the mouse"), Manager->IsActorTickEnabled());

        Manager->StartSkill(1);
        Manager->AimAt(&Good);
        TestTrue(TEXT("A ranged skill on one unit has an arrow too"),
                 Manager->IsActorTickEnabled() && Grid->GetAimArrow(To, GoodColor) && To == Good);

        // The enemy is 3 hexes away: a bow has an arrow.
        UWeapon* Bow = NewObject<UWeapon>();
        Bow->Reach = 4;
        Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Ranger, Start, Bow);
        Hero->StartTurn();
        Manager->SelectUnit(Hero);
        Manager->StartAttack();
        TestFalse(TEXT("Choosing something else removes the old arrow"), Grid->GetAimArrow(To, GoodColor));
        Manager->AimAt(&Good);
        TestTrue(TEXT("A ranged attack has an arrow"),
                 Manager->IsActorTickEnabled() && Grid->GetAimArrow(To, GoodColor) && To == Good);

        // Next to the enemy, with nothing in the hands.
        Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(2, 0));
        Hero->StartTurn();
        Manager->StartAttack();
        TestTrue(TEXT("A close attack can be chosen"), Manager->bChoosingAttack);
        TestFalse(TEXT("but has no arrow"), Manager->IsActorTickEnabled());
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
