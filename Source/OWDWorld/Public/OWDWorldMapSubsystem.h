#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "OWDWorldMapSubsystem.generated.h"

UENUM(BlueprintType)
enum class EOWDMapMarkerType : uint8
{
	Garage,
	Dealership,
	ClothingStore,
	House,
	GasStation,
	RaceEvent,
	DriftZone,
	SpeedTrap,
	PlayerVehicle,
	CustomWaypoint
};

USTRUCT(BlueprintType)
struct OWDWORLD_API FOWDMapMarker
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map")
	FName MarkerId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map")
	EOWDMapMarkerType Type = EOWDMapMarkerType::CustomWaypoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map")
	FVector WorldLocation = FVector::ZeroVector;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWDOnGPSWaypointChanged, bool, bHasWaypoint, FVector, TargetLocation);

/**
 * Central World Map & Minimap marker registry with GPS waypoint guidance.
 */
UCLASS()
class OWDWORLD_API UOWDWorldMapSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "OWD|WorldMap")
	void RegisterMarker(const FOWDMapMarker& Marker);

	UFUNCTION(BlueprintCallable, Category = "OWD|WorldMap")
	void UnregisterMarker(FName MarkerId);

	UFUNCTION(BlueprintPure, Category = "OWD|WorldMap")
	TArray<FOWDMapMarker> GetAllMarkers() const;

	UFUNCTION(BlueprintCallable, Category = "OWD|WorldMap")
	void SetGPSWaypoint(FVector WorldLocation);

	UFUNCTION(BlueprintCallable, Category = "OWD|WorldMap")
	void ClearGPSWaypoint();

	UFUNCTION(BlueprintPure, Category = "OWD|WorldMap")
	bool HasActiveGPSWaypoint() const { return bHasGPSWaypoint; }

	UFUNCTION(BlueprintPure, Category = "OWD|WorldMap")
	FVector GetGPSWaypointLocation() const { return ActiveGPSWaypoint; }

	UFUNCTION(BlueprintPure, Category = "OWD|WorldMap")
	float GetDistanceToWaypointMeters(FVector FromWorldLocation) const;

	UPROPERTY(BlueprintAssignable, Category = "OWD|WorldMap")
	FOWDOnGPSWaypointChanged OnGPSWaypointChanged;

private:
	TMap<FName, FOWDMapMarker> RegisteredMarkers;
	bool bHasGPSWaypoint = false;
	FVector ActiveGPSWaypoint = FVector::ZeroVector;
};
