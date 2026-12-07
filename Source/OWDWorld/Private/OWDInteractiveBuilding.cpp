#include "OWDInteractiveBuilding.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"

AOWDInteractiveBuilding::AOWDInteractiveBuilding()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	ExteriorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExteriorMesh"));
	ExteriorMesh->SetupAttachment(Root);

	InteriorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InteriorMesh"));
	InteriorMesh->SetupAttachment(Root);

	DoorHinge = CreateDefaultSubobject<USceneComponent>(TEXT("DoorHinge"));
	DoorHinge->SetupAttachment(Root);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(DoorHinge);

	InteriorTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("InteriorTrigger"));
	InteriorTrigger->SetupAttachment(Root);
	InteriorTrigger->SetBoxExtent(FVector(400.0f, 400.0f, 200.0f));
	InteriorTrigger->SetCollisionProfileName(TEXT("Trigger"));
}

void AOWDInteractiveBuilding::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float TargetYaw = bDoorOpen ? DoorOpenYawDegrees : 0.0f;
	if (!FMath::IsNearlyEqual(CurrentDoorYaw, TargetYaw, 0.25f))
	{
		CurrentDoorYaw = FMath::FInterpTo(CurrentDoorYaw, TargetYaw, DeltaSeconds, 6.0f);
		DoorHinge->SetRelativeRotation(FRotator(0.0f, CurrentDoorYaw, 0.0f));
	}
}

void AOWDInteractiveBuilding::GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const
{
	FOWDInteractionOption DoorOpt;
	DoorOpt.ActionId = TEXT("ToggleDoor");
	DoorOpt.DisplayLabel = bDoorOpen
		? NSLOCTEXT("OWD", "CloseBuildingDoor", "Fermer la porte")
		: NSLOCTEXT("OWD", "OpenBuildingDoor", "Ouvrir la porte");
	OutOptions.Add(DoorOpt);

	FOWDInteractionOption ServiceOpt;
	ServiceOpt.ActionId = TEXT("UseService");
	ServiceOpt.DisplayLabel = BuildingDisplayName.IsEmpty()
		? NSLOCTEXT("OWD", "UseBuildingService", "Interagir")
		: BuildingDisplayName;
	OutOptions.Add(ServiceOpt);
}

bool AOWDInteractiveBuilding::ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId)
{
	if (ActionId == TEXT("ToggleDoor"))
	{
		ToggleFrontDoor();
		return true;
	}
	if (ActionId == TEXT("UseService"))
	{
		OnServiceTriggered.Broadcast(this, Interactor);
		return true;
	}
	return false;
}

FVector AOWDInteractiveBuilding::GetInteractionPromptLocation_Implementation() const
{
	return DoorHinge->GetComponentLocation() + FVector(0.0f, 0.0f, 130.0f);
}

void AOWDInteractiveBuilding::ToggleFrontDoor()
{
	bDoorOpen = !bDoorOpen;
	OnDoorToggled.Broadcast(this, bDoorOpen);
}
