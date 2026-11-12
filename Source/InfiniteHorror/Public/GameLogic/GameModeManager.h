// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

// GameModeManager.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameModeManager.generated.h"

class UGameSettings;
class UHUDWidget;
class APatchStreamingManager;

/**
 * @brief Custom implementation of the game mode manager.
 */
UCLASS()
class INFINITEHORROR_API AGameModeManager : public AGameModeBase
{
    GENERATED_BODY()

public:
    /**
     * @brief Defers pawn spawning until the initial terrain patches around the player start are loaded.
     * @param NewPlayer The player controller that is ready to enter the game.
     */
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

protected:
    /**
     * @brief Called when the game starts or when the actor is spawned.
     */
    virtual void BeginPlay() override;

    /**
     * @brief Removes the loading overlay if it is still showing when the map ends.
     * @param EndPlayReason Why the actor is leaving play.
     */
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    /**
     * @brief Spawns pawns for every player that was waiting on terrain streaming, then keeps the
     * loading overlay up until rendering has settled around them.
     */
    UFUNCTION()
    void OnInitialPatchesLoaded();

public:
    /**
     * @brief Blueprint class reference for the UI widget controller.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
    TSubclassOf<UHUDWidget> UIWidgetBP;

    /**
     * @brief Viewport Z-order of the HUD. Kept above the pause menu (AMainCharacterController::PauseMenuZOrder)
     * so the HUD stays fully visible over the menu's backdrop.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
    int32 UIWidgetZOrder = 200;

    /**
     * @brief Pointer to the GameSettings instance.
     */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Settings")
    TObjectPtr<UGameSettings> GameSettings;

    /**
     * @brief Minimum seconds the loading overlay stays up after the players spawn, so streaming
     * (Nanite pages, texture mips) can start around their real view before the overlay drops.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading", meta = (ClampMin = "0.0"))
    float MinRenderSettleTime = 0.5f;

    /**
     * @brief Seconds that streaming and asset/shader compilation must stay idle before the overlay is removed.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading", meta = (ClampMin = "0.0"))
    float RenderSettleStableTime = 0.3f;

    /**
     * @brief Upper bound in seconds on the render-settle wait. The terrain and its collision already
     * exist at this point, so lifting the overlay early can only cause visual pop, not falling.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loading", meta = (ClampMin = "0.0"))
    float MaxRenderSettleTime = 15.0f;

private:
    APatchStreamingManager* FindPatchStreamingManager() const;
    void ShowLoadingOverlay();
    void HideLoadingOverlay();
    void BeginRenderSettle();
    void PollRenderSettle();
    static bool IsRenderWorkPending(FString& OutReason);
    void SetPlayersInputBlocked(bool bBlocked);

    /* Players whose input is blocked while the overlay hides the settle phase. */
    UPROPERTY(Transient)
    TArray<TObjectPtr<APlayerController>> PlayersBehindOverlay;

    FTimerHandle RenderSettleTimerHandle;
    double RenderSettleStartTime = 0.0;
    double RenderIdleSinceTime = -1.0;

    UPROPERTY(Transient)
    TArray<TObjectPtr<APlayerController>> PlayersWaitingForTerrain;

    /* Covers the world from the end of the map load until the initial terrain is ready. */
    TSharedPtr<SWidget> LoadingOverlay;
};
