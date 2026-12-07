#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "OWDWorldZoneVolume.generated.h"

class UBoxComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWDOnPlayerEnteredZone, FGameplayTag, ZoneTag, FText, ZoneDisplayName);

/**
 * Defines a distinct district/biome in the open world (Downtown, Residential, Coast, Mountains, Highway, etc.).
 * Drives zone UI notifications, ambient audio profiles, speed limits, and NPC traffic/pedestrian densities.
 */
UCLASS()
class OWDWORLD_API AOWDWorldZoneVolume : public AActor
{
	GENERATED_BODY()

public:
	AOWDWorldZoneVolume();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Zone")
	FGameplayTag ZoneTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Zone")
	FText ZoneDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Zone")
	float SpeedLimitKmh = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Zone", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float TrafficDensityMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Zone", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float PedestrianDensityMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OWD|Zone")
	TSoftObjectPtr<USoundBase> AmbientSoundscape;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Zone")
	FOWDOnPlayerEnteredZone OnPlayerEnteredZone;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleZoneOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Zone")
	TObjectPtr<UBoxComponent> ZoneBounds;
};
