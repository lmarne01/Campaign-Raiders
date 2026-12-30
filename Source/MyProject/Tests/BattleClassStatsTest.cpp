#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Battle/BattleUnit.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleClassStatsTest, "MyProject.Battle.ClassStats",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleClassStatsTest::RunTest(const FString& Parameters)
{
    // Health, defense, move, initiative. Must match Docs/Characters.md.
    struct FExpected { EUnitClass Class; int32 Health, Defense, Move, Initiative; };
    const FExpected Classes[] = {
        { EUnitClass::Warrior, 30, 3, 3, 10 },
        { EUnitClass::Wizard,  20, 1, 3,  8 },
        { EUnitClass::Ranger,  24, 2, 3, 12 },
        { EUnitClass::Paladin, 34, 4, 3,  9 },
        { EUnitClass::GoblinWarrior,    14, 2, 3,  7 },
        { EUnitClass::GoblinAxeThrower, 12, 1, 3, 11 },
        { EUnitClass::VoodooGoblin,     10, 0, 3,  6 },
        { EUnitClass::GoblinKing,       70, 3, 3,  5 },
        { EUnitClass::Cleric,   1, 0, 3,  0 },  // not designed yet: only the move is set
    };

    for (const FExpected& Expected : Classes)
    {
        ABattleUnit* Unit = NewObject<ABattleUnit>();
        Unit->InitUnit(EBattleTeam::Ally, Expected.Class, FHexCoord(0, 0));
        const FUnitStats& Stats = Unit->GetStats();
        const FString Name = UEnum::GetValueAsString(Expected.Class);
        TestEqual(Name + TEXT(" health"), Stats.MaxHealth, Expected.Health);
        TestEqual(Name + TEXT(" defense"), Stats.Defense, Expected.Defense);
        TestEqual(Name + TEXT(" move"), Stats.MoveRange, Expected.Move);
        TestEqual(Name + TEXT(" initiative"), Stats.Initiative, Expected.Initiative);
    }
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
