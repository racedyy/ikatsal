#include "OWDWorldZoneVolume.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

AOWDWorldZoneVolume::AOWDWorldZoneVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	ZoneBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("ZoneBounds"));
	SetRootComponent(ZoneBounds);
	ZoneBounds->SetBoxExtent(FVector(5000.0f, 5000.0f, 1500.0f));
	ZoneBounds->SetCollisionProfileName(TEXT("Trigger"));
}

void AOWDWorldZoneVolume::BeginPlay()
{
	Super::BeginPlay();
	ZoneBounds->OnComponentBeginOverlap.AddDynamic(this, &AOWDWorldZoneVolume::HandleZoneOverlapBegin);
}

void AOWDWorldZoneVolume::HandleZoneOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (APawn* Pawn = Cast<APawn>(OtherActor))
	{
		if (Pawn->IsPlayerControlled())
		{
			OnPlayerEnteredZone.Broadcast(ZoneTag, ZoneDisplayName);
		}
	}
}
