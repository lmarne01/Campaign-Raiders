#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Items/Attunement.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSynergyTest, "MyProject.Battle.Synergies",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSynergyTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Unit = World->SpawnActor<ABattleUnit>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Unit))
    {
        auto MakeSkill = [Manager](ESkillEffect Effect, bool bSpell, EElement Element = EElement::None)
        {
            USkill* Result = NewObject<USkill>(Manager);
            Result->Effect = Effect;
            Result->bIsSpell = bSpell;
            Result->Element = Element;
            return Result;
        };
        USkill* FireSpell = MakeSkill(ESkillEffect::Damage, true, EElement::Fire);
        USkill* IceSpell = MakeSkill(ESkillEffect::Damage, true, EElement::Ice);
        USkill* LightningSpell = MakeSkill(ESkillEffect::Damage, true, EElement::Lightning);
        USkill* Blow = MakeSkill(ESkillEffect::Damage, false);
        USkill* HealSpell = MakeSkill(ESkillEffect::Heal, true);
        USkill* Shout = MakeSkill(ESkillEffect::Buff, false);

        // Which skills count.
        Unit->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, FHexCoord(0, 0), nullptr);
        Unit->SetSkills({ FireSpell, IceSpell, LightningSpell, Blow, HealSpell, Shout });
        TestEqual(TEXT("Every skill"), Unit->CountSkills(ESkillGroup::Any), 6);
        TestEqual(TEXT("Spells"), Unit->CountSkills(ESkillGroup::Spell), 4);
        TestEqual(TEXT("Fire"), Unit->CountSkills(ESkillGroup::Fire), 1);
        TestEqual(TEXT("Ice"), Unit->CountSkills(ESkillGroup::Ice), 1);
        TestEqual(TEXT("Lightning"), Unit->CountSkills(ESkillGroup::Lightning), 1);
        TestEqual(TEXT("Damage"), Unit->CountSkills(ESkillGroup::Damage), 4);
        TestEqual(TEXT("Heal"), Unit->CountSkills(ESkillGroup::Heal), 1);
        TestEqual(TEXT("Buff"), Unit->CountSkills(ESkillGroup::Buff), 1);

        // What it says.
        auto MakeAttunement = [Manager](const FSkillBonus& Bonus)
        {
            UAttunement* Result = NewObject<UAttunement>(Manager);
            Result->SkillBuffs = { Bonus };
            return Result;
        };
        UAttunement* PerSpell = MakeAttunement({ { EUnitStat::Defense, 2, 0 }, ESkillGroup::Spell, 3 });
        UAttunement* PerFire = MakeAttunement({ { EUnitStat::Attack, 1, 2 }, ESkillGroup::Fire, 0 });
        TestEqual(TEXT("The tooltip shows the most it can give"), PerSpell->GetEffectText(),
                  FString(TEXT("DEF +2 per spell (max +6)")));
        TestEqual(TEXT("or how long it lasts"), PerFire->GetEffectText(),
                  FString(TEXT("ATK +1 per Fire skill for 2 turns")));

        // Attunements that count attunements, like the Lightning Necklace.
        UAttunement* Necklace = NewObject<UAttunement>(Manager);
        Necklace->Element = EElement::Lightning;
        Necklace->AttunementBuffs = { { { EUnitStat::LightningDamage, 1, 0 }, EElement::Lightning } };
        TestEqual(TEXT("It says what it counts"), Necklace->GetEffectText(),
                  FString(TEXT("LIGHTNING +1 per Lightning attunement")));
        UAttunement* Wand = NewObject<UAttunement>(Manager);
        Wand->Element = EElement::Lightning;
        UAttunement* Cloak = NewObject<UAttunement>(Manager);
        auto GetLightning = [World](const TArray<TObjectPtr<UAttunement>>& Worn)
        {
            ABattleUnit* Wearer = World->SpawnActor<ABattleUnit>();
            Wearer->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, FHexCoord(0, 0), nullptr);
            Wearer->SetAttunements(Worn);
            Wearer->AddItemBuffs();
            return Wearer->GetBuffTotal(EUnitStat::LightningDamage);
        };
        TestEqual(TEXT("It counts itself"), GetLightning({ Necklace }), 1);
        TestEqual(TEXT("and others of its element"), GetLightning({ Wand, Necklace }), 2);
        TestEqual(TEXT("but not the rest"), GetLightning({ Necklace, Cloak, Wand }), 2);
        Necklace->AttunementBuffs[0].Element = EElement::None;
        TestEqual(TEXT("unless it counts all of them"), GetLightning({ Necklace, Cloak, Wand }), 3);

        // The skills come from the attunements too, and are given before the buffs.
        PerSpell->Skills = { FireSpell };
        UAttunement* Book = NewObject<UAttunement>(Manager);
        Book->Skills = { IceSpell };
        FBattleUnitSpawn Two;
        Two.UnitClass = EUnitClass::Wizard;
        Two.Attunements = { PerSpell, Book };
        Two.Skills = { Blow, IceSpell };
        FBattleUnitSpawn Four = Two;
        Four.Skills = { LightningSpell, HealSpell };
        FBattleUnitSpawn None;
        None.Attunements = { PerFire };
        None.Skills = { Blow };
        Manager->Grid = Grid;
        Manager->Lineup = { Two, Four, None };
        Manager->SetupRandomBattle(5);
        const ABattleUnit* First = Manager->LineupUnits[0];
        const ABattleUnit* Second = Manager->LineupUnits[1];
        const ABattleUnit* Third = Manager->LineupUnits[2];
        if (TestTrue(TEXT("Everybody was placed"), First && Second && Third))
        {
            TestEqual(TEXT("Two spells, the same one twice counts once"), First->GetDefense(), First->GetStats().Defense + 4);
            TestEqual(TEXT("It is one buff"), First->GetBuffs().Num(), 1);
            TestEqual(TEXT("Four spells stop at the most, 3"), Second->GetDefense(), Second->GetStats().Defense + 6);
            TestTrue(TEXT("Without a matching skill there is no buff"), Third->GetBuffs().IsEmpty());
        }
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
