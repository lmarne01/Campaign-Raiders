#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Items/Attunement.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FContentAttunementsTest, "MyProject.Content.Attunements",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// The attunements in Content/Attunements. It does not check their numbers, so
// those can be changed without changing the test.
bool FContentAttunementsTest::RunTest(const FString& Parameters)
{
    TArray<FAssetData> Assets;
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get()
        .GetAssetsByPath(TEXT("/Game/Attunements"), Assets, /*bRecursive*/ true);
    TestTrue(TEXT("There are attunements"), Assets.Num() > 0);

    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    for (const FAssetData& Asset : Assets)
    {
        UAttunement* Attunement = Cast<UAttunement>(Asset.GetAsset());
        const FString Name = Asset.AssetName.ToString();
        if (!TestNotNull(Name, Attunement))
        {
            continue;
        }
        TestFalse(Name + TEXT(" has a name"), Attunement->DisplayName.IsEmpty());
        TestFalse(Name + TEXT(" does something"), Attunement->GetEffectText().IsEmpty());
        TestNotNull(Name + TEXT(" has a picture"), Attunement->Icon.Get());

        // Someone who can wear it gets all of its buffs.
        const EUnitClass Class = Attunement->AllowedClasses.IsEmpty() ? EUnitClass::Warrior : Attunement->AllowedClasses[0];
        ABattleUnit* Unit = World->SpawnActor<ABattleUnit>();
        Unit->InitUnit(EBattleTeam::Ally, Class, FHexCoord(0, 0));
        Unit->SetAttunements({ Attunement });
        Unit->AddItemBuffs();
        for (const FStatBonus& Buff : Attunement->Buffs)
        {
            TestEqual(Name + TEXT(" gives ") + GetStatLabel(Buff.Stat), Unit->GetBuffTotal(Buff.Stat), Buff.Amount);
        }
    }
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FContentWeaponsTest, "MyProject.Content.Weapons",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// The weapons that the player can get, which are those for certain classes. The
// goblins' weapons have no class. It does not check numbers, only that no two
// weapons are the same.
bool FContentWeaponsTest::RunTest(const FString& Parameters)
{
    TArray<FAssetData> Assets;
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get()
        .GetAssetsByPath(TEXT("/Game/Weapons"), Assets, /*bRecursive*/ true);
    int32 Num = 0;
    TMap<FString, FString> NamesByValues;
    for (const FAssetData& Asset : Assets)
    {
        const UWeapon* Weapon = Cast<UWeapon>(Asset.GetAsset());
        const FString Name = Asset.AssetName.ToString();
        if (TestNotNull(Name, Weapon) && !Weapon->AllowedClasses.IsEmpty())
        {
            ++Num;
            TestFalse(Name + TEXT(" has a name"), Weapon->DisplayName.IsEmpty());
            TestNotNull(Name + TEXT(" has a picture"), Weapon->Icon.Get());
            TestNotNull(Name + TEXT(" has a model"), Weapon->HeldModel.Get());
            TestTrue(Name + TEXT(" does damage"), Weapon->Attack > 0);
            TestTrue(Name + TEXT(" shows what it shoots"), Weapon->Reach == 1 || Weapon->Visuals.Projectile);

            // Two weapons for the same classes have to differ in something.
            TArray<EUnitClass> Classes = Weapon->AllowedClasses;
            Classes.Sort();
            FString Values = FString::Printf(TEXT("%d %d %d %d %s"), Weapon->Attack, Weapon->Reach,
                static_cast<int32>(Weapon->Element), Weapon->ElementalDamage, *Weapon->GetEffectText());
            for (const EUnitClass Class : Classes)
            {
                Values += FString::Printf(TEXT(" %d"), static_cast<int32>(Class));
            }
            TestEqual(Name + TEXT(" is not the same as another weapon"), NamesByValues.FindRef(Values), FString());
            NamesByValues.Add(Values, Name);
        }
    }
    TestTrue(TEXT("There are weapons for the player"), Num > 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FContentSkillsTest, "MyProject.Content.Skills",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// Skills on another unit, used in a battle: on an ally and on an enemy.
bool FContentSkillsTest::RunTest(const FString& Parameters)
{
    USkill* Shield = LoadObject<USkill>(nullptr, TEXT("/Game/Skills/DA_Skill_FaithfulShield"));
    USkill* Touch = LoadObject<USkill>(nullptr, TEXT("/Game/Skills/DA_Skill_HealingTouch"));
    USkill* Mark = LoadObject<USkill>(nullptr, TEXT("/Game/Skills/DA_Skill_MarkPrey"));
    if (!TestTrue(TEXT("The skills exist"), Shield && Touch && Mark))
    {
        return false;
    }

    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Paladin = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Ranger = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Enemy = World->SpawnActor<ABattleUnit>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Paladin && Ranger && Enemy))
    {
        Grid->SetLayout(12, 1, {});
        Manager->Grid = Grid;
        Manager->Units = { Paladin, Ranger, Enemy };
        Paladin->InitUnit(EBattleTeam::Ally, EUnitClass::Paladin, FHexCoord(0, 0));
        Ranger->InitUnit(EBattleTeam::Ally, EUnitClass::Ranger, FHexCoord(1, 0));
        Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 0));
        Paladin->SetSkills({ Shield, Touch, Mark });
        Ranger->SetSkills({ Shield, Touch, Mark });
        TestEqual(TEXT("The Paladin can use two of them"), Paladin->GetSkills().Num(), 2);
        TestEqual(TEXT("and the Ranger one"), Ranger->GetSkills().Num(), 1);

        Paladin->StartTurn();
        TestEqual(TEXT("The shield is a buff"), Paladin->UseSkill(0, *Ranger), Shield->BuffAmount);
        TestEqual(TEXT("for the ally"), Ranger->GetBuffTotal(Shield->BuffStat), Shield->BuffAmount);

        Ranger->LoseHealth(Touch->Power + 5);
        const int32 Before = Ranger->GetHealth();
        Paladin->StartTurn();
        Paladin->UseSkill(1, *Ranger);
        TestEqual(TEXT("The touch heals the ally"), Ranger->GetHealth(), Before + Touch->Power);

        Ranger->StartTurn();
        Manager->SelectedUnit = Ranger;
        TestTrue(TEXT("Only the enemy can be marked"), Manager->GetSkillTargets(0) == TArray<ABattleUnit*>{ Enemy });
        Ranger->UseSkill(0, *Enemy);
        TestTrue(TEXT("It is marked"), Enemy->GetBuffTotal(Mark->BuffStat) != 0);
        TestFalse(TEXT("It has to wait to do that again"), Ranger->CanUseSkill(0));
    }
    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
