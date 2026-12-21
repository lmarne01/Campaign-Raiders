#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Battle/BattleUnit.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleUnitModelTest, "MyProject.Battle.UnitModel",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace
{
    const UStaticMeshComponent* FindPart(const AActor* Actor, const TCHAR* Name)
    {
        for (const UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(Actor))
        {
            if (Part->GetFName() == Name)
            {
                return Part;
            }
        }
        return nullptr;
    }
}

bool FBattleUnitModelTest::RunTest(const FString& Parameters)
{
    // Any mesh will do as a model.
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));

    ABattleUnit* Ally = NewObject<ABattleUnit>();
    ABattleUnit* Enemy = NewObject<ABattleUnit>();
    Ally->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
    Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(1, 0));

    const UStaticMeshComponent* Body = FindPart(Ally, TEXT("Body"));
    const UStaticMeshComponent* Model = FindPart(Ally, TEXT("Model"));
    const UStaticMeshComponent* Marker = FindPart(Ally, TEXT("TeamMarker"));
    if (!TestNotNull(TEXT("The model was loaded"), Cube)
        || !TestTrue(TEXT("The unit has a body, a model and a team marker"), Body && Model && Marker))
    {
        return false;
    }

    Ally->SetModel(nullptr);
    TestTrue(TEXT("Without a model the cylinder is shown"), Body->IsVisible());
    TestNull(TEXT("and the model is empty"), Model->GetStaticMesh().Get());

    Ally->SetModel(Cube);
    Enemy->SetModel(Cube);
    TestTrue(TEXT("The model is shown"), Model->GetStaticMesh() == Cube);
    TestFalse(TEXT("The cylinder is hidden"), Body->IsVisible());
    TestTrue(TEXT("The hidden cylinder still catches clicks"), Body->IsCollisionEnabled());
    TestEqual(TEXT("Allies face right, turned to the camera"), Model->GetRelativeRotation().Yaw, 45.0);
    TestEqual(TEXT("Enemies face left, turned to the camera"),
              FindPart(Enemy, TEXT("Model"))->GetRelativeRotation().Yaw, 135.0);

    FLinearColor Color = FLinearColor::Black;
    TestTrue(TEXT("The team marker has a colour"),
             Marker->GetMaterial(0) && Marker->GetMaterial(0)->GetVectorParameterValue(FName("Color"), Color));
    TestTrue(TEXT("Allies have a blue marker"), Color.B > 0.9f && Color.R < 0.3f);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
