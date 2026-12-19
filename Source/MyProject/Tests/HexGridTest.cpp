#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Grid/HexGridActor.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHexGridWorldToHexTest, "MyProject.Grid.WorldToHex",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHexGridWorldToHexTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    // Not placed at the origin, so mistakes with the actor's position show up.
    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>(FVector(250.0, -130.0, 40.0), FRotator::ZeroRotator);
    if (TestNotNull(TEXT("Grid was created"), Grid))
    {
        Grid->BuildGrid();

        for (int32 Col = 0; Col < Grid->GetGridWidth(); ++Col)
        {
            for (const FHexCoord& Coord : Grid->GetColumn(Col))
            {
                const FString Name = FString::Printf(TEXT("(%d, %d)"), Coord.Q, Coord.R);
                const FVector Center = Grid->HexToWorld(Coord);

                TestTrue(Name + TEXT(" is on the grid"), Grid->Contains(Coord));
                TestTrue(Name + TEXT(" centre gives the same hex"), Grid->WorldToHex(Center) == Coord);

                // 80 cm out is still inside: a hex reaches 86 cm at its narrowest.
                for (int32 Angle = 0; Angle < 360; Angle += 30)
                {
                    const FVector Offset = FRotator(0.0, Angle, 0.0).Vector() * 80.0;
                    TestTrue(FString::Printf(TEXT("%s near its edge, at %d degrees"), *Name, Angle),
                             Grid->WorldToHex(Center + Offset) == Coord);
                }
            }
        }

        TestFalse(TEXT("Left of the grid"), Grid->Contains(FHexCoord(-1, 0)));
        TestFalse(TEXT("Right of the grid"), Grid->Contains(FHexCoord(Grid->GetGridWidth(), 0)));
        TestFalse(TEXT("Above the grid"), Grid->Contains(FHexCoord(0, -1)));
        TestFalse(TEXT("Below the grid"), Grid->Contains(FHexCoord(0, Grid->GetGridHeight())));
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
