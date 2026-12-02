// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "GameLogic/GraphicsSettingOptions.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HAL/IConsoleManager.h"
#include "RenderUtils.h"
#include "RHI.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/ConfigUtilities.h"
#include "CoreGlobals.h"
#include "Algo/AllOf.h"
#include "Algo/AnyOf.h"
#include "GameLogic/FogQuality.h"

#define LOCTEXT_NAMESPACE "GraphicsSettings"

namespace
{
	FText OffLabel() { return LOCTEXT("Off", "Off"); }
	FText OnLabel() { return LOCTEXT("On", "On"); }
	FText CustomLabel() { return LOCTEXT("Custom", "Custom"); }

	/** Display name of an enum value, used to name options after their group or toggle. */
	template <typename TEnum>
	FText EnumDisplayName(TEnum Value)
	{
		return StaticEnum<TEnum>()->GetDisplayNameTextByValue(static_cast<int64>(Value));
	}
}

// ---------------------------------------------------------------------------------------------
// UGraphicsSettingOption

bool UGraphicsSettingOption::IsSupported() const
{
	return IsFeatureSupported(RequiredFeature);
}

bool UGraphicsSettingOption::IsFeatureSupported(EGraphicsFeature Feature)
{
	switch (Feature)
	{
	case EGraphicsFeature::None:
		return true;
	case EGraphicsFeature::Lumen:
		return DoesPlatformSupportLumenGI(GMaxRHIShaderPlatform);
	case EGraphicsFeature::HardwareRayTracing:
		// Needs ray tracing enabled in the project (so the shaders exist), a GPU/RHI that supports it
		// (IsRayTracingEnabled checks GRHISupportsRayTracing), and a shader platform that can run it.
		return IsRayTracingEnabled(GMaxRHIShaderPlatform);
	case EGraphicsFeature::ForwardShading:
		return IsForwardShadingEnabled(GMaxRHIShaderPlatform);
	case EGraphicsFeature::WindowedModes:
		return FPlatformProperties::SupportsWindowedMode();
	}
	return false;
}

int32 UGraphicsSettingOption::GetEffectiveConsoleVariable(const FGraphicsSettingsState& State, FName Name)
{
	// The player's own choice is applied at game-override priority, above scalability.
	if (const int32* Override = State.ConsoleVariables.Find(Name))
	{
		return *Override;
	}

	IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name.ToString());
	if (!Variable)
	{
		return 0;
	}

	// Set by something scalability can't override (project settings, device profile, console...).
	if ((static_cast<uint32>(Variable->GetFlags()) & ECVF_SetByMask) > static_cast<uint32>(ECVF_SetByScalability))
	{
		return Variable->GetInt();
	}

	// What the pending levels will set it to. Same sections and order as Scalability::SetQualityLevels,
	// so a later group overrides an earlier one, as it does in the engine.
	TOptional<int32> FromScalability;
	const Scalability::FQualityLevels Counts = Scalability::GetQualityLevelCounts();
	const UEnum* GroupEnum = StaticEnum<EGraphicsQualityGroup>();
	for (int32 EnumIndex = 0; EnumIndex < GroupEnum->NumEnums() - 1; ++EnumIndex)
	{
		const EGraphicsQualityGroup Group = static_cast<EGraphicsQualityGroup>(GroupEnum->GetValueByIndex(EnumIndex));
		int32 Scalability::FQualityLevels::* Field = UScalabilityGroupOption::GetGroupField(Group);
		const FString Section = Scalability::GetScalabilitySectionString(UScalabilityGroupOption::GetIniSectionName(Group),
			State.Quality.*Field, FMath::Max(Counts.*Field, 1));

		UE::ConfigUtilities::ForEachCVarInSectionFromIni(*Section, *GScalabilityIni,
			[Variable, &FromScalability](IConsoleVariable* SectionVariable, const FString& /*Key*/, const FString& Value)
			{
				if (SectionVariable == Variable)
				{
					FromScalability = FCString::Atoi(*Value);
				}
			});
	}

	// Not in the pending presets: it keeps whatever it has now.
	return FromScalability.Get(Variable->GetInt());
}

bool FGraphicsOptionCondition::IsMet(const FGraphicsSettingsState& State) const
{
	return Values.Contains(UGraphicsSettingOption::GetEffectiveConsoleVariable(State, ConsoleVariable));
}

bool FGraphicsOptionConditionGroup::IsMet(const FGraphicsSettingsState& State) const
{
	return Algo::AllOf(AllOf, [&State](const FGraphicsOptionCondition& Condition) { return Condition.IsMet(State); });
}

bool FGraphicsOptionConditionGroup::IsAnyMet(const TArray<FGraphicsOptionConditionGroup>& Groups, const FGraphicsSettingsState& State)
{
	return Groups.Num() == 0 || Algo::AnyOf(Groups, [&State](const FGraphicsOptionConditionGroup& Group) { return Group.IsMet(State); });
}

int32 UGraphicsSettingOption::FindOrAppend(TArray<int32>& Values, TArray<FText>& Labels, int32 Value, const FText& Label)
{
	const int32 Index = Values.IndexOfByKey(Value);
	if (Index != INDEX_NONE)
	{
		return Index;
	}
	Values.Add(Value);
	Labels.Add(Label);
	return Values.Num() - 1;
}

void UGraphicsSettingOption::CreateDefaultOptions(UObject* Outer, TArray<TObjectPtr<UGraphicsSettingOption>>& OutOptions)
{
	const auto Add = [&OutOptions](UGraphicsSettingOption* Option)
	{
		if (Option->IsSupported())
		{
			OutOptions.Add(Option);
		}
	};
	
	// Quality: the overall preset, then every scalability group the engine defines.
	Add(NewObject<UOverallQualityOption>(Outer));
	const UEnum* GroupEnum = StaticEnum<EGraphicsQualityGroup>();
	for (int32 EnumIndex = 0; EnumIndex < GroupEnum->NumEnums() - 1; ++EnumIndex)
	{
		UScalabilityGroupOption* GroupOption = NewObject<UScalabilityGroupOption>(Outer);
		GroupOption->SetGroup(static_cast<EGraphicsQualityGroup>(GroupEnum->GetValueByIndex(EnumIndex)));
		Add(GroupOption);
	}
	{
		// Game setting rather than a scalability group (FogQuality.h). Follows the shadow level until picked.
		UConsoleVariableOption* Fog = NewObject<UConsoleVariableOption>(Outer);
		Fog->SetDisplayName(LOCTEXT("FogQuality", "Fog"));
		Fog->Setup(FogQuality::ConsoleVariableName, {
			{ UScalabilityGroupOption::GetLevelName(FogQuality::Low), FogQuality::Low },
			{ UScalabilityGroupOption::GetLevelName(FogQuality::Medium), FogQuality::Medium },
			{ UScalabilityGroupOption::GetLevelName(FogQuality::High), FogQuality::High },
			{ UScalabilityGroupOption::GetLevelName(FogQuality::Epic), FogQuality::Epic },
		});
		Add(Fog);
	}

	// Display.
	Add(NewObject<UWindowModeOption>(Outer));
	Add(NewObject<UResolutionOption>(Outer));
	{
		UToggleGraphicsOption* VSync = NewObject<UToggleGraphicsOption>(Outer);
		VSync->SetToggle(EGraphicsToggle::VSync);
		Add(VSync);
	}
	Add(NewObject<UFrameRateLimitOption>(Outer));

	// Rendering resolution and upscaling.
	Add(NewObject<UResolutionScaleOption>(Outer));
	{
		UConsoleVariableOption* Upscaler = NewObject<UConsoleVariableOption>(Outer);
		Upscaler->SetDisplayName(LOCTEXT("Upscaler", "Anti-Aliasing / Upscaler"));
		Upscaler->Setup(TEXT("r.AntiAliasingMethod"), {
			{ LOCTEXT("AAOff", "Off"), 0 },
			{ LOCTEXT("AAFXAA", "FXAA"), 1 },
			{ LOCTEXT("AATAA", "TAA"), 2 },
			{ LOCTEXT("AAMSAA", "MSAA"), 3, EGraphicsFeature::ForwardShading },
			{ LOCTEXT("AATSR", "TSR"), 4 },
		});
		Add(Upscaler);
	}
	{
		UToggleGraphicsOption* DynamicResolution = NewObject<UToggleGraphicsOption>(Outer);
		DynamicResolution->SetToggle(EGraphicsToggle::DynamicResolution);
		Add(DynamicResolution);
	}
	
	// Lighting method hard switches. The GI and Reflections groups above already turn Lumen off at
	// Low (and Medium for reflections) through the scalability presets; these pick the method outright.
	// What actually renders follows the renderer's rules (ShouldRenderLumenDiffuseGI/Reflections):
	// - Lumen GI: method Lumen, and allowed by the GI quality preset (r.Lumen.DiffuseIndirect.Allow);
	// - Lumen reflections: method Lumen, allowed by the reflection preset (r.Lumen.Reflections.Allow),
	//   and either Lumen GI active or hardware ray tracing (standalone reflections use hit lighting).
	// A Lumen choice cancelled out by those says so in its label, rather than claiming to be in use.
	const FGraphicsOptionCondition GIMethodIsLumen(TEXT("r.DynamicGlobalIlluminationMethod"), { 1 });
	const FGraphicsOptionCondition LumenGIAllowed(TEXT("r.Lumen.DiffuseIndirect.Allow"), { 1 });
	const FGraphicsOptionCondition ReflectionMethodIsLumen(TEXT("r.ReflectionMethod"), { 1 });
	const FGraphicsOptionCondition LumenReflectionsAllowed(TEXT("r.Lumen.Reflections.Allow"), { 1 });
	const FGraphicsOptionCondition HardwareRTOn(TEXT("r.Lumen.HardwareRayTracing"), { 1 });
	const bool bHardwareRT = IsFeatureSupported(EGraphicsFeature::HardwareRayTracing);
	{
		FGraphicsOptionChoice Lumen(LOCTEXT("GILumen", "Lumen"), 1, EGraphicsFeature::Lumen);
		Lumen.ActiveWhenAny.Emplace(TArray<FGraphicsOptionCondition>{ LumenGIAllowed });
		Lumen.InactiveLabel = LOCTEXT("GILumenInactive", "Lumen (off at this GI quality)");

		// Screen-space GI is switched off (r.SSGI.Quality=0) by the Effects Low preset, not the GI one
		// (SupportScreenSpaceDiffuseIndirect). It's also deprecated as of 5.8.
		FGraphicsOptionChoice ScreenSpace(LOCTEXT("GIScreenSpace", "Screen Space"), 2);
		ScreenSpace.ActiveWhenAny.Emplace(TArray<FGraphicsOptionCondition>{ { TEXT("r.SSGI.Quality"), { 1, 2, 3, 4 } } });
		ScreenSpace.InactiveLabel = LOCTEXT("GIScreenSpaceInactive", "Screen Space (off at this effects quality)");

		UConsoleVariableOption* GIMethod = NewObject<UConsoleVariableOption>(Outer);
		GIMethod->SetDisplayName(LOCTEXT("GIMethod", "Global Illumination Method"));
		GIMethod->Setup(TEXT("r.DynamicGlobalIlluminationMethod"), {
			{ LOCTEXT("GINone", "None"), 0 },
			Lumen,
			ScreenSpace,
		});
		Add(GIMethod);
	}
	{
		FGraphicsOptionChoice Lumen(LOCTEXT("ReflLumen", "Lumen"), 1, EGraphicsFeature::Lumen);
		Lumen.ActiveWhenAny.Emplace(TArray<FGraphicsOptionCondition>{ LumenReflectionsAllowed, GIMethodIsLumen, LumenGIAllowed });
		if (bHardwareRT)
		{
			Lumen.ActiveWhenAny.Emplace(TArray<FGraphicsOptionCondition>{ LumenReflectionsAllowed, HardwareRTOn });
		}
		Lumen.InactiveLabel = LOCTEXT("ReflLumenInactive", "Lumen (inactive with these settings)");

		UConsoleVariableOption* ReflectionMethod = NewObject<UConsoleVariableOption>(Outer);
		ReflectionMethod->SetDisplayName(LOCTEXT("ReflectionMethod", "Reflection Method"));
		ReflectionMethod->Setup(TEXT("r.ReflectionMethod"), {
			{ LOCTEXT("ReflNone", "None"), 0 },
			Lumen,
			{ LOCTEXT("ReflScreenSpace", "Screen Space"), 2 },
		});
		Add(ReflectionMethod);
	}
	{
		// Only on GPUs with ray tracing, and only while Lumen GI or reflections could render: method Lumen
		// and allowed by the quality preset. (Not requiring Lumen GI for reflections here, since hardware
		// ray tracing is what lets reflections run without it.)
		UConsoleVariableOption* HardwareRT = NewObject<UConsoleVariableOption>(Outer);
		HardwareRT->SetDisplayName(LOCTEXT("HardwareRT", "Hardware Ray Tracing"));
		HardwareRT->Setup(TEXT("r.Lumen.HardwareRayTracing"), {
			{ OffLabel(), 0 },
			{ OnLabel(), 1, EGraphicsFeature::HardwareRayTracing },
		}, EGraphicsFeature::Lumen);
		HardwareRT->AddRelevanceCondition({ GIMethodIsLumen, LumenGIAllowed });
		HardwareRT->AddRelevanceCondition({ ReflectionMethodIsLumen, LumenReflectionsAllowed });
		Add(HardwareRT);
	}
}

// ---------------------------------------------------------------------------------------------
// UOverallQualityOption

UOverallQualityOption::UOverallQualityOption()
{
	DisplayName = LOCTEXT("OverallQuality", "Overall Quality");
}

int32 UOverallQualityOption::GetLevelCount()
{
	// A preset level must exist in every group.
	const Scalability::FQualityLevels Counts = Scalability::GetQualityLevelCounts();
	int32 Count = MAX_int32;
	const UEnum* GroupEnum = StaticEnum<EGraphicsQualityGroup>();
	for (int32 EnumIndex = 0; EnumIndex < GroupEnum->NumEnums() - 1; ++EnumIndex)
	{
		const EGraphicsQualityGroup Group = static_cast<EGraphicsQualityGroup>(GroupEnum->GetValueByIndex(EnumIndex));
		Count = FMath::Min(Count, Counts.*UScalabilityGroupOption::GetGroupField(Group));
	}
	return FMath::Max(Count, 1);
}

void UOverallQualityOption::GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const
{
	const int32 Count = GetLevelCount();
	for (int32 Level = 0; Level < Count; ++Level)
	{
		OutLabels.Add(UScalabilityGroupOption::GetLevelName(Level));
	}
	if (State.Quality.GetSingleQualityLevel() == INDEX_NONE)
	{
		OutLabels.Add(CustomLabel());
	}
}

int32 UOverallQualityOption::GetSelectedIndex(const FGraphicsSettingsState& State) const
{
	const int32 Level = State.Quality.GetSingleQualityLevel();
	return Level == INDEX_NONE ? GetLevelCount() : FMath::Clamp(Level, 0, GetLevelCount() - 1);
}

void UOverallQualityOption::SelectIndex(FGraphicsSettingsState& State, int32 Index) const
{
	// The trailing "Custom" entry only describes the current mix; selecting it changes nothing.
	if (Index >= 0 && Index < GetLevelCount())
	{
		// Also sets the resolution scale the preset defines, as the engine's own preset does.
		State.Quality.SetFromSingleQualityLevel(Index);
	}
}

// ---------------------------------------------------------------------------------------------
// UScalabilityGroupOption

void UScalabilityGroupOption::SetGroup(EGraphicsQualityGroup InGroup)
{
	Group = InGroup;
	if (DisplayName.IsEmpty())
	{
		DisplayName = EnumDisplayName(Group);
	}
}

int32 Scalability::FQualityLevels::* UScalabilityGroupOption::GetGroupField(EGraphicsQualityGroup Group)
{
	using FLevels = Scalability::FQualityLevels;
	switch (Group)
	{
	case EGraphicsQualityGroup::ViewDistance:		return &FLevels::ViewDistanceQuality;
	case EGraphicsQualityGroup::AntiAliasing:		return &FLevels::AntiAliasingQuality;
	case EGraphicsQualityGroup::Shadows:			return &FLevels::ShadowQuality;
	case EGraphicsQualityGroup::GlobalIllumination:	return &FLevels::GlobalIlluminationQuality;
	case EGraphicsQualityGroup::Reflections:		return &FLevels::ReflectionQuality;
	case EGraphicsQualityGroup::PostProcess:		return &FLevels::PostProcessQuality;
	case EGraphicsQualityGroup::Textures:			return &FLevels::TextureQuality;
	case EGraphicsQualityGroup::Effects:			return &FLevels::EffectsQuality;
	case EGraphicsQualityGroup::Foliage:			return &FLevels::FoliageQuality;
	case EGraphicsQualityGroup::Shading:			return &FLevels::ShadingQuality;
	case EGraphicsQualityGroup::Landscape:			return &FLevels::LandscapeQuality;
	}
	checkNoEntry();
	return &FLevels::ViewDistanceQuality;
}

const TCHAR* UScalabilityGroupOption::GetIniSectionName(EGraphicsQualityGroup Group)
{
	// The names Scalability.cpp applies the groups under.
	switch (Group)
	{
	case EGraphicsQualityGroup::ViewDistance:		return TEXT("ViewDistanceQuality");
	case EGraphicsQualityGroup::AntiAliasing:		return TEXT("AntiAliasingQuality");
	case EGraphicsQualityGroup::Shadows:			return TEXT("ShadowQuality");
	case EGraphicsQualityGroup::GlobalIllumination:	return TEXT("GlobalIlluminationQuality");
	case EGraphicsQualityGroup::Reflections:		return TEXT("ReflectionQuality");
	case EGraphicsQualityGroup::PostProcess:		return TEXT("PostProcessQuality");
	case EGraphicsQualityGroup::Textures:			return TEXT("TextureQuality");
	case EGraphicsQualityGroup::Effects:			return TEXT("EffectsQuality");
	case EGraphicsQualityGroup::Foliage:			return TEXT("FoliageQuality");
	case EGraphicsQualityGroup::Shading:			return TEXT("ShadingQuality");
	case EGraphicsQualityGroup::Landscape:			return TEXT("LandscapeQuality");
	}
	checkNoEntry();
	return TEXT("");
}

FText UScalabilityGroupOption::GetLevelName(int32 Level)
{
	// The engine names levels 0-4; projects that define more levels get numbers past Cinematic.
	return Level <= 4 ? Scalability::GetScalabilityNameFromQualityLevel(Level) : FText::AsNumber(Level);
}

int32 UScalabilityGroupOption::GetLevelCount() const
{
	return FMath::Max(Scalability::GetQualityLevelCounts().*GetGroupField(Group), 1);
}

void UScalabilityGroupOption::GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const
{
	for (int32 Level = 0; Level < GetLevelCount(); ++Level)
	{
		OutLabels.Add(GetLevelName(Level));
	}
}

int32 UScalabilityGroupOption::GetSelectedIndex(const FGraphicsSettingsState& State) const
{
	return FMath::Clamp(State.Quality.*GetGroupField(Group), 0, GetLevelCount() - 1);
}

void UScalabilityGroupOption::SelectIndex(FGraphicsSettingsState& State, int32 Index) const
{
	State.Quality.*GetGroupField(Group) = FMath::Clamp(Index, 0, GetLevelCount() - 1);
}

// ---------------------------------------------------------------------------------------------
// UWindowModeOption

UWindowModeOption::UWindowModeOption()
{
	DisplayName = LOCTEXT("WindowMode", "Window Mode");
}

void UWindowModeOption::GetModes(TArray<EWindowMode::Type>& OutModes)
{
	OutModes.Add(EWindowMode::Fullscreen);
	if (IsFeatureSupported(EGraphicsFeature::WindowedModes))
	{
		OutModes.Add(EWindowMode::WindowedFullscreen);
		OutModes.Add(EWindowMode::Windowed);
	}
}

void UWindowModeOption::GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const
{
	TArray<EWindowMode::Type> Modes;
	GetModes(Modes);
	for (const EWindowMode::Type Mode : Modes)
	{
		switch (Mode)
		{
		case EWindowMode::Fullscreen:			OutLabels.Add(LOCTEXT("Fullscreen", "Fullscreen")); break;
		case EWindowMode::WindowedFullscreen:	OutLabels.Add(LOCTEXT("Borderless", "Borderless")); break;
		default:								OutLabels.Add(LOCTEXT("Windowed", "Windowed")); break;
		}
	}
}

int32 UWindowModeOption::GetSelectedIndex(const FGraphicsSettingsState& State) const
{
	TArray<EWindowMode::Type> Modes;
	GetModes(Modes);
	return FMath::Max(Modes.IndexOfByKey(State.WindowMode), 0);
}

void UWindowModeOption::SelectIndex(FGraphicsSettingsState& State, int32 Index) const
{
	TArray<EWindowMode::Type> Modes;
	GetModes(Modes);
	if (!Modes.IsValidIndex(Index) || State.WindowMode == Modes[Index])
	{
		return;
	}

	State.WindowMode = Modes[Index];
	if (State.WindowMode == EWindowMode::WindowedFullscreen)
	{
		// Borderless always covers the desktop; keep the stored resolution in step with that.
		if (const UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
		{
			State.Resolution = Settings->GetDesktopResolution();
		}
	}
}

// ---------------------------------------------------------------------------------------------
// UResolutionOption

UResolutionOption::UResolutionOption()
{
	DisplayName = LOCTEXT("Resolution", "Resolution");
}

bool UResolutionOption::IsRelevant(const FGraphicsSettingsState& State) const
{
	return State.WindowMode != EWindowMode::WindowedFullscreen;
}

void UResolutionOption::GetResolutions(const FGraphicsSettingsState& State, TArray<FIntPoint>& OutResolutions)
{
	if (State.WindowMode == EWindowMode::Fullscreen)
	{
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(OutResolutions);
	}
	else
	{
		UKismetSystemLibrary::GetConvenientWindowedResolutions(OutResolutions);
	}

	// Keep the current resolution selectable even when the display doesn't list it.
	if (State.Resolution.X > 0 && State.Resolution.Y > 0)
	{
		OutResolutions.AddUnique(State.Resolution);
	}

	// Duplicates differ only by refresh rate in some lists.
	TArray<FIntPoint> Unique;
	for (const FIntPoint& Resolution : OutResolutions)
	{
		Unique.AddUnique(Resolution);
	}
	Unique.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X < B.X : A.Y < B.Y; });
	OutResolutions = MoveTemp(Unique);
}

void UResolutionOption::GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const
{
	TArray<FIntPoint> Resolutions;
	GetResolutions(State, Resolutions);
	for (const FIntPoint& Resolution : Resolutions)
	{
		OutLabels.Add(FText::Format(LOCTEXT("ResolutionFormat", "{0} x {1}"), FText::AsNumber(Resolution.X, &FNumberFormattingOptions::DefaultNoGrouping()), FText::AsNumber(Resolution.Y, &FNumberFormattingOptions::DefaultNoGrouping())));
	}
}

int32 UResolutionOption::GetSelectedIndex(const FGraphicsSettingsState& State) const
{
	TArray<FIntPoint> Resolutions;
	GetResolutions(State, Resolutions);
	return FMath::Max(Resolutions.IndexOfByKey(State.Resolution), 0);
}

void UResolutionOption::SelectIndex(FGraphicsSettingsState& State, int32 Index) const
{
	TArray<FIntPoint> Resolutions;
	GetResolutions(State, Resolutions);
	if (Resolutions.IsValidIndex(Index))
	{
		State.Resolution = Resolutions[Index];
	}
}

// ---------------------------------------------------------------------------------------------
// UToggleGraphicsOption

void UToggleGraphicsOption::SetToggle(EGraphicsToggle InToggle)
{
	Toggle = InToggle;
	if (DisplayName.IsEmpty())
	{
		DisplayName = EnumDisplayName(Toggle);
	}
}

bool& UToggleGraphicsOption::GetValue(FGraphicsSettingsState& State) const
{
	return Toggle == EGraphicsToggle::VSync ? State.bVSync : State.bDynamicResolution;
}

void UToggleGraphicsOption::GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const
{
	OutLabels.Add(OffLabel());
	OutLabels.Add(OnLabel());
}

int32 UToggleGraphicsOption::GetSelectedIndex(const FGraphicsSettingsState& State) const
{
	return GetValue(const_cast<FGraphicsSettingsState&>(State)) ? 1 : 0;
}

void UToggleGraphicsOption::SelectIndex(FGraphicsSettingsState& State, int32 Index) const
{
	GetValue(State) = Index == 1;
}

// ---------------------------------------------------------------------------------------------
// UFrameRateLimitOption

UFrameRateLimitOption::UFrameRateLimitOption()
{
	DisplayName = LOCTEXT("FrameRateLimit", "Frame Rate Limit");
	Limits = { 30, 60, 90, 120, 144, 165, 240, 0 };
}

void UFrameRateLimitOption::GetChoices(const FGraphicsSettingsState& State, TArray<int32>& OutValues, TArray<FText>& OutLabels) const
{
	const auto LabelFor = [](int32 Limit)
	{
		return Limit <= 0 ? LOCTEXT("Unlimited", "Unlimited") : FText::Format(LOCTEXT("FpsFormat", "{0} FPS"), Limit);
	};
	for (const int32 Limit : Limits)
	{
		OutValues.Add(Limit);
		OutLabels.Add(LabelFor(Limit));
	}
	const int32 Current = FMath::RoundToInt(State.FrameRateLimit);
	FindOrAppend(OutValues, OutLabels, Current, LabelFor(Current));
}

void UFrameRateLimitOption::GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const
{
	TArray<int32> Values;
	GetChoices(State, Values, OutLabels);
}

int32 UFrameRateLimitOption::GetSelectedIndex(const FGraphicsSettingsState& State) const
{
	TArray<int32> Values;
	TArray<FText> Labels;
	GetChoices(State, Values, Labels);
	return FMath::Max(Values.IndexOfByKey(FMath::RoundToInt(State.FrameRateLimit)), 0);
}

void UFrameRateLimitOption::SelectIndex(FGraphicsSettingsState& State, int32 Index) const
{
	TArray<int32> Values;
	TArray<FText> Labels;
	GetChoices(State, Values, Labels);
	if (Values.IsValidIndex(Index))
	{
		State.FrameRateLimit = static_cast<float>(FMath::Max(Values[Index], 0));
	}
}

// ---------------------------------------------------------------------------------------------
// UResolutionScaleOption

UResolutionScaleOption::UResolutionScaleOption()
{
	DisplayName = LOCTEXT("ResolutionScale", "Resolution Scale");
	Percentages = { 0, 50, 59, 67, 77, 100 };
}

void UResolutionScaleOption::GetChoices(const FGraphicsSettingsState& State, TArray<int32>& OutValues, TArray<FText>& OutLabels) const
{
	const auto LabelFor = [](int32 Percentage)
	{
		return Percentage <= 0 ? LOCTEXT("ScaleAuto", "Auto") : FText::Format(LOCTEXT("PercentFormat", "{0}%"), Percentage);
	};
	for (const int32 Percentage : Percentages)
	{
		if (Percentage >= Scalability::MinResolutionScale && Percentage <= Scalability::MaxResolutionScale)
		{
			OutValues.Add(Percentage);
			OutLabels.Add(LabelFor(Percentage));
		}
	}
	const int32 Current = FMath::RoundToInt(State.Quality.ResolutionQuality);
	FindOrAppend(OutValues, OutLabels, Current, LabelFor(Current));
}

void UResolutionScaleOption::GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const
{
	TArray<int32> Values;
	GetChoices(State, Values, OutLabels);
}

int32 UResolutionScaleOption::GetSelectedIndex(const FGraphicsSettingsState& State) const
{
	TArray<int32> Values;
	TArray<FText> Labels;
	GetChoices(State, Values, Labels);
	return FMath::Max(Values.IndexOfByKey(FMath::RoundToInt(State.Quality.ResolutionQuality)), 0);
}

void UResolutionScaleOption::SelectIndex(FGraphicsSettingsState& State, int32 Index) const
{
	TArray<int32> Values;
	TArray<FText> Labels;
	GetChoices(State, Values, Labels);
	if (Values.IsValidIndex(Index))
	{
		State.Quality.ResolutionQuality = static_cast<float>(Values[Index]);
	}
}

// ---------------------------------------------------------------------------------------------
// UConsoleVariableOption

void UConsoleVariableOption::Setup(FName InConsoleVariable, const TArray<FGraphicsOptionChoice>& InChoices, EGraphicsFeature InRequiredFeature)
{
	ConsoleVariable = InConsoleVariable;
	Choices = InChoices;
	RequiredFeature = InRequiredFeature;
}

void UConsoleVariableOption::AddRelevanceCondition(const TArray<FGraphicsOptionCondition>& AllOf)
{
	RelevantWhenAny.Emplace(AllOf);
}

void UConsoleVariableOption::GetAvailableChoices(TArray<const FGraphicsOptionChoice*>& OutChoices) const
{
	for (const FGraphicsOptionChoice& Choice : Choices)
	{
		if (IsFeatureSupported(Choice.RequiredFeature))
		{
			OutChoices.Add(&Choice);
		}
	}
}

bool UConsoleVariableOption::IsSupported() const
{
	if (!Super::IsSupported() || ConsoleVariable.IsNone() || !IConsoleManager::Get().FindConsoleVariable(*ConsoleVariable.ToString()))
	{
		return false;
	}

	// A single available choice is nothing to choose between (e.g. ray tracing on a GPU without it).
	TArray<const FGraphicsOptionChoice*> Available;
	GetAvailableChoices(Available);
	return Available.Num() >= 2;
}

bool UConsoleVariableOption::IsRelevant(const FGraphicsSettingsState& State) const
{
	return FGraphicsOptionConditionGroup::IsAnyMet(RelevantWhenAny, State);
}

void UConsoleVariableOption::GetChoices(const FGraphicsSettingsState& State, TArray<int32>& OutValues, TArray<FText>& OutLabels) const
{
	TArray<const FGraphicsOptionChoice*> Available;
	GetAvailableChoices(Available);
	for (const FGraphicsOptionChoice* Choice : Available)
	{
		OutValues.Add(Choice->Value);
		// A choice other settings currently cancel out (Lumen at Low GI quality) says so, but stays selectable.
		const bool bInactive = !Choice->InactiveLabel.IsEmpty() && !FGraphicsOptionConditionGroup::IsAnyMet(Choice->ActiveWhenAny, State);
		OutLabels.Add(bInactive ? Choice->InactiveLabel : Choice->Label);
	}
	// A value set elsewhere (project settings, console) that isn't one of the choices.
	FindOrAppend(OutValues, OutLabels, GetEffectiveConsoleVariable(State, ConsoleVariable), CustomLabel());
}

void UConsoleVariableOption::GetChoiceLabels(const FGraphicsSettingsState& State, TArray<FText>& OutLabels) const
{
	TArray<int32> Values;
	GetChoices(State, Values, OutLabels);
}

int32 UConsoleVariableOption::GetSelectedIndex(const FGraphicsSettingsState& State) const
{
	TArray<int32> Values;
	TArray<FText> Labels;
	GetChoices(State, Values, Labels);
	return FMath::Max(Values.IndexOfByKey(GetEffectiveConsoleVariable(State, ConsoleVariable)), 0);
}

void UConsoleVariableOption::SelectIndex(FGraphicsSettingsState& State, int32 Index) const
{
	TArray<int32> Values;
	TArray<FText> Labels;
	GetChoices(State, Values, Labels);
	if (Values.IsValidIndex(Index) && Values[Index] != GetEffectiveConsoleVariable(State, ConsoleVariable))
	{
		State.SetConsoleVariable(ConsoleVariable, Values[Index]);
	}
}

#undef LOCTEXT_NAMESPACE
