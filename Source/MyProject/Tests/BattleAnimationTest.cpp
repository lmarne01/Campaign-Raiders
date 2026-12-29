#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Battle/ActionVisuals.h"
#include "Battle/BattleAnimator.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Battle/RaiderParts.h"
#include "Battle/RaiderPose.h"
#include "Battle/RaiderRig.h"
#include "Grid/HexGridActor.h"
#include "Items/Weapon.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleAnimationTest, "MyProject.Battle.Animation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleRaiderRigTest, "MyProject.Battle.RaiderRig",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// An action changes the rules at once, but is shown frame by frame.
bool FBattleAnimationTest::RunTest(const FString& Parameters)
{
    UWeapon* Sword = NewObject<UWeapon>();
    Sword->Attack = 100; // defeats anyone in one hit

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Hero = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Near = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Monster = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Hero && Near && Monster))
    {
        Grid->BuildGrid();
        Hero->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0), Sword);
        Near->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(3, 0));
        Monster->InitUnit(EBattleTeam::Enemy, EUnitClass::Ranger, FHexCoord(2, 4)); // acts before a Warrior
        Manager->Grid = Grid;
        Manager->Units = { Hero, Near, Monster };
        Manager->SetupAnimator();
        UBattleAnimator* Animator = Manager->Animator;
        for (ABattleUnit* Unit : { Hero, Near, Monster })
        {
            Unit->SetActorLocation(Grid->HexToWorld(Unit->GetCoord()));
            Animator->AddUnit(Unit);
        }
        Manager->ActiveUnit = Hero;
        Manager->SelectUnit(Hero);

        // Goes on until everything has been shown. Returns the frames it took.
        auto PlayAll = [Animator]()
        {
            int32 Frames = 0;
            while (Animator->IsPlaying() && Frames < 1000)
            {
                Animator->AdvanceFrame();
                ++Frames;
            }
            return Frames;
        };

        // The path visits every hex on the way.
        const TArray<FHexCoord> Path =
            ABattleManager::TracePath(Manager->GetReachableHexes(), FHexCoord(2, 0));
        TestTrue(TEXT("The path goes through each hex"),
                 Path == TArray<FHexCoord>({ FHexCoord(1, 0), FHexCoord(2, 0) }));

        // A move of 2 hexes.
        const FVector Start = Hero->GetActorLocation();
        const FVector End = Grid->HexToWorld(FHexCoord(2, 0));
        TestTrue(TEXT("The unit moves"), Manager->MoveSelectedUnit(FHexCoord(2, 0)));
        TestTrue(TEXT("The rules move it at once"), Hero->GetCoord() == FHexCoord(2, 0));
        TestTrue(TEXT("On screen it has not left yet"), Hero->GetActorLocation().Equals(Start, 0.1));
        TestTrue(TEXT("The animation is playing"), Animator->IsPlaying());
        Manager->StartAttack();
        TestFalse(TEXT("No new action can be chosen meanwhile"), Manager->bChoosingAttack);
        Manager->EndTurn();
        TestTrue(TEXT("and the turn cannot be ended"), Manager->GetActiveUnit() == Hero);
        TestEqual(TEXT("2 hops of 6 frames, after 1 to start"), PlayAll(), 13);
        TestTrue(TEXT("It ends on its hex"), Hero->GetActorLocation().Equals(End, 0.1));

        // An attack that defeats its target.
        TestTrue(TEXT("The unit attacks"), Manager->AttackWithSelectedUnit(Near));
        TestFalse(TEXT("The rules defeat the enemy at once"), Near->IsAlive());
        for (int32 Frame = 0; Frame < RaiderPose::GetImpactFrame(ERaiderClip::Strike); ++Frame)
        {
            Animator->AdvanceFrame();
        }
        TestFalse(TEXT("It still stands until the swing lands"), Near->IsHidden());
        TestTrue(TEXT("and does not react yet"), Near->GetRig()->GetClip() == ERaiderClip::Idle);
        Animator->AdvanceFrame();
        TestTrue(TEXT("Then it falls"), Near->GetRig()->GetClip() == ERaiderClip::Defeat);
        PlayAll();
        TestTrue(TEXT("and disappears"), Near->IsHidden());

        // A shot: the arrow has to arrive before the target reacts.
        UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
        FActionVisuals Visuals;
        Visuals.Projectile = Cube;
        Visuals.Impact = Cube;
        bool bLanded = false;
        const FVector Aim = Grid->HexToWorld(FHexCoord(4, 0));
        const int32 PartsBefore = TInlineComponentArray<UStaticMeshComponent*>(Manager).Num();
        Animator->Act(*Hero, ERaiderClip::Shoot, Aim, [&bLanded]() { bLanded = true; }, Visuals, { Aim });
        for (int32 Frame = 0; Frame <= RaiderPose::GetImpactFrame(ERaiderClip::Shoot); ++Frame)
        {
            TestFalse(TEXT("The arrow waits for the bow to be drawn"), Animator->IsProjectileFlying());
            Animator->AdvanceFrame();
        }
        TestTrue(TEXT("Then it flies"), Animator->IsProjectileFlying());
        TestFalse(TEXT("and has not landed yet"), bLanded);
        while (Animator->IsProjectileFlying())
        {
            TestFalse(TEXT("Nothing lands while it flies"), bLanded);
            Animator->AdvanceFrame();
        }
        TestTrue(TEXT("It lands when it arrives"), bLanded);
        PlayAll();
        TestEqual(TEXT("The arrow and the impact are cleaned up"),
                  TInlineComponentArray<UStaticMeshComponent*>(Manager).Num(), PartsBefore);

        // Lightning on two units: a beam to the first, and one from there.
        FActionVisuals Lightning;
        Lightning.Beam = Cube;
        Animator->Act(*Hero, ERaiderClip::Cast, Aim, []() {}, Lightning, { Aim, Grid->HexToWorld(FHexCoord(3, 1)) });
        for (int32 Frame = 0; Frame <= RaiderPose::GetImpactFrame(ERaiderClip::Cast); ++Frame)
        {
            Animator->AdvanceFrame();
        }
        TInlineComponentArray<UStaticMeshComponent*> Beams(Manager);
        if (TestEqual(TEXT("There are two beams"), Beams.Num(), PartsBefore + 2))
        {
            // Beams are 100 cm long before they are stretched.
            const FTransform Last = Beams.Last()->GetComponentTransform();
            TestTrue(TEXT("The second one starts at the first unit"), FVector::Dist2D(Last.GetLocation(), Aim) < 1.0);
            TestTrue(TEXT("and ends at the second"), FVector::Dist2D(
                Last.TransformPosition(FVector(100.0, 0.0, 0.0)), Grid->HexToWorld(FHexCoord(3, 1))) < 1.0);
        }
        PlayAll();
        // Through two units: one beam, to the point it is aimed at.
        const FVector LineEnd = Grid->HexToWorld(FHexCoord(4, 1));
        Animator->Act(*Hero, ERaiderClip::Cast, LineEnd, []() {}, Lightning,
                      { Aim, Grid->HexToWorld(FHexCoord(3, 1)) }, 1.f, /*bThrough*/ true);
        for (int32 Frame = 0; Frame <= RaiderPose::GetImpactFrame(ERaiderClip::Cast); ++Frame)
        {
            Animator->AdvanceFrame();
        }
        TInlineComponentArray<UStaticMeshComponent*> Through(Manager);
        if (TestEqual(TEXT("There is one beam"), Through.Num(), PartsBefore + 1))
        {
            TestTrue(TEXT("It ends where it is aimed"), FVector::Dist2D(
                Through.Last()->GetComponentTransform().TransformPosition(FVector(100.0, 0.0, 0.0)), LineEnd) < 1.0);
        }
        PlayAll();
        TestEqual(TEXT("The beams are cleaned up"),
                  TInlineComponentArray<UStaticMeshComponent*>(Manager).Num(), PartsBefore);

        // A pushed unit slides, and the next step waits for it.
        const FVector SlideStart = Monster->GetActorLocation();
        const FVector SlideEnd = Grid->HexToWorld(FHexCoord(4, 1));
        Animator->Act(*Hero, ERaiderClip::Cast, Aim, [&]() { Animator->Slide(*Monster, SlideEnd); });
        PlayAll();
        TestTrue(TEXT("It slides to the end"), Monster->GetActorLocation().Equals(SlideEnd, 0.1));
        Monster->SetActorLocation(SlideStart);

        // The enemy's turn waits for its animation before the hero's turn starts.
        Manager->EndTurn();
        TestNull(TEXT("Nobody can act during the enemy's turn"), Manager->GetActiveUnit());
        TestTrue(TEXT("The enemy is walking"), Animator->IsPlaying());
        PlayAll();
        TestTrue(TEXT("The enemy is on its hex"),
                 Monster->GetActorLocation().Equals(Grid->HexToWorld(Monster->GetCoord()), 0.1));
        TestTrue(TEXT("Then it is the hero's turn"), Manager->GetActiveUnit() == Hero);
        TestFalse(TEXT("and nothing is playing"), Animator->IsPlaying());
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

// The rig builds the parts, turns them around their joints, and flashes.
bool FBattleRaiderRigTest::RunTest(const FString& Parameters)
{
    // Any mesh and material will do.
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UMaterialInterface* White = LoadObject<UMaterialInterface>(
        nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

    // Like the Ranger: left-handed. Like the Wizard: no legs.
    URaiderParts* Parts = NewObject<URaiderParts>();
    Parts->Body = Parts->ArmLeft = Parts->ArmRight = Parts->Weapon = Parts->Smear = Cube;
    Parts->WeaponHand = FVector(8.0, -27.0, 56.0);
    Parts->FlashMaterial = White;

    ABattleUnit* Unit = NewObject<ABattleUnit>();
    Unit->InitUnit(EBattleTeam::Ally, EUnitClass::Ranger, FHexCoord(0, 0));
    Unit->SetParts(Parts);
    URaiderRig* Rig = Unit->GetRig();

    auto Find = [Unit](const TCHAR* Name)
    {
        return Cast<UStaticMeshComponent>(StaticFindObjectFast(UStaticMeshComponent::StaticClass(), Unit, Name));
    };
    const UStaticMeshComponent* Weapon = Find(TEXT("RigWeapon"));
    const UStaticMeshComponent* Smear = Find(TEXT("RigSmear"));
    const UStaticMeshComponent* Body = Find(TEXT("RigBody"));
    if (!TestTrue(TEXT("The parts were created"), Weapon && Smear && Body))
    {
        return false;
    }

    TestTrue(TEXT("The bow is in the left hand"), Weapon->GetAttachParent() == Find(TEXT("RigArmLeft")));
    TestTrue(TEXT("Without a weapon model, it is the one of the class"), Weapon->GetStaticMesh() == Cube);

    // A weapon with a model of its own is held in the same hand and place.
    UWeapon* Bow = NewObject<UWeapon>();
    Bow->HeldModel = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    ABattleUnit* Archer = NewObject<ABattleUnit>();
    Archer->InitUnit(EBattleTeam::Ally, EUnitClass::Ranger, FHexCoord(1, 0), Bow);
    Archer->SetParts(Parts);
    const UStaticMeshComponent* Held = Cast<UStaticMeshComponent>(
        StaticFindObjectFast(UStaticMeshComponent::StaticClass(), Archer, TEXT("RigWeapon")));
    if (TestNotNull(TEXT("The archer holds something"), Held))
    {
        TestTrue(TEXT("It is the weapon's own model"), Bow->HeldModel && Held->GetStaticMesh() == Bow->HeldModel);
        TestTrue(TEXT("in the same place"), Held->GetRelativeLocation().Equals(Weapon->GetRelativeLocation()));
    }
    TestEqual(TEXT("Allies face right, turned to the camera"), Rig->GetRelativeRotation().Yaw, 45.0);
    TestFalse(TEXT("No smear while standing"), Smear->IsVisible());

    // The strike: a smear while swinging, and a lunge that is held at impact.
    Rig->Play(ERaiderClip::Strike);
    const int32 Impact = RaiderPose::GetImpactFrame(ERaiderClip::Strike);
    for (int32 Frame = 1; Frame < Impact; ++Frame)
    {
        Rig->AdvanceFrame();
    }
    TestTrue(TEXT("A smear just before impact"), Smear->IsVisible());
    TestTrue(TEXT("The impact pose is held for 2 frames"),
             RaiderPose::Get(ERaiderClip::Strike, Impact).Forward
             == RaiderPose::Get(ERaiderClip::Strike, Impact + 1).Forward);
    for (int32 Frame = Impact; Frame <= RaiderPose::GetLength(ERaiderClip::Strike); ++Frame)
    {
        Rig->AdvanceFrame();
    }
    TestTrue(TEXT("Then it stands again"), Rig->GetClip() == ERaiderClip::Idle);
    TestTrue(TEXT("where it was"), Rig->GetRelativeLocation().IsNearlyZero(0.1));

    // A hit: white for 2 frames.
    Rig->Play(ERaiderClip::Hit);
    TestTrue(TEXT("White when hit"), Body->GetMaterial(0) == White);
    Rig->AdvanceFrame();
    Rig->AdvanceFrame();
    TestTrue(TEXT("Then its own material again"), Body->GetMaterial(0) == Cube->GetMaterial(0));

    // Every clip that plays once ends in a pose that Idle can go on from.
    for (const ERaiderClip Clip : { ERaiderClip::Hop, ERaiderClip::Strike, ERaiderClip::Cast,
                                    ERaiderClip::Shoot, ERaiderClip::Raise, ERaiderClip::Hit })
    {
        const FRaiderPose Last = RaiderPose::Get(Clip, RaiderPose::GetLength(Clip) - 1);
        TestTrue(TEXT("The clip ends standing still"),
                 Last.Height == 0.f && Last.Forward == 0.f && Last.Lean == 0.f && Last.WeaponArm == 0.f
                 && Last.Weapon == 0.f && !Last.bFlash && !Last.bSmear);
    }
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
