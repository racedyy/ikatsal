#include "OWDRaceTrackActor.h"
#include "OWDVehiclePawn.h"
#include "Components/BoxComponent.h"
#include "Components/SplineComponent.h"

AOWDRaceTrackActor::AOWDRaceTrackActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	StartGateTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("StartGateTrigger"));
	StartGateTrigger->SetupAttachment(Root);
	StartGateTrigger->SetBoxExtent(FVector(250.0f, 650.0f, 250.0f));
	StartGateTrigger->SetCollisionProfileName(TEXT("Trigger"));

	RouteSpline = CreateDefaultSubobject<USplineComponent>(TEXT("RouteSpline"));
	RouteSpline->SetupAttachment(Root);
}

void AOWDRaceTrackActor::BeginPlay()
{
	Super::BeginPlay();
	StartGateTrigger->OnComponentBeginOverlap.AddDynamic(this, &AOWDRaceTrackActor::HandleStartTriggerOverlap);
}

void AOWDRaceTrackActor::HandleStartTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AOWDVehiclePawn* Vehicle = Cast<AOWDVehiclePawn>(OtherActor);
	if (!Vehicle || !Vehicle->IsPlayerControlled())
	{
		return;
	}

	if (UOWDActivitySubsystem* ActivitySys = GetWorld()->GetSubsystem<UOWDActivitySubsystem>())
	{
		if (ActivityType == EOWDActivityType::SpeedTrap)
		{
			ActivitySys->TriggerSpeedTrap(ActivityId, Vehicle, SpeedTrapTargetKmh, BaseReward);
		}
	}
}

void AOWDRaceTrackActor::GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const
{
	if (ActivityType == EOWDActivityType::SpeedTrap)
	{
		return;
	}

	FOWDInteractionOption StartOpt;
	StartOpt.ActionId = TEXT("StartActivity");
	StartOpt.DisplayLabel = DisplayName.IsEmpty()
		? NSLOCTEXT("OWD", "StartRace", "Lancer l'epreuve")
		: DisplayName;
	OutOptions.Add(StartOpt);
}

bool AOWDRaceTrackActor::ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId)
{
	if (ActionId != TEXT("StartActivity"))
	{
		return false;
	}

	AOWDVehiclePawn* Vehicle = Cast<AOWDVehiclePawn>(Interactor);
	if (!Vehicle)
	{
		return false;
	}

	if (UOWDActivitySubsystem* ActivitySys = GetWorld()->GetSubsystem<UOWDActivitySubsystem>())
	{
		const int32 CheckpointsCount = FMath::Max(1, CheckpointLocalOffsets.Num());
		return ActivitySys->StartActivity(ActivityId, ActivityType, Vehicle, CheckpointsCount, TotalLaps, BaseReward);
	}
	return false;
}

FVector AOWDRaceTrackActor::GetInteractionPromptLocation_Implementation() const
{
	return StartGateTrigger->GetComponentLocation() + FVector(0.0f, 0.0f, 180.0f);
}
