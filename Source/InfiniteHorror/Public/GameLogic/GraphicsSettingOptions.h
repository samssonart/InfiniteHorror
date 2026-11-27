// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameLogic/GraphicsSettingsState.h"
#include "GraphicsSettingOptions.generated.h"

/** Scalability groups of UGameUserSettings. What each level means is tuned in DefaultScalability.ini. */
UENUM(BlueprintType)
enum class EGraphicsQualityGroup : uint8
{
	ViewDistance		UMETA(DisplayName = "View Distance"),
	AntiAliasing		UMETA(DisplayName = "Anti-Aliasing Quality"),
	Shadows				UMETA(DisplayName = "Shadows"),
	GlobalIllumination	UMETA(DisplayName = "Global Illumination"),
	Reflections			UMETA(DisplayName = "Reflections"),
	PostProcess			UMETA(DisplayName = "Post Processing"),
	Textures			UMETA(DisplayName = "Textures"),
	Effects				UMETA(DisplayName = "Effects"),
	Foliage				UMETA(DisplayName = "Foliage"),
	Shading				UMETA(DisplayName = "Shading"),
	Landscape			UMETA(DisplayName = "Landscape"),
};

/** Hardware or project features an option or a single choice needs. */
UENUM(BlueprintType)
enum class EGraphicsFeature : uint8
{
	None,
	/** Lumen global illumination and reflections. */
	Lumen,
	/** Ray tracing enabled in the project and supported by the GPU and RHI. */
	HardwareRayTracing,
	/** The forward renderer (needed by MSAA). */
	ForwardShading,
	/** A windowed mode (not available on every platform). */
	WindowedModes,
};

/**
 * Holds while a console variable has one of the listed values. The value checked is the effective one for
 * the pending settings, including what the pending scalability levels will set it to
 * (UGraphicsSettingOption::GetEffectiveConsoleVariable).
 */
USTRUCT(BlueprintType)
struct FGraphicsOptionCondition
{
	GENERATED_BODY()

	FGraphicsOptionCondition() = default;
	FGraphicsOptionCondition(FName InConsoleVariable, const TArray<int32>& InValues)
		: ConsoleVariable(InConsoleVariable), Values(InValues)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics")
	FName ConsoleVariable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics")
	TArray<int32> Values;

	bool IsMet(const FGraphicsSettingsState& State) const;
};

/** Holds while every one of its conditions holds. Lists of these hold when any one of them does. */
USTRUCT(BlueprintType)
struct FGraphicsOptionConditionGroup
{
	GENERATED_BODY()

	FGraphicsOptionConditionGroup() = default;
	FGraphicsOptionConditionGroup(const TArray<FGraphicsOptionCondition>& InAllOf)
		: AllOf(InAllOf)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics")
	TArray<FGraphicsOptionCondition> AllOf;

	bool IsMet(const FGraphicsSettingsState& State) const;

	/** True when Groups is empty or any group holds. */
	static bool IsAnyMet(const TArray<FGraphicsOptionConditionGroup>& Groups, const FGraphicsSettingsState& State);
};

/** One choice of a console variable option. */
USTRUCT(BlueprintType)
struct FGraphicsOptionChoice
{
	GENERATED_BODY()

	FGraphicsOptionChoice() = default;
	FGraphicsOptionChoice(const FText& InLabel, int32 InValue, EGraphicsFeature InRequiredFeature = EGraphicsFeature::None)
		: Label(InLabel), Value(InValue), RequiredFeature(InRequiredFeature)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics")
	int32 Value = 0;

	/** The choice is left out when this feature isn't available. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics")
	EGraphicsFeature RequiredFeature = EGraphicsFeature::None;

	/**
	 * If set, the choice only takes effect while one of these holds (Lumen needs GI or reflection quality
	 * high enough to allow it). Otherwise it can still be picked, but shows InactiveLabel.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics")
	TArray<FGraphicsOptionConditionGroup> ActiveWhenAny;

	/** Shown instead of Label while ActiveWhenAny doesn't hold, e.g. "Lumen (off at this GI quality)". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics")
	FText InactiveLabel;
};

/**
 * @brief One line of the graphics settings page: a name and a list of choices, read from and written to
 * a FGraphicsSettingsState. Subclasses adapt one kind of setting; the page treats them all alike.
 *
 * Options are instanced, so a page Blueprint can list, configure and order them in its defaults. A page
 * with no options listed uses CreateDefaultOptions, the full set of built-in engine settings.
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class INFINITEHORROR_API UGraphicsSettingOption : public UObject
{
	GENERATED_BODY()

public:
	/** Name shown next to the choices. */
	const FText& GetDisplayName() const { return DisplayName; }

	/**
	 * @brief Whether this hardware/platform can use the option at all. Unsupported options get no row,
	 * rather than a greyed-out one.
	 */
	virtual bool IsSupported() const;

	/** Whether the option means anything with the other pending values (resolution in borderless mode doesn't). */
	virtual bool IsRelevant(const FGraphicsSettingsState& State) const { return true; }

	/** Labels of the choices for the given state. */
	virtual void GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const PURE_VIRTUAL(UGraphicsSettingOption::GetChoiceLabels, );

	/** Index into GetChoiceLabels of the state's current value. */
	virtual int32 GetSelectedIndex(const FGraphicsSettingsState& State) const PURE_VIRTUAL(UGraphicsSettingOption::GetSelectedIndex, return 0;);

	/** Writes the choice at Index into the state. */
	virtual void SelectIndex(FGraphicsSettingsState& State, int32 Index) const PURE_VIRTUAL(UGraphicsSettingOption::SelectIndex, );

	/** Whether Feature is available on this machine. */
	static bool IsFeatureSupported(EGraphicsFeature Feature);

	/**
	 * @brief The value a console variable will have once State is applied: the state's own override if it
	 * has one; else what the state's scalability levels set it to (read from the scalability ini, as the
	 * engine does), unless something with higher priority than scalability already set it; else its
	 * current value.
	 */
	static int32 GetEffectiveConsoleVariable(const FGraphicsSettingsState& State, FName Name);

	/**
	 * @brief Creates every built-in engine graphics option this machine supports, in display order:
	 * display mode, frame pacing and upscaling, the overall preset and each scalability group, then the
	 * lighting method switches.
	 */
	static void CreateDefaultOptions(UObject* Outer, TArray<TObjectPtr<UGraphicsSettingOption>>& OutOptions);

	/** Sets the display name; for options created in code. */
	void SetDisplayName(const FText& InDisplayName) { DisplayName = InDisplayName; }

protected:
	/** Name shown next to the choices. */
	UPROPERTY(EditAnywhere, Category = "Option")
	FText DisplayName;

	/** The whole option is hidden without this feature. */
	UPROPERTY(EditAnywhere, Category = "Option")
	EGraphicsFeature RequiredFeature = EGraphicsFeature::None;

	/** Index of Value in Values, appending it (with Label) when it isn't one of them. */
	static int32 FindOrAppend(TArray<int32>& Values, TArray<FText>& Labels, int32 Value, const FText& Label);
};

/** Sets every scalability group to the same level. Shows "Custom" when the groups differ. */
UCLASS(meta = (DisplayName = "Overall Quality"))
class INFINITEHORROR_API UOverallQualityOption : public UGraphicsSettingOption
{
	GENERATED_BODY()

public:
	UOverallQualityOption();

	virtual void GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const override;
	virtual int32 GetSelectedIndex(const FGraphicsSettingsState& State) const override;
	virtual void SelectIndex(FGraphicsSettingsState& State, int32 Index) const override;

private:
	static int32 GetLevelCount();
};

/** One scalability group, with as many levels as the scalability settings define for it. */
UCLASS(meta = (DisplayName = "Scalability Group"))
class INFINITEHORROR_API UScalabilityGroupOption : public UGraphicsSettingOption
{
	GENERATED_BODY()

public:
	/** Sets the group and, when DisplayName is empty, names the option after it. */
	void SetGroup(EGraphicsQualityGroup InGroup);

	virtual void GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const override;
	virtual int32 GetSelectedIndex(const FGraphicsSettingsState& State) const override;
	virtual void SelectIndex(FGraphicsSettingsState& State, int32 Index) const override;

	/** The level field of a group in the quality levels. */
	static int32 Scalability::FQualityLevels::* GetGroupField(EGraphicsQualityGroup Group);

	/** The group's section name in the scalability ini, without the level ("ShadowQuality"). */
	static const TCHAR* GetIniSectionName(EGraphicsQualityGroup Group);

	/** Display name of a quality level (Low, Medium...). */
	static FText GetLevelName(int32 Level);

private:
	UPROPERTY(EditAnywhere, Category = "Option")
	EGraphicsQualityGroup Group = EGraphicsQualityGroup::ViewDistance;

	int32 GetLevelCount() const;
};

/** Fullscreen, windowed fullscreen (borderless) or windowed. */
UCLASS(meta = (DisplayName = "Window Mode"))
class INFINITEHORROR_API UWindowModeOption : public UGraphicsSettingOption
{
	GENERATED_BODY()

public:
	UWindowModeOption();

	virtual void GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const override;
	virtual int32 GetSelectedIndex(const FGraphicsSettingsState& State) const override;
	virtual void SelectIndex(FGraphicsSettingsState& State, int32 Index) const override;

private:
	static void GetModes(TArray<EWindowMode::Type>& OutModes);
};

/** Screen resolution, from the resolutions the display supports for the pending window mode. */
UCLASS(meta = (DisplayName = "Resolution"))
class INFINITEHORROR_API UResolutionOption : public UGraphicsSettingOption
{
	GENERATED_BODY()

public:
	UResolutionOption();

	/** Borderless always uses the desktop resolution. */
	virtual bool IsRelevant(const FGraphicsSettingsState& State) const override;
	virtual void GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const override;
	virtual int32 GetSelectedIndex(const FGraphicsSettingsState& State) const override;
	virtual void SelectIndex(FGraphicsSettingsState& State, int32 Index) const override;

private:
	static void GetResolutions(const FGraphicsSettingsState& State, TArray<FIntPoint>& OutResolutions);
};

/** On/off settings of UGameUserSettings. */
UENUM(BlueprintType)
enum class EGraphicsToggle : uint8
{
	VSync				UMETA(DisplayName = "VSync"),
	DynamicResolution	UMETA(DisplayName = "Dynamic Resolution"),
};

/** An on/off setting of UGameUserSettings. */
UCLASS(meta = (DisplayName = "Toggle"))
class INFINITEHORROR_API UToggleGraphicsOption : public UGraphicsSettingOption
{
	GENERATED_BODY()

public:
	/** Sets the setting and, when DisplayName is empty, names the option after it. */
	void SetToggle(EGraphicsToggle InToggle);

	virtual void GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const override;
	virtual int32 GetSelectedIndex(const FGraphicsSettingsState& State) const override;
	virtual void SelectIndex(FGraphicsSettingsState& State, int32 Index) const override;

private:
	UPROPERTY(EditAnywhere, Category = "Option")
	EGraphicsToggle Toggle = EGraphicsToggle::VSync;

	bool& GetValue(FGraphicsSettingsState& State) const;
};

/** Frame rate cap, from a list of limits. */
UCLASS(meta = (DisplayName = "Frame Rate Limit"))
class INFINITEHORROR_API UFrameRateLimitOption : public UGraphicsSettingOption
{
	GENERATED_BODY()

public:
	UFrameRateLimitOption();

	virtual void GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const override;
	virtual int32 GetSelectedIndex(const FGraphicsSettingsState& State) const override;
	virtual void SelectIndex(FGraphicsSettingsState& State, int32 Index) const override;

private:
	/** Frames per second; 0 is unlimited. */
	UPROPERTY(EditAnywhere, Category = "Option")
	TArray<int32> Limits;

	void GetChoices(const FGraphicsSettingsState& State, TArray<int32>& OutValues, TArray<FText>& OutLabels) const;
};

/** Resolution scale (screen percentage the scene renders at before upscaling). */
UCLASS(meta = (DisplayName = "Resolution Scale"))
class INFINITEHORROR_API UResolutionScaleOption : public UGraphicsSettingOption
{
	GENERATED_BODY()

public:
	UResolutionScaleOption();

	virtual void GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const override;
	virtual int32 GetSelectedIndex(const FGraphicsSettingsState& State) const override;
	virtual void SelectIndex(FGraphicsSettingsState& State, int32 Index) const override;

private:
	/** Percentages; 0 is automatic (the project's default screen percentage for the upscaler in use). */
	UPROPERTY(EditAnywhere, Category = "Option")
	TArray<int32> Percentages;

	void GetChoices(const FGraphicsSettingsState& State, TArray<int32>& OutValues, TArray<FText>& OutLabels) const;
};

/**
 * @brief A console variable with a list of values, for runtime switches that aren't scalability
 * groups, such as the global illumination and reflection methods or the anti-aliasing method.
 */
UCLASS(meta = (DisplayName = "Console Variable"))
class INFINITEHORROR_API UConsoleVariableOption : public UGraphicsSettingOption
{
	GENERATED_BODY()

public:
	/** Configures the option; for options created in code. */
	void Setup(FName InConsoleVariable, const TArray<FGraphicsOptionChoice>& InChoices, EGraphicsFeature InRequiredFeature = EGraphicsFeature::None);

	/** Shows the option while all of these conditions hold. Each call adds an alternative (OR). */
	void AddRelevanceCondition(const TArray<FGraphicsOptionCondition>& AllOf);

	/** Hidden when the variable doesn't exist or fewer than two choices are available. */
	virtual bool IsSupported() const override;
	virtual bool IsRelevant(const FGraphicsSettingsState& State) const override;
	virtual void GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const override;
	virtual int32 GetSelectedIndex(const FGraphicsSettingsState& State) const override;
	virtual void SelectIndex(FGraphicsSettingsState& State, int32 Index) const override;

private:
	UPROPERTY(EditAnywhere, Category = "Option")
	FName ConsoleVariable;

	UPROPERTY(EditAnywhere, Category = "Option", meta = (TitleProperty = "Label"))
	TArray<FGraphicsOptionChoice> Choices;

	/** If set, the option only shows while at least one of these holds. */
	UPROPERTY(EditAnywhere, Category = "Option")
	TArray<FGraphicsOptionConditionGroup> RelevantWhenAny;

	void GetAvailableChoices(TArray<const FGraphicsOptionChoice*>& OutChoices) const;
	void GetChoices(const FGraphicsSettingsState& State, TArray<int32>& OutValues, TArray<FText>& OutLabels) const;
};
