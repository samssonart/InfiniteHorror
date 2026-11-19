// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MainCharacterController.generated.h"

class UCommonActivatableWidget;
class UInputAction;
class UInputMappingContext;
class UMenuStackHostWidget;
class UPauseMenuWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPauseMenuStateChanged, bool, bIsOpen);

/**
 * @brief Player controller for the main character. Owns the pause menu and the game's pause state.
 */
UCLASS()
class INFINITEHORROR_API AMainCharacterController : public APlayerController
{
	GENERATED_BODY()

public:
	/**
	 * @brief Constructor for the AMainCharacterController class.
	 */
	explicit AMainCharacterController();

	/**
	 * @brief Pauses the game and shows the pause menu.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void OpenPauseMenu();

	/**
	 * @brief Closes the pause menu and resumes the game.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ClosePauseMenu();

	/**
	 * @brief Returns whether the pause menu is currently shown.
	 * @return True if the pause menu is active.
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	bool IsPauseMenuOpen() const;

	/** Broadcast after the pause menu opens (true) or closes (false). */
	UPROPERTY(BlueprintAssignable, Category = "UI")
	FOnPauseMenuStateChanged OnPauseMenuStateChanged;

protected:
	/**
	 * @brief Hands input to the game; a menu in the previous map may have left CommonUI in menu mode.
	 */
	virtual void BeginPlay() override;

	/**
	 * @brief Binds the controller-level input actions.
	 */
	virtual void SetupInputComponent() override;

private:
	void TogglePauseMenu();

	/* Esc and gamepad Start always reach the pause menu, even after the Menu action is rebound, so a
	   player can't lock themselves out. Skipped while the action is still mapped to that key. */
	void HandleReservedPauseKey(FKey Key);
	void HandleEscapeKey() { HandleReservedPauseKey(EKeys::Escape); }
	void HandleGamepadStartKey() { HandleReservedPauseKey(EKeys::Gamepad_Special_Right); }

	/* CommonUI keeps the last applied config when no activatable widget remains, so this is explicit. */
	void ApplyGameInputConfig();

	/* Ends the pause once the stack is empty, however that happened (Resume button, back action, or the pause key). */
	void HandlePauseStackChanged(UCommonActivatableWidget* DisplayedWidget);

	/** Toggles the pause menu. Must have bTriggerWhenPaused enabled so it can also close the menu. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> PauseMenuAction;

	/** Context whose player-mappable keys are registered with the Enhanced Input user settings, so saved custom keys apply. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputMappingContext> RebindableMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UPauseMenuWidget> PauseMenuClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI", meta = (AllowPrivateAccess = "true"))
	int32 PauseMenuZOrder = 100;

	/* Holds the pause menu and screens opened from it, such as Settings. Created on first open and reused. */
	UPROPERTY(Transient)
	TObjectPtr<UMenuStackHostWidget> PauseMenuHost = nullptr;

	/* The pause menu instance currently in the stack, if any. */
	UPROPERTY(Transient)
	TObjectPtr<UPauseMenuWidget> PauseMenuWidget = nullptr;

	bool bPauseMenuOpen = false;
};
