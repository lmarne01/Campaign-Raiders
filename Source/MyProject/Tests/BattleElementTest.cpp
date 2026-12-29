#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleUnit.h"
#include "Items/Attunement.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleElementTest, "MyProject.Battle.Elements",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleElementTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    // A sword with 8 attack and 2 Fire damage, and one without an element.
    UWeapon* FireSword = NewObject<UWeapon>(World);
    FireSword->Attack = 8;
    FireSword->Element = EElement::Fire;
    FireSword->ElementalDamage = 2;
    UWeapon* Sword = NewObject<UWeapon>(World);
    Sword->Attack = 8;
    Sword->ElementalDamage = 5; // does not count without an element

    // An attunement with +2 Fire damage.
    UAttunement* Wand = NewObject<UAttunement>(World);
    Wand->Buffs = { { EUnitStat::FireDamage, 2, 0 } };

    auto MakeSkill = [World](EElement Element, bool bSpell)
    {
        USkill* Skill = NewObject<USkill>(World);
        Skill->Element = Element;
        Skill->bIsSpell = bSpell;
        Skill->Power = 7;
        return Skill;
    };
    const USkill* FireSpell = MakeSkill(EElement::Fire, true);
    const USkill* IceSpell = MakeSkill(EElement::Ice, true);
    const USkill* Blow = MakeSkill(EElement::None, false);
    const USkill* FireBlow = MakeSkill(EElement::Fire, false);

    ABattleUnit* Burner = World->SpawnActor<ABattleUnit>(); // the Fire sword
    ABattleUnit* Plain = World->SpawnActor<ABattleUnit>();  // the other sword
    ABattleUnit* Enemy = World->SpawnActor<ABattleUnit>();
    if (TestTrue(TEXT("Everything was created"), Burner && Plain && Enemy))
    {
        Burner->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0), FireSword);
        Plain->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(1, 0), Sword);
        Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(0, 1));

        // Without the wand.
        TestEqual(TEXT("The Fire is added to a hit"), Burner->GetWeaponHitAttack(), 10);
        TestEqual(TEXT("but not without an element"), Plain->GetWeaponHitAttack(), 8);
        TestEqual(TEXT("A weapon skill gets it after its 150%"), Burner->GetSkillAttack(*Blow), 14);
        TestEqual(TEXT("A spell does not use the weapon"), Burner->GetSkillAttack(*IceSpell), 7);
        Burner->StartTurn();
        const int32 Defense = Enemy->GetDefense();
        TestEqual(TEXT("The defense counts once"), Burner->AttackUnit(*Enemy), 10 - Defense);

        // With the wand: only for what already does Fire damage.
        TestEqual(TEXT("Both wear the wand"), Burner->SetAttunements({ Wand }) + Plain->SetAttunements({ Wand }), 0);
        Burner->AddItemBuffs();
        Plain->AddItemBuffs();
        TestEqual(TEXT("A Fire weapon does more"), Burner->GetWeaponHitAttack(), 12);
        TestEqual(TEXT("Another weapon does not"), Plain->GetWeaponHitAttack(), 8);
        TestEqual(TEXT("A Fire spell does more"), Plain->GetSkillAttack(*FireSpell), 9);
        TestEqual(TEXT("An Ice spell does not"), Plain->GetSkillAttack(*IceSpell), 7);
        TestEqual(TEXT("A Fire skill does, with any weapon"), Plain->GetSkillAttack(*FireBlow), 14);
        TestEqual(TEXT("A Fire skill with a Fire weapon gets it once"), Burner->GetSkillAttack(*FireBlow), 16);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
