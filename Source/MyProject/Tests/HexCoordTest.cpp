#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Grid/HexCoord.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHexDistanceTest, "MyProject.Grid.HexDistance",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHexDistanceTest::RunTest(const FString& Parameters)
{
    const FHexCoord Start(0, 0);

    TestEqual(TEXT("A hex is 0 steps from itself"), FHexCoord::Distance(Start, Start), 0);

    for (int32 Direction = 0; Direction < 6; ++Direction)
    {
        TestEqual(FString::Printf(TEXT("Neighbour %d is 1 step away"), Direction),
                  FHexCoord::Distance(Start, Start.Neighbor(Direction)), 1);
    }

    const FHexCoord Far(3, -2);
    TestEqual(TEXT("(3, -2) is 3 steps away"), FHexCoord::Distance(Start, Far), 3);
    TestEqual(TEXT("Distance is the same in both directions"), FHexCoord::Distance(Far, Start), 3);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
