#include "OWDWorldMapSubsystem.h"

void UOWDWorldMapSubsystem::RegisterMarker(const FOWDMapMarker& Marker)
{
	if (Marker.MarkerId != NAME_None)
	{
		RegisteredMarkers.Add(Marker.MarkerId, Marker);
	}
}

void UOWDWorldMapSubsystem::UnregisterMarker(FName MarkerId)
{
	RegisteredMarkers.Remove(MarkerId);
}

TArray<FOWDMapMarker> UOWDWorldMapSubsystem::GetAllMarkers() const
{
	TArray<FOWDMapMarker> Out;
	RegisteredMarkers.GenerateValueArray(Out);
	return Out;
}

void UOWDWorldMapSubsystem::SetGPSWaypoint(FVector WorldLocation)
{
	bHasGPSWaypoint = true;
	ActiveGPSWaypoint = WorldLocation;
	OnGPSWaypointChanged.Broadcast(true, ActiveGPSWaypoint);
}

void UOWDWorldMapSubsystem::ClearGPSWaypoint()
{
	bHasGPSWaypoint = false;
	ActiveGPSWaypoint = FVector::ZeroVector;
	OnGPSWaypointChanged.Broadcast(false, ActiveGPSWaypoint);
}

float UOWDWorldMapSubsystem::GetDistanceToWaypointMeters(FVector FromWorldLocation) const
{
	if (!bHasGPSWaypoint)
	{
		return 0.0f;
	}
	return FVector::Dist2D(FromWorldLocation, ActiveGPSWaypoint) * 0.01f;
}
