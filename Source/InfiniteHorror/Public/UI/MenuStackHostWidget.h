// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "MenuStackHostWidget.generated.h"

class UCommonActivatableWidgetStack;

/**
 * @brief Full-screen widget whose only content is an activatable widget stack, built in C++ so it
 * needs no UMG asset. Hosts menus that can open further screens, such as pause -> settings.
 */
UCLASS()
class INFINITEHORROR_API UMenuStackHostWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * @brief The stack that menus are pushed onto. Valid once the widget is initialized.
	 */
	UCommonActivatableWidgetStack* GetStack() const { return Stack; }

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UCommonActivatableWidgetStack> Stack;
};
