// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/FrontEndRootWidget.h"
#include "CommonActivatableWidget.h"
#include "UI/ButtonMenuWidget.h"
#include "InfiniteHorror/GameManager.h"
#include "InfiniteHorrorLog.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UFrontEndRootWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (bFlowStarted)
	{
		return;
	}
	bFlowStarted = true;

	// The game instance outlives map travel, so returning to the front end from a run skips the splashes.
	UGameManager* GameManager = GetGameInstance<UGameManager>();
	const bool bPlaySplashes = !GameManager || !GameManager->HaveSplashScreensPlayed();
	if (GameManager)
	{
		GameManager->MarkSplashScreensPlayed();
	}

	SplashQueue->OnDisplayedWidgetChanged().AddUObject(this, &UFrontEndRootWidget::HandleSplashDisplayChanged);

	bool bAnySplashQueued = false;
	if (bPlaySplashes)
	{
		for (const TSubclassOf<UCommonActivatableWidget>& SplashClass : SplashScreens)
		{
			bAnySplashQueued |= SplashQueue->AddWidget<UCommonActivatableWidget>(SplashClass) != nullptr;
		}
	}

	if (!bAnySplashQueued)
	{
		ShowMainMenu();
	}
}

void UFrontEndRootWidget::HandleSplashDisplayChanged(UCommonActivatableWidget* DisplayedWidget)
{
	// The queue displays nothing once its last screen has finished.
	if (!DisplayedWidget)
	{
		ShowMainMenu();
	}
}

void UFrontEndRootWidget::ShowMainMenu()
{
	if (bMainMenuShown)
	{
		return;
	}
	bMainMenuShown = true;

	UE_LOG(LogInfiniteHorror, Log, TEXT("%s: Showing the main menu."), *GetName());
	UCommonActivatableWidget* MainMenu = MainMenuClass ? MenuStack->AddWidget<UCommonActivatableWidget>(MainMenuClass) : nullptr;
	if (!MainMenu)
	{
		UE_LOG(LogInfiniteHorror, Error, TEXT("%s: MainMenuClass is not set or could not be created."), *GetName());
		return;
	}

	// Lets the main menu open screens such as Settings on top of itself.
	if (UButtonMenuWidget* MainMenuWidget = Cast<UButtonMenuWidget>(MainMenu))
	{
		MainMenuWidget->SetOwningStack(MenuStack, ModalStack);
	}
}
