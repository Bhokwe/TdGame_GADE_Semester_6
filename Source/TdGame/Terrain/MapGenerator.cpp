#include "MapGenerator.h"
#include "GridMath.h"
#include "Actors/CentralTower.h"
#include "Actors/DefenderSlot.h"
#include "Actors/EnemySpawner.h"
#include "ProceduralMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"

AMapGenerator::AMapGenerator()
{
	PrimaryActorTick.bCanEverTick = false;

	TerrainMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TerrainMesh"));
	SetRootComponent(TerrainMesh);
	TerrainMesh->bUseAsyncCooking = true;
}

void AMapGenerator::GenerateWorld(int32 Seed)
{
	ClearPreviousGeneration();

	Map = FGeneratedMap();
	Map.Seed = Seed;
	Map.Resolution = Resolution;
	Map.CellSize = CellSize;
	Map.Height.SetNumZeroed(Resolution * Resolution);
	Map.Tags.SetNumZeroed(Resolution * Resolution);

	FRandomStream Rng(Seed);

	BuildHeightfield(Rng);
	ChooseTowerCell();
	ChooseSpawnCells(Rng);
	BuildPaths();
	CarvePaths();
	ExtractSlots();
	BuildMesh();
	SpawnGameplayActors();

	if (bDrawDebug)
	{
		DrawDebugOverlay();
	}

	UE_LOG(LogTemp, Log, TEXT("Td: generated map seed %d  paths %d  slots %d"),
		Map.Seed, Map.Paths.Num(), Map.Slots.Num());
}

void AMapGenerator::ClearPreviousGeneration()
{
	if (SpawnedTower)
	{
		SpawnedTower->Destroy();
		SpawnedTower = nullptr;
	}
	for (ADefenderSlot* Slot : SpawnedSlots)
	{
		if (Slot) { Slot->Destroy(); }
	}
	SpawnedSlots.Reset();
	for (AEnemySpawner* Spawner : SpawnedSpawners)
	{
		if (Spawner) { Spawner->Destroy(); }
	}
	SpawnedSpawners.Reset();
	SpawnCells.Reset();

	if (TerrainMesh)
	{
		TerrainMesh->ClearAllMeshSections();
	}
}

void AMapGenerator::SpawnGameplayActors()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (TowerClass)
	{
		FActorSpawnParameters Params;
		Params.Owner = this;
		SpawnedTower = World->SpawnActor<ACentralTower>(TowerClass, Map.TowerTransform, Params);
	}

	if (SlotClass)
	{
		for (const FTdSlotData& SlotData : Map.Slots)
		{
			ADefenderSlot* Slot = World->SpawnActor<ADefenderSlot>(SlotClass, SlotData.WorldTransform);
			if (Slot)
			{
				Slot->Configure(SlotData);
				SpawnedSlots.Add(Slot);
			}
		}
	}

	if (SpawnerClass)
	{
		for (int32 i = 0; i < Map.Paths.Num(); ++i)
		{
			const FTransform& Xform = Map.SpawnTransforms.IsValidIndex(i)
				? Map.SpawnTransforms[i]
				: FTransform::Identity;

			AEnemySpawner* Spawner = World->SpawnActor<AEnemySpawner>(SpawnerClass, Xform);
			if (Spawner)
			{
				Spawner->Configure(Map.Paths[i]);
				SpawnedSpawners.Add(Spawner);
			}
		}
	}
}

void AMapGenerator::DrawDebugOverlay() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Life = 20.f;

	for (const FTdPath& Path : Map.Paths)
	{
		for (int32 i = 1; i < Path.Waypoints.Num(); ++i)
		{
			DrawDebugLine(World, Path.Waypoints[i - 1], Path.Waypoints[i], FColor::Cyan, false, Life, 0, 6.f);
		}
	}

	for (const FTdSlotData& Slot : Map.Slots)
	{
		DrawDebugSphere(World, Slot.WorldTransform.GetLocation() + FVector(0, 0, 40.f), 30.f, 8, FColor::Yellow, false, Life, 0, 2.f);
	}

	DrawDebugBox(World, Map.TowerTransform.GetLocation() + FVector(0, 0, 80.f), FVector(60.f), FColor::White, false, Life, 0, 3.f);
}

// =============================================================================
// PIPELINE — implement these. The comments are the assignment, not the solution.
// =============================================================================

void AMapGenerator::BuildHeightfield(FRandomStream& Rng)
{
	// TODO: Fill Map.Height[TdGrid::Index(X,Y,Resolution)] for every cell.
	//
	// 1. Layered noise. 3-4 octaves: frequency doubles, amplitude halves each octave.
	//    Sample with Rng or a hash of (X, Y, Seed) so the same seed is deterministic.
	//    Cite Perlin 1985 (IEEE) in your README when you use gradient noise.
	// 2. Add a RADIAL BASIN: height -= BasinStrength * (1 - DistFromCentre / MaxDist).
	//    Paths will then WANT to flow inward. That is a design rule, not a hope.
	// 3. Optionally add a small random wander term so A* does not produce spokes.
	//
	// Until this is filled, the field stays zero (a flat plane).

	(void)Rng;
}

void AMapGenerator::ChooseTowerCell()
{
	// TODO: Pick Map.TowerCell.
	// Simplest legal choice: the centre cell.
	// Better: lowest cell inside the inner 20% radius (hub in a basin).
	// Flatten a 3x3 pad afterwards so the tower sits level.
	// Set Map.TowerTransform from TdGrid::CellCentre + actor origin.

	Map.TowerCell = FTdGridCoord(Resolution / 2, Resolution / 2);
	const float Z = Map.Height.IsValidIndex(TdGrid::Index(Map.TowerCell, Resolution))
		? Map.Height[TdGrid::Index(Map.TowerCell, Resolution)]
		: 0.f;
	Map.TowerTransform = FTransform(TdGrid::CellCentre(Map.TowerCell, CellSize, Z));
}

void AMapGenerator::ChooseSpawnCells(FRandomStream& Rng)
{
	// TODO: Place PathCount (>= 3) spawn cells on the OUTER RING.
	// 1. Equal angles around the circle (stratified), then jitter with Rng.
	// 2. Reject if two spawns are closer than MinSeparation cells.
	// 3. Store in SpawnCells. Later BuildPaths turns each into a path + Map.SpawnTransforms.
	//
	// Placeholder: three corners. Replace this — corners make boring paths.

	SpawnCells.Reset();
	SpawnCells.Add(FTdGridCoord(2, 2));
	SpawnCells.Add(FTdGridCoord(Resolution - 3, 2));
	SpawnCells.Add(FTdGridCoord(2, Resolution - 3));
	if (PathCount > 3)
	{
		SpawnCells.Add(FTdGridCoord(Resolution - 3, Resolution - 3));
	}
	(void)Rng;
}

void AMapGenerator::BuildPaths()
{
	Map.Paths.Reset();
	Map.SpawnTransforms.Reset();

	for (const FTdGridCoord& Start : SpawnCells)
	{
		FTdPath Path;
		if (FindPathAStar(Start, Map.TowerCell, Path) && Path.Cells.Num() > 1)
		{
			Map.Paths.Add(Path);
			const FVector StartWorld = Path.Waypoints.Num() > 0 ? Path.Waypoints[0] : FVector::ZeroVector;
			Map.SpawnTransforms.Add(FTransform(StartWorld));
		}
	}
}

bool AMapGenerator::FindPathAStar(const FTdGridCoord& Start, const FTdGridCoord& Goal, FTdPath& OutPath) const
{
	OutPath = FTdPath();

	// TODO: Classic A* on the grid. Cite Hart, Nilsson, Raphael 1968 (IEEE).
	//
	// Open set: TArray or TSet of FTdGridCoord, pick lowest F = G + H.
	// Closed set: TSet<FTdGridCoord>.
	// Parent: TMap<FTdGridCoord, FTdGridCoord>.
	// GScore: TMap<FTdGridCoord, float>.
	//
	// Neighbours: TdGrid::Neighbours4 (prefer 4-connected for Part 1).
	// Tentative G = GScore[Current] + StepCost(Current, Neighbour).
	// H = Heuristic(Neighbour, Goal).
	//
	// Reconstruct: walk Parent from Goal to Start, reverse, fill OutPath.Cells.
	// Then for each cell, OutPath.Waypoints.Add(TdGrid::CellCentre(...)).
	// Lift waypoints slightly above the road so enemies do not clip the mesh.
	//
	// Return false if the open set empties — then your height costs are too hostile
	// or the spawn is boxed in. Relax StepCost, do not fake a straight line.

	(void)Start;
	(void)Goal;
	return false;
}

float AMapGenerator::StepCost(const FTdGridCoord& From, const FTdGridCoord& To) const
{
	// TODO: 1 + k * |height delta| + j * wander.
	// k punishes cliffs (roads hug contours).
	// j (a stored noise value per cell) stops perfectly radial spokes.
	(void)From;
	(void)To;
	return 1.f;
}

float AMapGenerator::Heuristic(const FTdGridCoord& From, const FTdGridCoord& To) const
{
	// Manhattan is admissible for 4-connected grids.
	return static_cast<float>(FMath::Abs(From.X - To.X) + FMath::Abs(From.Y - To.Y));
}

void AMapGenerator::CarvePaths()
{
	// TODO:
	// 1. For every cell on every path, set Tags = Path and lower Height into a road band.
	// 2. Smooth a 1-cell bank so the road is not a knife edge.
	// 3. Flatten the 3x3 tower pad, tag TowerPad.
	// 4. Remaining cells: if slope (max neighbour height delta) is below a threshold
	//    -> Buildable, else Blocked.
	//
	// Tags, not materials, decide placement later.
}

void AMapGenerator::ExtractSlots()
{
	Map.Slots.Reset();

	// TODO:
	// Walk every Buildable cell. Keep it if it is adjacent to at least one Path cell,
	// slope is legal, and it is not already a slot neighbour (spacing).
	// Cap at MaxSlots (8-14). Shuffle with the seed so the same seed is stable
	// but you do not always pick the first N in scan order.
	//
	// Fill FTdSlotData: Cell, WorldTransform, HeightAdvantage = world Z.
	// HeightAdvantage is how you make generation TACTICAL (extra defender range).
}

void AMapGenerator::BuildMesh()
{
	// TODO: Runtime mesh. This is the brief's "mesh generated at runtime".
	//
	// Vertices: (Resolution+1) x (Resolution+1) at cell CORNERS.
	//   X = Col * CellSize, Y = Row * CellSize
	//   Z = average of the (up to 4) adjacent cell heights, or sample the field.
	//
	// Two triangles per quad, CCW from above:
	//   (C,R) (C+1,R) (C,R+1)
	//   (C+1,R) (C+1,R+1) (C,R+1)
	//
	// Normals: per-triangle cross product, accumulate at vertices, then Normalize.
	// UVs: U = Col / Resolution, V = Row / Resolution. Do not skip — Part 3 shaders need them.
	// Vertex colours (optional): Path = dirt, Buildable = grass, Blocked = rock.
	//
	// TerrainMesh->CreateMeshSection(0, Verts, Tris, Normals, UVs, Colors, Tangents, true);
	// Last argument true = collision.
	//
	// Then apply a material. Two materials (road vs ground) can wait until Day 8;
	// vertex colour in one material is enough to read the map on Day 4.
}
