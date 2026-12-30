#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Components/WidgetComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleUnit.h"
#include "Battle/StatusChipsWidget.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleBuffTest, "MyProject.Battle.Buffs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleBuffTest::RunTest(const FString& Parameters)
{
    // Shield Wall, as in Docs/Skills.md.
    USkill* ShieldWall = NewObject<USkill>();
    ShieldWall->AllowedClasses = { EUnitClass::Paladin };
    ShieldWall->Target = ESkillTarget::Self;
    ShieldWall->Effect = ESkillEffect::Buff;
    ShieldWall->BuffStat = EUnitStat::Fortify;
    ShieldWall->BuffAmount = 50;
    ShieldWall->BuffTurns = 2;
    ShieldWall->Cooldown = 4;

    UWeapon* Greatsword = NewObject<UWeapon>();
    Greatsword->Attack = 8;

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    ABattleUnit* Paladin = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Warrior = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Paladin && Warrior))
    {
        Paladin->InitUnit(EBattleTeam::Ally, EUnitClass::Paladin, FHexCoord(0, 0));
        Warrior->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(1, 0), Greatsword);
        Paladin->SetSkills({ ShieldWall });

        // Turn 1: Shield Wall. Hits do half of their damage.
        Paladin->StartTurn();
        TestEqual(TEXT("Shield Wall gives 50%"), Paladin->UseSkill(0, *Paladin), 50);
        TestEqual(TEXT("The defense is unchanged"), Paladin->GetDefense(), 4);
        TestEqual(TEXT("The Greatsword does half of 8 - 4"), Warrior->AttackUnit(*Paladin), 2);
        TestEqual(TEXT("Halves are rounded down"), Paladin->GetHitDamage(9), 2);
        TestEqual(TEXT("At least 1"), Paladin->GetHitDamage(1), 1);

        // The chip below the Paladin.
        TArray<UWidgetComponent*> WidgetComponents;
        Paladin->GetComponents(WidgetComponents);
        const UStatusChipsWidget* Chips = nullptr;
        for (const UWidgetComponent* Component : WidgetComponents)
        {
            Chips = Chips ? Chips : Cast<UStatusChipsWidget>(Component->GetUserWidgetObject());
        }
        if (TestNotNull(TEXT("The Paladin has status chips"), Chips))
        {
            TestTrue(TEXT("One chip: FORTIFY (2)"), Chips->GetLabels() == TArray<FString>({ TEXT("FORTIFY (2)") }));
        }

        // Turn 2: still on, with 1 turn left. Shield Wall is cooling down.
        Paladin->StartTurn();
        TestEqual(TEXT("Still half on the next turn"), Paladin->GetHitDamage(8), 2);
        TestEqual(TEXT("1 turn left"), Paladin->GetBuffs()[0].TurnsLeft, 1);
        TestFalse(TEXT("Cooldown 4 blocks it"), Paladin->CanUseSkill(0));
        if (Chips)
        {
            TestTrue(TEXT("The chip counts down"), Chips->GetLabels() == TArray<FString>({ TEXT("FORTIFY (1)") }));
        }

        // Turn 3: it has ended.
        Paladin->StartTurn();
        TestEqual(TEXT("Ends at the start of the 2nd turn after"), Paladin->GetHitDamage(8), 4);
        TestTrue(TEXT("No buffs left"), Paladin->GetBuffs().IsEmpty());
        if (Chips)
        {
            TestTrue(TEXT("No chips left"), Chips->GetLabels().IsEmpty());
        }

        // Buffs stack.
        FUnitBuff Buff;
        Buff.Stat = EUnitStat::Defense;
        Buff.Amount = 3;
        Buff.TurnsLeft = 2;
        Paladin->AddBuff(Buff);
        Paladin->AddBuff(Buff);
        TestEqual(TEXT("Two +3 buffs give +6"), Paladin->GetDefense(), 10);

        // Fortify does not: only its turns add up.
        FUnitBuff Fortify;
        Fortify.Stat = EUnitStat::Fortify;
        Fortify.Amount = 50;
        Fortify.TurnsLeft = 2;
        Paladin->AddBuff(Fortify);
        Paladin->AddBuff(Fortify);
        TestEqual(TEXT("Twice is still half: (20 - 10) / 2"), Paladin->GetHitDamage(20), 5);
        TestEqual(TEXT("for 4 turns"), Paladin->GetBuffs().Last().TurnsLeft, 4);

        // Debuffs, and the lowest each stat can go.
        Buff.Amount = -20;
        Paladin->AddBuff(Buff);
        TestEqual(TEXT("Defense cannot go below 0"), Paladin->GetDefense(), 0);
        Buff.Stat = EUnitStat::Reach;
        Paladin->AddBuff(Buff);
        TestEqual(TEXT("Reach cannot go below 1"), Paladin->GetReach(), 1);
        Buff.Stat = EUnitStat::Attack;
        Warrior->AddBuff(Buff);
        TestEqual(TEXT("Attack cannot go below 0"), Warrior->GetAttack(), 0);

        // Attack and move buffs.
        Buff.Amount = 2;
        Buff.Stat = EUnitStat::Attack;
        ABattleUnit* Fresh = World->SpawnActor<ABattleUnit>();
        Fresh->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 0), Greatsword);
        Fresh->AddBuff(Buff);
        TestEqual(TEXT("Attack 8 + 2 = 10"), Fresh->GetAttack(), 10);
        Buff.Stat = EUnitStat::MoveRange;
        Fresh->AddBuff(Buff);
        Fresh->StartTurn();
        TestEqual(TEXT("Move 3 + 2 = 5 steps on its next turn"), Fresh->GetStepsLeft(), 5);
        TestEqual(TEXT("The move shown is 5 too"), Fresh->GetMoveRange(), 5);

        // Two buffs from one skill, like Lightning Barrier in Docs/Skills.md.
        USkill* Barrier = NewObject<USkill>();
        Barrier->Target = ESkillTarget::Self;
        Barrier->Effect = ESkillEffect::Buff;
        Barrier->BuffStat = EUnitStat::TempHealth;
        Barrier->BuffAmount = 8;
        Barrier->BuffTurns = 2;
        Barrier->ExtraBuffs = { { EUnitStat::Thorns, 2, 2 } };
        TestTrue(TEXT("The tooltip shows both"),
                 Barrier->GetTooltip().Text.StartsWith(TEXT("TEMP HP +8 for 2 turns\nTHORNS +2 for 2 turns\n")));
        ABattleUnit* Caster = World->SpawnActor<ABattleUnit>();
        Caster->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, FHexCoord(4, 0));
        Caster->SetSkills({ Barrier });
        Caster->StartTurn();
        Caster->UseSkill(0, *Caster);
        TestEqual(TEXT("It gives temporary health"), Caster->GetTempHealth(), 8);
        TestEqual(TEXT("and thorns"), Caster->GetBuffTotal(EUnitStat::Thorns), 2);
        const int32 AttackerHealth = Fresh->GetHealth();
        Fresh->AttackUnit(*Caster);
        TestEqual(TEXT("The thorns hurt a melee attacker"), Fresh->GetHealth(), AttackerHealth - 2);
        Caster->StartTurn();
        TestEqual(TEXT("They last through the next turn"), Caster->GetBuffTotal(EUnitStat::Thorns), 2);
        Caster->StartTurn();
        TestTrue(TEXT("and are both gone after it"), Caster->GetBuffs().IsEmpty());
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
