// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "InputCoreTypes.h"

/**
 * @brief Slate input preprocessor that captures the next key or mouse button for rebinding.
 *
 * It runs ahead of CommonUI, the viewport and the game, and swallows every button, axis and wheel
 * event while registered, so a pressed key never also navigates the menu, triggers the back action
 * or reaches gameplay. Each key-down is reported through OnKeyPressed; the owner then either keeps
 * listening or calls FinishAfterRelease, which keeps swallowing input until that key is released
 * (so its key-up doesn't leak either) and then unregisters the processor. If that release is missed
 * (the app lost focus, the mouse was let go outside the window), Tick stops waiting for it.
 */
class FKeyCaptureInputProcessor : public IInputProcessor, public TSharedFromThis<FKeyCaptureInputProcessor>
{
public:
	DECLARE_DELEGATE_OneParam(FOnKeyPressed, const FKey& /*Key*/);

	/** Fired for each fresh key or mouse button press while capturing. */
	FOnKeyPressed OnKeyPressed;

	/** Registers the processor ahead of every other preprocessor. */
	void Start();

	/** Stops reporting presses and unregisters once ReleasedKey is let go. */
	void FinishAfterRelease(const FKey& ReleasedKey);

	/** Unregisters immediately. */
	void Stop();

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override;
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override { return true; }
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	virtual bool HandleMouseButtonUpEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent) override { return true; }
	virtual const TCHAR* GetDebugName() const override { return TEXT("InfiniteHorrorKeyCapture"); }

private:
	void HandlePressed(const FKey& Key);
	void HandleReleased(const FKey& Key);

	bool bRegistered = false;
	bool bFinishing = false;
	FKey KeyToRelease;

	/** Real time spent waiting for KeyToRelease. */
	float FinishingSeconds = 0.0f;

	/** Longest wait for a key or gamepad release; holding the key longer lets its release through. */
	static constexpr float MaxFinishingSeconds = 3.0f;
};
