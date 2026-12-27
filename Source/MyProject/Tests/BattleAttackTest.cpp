#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Battle/HealthBarWidget.h"
#include "Grid/HexGridActor.h"
#include "Items/Weapon.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleAttackUnitTest, "MyProject.Battle.AttackUnit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleAttackUnitTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Damage is attack minus defense"), ABattleUnit::GetDamage(8, 3), 5);
    TestEqual(TEXT("Damage is never below 1"), ABattleUnit::GetDamage(2, 5), 1);

    UWeapon* Sword = NewObject<UWeapon>();
    Sword->Attack = 8;
    Sword->Reach = 1;
    UWeapon* Spear = NewObject<UWeapon>();
    Spear->Attack = 6;
    Spear->Reach = 3;

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Warrior = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Friend = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Near = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Far = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Warrior && Friend && Near && Far))
    {
        Grid->BuildGrid();
        Warrior->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0), Sword);
        Friend->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 1), Spear);
        Near->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(1, 0));
        Far->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 0));
        Manager->Grid = Grid;
        Manager->Units = { Warrior, Friend, Near, Far };
        Manager->ActiveUnit = Warrior;

        // Enemies are red.
        FLinearColor Color = FLinearColor::Black;
        const UStaticMeshComponent* Body = nullptr;
        for (const UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(Near))
        {
            Body = Part->GetFName() == TEXT("Body") ? Part : Body;
        }
        TestTrue(TEXT("The body has a colour"),
                 Body && Body->GetMaterial(0) && Body->GetMaterial(0)->GetVectorParameterValue(FName("Color"), Color));
        TestTrue(TEXT("The enemy is red"), Color.R > 0.9f && Color.G < 0.3f && Color.B < 0.3f);

        TestFalse(TEXT("Cannot attack when nothing is selected"), Manager->AttackWithSelectedUnit(Near));

        Manager->SelectUnit(Warrior);
        TestFalse(TEXT("Cannot attack an enemy out of range"), Manager->AttackWithSelectedUnit(Far));
        TestFalse(TEXT("Cannot attack an ally"), Manager->AttackWithSelectedUnit(Friend));
        TestFalse(TEXT("Refused attacks do not use the action"), Warrior->IsActionUsed());

        // 8 attack - 3 defense = 5 damage.
        TestTrue(TEXT("Attacks the enemy next to it"), Manager->AttackWithSelectedUnit(Near));
        TestEqual(TEXT("The enemy lost 5 of its 30 health"), Near->GetHealth(), 25);

        // The unit has more than one widget: find the one with the health bar.
        TArray<UWidgetComponent*> WidgetComponents;
        Near->GetComponents(WidgetComponents);
        const UHealthBarWidget* Bar = nullptr;
        for (const UWidgetComponent* Component : WidgetComponents)
        {
            Bar = Bar ? Bar : Cast<UHealthBarWidget>(Component->GetUserWidgetObject());
        }
        if (TestNotNull(TEXT("The enemy has a health bar"), Bar))
        {
            TestEqual(TEXT("The bar shows 25 of 30"), Bar->GetPercent(), 25.f / 30.f);
        }

        TestEqual(TEXT("Attacking uses no steps"), Warrior->GetStepsLeft(), 3);
        TestFalse(TEXT("Only one attack per turn"), Manager->AttackWithSelectedUnit(Near));
        TestEqual(TEXT("The second attack did nothing"), Near->GetHealth(), 25);

        // The other ally is also 3 hexes from the far enemy, but has a longer reach.
        Manager->ActiveUnit = Friend;
        Manager->SelectUnit(Friend);
        TestTrue(TEXT("A longer weapon reaches further"), Manager->AttackWithSelectedUnit(Far));
        TestEqual(TEXT("The damage comes from the weapon"), Far->GetHealth(), 27);

        TestEqual(TEXT("An unarmed unit has reach 1"), Near->GetReach(), 1);
        TestEqual(TEXT("An unarmed unit does 1 damage"), Near->AttackUnit(*Warrior), 1);

        Manager->ActiveUnit = Warrior;
        Manager->SelectUnit(Warrior);
        TestFalse(TEXT("A living enemy blocks its hex"), Manager->GetReachableHexes().Contains(FHexCoord(1, 0)));
        Near->LoseHealth(100);
        TestEqual(TEXT("Health stops at 0"), Near->GetHealth(), 0);
        TestFalse(TEXT("It is defeated"), Near->IsAlive());
        TestTrue(TEXT("A defeated enemy frees its hex"), Manager->GetReachableHexes().Contains(FHexCoord(1, 0)));
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
