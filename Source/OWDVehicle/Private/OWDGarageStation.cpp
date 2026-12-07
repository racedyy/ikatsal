#include "OWDGarageStation.h"
#include "OWDVehiclePawn.h"
#include "Components/BoxComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"

AOWDGarageStation::AOWDGarageStation()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BayTriggerVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("BayTriggerVolume"));
	BayTriggerVolume->SetupAttachment(Root);
	BayTriggerVolume->SetBoxExtent(FVector(350.0f, 220.0f, 150.0f));
	BayTriggerVolume->SetCollisionProfileName(TEXT("Trigger"));

	VehicleBayAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("VehicleBayAnchor"));
	VehicleBayAnchor->SetupAttachment(Root);

	ShowcaseSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("ShowcaseSpringArm"));
	ShowcaseSpringArm->SetupAttachment(VehicleBayAnchor);
	ShowcaseSpringArm->TargetArmLength = 480.0f;
	ShowcaseSpringArm->SetRelativeRotation(FRotator(-14.0f, 35.0f, 0.0f));
	ShowcaseSpringArm->bDoCollisionTest = false;
	ShowcaseSpringArm->bEnableCameraRotationLag = true;
	ShowcaseSpringArm->CameraRotationLagSpeed = 8.0f;

	ShowcaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ShowcaseCamera"));
	ShowcaseCamera->SetupAttachment(ShowcaseSpringArm, USpringArmComponent::SocketName);
}

void AOWDGarageStation::GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const
{
	FOWDInteractionOption Opt;
	Opt.ActionId = TEXT("OpenGarage");
	Opt.DisplayLabel = NSLOCTEXT("OWD", "OpenGarage", "Ouvrir l'atelier de personnalisation");
	OutOptions.Add(Opt);
}

bool AOWDGarageStation::ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId)
{
	if (ActionId != TEXT("OpenGarage") || !Interactor)
	{
		return false;
	}

	AOWDVehiclePawn* Vehicle = Cast<AOWDVehiclePawn>(Interactor);
	APlayerController* PC = Vehicle ? Cast<APlayerController>(Vehicle->GetController()) : nullptr;
	if (Vehicle && PC)
	{
		return EnterGarage(Vehicle, PC);
	}
	return false;
}

FVector AOWDGarageStation::GetInteractionPromptLocation_Implementation() const
{
	return VehicleBayAnchor->GetComponentLocation() + FVector(0.0f, 0.0f, 150.0f);
}

bool AOWDGarageStation::EnterGarage(AOWDVehiclePawn* Vehicle, APlayerController* PlayerController)
{
	if (!Vehicle || !PlayerController)
	{
		return false;
	}

	CurrentVehicle = Vehicle;
	Vehicle->SetActorTransform(VehicleBayAnchor->GetComponentTransform(), false, nullptr, ETeleportType::ResetPhysics);
	Vehicle->SetEngineRunning(false);

	PlayerController->SetViewTargetWithBlend(this, 0.65f, EViewTargetBlendFunction::VTBlend_Cubic);
	PlayerController->bShowMouseCursor = true;
	OnGarageEntered.Broadcast(Vehicle);
	return true;
}

void AOWDGarageStation::ExitGarage(APlayerController* PlayerController)
{
	AOWDVehiclePawn* Vehicle = CurrentVehicle.Get();
	if (PlayerController && Vehicle)
	{
		Vehicle->SetEngineRunning(true);
		PlayerController->bShowMouseCursor = false;
		PlayerController->SetViewTargetWithBlend(Vehicle, 0.5f, EViewTargetBlendFunction::VTBlend_Cubic);
	}
	CurrentVehicle.Reset();
	OnGarageExited.Broadcast(Vehicle);
}

void AOWDGarageStation::OrbitCamera(float DeltaYaw, float DeltaPitch)
{
	FRotator Rot = ShowcaseSpringArm->GetRelativeRotation();
	Rot.Yaw += DeltaYaw;
	Rot.Pitch = FMath::Clamp(Rot.Pitch + DeltaPitch, -55.0f, -2.0f);
	ShowcaseSpringArm->SetRelativeRotation(Rot);
}

void AOWDGarageStation::ZoomCamera(float DeltaZoom)
{
	ShowcaseSpringArm->TargetArmLength = FMath::Clamp(ShowcaseSpringArm->TargetArmLength + DeltaZoom, 240.0f, 750.0f);
}
