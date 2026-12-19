#include "HexGridActor.h"
#include "Environment/BattlefieldEnvironment.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "DrawDebugHelpers.h"

namespace
{
    // How far the floor may extend when the camera sees near the horizon (cm).
    constexpr float MaxFloorDistance = 20000.f;

    // Small extra floor beyond the screen edges, to avoid gaps (cm).
    constexpr float FloorOverscan = 50.f;
}

AHexGridActor::AHexGridActor()
{
    PrimaryActorTick.bCanEverTick = false;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    Floor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Floor"));
    Floor->SetupAttachment(RootComponent);

    // Engine's built-in 100 x 100 cm plane.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(
        TEXT("/Engine/BasicShapes/Plane.Plane"));
    if (PlaneMesh.Succeeded())
    {
        Floor->SetStaticMesh(PlaneMesh.Object);
    }
}

void AHexGridActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    BuildGrid();
    FrameCamera();
    UpdateFloor();
    DrawGrid();
}

void AHexGridActor::BeginPlay()
{
    Super::BeginPlay();
    BuildGrid();
    FrameCamera();
    UpdateFloor();
    DrawGrid();
}

void AHexGridActor::BuildGrid()
{
    Cells.Reset();

    // Rectangular layout: shift Q back every two rows so the grid
    // forms a rectangle instead of a slanted parallelogram.
    for (int32 Row = 0; Row < Height; ++Row)
    {
        for (int32 Col = 0; Col < Width; ++Col)
        {
            Cells.Add(ColRowToHex(Col, Row));
        }
    }

    // Centre the drawn grid on the actor and measure its size.
    CenterOffset = FVector::ZeroVector;
    FBox CenterBounds(ForceInit);
    for (const FHexCoord& Cell : Cells)
    {
        CenterBounds += HexToLocal(Cell);
    }
    CenterOffset = -CenterBounds.GetCenter();
    CenterOffset.Z = 0.f;

    // Cell centres + half a hex on each side (pointy-top hex).
    const FVector HalfCenters = CenterBounds.GetExtent();
    GridExtent = FVector2D(HalfCenters.X + FMath::Sqrt(3.f) * 0.5f * HexSize,
                           HalfCenters.Y + HexSize);
}

void AHexGridActor::FrameCamera()
{
    if (!BattleCamera || !bAutoFrameCamera)
    {
        return;
    }

    const UCameraComponent* CameraComp = BattleCamera->GetCameraComponent();
    if (!CameraComp)
    {
        return;
    }

    // Camera direction from the chosen angle.
    const FRotator ViewRotation(CameraPitch, CameraYaw, 0.f);
    const FRotationMatrix ViewAxes(ViewRotation);
    const FVector Forward = ViewAxes.GetUnitAxis(EAxis::X);
    const FVector Right   = ViewAxes.GetUnitAxis(EAxis::Y);
    const FVector Up      = ViewAxes.GetUnitAxis(EAxis::Z);

    // How wide/tall the view opens per unit of distance.
    const float TanH = FMath::Tan(FMath::DegreesToRadians(CameraComp->FieldOfView * 0.5f));
    const float TanV = TanH / FMath::Max(CameraComp->AspectRatio, 0.1f);

    // Aim at the grid centre and back off until every grid corner fits.
    const FVector Target = GetActorLocation();
    const FVector2D Half = GridExtent + FVector2D(CameraPadding, CameraPadding);

    float Distance = 0.f;
    for (int32 i = 0; i < 4; ++i)
    {
        const FVector LocalCorner((i & 1) ? Half.X : -Half.X,
                                  (i & 2) ? Half.Y : -Half.Y,
                                  0.f);
        const FVector Offset = GetActorTransform().TransformPosition(LocalCorner) - Target;

        const float Depth = FVector::DotProduct(Offset, Forward);
        const float Side  = FMath::Abs(FVector::DotProduct(Offset, Right));
        const float Vert  = FMath::Abs(FVector::DotProduct(Offset, Up));

        // Distance needed so this corner fits horizontally and vertically.
        Distance = FMath::Max(Distance, Side / TanH - Depth);
        Distance = FMath::Max(Distance, Vert / TanV - Depth);
    }

    BattleCamera->SetActorLocationAndRotation(Target - Forward * Distance, ViewRotation);
}

void AHexGridActor::UpdateFloor()
{
    if (!Floor)
    {
        return;
    }

    // 1. The grid plus the environment's margin (local space).
    const float Margin = Environment ? Environment->FloorMargin : 200.f;
    const FVector2D GridArea = GridExtent + FVector2D(Margin, Margin);

    FBox2D Area(ForceInit);
    Area += -GridArea;
    Area += GridArea;

    // 2. Everything the camera can see on the ground.
    if (BattleCamera)
    {
        if (const UCameraComponent* CameraComp = BattleCamera->GetCameraComponent())
        {
            const FVector CamLocation = CameraComp->GetComponentLocation();
            const FRotationMatrix CamAxes(CameraComp->GetComponentRotation());
            const FVector Forward = CamAxes.GetUnitAxis(EAxis::X);
            const FVector Right   = CamAxes.GetUnitAxis(EAxis::Y);
            const FVector Up      = CamAxes.GetUnitAxis(EAxis::Z);

            const float TanH = FMath::Tan(FMath::DegreesToRadians(CameraComp->FieldOfView * 0.5f));
            const float TanV = TanH / FMath::Max(CameraComp->AspectRatio, 0.1f);
            const float GroundZ = GetActorLocation().Z;

            // Cast a ray through each corner of the screen onto the ground.
            for (int32 i = 0; i < 4; ++i)
            {
                const float SideSign = (i & 1) ? 1.f : -1.f;
                const float VertSign = (i & 2) ? 1.f : -1.f;
                const FVector RayDir = Forward + Right * (SideSign * TanH) + Up * (VertSign * TanV);

                FVector Hit;
                if (RayDir.Z < -KINDA_SMALL_NUMBER)
                {
                    const float T = (GroundZ - CamLocation.Z) / RayDir.Z;
                    Hit = CamLocation + RayDir * T;
                }
                else
                {
                    // Ray never reaches the ground (looking at the horizon).
                    Hit = CamLocation + RayDir.GetSafeNormal2D() * MaxFloorDistance;
                }

                // Keep the floor a sensible size.
                FVector Flat = Hit - CamLocation;
                Flat.Z = 0.f;
                if (Flat.Size() > MaxFloorDistance)
                {
                    Hit = CamLocation + Flat.GetSafeNormal() * MaxFloorDistance;
                }

                const FVector LocalHit = GetActorTransform().InverseTransformPosition(Hit);
                Area += FVector2D(LocalHit.X, LocalHit.Y);
            }

            Area = Area.ExpandBy(FloorOverscan);
        }
    }

    // 3. Position and scale the 100 x 100 cm plane to cover the area.
    const FVector2D Center = Area.GetCenter();
    const FVector2D Size = Area.GetSize();
    Floor->SetRelativeLocation(FVector(Center.X, Center.Y, 0.f));
    Floor->SetRelativeScale3D(FVector(Size.X / 100.0, Size.Y / 100.0, 1.0));

    if (Environment && Environment->FloorMaterial)
    {
        UMaterialInstanceDynamic* FloorMID =
            UMaterialInstanceDynamic::Create(Environment->FloorMaterial, this);
        FloorMID->SetVectorParameterValue(TEXT("FloorColor"), Environment->FloorColor);
        Floor->SetMaterial(0, FloorMID);
    }
    else
    {
        Floor->SetMaterial(0, nullptr); // engine default material
    }
}

FVector AHexGridActor::HexToLocal(const FHexCoord& Coord) const
{
    // Pointy-top hex layout.
    const float X = HexSize * FMath::Sqrt(3.f) * (Coord.Q + Coord.R * 0.5f);
    const float Y = HexSize * 1.5f * Coord.R;
    return FVector(X, Y, 2.f) + CenterOffset; // lifted 2 cm above the floor
}

void AHexGridActor::DrawGrid() const
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    FlushPersistentDebugLines(World);

    for (const FHexCoord& Cell : Cells)
    {
        // Highlight the origin (0, 0) so you can check the coordinates.
        const FColor Color = (Cell == FHexCoord(0, 0)) ? FColor::Yellow : FColor::White;
        DrawHex(Cell, HexSize, Color, 3.f);
    }

    // Drawn slightly smaller, so neighbouring outlines do not cover them.
    for (const TPair<FHexCoord, FColor>& Highlight : Highlights)
    {
        DrawHex(Highlight.Key, HexSize * 0.88f, Highlight.Value, 6.f);
    }
}

void AHexGridActor::DrawHex(const FHexCoord& Coord, float Radius, const FColor& Color, float Thickness) const
{
    const FVector Center = HexToLocal(Coord);

    FVector Corners[6];
    for (int32 i = 0; i < 6; ++i)
    {
        const float Angle = FMath::DegreesToRadians(60.f * i - 30.f);
        const FVector LocalCorner = Center + FVector(Radius * FMath::Cos(Angle),
                                                     Radius * FMath::Sin(Angle),
                                                     0.f);
        Corners[i] = GetActorTransform().TransformPosition(LocalCorner);
    }

    for (int32 i = 0; i < 6; ++i)
    {
        DrawDebugLine(GetWorld(), Corners[i], Corners[(i + 1) % 6], Color,
                      /*bPersistentLines*/ true, /*LifeTime*/ -1.f,
                      /*DepthPriority*/ 0, Thickness);
    }
}

void AHexGridActor::SetHighlights(const TMap<FHexCoord, FColor>& InHighlights)
{
    Highlights = InHighlights;
    DrawGrid();
}

FHexCoord AHexGridActor::ColRowToHex(int32 Col, int32 Row)
{
    // Rectangular layout: shift Q back every two rows.
    return FHexCoord(Col - Row / 2, Row);
}

TArray<FHexCoord> AHexGridActor::GetColumn(int32 Col) const
{
    TArray<FHexCoord> Result;
    if (Col < 0 || Col >= Width)
    {
        return Result;
    }
    for (int32 Row = 0; Row < Height; ++Row)
    {
        Result.Add(ColRowToHex(Col, Row));
    }
    return Result;
}

FVector AHexGridActor::HexToWorld(const FHexCoord& Coord) const
{
    return GetActorTransform().TransformPosition(HexToLocal(Coord));
}

FHexCoord AHexGridActor::WorldToHex(const FVector& WorldLocation) const
{
    // Inverse of HexToLocal, giving a fractional hex.
    const FVector Local = GetActorTransform().InverseTransformPosition(WorldLocation) - CenterOffset;
    const double R = Local.Y / (HexSize * 1.5);
    const double Q = Local.X / (HexSize * FMath::Sqrt(3.0)) - R * 0.5;
    const double S = -Q - R;

    // Round all three, then recompute the one with the largest error so Q + R + S == 0.
    int32 RoundQ = FMath::RoundToInt32(Q);
    int32 RoundR = FMath::RoundToInt32(R);
    const int32 RoundS = FMath::RoundToInt32(S);
    const double ErrorQ = FMath::Abs(RoundQ - Q);
    const double ErrorR = FMath::Abs(RoundR - R);
    const double ErrorS = FMath::Abs(RoundS - S);

    if (ErrorQ > ErrorR && ErrorQ > ErrorS)
    {
        RoundQ = -RoundR - RoundS;
    }
    else if (ErrorR > ErrorS)
    {
        RoundR = -RoundQ - RoundS;
    }
    return FHexCoord(RoundQ, RoundR);
}

bool AHexGridActor::Contains(const FHexCoord& Coord) const
{
    if (Coord.R < 0 || Coord.R >= Height)
    {
        return false;
    }
    const int32 Col = Coord.Q + Coord.R / 2; // inverse of ColRowToHex
    return Col >= 0 && Col < Width;
}

TMap<FHexCoord, int32> AHexGridActor::GetReachable(const FHexCoord& Start, int32 MaxSteps,
                                                   const TSet<FHexCoord>& Blocked) const
{
    // Breadth-first search, one ring of steps at a time.
    TMap<FHexCoord, int32> Steps;
    Steps.Add(Start, 0);
    TArray<FHexCoord> Frontier = { Start };

    for (int32 Step = 1; Step <= MaxSteps && Frontier.Num() > 0; ++Step)
    {
        TArray<FHexCoord> Next;
        for (const FHexCoord& Current : Frontier)
        {
            for (int32 Direction = 0; Direction < 6; ++Direction)
            {
                const FHexCoord Neighbor = Current.Neighbor(Direction);
                if (Contains(Neighbor) && !Blocked.Contains(Neighbor) && !Steps.Contains(Neighbor))
                {
                    Steps.Add(Neighbor, Step);
                    Next.Add(Neighbor);
                }
            }
        }
        Frontier = MoveTemp(Next);
    }

    Steps.Remove(Start);
    return Steps;
}

FVector AHexGridActor::GetDirectionToCamera() const
{
    // An auto-framed camera always uses the chosen angle, even before it is placed.
    const FRotator ViewRotation = (BattleCamera && !bAutoFrameCamera)
        ? BattleCamera->GetActorRotation()
        : FRotator(CameraPitch, CameraYaw, 0.f);
    return -ViewRotation.Vector();
}
