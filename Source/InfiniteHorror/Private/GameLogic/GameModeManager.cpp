// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "GameLogic/GameModeManager.h"
#include "GameLogic/GameSettings.h"
#include "GameLogic/HUDWidget.h"
#include "UI/SLoadingScreen.h"
#include "World/PatchStreamingManager.h"
#include "InfiniteHorrorLog.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "AssetCompilingManager.h"
#include "ContentStreaming.h"
#include "ShaderCompiler.h"
#include "TimerManager.h"

namespace
{
	/** Above every UMG widget the game adds to the viewport, including the HUD. */
	constexpr int32 LoadingOverlayZOrder = 10000;
}

void AGameModeManager::BeginPlay()
{
	Super::BeginPlay();

	// Added here so it is already up when the movie player's loading screen ends.
	APatchStreamingManager* PatchManager = FindPatchStreamingManager();
	if (PatchManager && !PatchManager->AreInitialPatchesLoaded())
	{
		ShowLoadingOverlay();
		PatchManager->OnInitialPatchesLoaded.AddUniqueDynamic(this, &AGameModeManager::OnInitialPatchesLoaded);
	}

	if (GEngine)
	{
		GameSettings = Cast<UGameSettings>(GEngine->GetGameUserSettings());
	}

	if (GameSettings)
	{
		// Set the game difficulty to a random value. This is just for testing purposes
		// TODO: Remove this code and set the difficulty based on user input
		EDifficulty RandomDifficulty = StaticCast<EDifficulty>(FMath::RandRange(1, 3));
		FString InfoMessage = FString::Printf(TEXT("Difficulty set to %d"), StaticCast<int>(RandomDifficulty));
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, InfoMessage);
		GameSettings->SetGameDifficulty(RandomDifficulty);
	}
	else
	{
		UE_LOG(LogInfiniteHorror, Error, TEXT("GameUserSettings is not a UGameSettings. Set GameUserSettingsClassName=/Script/InfiniteHorror.GameSettings under [/Script/Engine.Engine] in DefaultEngine.ini."));
	}

	if (UIWidgetBP)
	{
		UUserWidget* Widget = CreateWidget<UUserWidget>(GetWorld(), UIWidgetBP);
		if (Widget)
		{
			Widget->AddToViewport(UIWidgetZOrder);
		}
	}
}

void AGameModeManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(RenderSettleTimerHandle);
	SetPlayersInputBlocked(false);
	HideLoadingOverlay();
	Super::EndPlay(EndPlayReason);
}

void AGameModeManager::ShowLoadingOverlay()
{
	UGameViewportClient* GameViewport = GetWorld()->GetGameViewport();
	if (GameViewport && !LoadingOverlay.IsValid())
	{
		LoadingOverlay = SNew(SLoadingScreen);
		GameViewport->AddViewportWidgetContent(LoadingOverlay.ToSharedRef(), LoadingOverlayZOrder);
		UE_LOG(LogInfiniteHorror, Log, TEXT("%s: Loading overlay shown while the initial terrain loads."), *GetName());
	}
}

void AGameModeManager::HideLoadingOverlay()
{
	if (LoadingOverlay.IsValid())
	{
		if (UGameViewportClient* GameViewport = GetWorld()->GetGameViewport())
		{
			GameViewport->RemoveViewportWidgetContent(LoadingOverlay.ToSharedRef());
		}
		LoadingOverlay.Reset();
		UE_LOG(LogInfiniteHorror, Log, TEXT("%s: Loading overlay removed."), *GetName());
	}
}

void AGameModeManager::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	APatchStreamingManager* PatchManager = FindPatchStreamingManager();
	if (!PatchManager || PatchManager->AreInitialPatchesLoaded())
	{
		Super::HandleStartingNewPlayer_Implementation(NewPlayer);
		return;
	}

	if (const AActor* StartSpot = FindPlayerStart(NewPlayer))
	{
		PatchManager->RequestInitialLoad(StartSpot->GetActorLocation());
	}

	PlayersWaitingForTerrain.AddUnique(NewPlayer);
	PatchManager->OnInitialPatchesLoaded.AddUniqueDynamic(this, &AGameModeManager::OnInitialPatchesLoaded);
}

void AGameModeManager::OnInitialPatchesLoaded()
{
	TArray<TObjectPtr<APlayerController>> Players = MoveTemp(PlayersWaitingForTerrain);
	PlayersWaitingForTerrain.Reset();

	// Terrain and its collision are in the world now, so spawning is safe. Spawn behind the overlay
	// so the streaming systems prioritise the player's actual view before it is revealed.
	for (APlayerController* Player : Players)
	{
		if (IsValid(Player))
		{
			Super::HandleStartingNewPlayer_Implementation(Player);
			PlayersBehindOverlay.AddUnique(Player);
		}
	}

	BeginRenderSettle();
}

void AGameModeManager::BeginRenderSettle()
{
	if (!LoadingOverlay.IsValid())
	{
		PlayersBehindOverlay.Reset();
		return;
	}

	SetPlayersInputBlocked(true);
	RenderSettleStartTime = FPlatformTime::Seconds();
	RenderIdleSinceTime = -1.0;
	GetWorldTimerManager().SetTimer(RenderSettleTimerHandle, this, &AGameModeManager::PollRenderSettle, 0.1f, true);
}

void AGameModeManager::PollRenderSettle()
{
	const double Now = FPlatformTime::Seconds();
	const double Elapsed = Now - RenderSettleStartTime;

	FString PendingReason;
	const bool bPending = IsRenderWorkPending(PendingReason);
	if (bPending)
	{
		RenderIdleSinceTime = -1.0;
	}
	else if (RenderIdleSinceTime < 0.0)
	{
		RenderIdleSinceTime = Now;
	}

	const bool bSettled = !bPending && Elapsed >= MinRenderSettleTime && (Now - RenderIdleSinceTime) >= RenderSettleStableTime;
	const bool bTimedOut = MaxRenderSettleTime > 0.0f && Elapsed >= MaxRenderSettleTime;
	if (!bSettled && !bTimedOut)
	{
		return;
	}

	if (bSettled)
	{
		UE_LOG(LogInfiniteHorror, Log, TEXT("%s: Rendering settled %.2fs after spawn."), *GetName(), Elapsed);
	}
	else
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: Rendering not settled after %.1fs (%s); removing the loading overlay anyway."),
			*GetName(), Elapsed, *PendingReason);
	}

	GetWorldTimerManager().ClearTimer(RenderSettleTimerHandle);
	SetPlayersInputBlocked(false);
	HideLoadingOverlay();
}

bool AGameModeManager::IsRenderWorkPending(FString& OutReason)
{
	// Texture and mesh LOD streaming requests that have not been fulfilled yet.
	const int32 WantingResources = IStreamingManager::Get().GetNumWantingResources();
	if (WantingResources > 0)
	{
		OutReason = FString::Printf(TEXT("%d streaming resources pending"), WantingResources);
		return true;
	}

	// In the editor, meshes and textures that are still building render as placeholders and
	// materials fall back to the default material until their shaders compile. Both get much
	// slower under memory pressure. Both are no-ops in cooked builds.
	const int32 CompilingAssets = FAssetCompilingManager::Get().GetNumRemainingAssets();
	if (CompilingAssets > 0)
	{
		OutReason = FString::Printf(TEXT("%d assets compiling"), CompilingAssets);
		return true;
	}

	if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling())
	{
		OutReason = FString::Printf(TEXT("%d shader jobs remaining"), GShaderCompilingManager->GetNumRemainingJobs());
		return true;
	}

	OutReason.Reset();
	return false;
}

void AGameModeManager::SetPlayersInputBlocked(bool bBlocked)
{
	for (APlayerController* Player : PlayersBehindOverlay)
	{
		if (IsValid(Player))
		{
			// Ref-counted by the controller, so each block must be paired with one unblock.
			Player->SetIgnoreMoveInput(bBlocked);
			Player->SetIgnoreLookInput(bBlocked);
		}
	}

	if (!bBlocked)
	{
		PlayersBehindOverlay.Reset();
	}
}

APatchStreamingManager* AGameModeManager::FindPatchStreamingManager() const
{
	return Cast<APatchStreamingManager>(UGameplayStatics::GetActorOfClass(GetWorld(), APatchStreamingManager::StaticClass()));
}



