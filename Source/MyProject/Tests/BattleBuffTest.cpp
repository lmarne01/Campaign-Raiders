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
    ShieldWall->BuffStat = EUnitStat::Defense;
    ShieldWall->BuffAmount = 3;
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

        // Turn 1: Shield Wall. Defense 4 + 3 = 7.
        Paladin->StartTurn();
        TestEqual(TEXT("Shield Wall gives +3"), Paladin->UseSkill(0, *Paladin), 3);
        TestEqual(TEXT("Defense is 7"), Paladin->GetDefense(), 7);
        TestEqual(TEXT("The class's own defense is unchanged"), Paladin->GetStats().Defense, 4);
        TestEqual(TEXT("The Greatsword now does 8 - 7 = 1"), Warrior->AttackUnit(*Paladin), 1);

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
            TestTrue(TEXT("One chip: DEF +3 (2)"), Chips->GetLabels() == TArray<FString>({ TEXT("DEF +3 (2)") }));
        }

        // Turn 2: still on, with 1 turn left. Shield Wall is cooling down.
        Paladin->StartTurn();
        TestEqual(TEXT("Still defense 7 on the next turn"), Paladin->GetDefense(), 7);
        TestEqual(TEXT("1 turn left"), Paladin->GetBuffs()[0].TurnsLeft, 1);
        TestFalse(TEXT("Cooldown 4 blocks it"), Paladin->CanUseSkill(0));
        if (Chips)
        {
            TestTrue(TEXT("The chip counts down"), Chips->GetLabels() == TArray<FString>({ TEXT("DEF +3 (1)") }));
        }

        // Turn 3: it has ended.
        Paladin->StartTurn();
        TestEqual(TEXT("Ends at the start of the 2nd turn after"), Paladin->GetDefense(), 4);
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
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
