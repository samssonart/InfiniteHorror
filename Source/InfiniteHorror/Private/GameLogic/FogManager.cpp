// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "GameLogic/FogManager.h"
#include "GameLogic/FogQuality.h"
#include "InfiniteHorrorLog.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "EngineUtils.h"

// Sets default values
AFogManager::AFogManager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void AFogManager::BeginPlay()
{
	Super::BeginPlay();

	MainCharacter = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
	if (MainCharacter)
	{
		PreviousPlayerFogPosition = MainCharacter->GetActorLocation();
	}
	if (MaterialParameterCollection)
	{
		MPCInstance = GetWorld()->GetParameterCollectionInstance(MaterialParameterCollection);
	}

	if (MPCInstance)
	{
		MPCInstance->SetVectorParameterValue(FName("FogCenter"), PreviousPlayerFogPosition);
	}

	if (!HeightFog)
	{
		TActorIterator<AExponentialHeightFog> It(GetWorld());
		HeightFog = It ? *It : nullptr;
	}

	if (PostProcessFogMaterial)
	{
		for (APostProcessVolume* Volume : TActorRange<APostProcessVolume>(GetWorld()))
		{
			const TArray<FWeightedBlendable>& Blendables = Volume->Settings.WeightedBlendables.Array;
			for (int32 Index = 0; Index < Blendables.Num(); ++Index)
			{
				if (Blendables[Index].Object == PostProcessFogMaterial)
				{
					FogBlendables.Add({ Volume, Index, Blendables[Index].Weight });
				}
			}
		}
		if (FogBlendables.IsEmpty())
		{
			UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: no post-process volume uses %s; it can't be switched off for volumetric fog."),
				*GetName(), *PostProcessFogMaterial->GetName());
		}
	}

	// The renderer settings normally follow ih.FogQuality as it's set; apply them here too in case it was set
	// before its change callback was registered.
	FogQuality::ApplyRendererSettings();
	ApplyFogQuality();
	FogQualityChangedHandle = FogQuality::OnChanged().AddUObject(this, &AFogManager::ApplyFogQuality);
}

void AFogManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FogQuality::OnChanged().Remove(FogQualityChangedHandle);
	Super::EndPlay(EndPlayReason);
}

void AFogManager::ApplyFogQuality()
{
	const bool bVolumetric = FogQuality::UsesVolumetricFog(FogQuality::Get());

	if (HeightFog)
	{
		HeightFog->GetComponent()->SetVolumetricFog(bVolumetric);
	}
	else if (bVolumetric)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: no exponential height fog in the level to render volumetric fog."), *GetName());
	}

	const bool bWasPostProcessFogActive = bPostProcessFogActive;
	bPostProcessFogActive = !bVolumetric;
	if (bPostProcessFogActive && !bWasPostProcessFogActive)
	{
		// The centre wasn't kept up to date while the post-process fog was off.
		RecenterFog();
	}

	for (const FFogBlendable& Blendable : FogBlendables)
	{
		if (APostProcessVolume* Volume = Blendable.Volume.Get())
		{
			TArray<FWeightedBlendable>& Blendables = Volume->Settings.WeightedBlendables.Array;
			if (Blendables.IsValidIndex(Blendable.Index))
			{
				Blendables[Blendable.Index].Weight = bPostProcessFogActive ? Blendable.Weight : 0.0f;
			}
		}
	}
}

void AFogManager::RecenterFog()
{
	if (MainCharacter && MPCInstance)
	{
		PreviousPlayerFogPosition = MainCharacter->GetActorLocation();
		MPCInstance->SetVectorParameterValue(FName("FogCenter"), PreviousPlayerFogPosition);
	}
}

// Called every frame
void AFogManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!MainCharacter)
	{
		MainCharacter = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
		if (MainCharacter)
		{
			PreviousPlayerFogPosition = MainCharacter->GetActorLocation();
		}
	}
	if (bPostProcessFogActive && MainCharacter && MPCInstance)
	{
		const FVector PlayerPosition = MainCharacter->GetActorLocation();
		const float FogSqrDisplacement = FVector::DistSquared(PlayerPosition, PreviousPlayerFogPosition);
		if (FogSqrDisplacement > MaxFogRecenterDistanceSqr)
		{
			RecenterFog();
		}
	}
}
