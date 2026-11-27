// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "KeyCaptureInputProcessor.h"
#include "Framework/Application/SlateApplication.h"

void FKeyCaptureInputProcessor::Start()
{
	bFinishing = false;
	KeyToRelease = FKey();
	if (!bRegistered && FSlateApplication::IsInitialized())
	{
		// Index 0: ahead of CommonInput's preprocessor too, so the active input device doesn't flip
		// (and re-label the bindings) while the player is choosing a key.
		bRegistered = FSlateApplication::Get().RegisterInputPreProcessor(AsShared(), 0);
	}
}

void FKeyCaptureInputProcessor::FinishAfterRelease(const FKey& ReleasedKey)
{
	bFinishing = true;
	KeyToRelease = ReleasedKey;
	FinishingSeconds = 0.0f;
}

void FKeyCaptureInputProcessor::Stop()
{
	bFinishing = false;
	if (bRegistered && FSlateApplication::IsInitialized())
	{
		// Safe from inside an input handler: Slate defers the removal until it finishes iterating.
		FSlateApplication::Get().UnregisterInputPreProcessor(AsShared());
	}
	bRegistered = false;
}

void FKeyCaptureInputProcessor::Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor)
{
	if (!bFinishing)
	{
		return;
	}

	// Never leave every input swallowed because a release didn't arrive:
	// - focus moved to another app (alt-tab mid-press), so the release goes elsewhere;
	// - a mouse button Slate no longer considers held (let go outside the window);
	// - anything else, after a short timeout. Slate tracks pressed mouse buttons but not keys.
	FinishingSeconds += DeltaTime;
	const bool bMouseReleased = KeyToRelease.IsMouseButton() && !SlateApp.GetPressedMouseButtons().Contains(KeyToRelease);
	if (!SlateApp.IsActive() || bMouseReleased || FinishingSeconds >= MaxFinishingSeconds)
	{
		Stop();
	}
}

bool FKeyCaptureInputProcessor::HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
	if (!InKeyEvent.IsRepeat())
	{
		HandlePressed(InKeyEvent.GetKey());
	}
	return true;
}

bool FKeyCaptureInputProcessor::HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
	HandleReleased(InKeyEvent.GetKey());
	return true;
}

bool FKeyCaptureInputProcessor::HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
	HandlePressed(MouseEvent.GetEffectingButton());
	return true;
}

bool FKeyCaptureInputProcessor::HandleMouseButtonUpEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
	HandleReleased(MouseEvent.GetEffectingButton());
	return true;
}

bool FKeyCaptureInputProcessor::HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
	// The second press of a quick double click arrives as a double-click rather than a button-down.
	HandlePressed(MouseEvent.GetEffectingButton());
	return true;
}

void FKeyCaptureInputProcessor::HandlePressed(const FKey& Key)
{
	if (!bFinishing)
	{
		// Keep this alive through the callback, which may Stop() and drop the owner's reference.
		TSharedRef<FKeyCaptureInputProcessor> KeepAlive = AsShared();
		if (!OnKeyPressed.ExecuteIfBound(Key))
		{
			// The owner is gone; never keep swallowing input on its behalf.
			Stop();
		}
	}
}

void FKeyCaptureInputProcessor::HandleReleased(const FKey& Key)
{
	if (bFinishing && Key == KeyToRelease)
	{
		Stop();
	}
}
