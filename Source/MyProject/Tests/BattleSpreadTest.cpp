#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Items/Attunement.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSpreadTest, "MyProject.Battle.Spread",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSpreadTest::RunTest(const FString& Parameters)
{
    // Like the Lightning Greatsword in Docs/Items.md.
    UWeapon* Sword = NewObject<UWeapon>();
    Sword->Attack = 8;
    Sword->Element = EElement::Lightning;
    Sword->AttunementBuffs = { { { EUnitStat::Spread, 1, 0 }, EElement::Lightning } };
    TestEqual(TEXT("The tooltip says that it counts equipment"), Sword->GetEffectText(),
              FString(TEXT("Attack 8, SPREAD +1 per Lightning equipment")));
    UAttunement* Necklace = NewObject<UAttunement>();
    Necklace->Element = EElement::Lightning;
    Necklace->AttunementBuffs = { { { EUnitStat::LightningDamage, 1, 0 }, EElement::Lightning } };
    UAttunement* Ring = NewObject<UAttunement>();
    Ring->Element = EElement::Lightning;
    UAttunement* Cloak = NewObject<UAttunement>();

    USkill* Blow = NewObject<USkill>();
    Blow->Range = 1;
    USkill* Spell = NewObject<USkill>();
    Spell->bIsSpell = true;
    Spell->Power = 5;
    Spell->Range = 1;

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    TArray<ABattleUnit*> Units;
    for (int32 Index = 0; Index < 6; ++Index)
    {
        Units.Add(World->SpawnActor<ABattleUnit>());
    }
    if (TestTrue(TEXT("Everything was created"), Grid && Manager && !Units.Contains(nullptr)))
    {
        ABattleUnit* Hero = Units[0];
        ABattleUnit* Friend = Units[1];  // next to the target too
        ABattleUnit* Target = Units[2];
        ABattleUnit* Near = Units[3];
        ABattleUnit* AlsoNear = Units[4];
        ABattleUnit* Far = Units[5];     // next to Near, but not to the target
        Grid->SetLayout(9, 7, {});
        Manager->Grid = Grid;
        Manager->Units.Append(Units);

        // Everybody in place and healthy, and the hero with this equipment.
        auto Reset = [&](const TArray<TObjectPtr<UAttunement>>& Worn)
        {
            Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(3, 3), Sword);
            Friend->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(4, 2));
            Target->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 3));
            Near->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(5, 3));
            AlsoNear->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 4));
            Far->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(6, 3));
            Hero->SetAttunements(Worn);
            Hero->SetSkills({ Blow, Spell });
            Hero->AddItemBuffs();
            Manager->BattleResult = EBattleResult::Ongoing;
            Manager->ActiveUnit = Hero;
            Manager->SelectUnit(Hero);
        };
        auto GetLost = [](const ABattleUnit* Unit) { return Unit->GetStats().MaxHealth - Unit->GetHealth(); };

        // The count.
        Reset({});
        TestEqual(TEXT("The sword counts itself"), Hero->GetBuffTotal(EUnitStat::Spread), 1);
        Reset({ Necklace, Cloak, Ring });
        TestEqual(TEXT("and the attunements of its element"), Hero->GetBuffTotal(EUnitStat::Spread), 3);
        TestEqual(TEXT("An attunement does not count the weapon"), Hero->GetBuffTotal(EUnitStat::LightningDamage), 2);

        // An attack: 8 and 2 Lightning damage, minus 3 defense, and then 3 around the target.
        TestTrue(TEXT("The hero attacks"), Manager->AttackWithSelectedUnit(Target));
        TestEqual(TEXT("The target takes the normal damage"), GetLost(Target), 7);
        TestEqual(TEXT("An enemy next to it loses the spread, whatever its defense"), GetLost(Near), 3);
        TestEqual(TEXT("and so does another"), GetLost(AlsoNear), 3);
        TestEqual(TEXT("It does not spread on"), GetLost(Far), 0);
        TestEqual(TEXT("An ally is not hurt"), GetLost(Friend), 0);
        TestEqual(TEXT("nor is the attacker"), GetLost(Hero), 0);

        // A hit that does nothing does not spread.
        Reset({});
        Target->AddBonus({ EUnitStat::Immunity, 1, 0 });
        Manager->AttackWithSelectedUnit(Target);
        TestEqual(TEXT("Nothing spreads from an immune target"), GetLost(Near), 0);

        // It can defeat, and a defeated target still spreads.
        Reset({});
        Target->LoseHealth(Target->GetHealth() - 1);
        Near->LoseHealth(Near->GetHealth() - 1);
        Manager->AttackWithSelectedUnit(Target);
        TestFalse(TEXT("The target is defeated"), Target->IsAlive());
        TestFalse(TEXT("and the spread defeats the one next to it"), Near->IsAlive());

        // Skills.
        Reset({});
        TestTrue(TEXT("The hero uses a skill with the weapon"), Manager->UseSkillWithSelectedUnit(0, Target));
        TestEqual(TEXT("It spreads too"), GetLost(Near), 1);
        Reset({});
        TestTrue(TEXT("The hero casts a spell"), Manager->UseSkillWithSelectedUnit(1, Target));
        TestTrue(TEXT("It hurts the target"), GetLost(Target) > 0);
        TestEqual(TEXT("but a spell does not spread"), GetLost(Near), 0);

        // The same for an enemy with such a weapon.
        Reset({});
        Target->AddBonus({ EUnitStat::Spread, 2, 0 });
        Manager->HitAlly(*Target, INDEX_NONE, *Hero);
        TestEqual(TEXT("An enemy's hit spreads to the player's units"), GetLost(Friend), 2);
        TestEqual(TEXT("and not to its own team"), GetLost(Near), 0);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
