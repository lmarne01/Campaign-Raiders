#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleUnit.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleWeaponSkillTest, "MyProject.Battle.WeaponSkills",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleWeaponSkillTest::RunTest(const FString& Parameters)
{
    // Firebolt and the Staff, as in Docs/Skills.md and Docs/Items.md.
    USkill* Firebolt = NewObject<USkill>();
    Firebolt->AllowedClasses = { EUnitClass::Wizard };
    Firebolt->bIsSpell = true;
    Firebolt->Power = 7;
    Firebolt->Range = 3;

    USkill* Fireball = NewObject<USkill>();
    Fireball->AllowedClasses = { EUnitClass::Wizard };

    UWeapon* Staff = NewObject<UWeapon>();
    Staff->Attack = 5;
    Staff->Reach = 1;
    Staff->Skills = { Firebolt };

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    ABattleUnit* Wizard = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Warrior = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Enemy = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Wizard && Warrior && Enemy))
    {
        Wizard->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, FHexCoord(0, 0), Staff);
        Warrior->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(1, 0), Staff);
        Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(2, 0));

        // The Staff's Firebolt comes first, then the lineup's Fireball.
        // Firebolt listed again in the lineup is not given twice.
        TestEqual(TEXT("Nothing is left out"), Wizard->SetSkills({ Fireball, Firebolt }), 0);
        TestEqual(TEXT("The Wizard has 2 skills"), Wizard->GetSkills().Num(), 2);
        TestTrue(TEXT("The weapon's skill is first"), Wizard->GetSkills()[0].Skill == Firebolt);
        TestTrue(TEXT("The lineup's skill is next"), Wizard->GetSkills()[1].Skill == Fireball);

        // A Warrior holding the Staff cannot use a Wizard spell.
        TestEqual(TEXT("A Warrior does not get Firebolt"), Warrior->SetSkills({}), 1);
        TestTrue(TEXT("and has no skills"), Warrior->GetSkills().IsEmpty());

        // The Staff's own attack is weak. Firebolt is 7, minus 3 defense = 4.
        TestEqual(TEXT("The Staff attacks for 5"), Wizard->GetAttack(), 5);
        TestEqual(TEXT("Firebolt's attack is its Power"), Wizard->GetSkillAttack(*Firebolt), 7);
        Wizard->StartTurn();
        TestEqual(TEXT("Firebolt does 4 to a Warrior"), Wizard->UseSkill(0, *Enemy), 4);
        TestEqual(TEXT("The enemy has 26 health left"), Enemy->GetHealth(), 26);

        // No cooldown: it is ready again next turn.
        Wizard->StartTurn();
        TestTrue(TEXT("Firebolt can be used every turn"), Wizard->CanUseSkill(0));
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
