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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHexConeTest, "MyProject.Grid.HexCone",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHexConeTest::RunTest(const FString& Parameters)
{
    const FHexCoord Start(2, -1);
    for (int32 Direction = 0; Direction < 6; ++Direction)
    {
        const FString Name = FString::Printf(TEXT("Direction %d: "), Direction);
        const FHexCoord Next = Start.Neighbor(Direction);
        TestEqual(Name + TEXT("a neighbour is in that direction"), FHexCoord::GetDirection(Start, Next), Direction);
        TestEqual(Name + TEXT("so is a hex further on"),
                  FHexCoord::GetDirection(Start, Next.Neighbor(Direction).Neighbor(Direction)), Direction);

        // A line goes on in that direction.
        TestTrue(Name + TEXT("a line is one hex after the other"), FHexCoord::GetLine(Start, Direction, 3)
                 == TArray<FHexCoord>{ Next, Next.Neighbor(Direction), Next.Neighbor(Direction).Neighbor(Direction) });

        // The hex in front and the one on each side of it.
        const TSet<FHexCoord> Small(FHexCoord::GetCone(Start, Direction, 1));
        TestTrue(Name + TEXT("a short cone is the 3 hexes in front"), Small.Num() == 3 && Small.Contains(Next)
                 && Small.Contains(Start.Neighbor(Direction - 1)) && Small.Contains(Start.Neighbor(Direction + 1)));

        // The second row: 5 different hexes, 2 steps away and next to the first.
        const TSet<FHexCoord> Large(FHexCoord::GetCone(Start, Direction, 2));
        TestTrue(Name + TEXT("a longer one starts with the same 3"), Large.Num() == 8 && Large.Includes(Small));
        for (const FHexCoord& Hex : Large.Difference(Small))
        {
            bool bTouches = false;
            for (const FHexCoord& Inner : Small)
            {
                bTouches |= FHexCoord::Distance(Hex, Inner) == 1;
            }
            TestTrue(Name + TEXT("the second row is right behind the first"),
                     bTouches && FHexCoord::Distance(Start, Hex) == 2);
        }
    }
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
