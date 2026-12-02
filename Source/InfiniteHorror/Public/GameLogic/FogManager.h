// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FogManager.generated.h"

class ACharacter;
class AExponentialHeightFog;
class APostProcessVolume;
class UMaterialInterface;
class UMaterialParameterCollection;
class UMaterialParameterCollectionInstance;

/**
 * @brief Runs the level's fog for the current fog quality (see FogQuality.h), switching live when it changes.
 * - Low: the post-process fog material, re-centred on the player.
 * - Medium and up: height fog renders volumetric fog.
 */
UCLASS()
class INFINITEHORROR_API AFogManager : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AFogManager();

	/*
	 * @brief Reference to the Material Parameter Collection
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialParameterCollection> MaterialParameterCollection;

	/*
	 * @brief Max squared distance the player can move before the fog re-centers
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog", meta = (AllowPrivateAccess = "true"))
	float MaxFogRecenterDistanceSqr;

	/**
	 * @brief The post-process fog material (Mat_Fog). Every post-process volume blending it in is switched off
	 * above Low quality. If unset, the post-process fog is never switched off.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog|Quality")
	TObjectPtr<UMaterialInterface> PostProcessFogMaterial;

	/** @brief The height fog that renders volumetric fog above Low quality. If unset, the level's first one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog|Quality")
	TObjectPtr<AExponentialHeightFog> HeightFog;

	// Called every frame
	virtual void Tick(float DeltaTime) override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** A post-process volume blendable that is the post-process fog, and the weight the level gave it. */
	struct FFogBlendable
	{
		TWeakObjectPtr<APostProcessVolume> Volume;
		int32 Index = INDEX_NONE;
		float Weight = 1.0f;
	};

	/** Switches between the post-process and volumetric fog for the current fog quality. */
	void ApplyFogQuality();

	/** Moves the post-process fog's centre to the player. */
	void RecenterFog();

	FVector PreviousPlayerFogPosition = FVector::ZeroVector;

	/** Whether the post-process fog is in use (fog quality Low), so it needs re-centring. */
	bool bPostProcessFogActive = true;

	TArray<FFogBlendable> FogBlendables;

	FDelegateHandle FogQualityChangedHandle;

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> MainCharacter;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialParameterCollectionInstance> MPCInstance;
};
