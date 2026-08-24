#include "TdGameMode.h"
#include "TdGameState.h"
#include "TdPawn.h"
#include "TdPlayerController.h"
#include "Terrain/MapGenerator.h"
#include "Actors/EnemySpawner.h"
#include "Actors/Enemy.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ATdGameMode::ATdGameMode()
{
	GameStateClass = ATdGameState::StaticClass();
	DefaultPawnClass = ATdPawn::StaticClass();
	PlayerControllerClass = ATdPlayerController::StaticClass();
}

void ATdGameMode::BeginPlay()
{
	Super::BeginPlay();
	StartNewMatch();
}

void ATdGameMode::StartNewMatch()
{
	UWorld* World = GetWorld();
	ATdGameState* GS = GetGameState<ATdGameState>();
	if (!World || !GS)
	{
		return;
	}

	GS->Gold = StartingGold;
	GS->Kills = 0;
	GS->MatchTime = 0.f;
	GS->Seed = FMath::Rand();
	GS->MatchState = ETdMatchState::Playing;
	UGameplayStatics::SetGamePaused(this, false);

	if (!Generator && GeneratorClass)
	{
		FActorSpawnParameters Params;
		Params.Owner = this;
		Generator = World->SpawnActor<AMapGenerator>(GeneratorClass, FTransform::Identity, Params);
	}

	if (Generator)
	{
		Generator->GenerateWorld(GS->Seed);

		TArray<AActor*> Spawners;
		UGameplayStatics::GetAllActorsOfClass(World, AEnemySpawner::StaticClass(), Spawners);
		for (AActor* Actor : Spawners)
		{
			if (AEnemySpawner* Spawner = Cast<AEnemySpawner>(Actor))
			{
				Spawner->StartSpawning(EnemyClass, StarterEnemy, SpawnInterval);
			}
		}
	}
}

void ATdGameMode::RestartMatch()
{
	// New seed, new map. This is the brief's "different every time you start a new game."
	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), Enemies);
	for (AActor* E : Enemies)
	{
		E->Destroy();
	}

	StartNewMatch();
}

void ATdGameMode::SetPausedMatch(bool bPause)
{
	if (ATdGameState* GS = GetGameState<ATdGameState>())
	{
		if (GS->MatchState == ETdMatchState::GameOver)
		{
			return;
		}
		GS->MatchState = bPause ? ETdMatchState::Paused : ETdMatchState::Playing;
	}
	UGameplayStatics::SetGamePaused(this, bPause);
}

void ATdGameMode::NotifyTowerDestroyed()
{
	if (ATdGameState* GS = GetGameState<ATdGameState>())
	{
		GS->MatchState = ETdMatchState::GameOver;
	}

	TArray<AActor*> Spawners;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemySpawner::StaticClass(), Spawners);
	for (AActor* Actor : Spawners)
	{
		if (AEnemySpawner* Spawner = Cast<AEnemySpawner>(Actor))
		{
			Spawner->StopSpawning();
		}
	}

	// TODO (Day 7): show a game-over UMG widget (survived time, kills, Restart button).
}
