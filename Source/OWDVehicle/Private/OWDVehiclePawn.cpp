#include "OWDVehiclePawn.h"
#include "OWDVehicleCustomizationComponent.h"
#include "OWDVehicleModule.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Components/SkeletalMeshComponent.h"

AOWDVehiclePawn::AOWDVehiclePawn()
{
	PrimaryActorTick.bCanEverTick = true;

	ExteriorSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("ExteriorSpringArm"));
	ExteriorSpringArm->SetupAttachment(GetMesh());
	ExteriorSpringArm->TargetArmLength = 540.0f;
	ExteriorSpringArm->SocketOffset = FVector(0.0f, 0.0f, 165.0f);
	ExteriorSpringArm->bEnableCameraLag = true;
	ExteriorSpringArm->CameraLagSpeed = 8.0f;
	ExteriorSpringArm->bEnableCameraRotationLag = true;
	ExteriorSpringArm->CameraRotationLagSpeed = 6.0f;
	ExteriorSpringArm->bUsePawnControlRotation = false;

	ExteriorCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ExteriorCamera"));
	ExteriorCamera->SetupAttachment(ExteriorSpringArm, USpringArmComponent::SocketName);

	InteriorCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("InteriorCamera"));
	InteriorCamera->SetupAttachment(GetMesh(), TEXT("Camera_Cockpit"));
	InteriorCamera->bAutoActivate = false;

	HoodCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("HoodCamera"));
	HoodCamera->SetupAttachment(GetMesh(), TEXT("Camera_Hood"));
	HoodCamera->bAutoActivate = false;

	CustomizationComponent = CreateDefaultSubobject<UOWDVehicleCustomizationComponent>(TEXT("CustomizationComponent"));

	// Default 2-seat layout (extendable in Blueprint per vehicle)
	FOWDVehicleSeat DriverSeat;
	DriverSeat.Role = EOWDVehicleSeatRole::Driver;
	DriverSeat.SeatSocketName = TEXT("Seat_Driver");
	DriverSeat.EntryPointSocketName = TEXT("Entry_Driver");
	DriverSeat.DoorName = TEXT("Door_FL");
	Seats.Add(DriverSeat);

	FOWDVehicleSeat PassengerSeat;
	PassengerSeat.Role = EOWDVehicleSeatRole::FrontPassenger;
	PassengerSeat.SeatSocketName = TEXT("Seat_Passenger");
	PassengerSeat.EntryPointSocketName = TEXT("Entry_Passenger");
	PassengerSeat.DoorName = TEXT("Door_FR");
	Seats.Add(PassengerSeat);

	ZoneHealth.Add(EOWDVehicleDamageZone::Front, 100.0f);
	ZoneHealth.Add(EOWDVehicleDamageZone::Rear, 100.0f);
	ZoneHealth.Add(EOWDVehicleDamageZone::Left, 100.0f);
	ZoneHealth.Add(EOWDVehicleDamageZone::Right, 100.0f);
	ZoneHealth.Add(EOWDVehicleDamageZone::Roof, 100.0f);
}

void AOWDVehiclePawn::BeginPlay()
{
	Super::BeginPlay();

	if (USkeletalMeshComponent* VehicleMesh = GetMesh())
	{
		VehicleMesh->SetNotifyRigidBodyCollision(true);
		VehicleMesh->OnComponentHit.AddDynamic(this, &AOWDVehiclePawn::HandleMeshHit);
	}

	SetCameraMode(EOWDVehicleCameraMode::ExteriorChase);
}

void AOWDVehiclePawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdatePanelAnimations(DeltaSeconds);
}

void AOWDVehiclePawn::UpdatePanelAnimations(float DeltaSeconds)
{
	constexpr float InterpSpeed = 5.0f;
	for (FOWDVehicleSeat& Seat : Seats)
	{
		const float Target = Seat.bDoorOpen ? 1.0f : 0.0f;
		Seat.DoorOpenAlpha = FMath::FInterpTo(Seat.DoorOpenAlpha, Target, DeltaSeconds, InterpSpeed);
	}

	TrunkOpenAlpha = FMath::FInterpTo(TrunkOpenAlpha, bTrunkOpen ? 1.0f : 0.0f, DeltaSeconds, InterpSpeed);
	HoodOpenAlpha = FMath::FInterpTo(HoodOpenAlpha, bHoodOpen ? 1.0f : 0.0f, DeltaSeconds, InterpSpeed);
}

void AOWDVehiclePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		return;
	}

	if (IA_Throttle)
	{
		EIC->BindAction(IA_Throttle, ETriggerEvent::Triggered, this, &AOWDVehiclePawn::Input_Throttle);
		EIC->BindAction(IA_Throttle, ETriggerEvent::Completed, this, &AOWDVehiclePawn::Input_Throttle);
	}
	if (IA_Brake)
	{
		EIC->BindAction(IA_Brake, ETriggerEvent::Triggered, this, &AOWDVehiclePawn::Input_Brake);
		EIC->BindAction(IA_Brake, ETriggerEvent::Completed, this, &AOWDVehiclePawn::Input_Brake);
	}
	if (IA_Steering)
	{
		EIC->BindAction(IA_Steering, ETriggerEvent::Triggered, this, &AOWDVehiclePawn::Input_Steering);
		EIC->BindAction(IA_Steering, ETriggerEvent::Completed, this, &AOWDVehiclePawn::Input_Steering);
	}
	if (IA_Handbrake)
	{
		EIC->BindAction(IA_Handbrake, ETriggerEvent::Started, this, &AOWDVehiclePawn::Input_HandbrakeStarted);
		EIC->BindAction(IA_Handbrake, ETriggerEvent::Completed, this, &AOWDVehiclePawn::Input_HandbrakeCompleted);
	}
	if (IA_LookAround)
	{
		EIC->BindAction(IA_LookAround, ETriggerEvent::Triggered, this, &AOWDVehiclePawn::Input_LookAround);
	}
	if (IA_CycleCamera)
	{
		EIC->BindAction(IA_CycleCamera, ETriggerEvent::Started, this, &AOWDVehiclePawn::CycleCameraMode);
	}
	if (IA_ShiftUp)
	{
		EIC->BindAction(IA_ShiftUp, ETriggerEvent::Started, this, &AOWDVehiclePawn::ShiftGearUp);
	}
	if (IA_ShiftDown)
	{
		EIC->BindAction(IA_ShiftDown, ETriggerEvent::Started, this, &AOWDVehiclePawn::ShiftGearDown);
	}
	if (IA_ToggleTransmission)
	{
		EIC->BindAction(IA_ToggleTransmission, ETriggerEvent::Started, this, &AOWDVehiclePawn::ToggleTransmissionMode);
	}
	if (IA_ExitVehicle)
	{
		EIC->BindAction(IA_ExitVehicle, ETriggerEvent::Started, this, &AOWDVehiclePawn::Input_RequestExit);
	}
}

void AOWDVehiclePawn::GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const
{
	if (FindAvailableSeatIndex(EOWDVehicleSeatRole::Driver) != INDEX_NONE)
	{
		FOWDInteractionOption EnterDriver;
		EnterDriver.ActionId = TEXT("EnterDriver");
		EnterDriver.DisplayLabel = NSLOCTEXT("OWD", "EnterDriver", "Conduire le vehicule");
		OutOptions.Add(EnterDriver);
	}

	if (FindAvailableSeatIndex(EOWDVehicleSeatRole::FrontPassenger) != INDEX_NONE)
	{
		FOWDInteractionOption EnterPassenger;
		EnterPassenger.ActionId = TEXT("EnterPassenger");
		EnterPassenger.DisplayLabel = NSLOCTEXT("OWD", "EnterPassenger", "Monter en passager");
		OutOptions.Add(EnterPassenger);
	}

	FOWDInteractionOption TrunkOpt;
	TrunkOpt.ActionId = TEXT("ToggleTrunk");
	TrunkOpt.DisplayLabel = bTrunkOpen
		? NSLOCTEXT("OWD", "CloseTrunk", "Fermer le coffre")
		: NSLOCTEXT("OWD", "OpenTrunk", "Ouvrir le coffre");
	OutOptions.Add(TrunkOpt);

	FOWDInteractionOption HoodOpt;
	HoodOpt.ActionId = TEXT("ToggleHood");
	HoodOpt.DisplayLabel = bHoodOpen
		? NSLOCTEXT("OWD", "CloseHood", "Fermer le capot")
		: NSLOCTEXT("OWD", "OpenHood", "Ouvrir le capot");
	OutOptions.Add(HoodOpt);
}

bool AOWDVehiclePawn::ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId)
{
	if (ActionId == TEXT("ToggleTrunk"))
	{
		ToggleTrunk();
		return true;
	}
	if (ActionId == TEXT("ToggleHood"))
	{
		ToggleHood();
		return true;
	}
	// EnterDriver / EnterPassenger are orchestrated by AOWDCharacter to play animated entry
	return false;
}

FVector AOWDVehiclePawn::GetInteractionPromptLocation_Implementation() const
{
	return GetActorLocation() + FVector(0.0f, 0.0f, 120.0f);
}

int32 AOWDVehiclePawn::FindAvailableSeatIndex(EOWDVehicleSeatRole PreferredRole) const
{
	for (int32 i = 0; i < Seats.Num(); ++i)
	{
		if (Seats[i].Role == PreferredRole && !Seats[i].Occupant.IsValid())
		{
			return i;
		}
	}
	return INDEX_NONE;
}

bool AOWDVehiclePawn::AssignOccupantToSeat(AActor* Occupant, int32 SeatIndex)
{
	if (!Occupant || !Seats.IsValidIndex(SeatIndex) || Seats[SeatIndex].Occupant.IsValid())
	{
		return false;
	}

	Seats[SeatIndex].Occupant = Occupant;
	if (Seats[SeatIndex].Role == EOWDVehicleSeatRole::Driver)
	{
		SetEngineRunning(true);
	}
	return true;
}

void AOWDVehiclePawn::VacateSeat(AActor* Occupant)
{
	for (FOWDVehicleSeat& Seat : Seats)
	{
		if (Seat.Occupant.Get() == Occupant)
		{
			Seat.Occupant.Reset();
			if (Seat.Role == EOWDVehicleSeatRole::Driver)
			{
				if (UChaosVehicleMovementComponent* Move = GetVehicleMovementComponent())
				{
					Move->SetThrottleInput(0.0f);
					Move->SetBrakeInput(0.5f);
					Move->SetHandbrakeInput(true);
				}
			}
			break;
		}
	}
}

bool AOWDVehiclePawn::SwitchOccupantSeat(AActor* Occupant, int32 TargetSeatIndex)
{
	if (!Occupant || !Seats.IsValidIndex(TargetSeatIndex) || Seats[TargetSeatIndex].Occupant.IsValid())
	{
		return false;
	}

	VacateSeat(Occupant);
	return AssignOccupantToSeat(Occupant, TargetSeatIndex);
}

FTransform AOWDVehiclePawn::GetSeatWorldTransform(int32 SeatIndex) const
{
	if (Seats.IsValidIndex(SeatIndex) && GetMesh() && GetMesh()->DoesSocketExist(Seats[SeatIndex].SeatSocketName))
	{
		return GetMesh()->GetSocketTransform(Seats[SeatIndex].SeatSocketName);
	}
	return GetActorTransform();
}

FTransform AOWDVehiclePawn::GetEntryPointWorldTransform(int32 SeatIndex) const
{
	if (Seats.IsValidIndex(SeatIndex) && GetMesh() && GetMesh()->DoesSocketExist(Seats[SeatIndex].EntryPointSocketName))
	{
		return GetMesh()->GetSocketTransform(Seats[SeatIndex].EntryPointSocketName);
	}

	const float SideOffset = (SeatIndex % 2 == 0) ? -140.0f : 140.0f;
	FTransform Fallback = GetActorTransform();
	Fallback.SetLocation(GetActorLocation() + GetActorRightVector() * SideOffset);
	return Fallback;
}

void AOWDVehiclePawn::SetDoorOpen(int32 SeatIndex, bool bOpen)
{
	if (Seats.IsValidIndex(SeatIndex) && Seats[SeatIndex].bDoorOpen != bOpen)
	{
		Seats[SeatIndex].bDoorOpen = bOpen;
		OnDoorStateChanged.Broadcast(Seats[SeatIndex].DoorName, bOpen);
	}
}

void AOWDVehiclePawn::ToggleTrunk()
{
	bTrunkOpen = !bTrunkOpen;
	OnDoorStateChanged.Broadcast(TEXT("Trunk"), bTrunkOpen);
}

void AOWDVehiclePawn::ToggleHood()
{
	bHoodOpen = !bHoodOpen;
	OnDoorStateChanged.Broadcast(TEXT("Hood"), bHoodOpen);
}

void AOWDVehiclePawn::SetEngineRunning(bool bRunning)
{
	bEngineRunning = bRunning;
	if (!bEngineRunning)
	{
		if (UChaosVehicleMovementComponent* Move = GetVehicleMovementComponent())
		{
			Move->SetThrottleInput(0.0f);
		}
	}
}

void AOWDVehiclePawn::ToggleTransmissionMode()
{
	bManualTransmission = !bManualTransmission;
	if (UChaosWheeledVehicleMovementComponent* Move = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
	{
		Move->SetUseAutomaticGears(!bManualTransmission);
	}
}

void AOWDVehiclePawn::ShiftGearUp()
{
	if (!bManualTransmission)
	{
		return;
	}
	if (UChaosVehicleMovementComponent* Move = GetVehicleMovementComponent())
	{
		Move->SetTargetGear(Move->GetCurrentGear() + 1, true);
	}
}

void AOWDVehiclePawn::ShiftGearDown()
{
	if (!bManualTransmission)
	{
		return;
	}
	if (UChaosVehicleMovementComponent* Move = GetVehicleMovementComponent())
	{
		Move->SetTargetGear(Move->GetCurrentGear() - 1, true);
	}
}

void AOWDVehiclePawn::SetEnvironmentGripMultiplier(float Multiplier)
{
	EnvironmentGripMultiplier = FMath::Clamp(Multiplier, 0.35f, 1.25f);
	if (UChaosWheeledVehicleMovementComponent* Move = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
	{
		for (int32 i = 0; i < Move->Wheels.Num(); ++i)
		{
			Move->SetWheelFrictionMultiplier(i, EnvironmentGripMultiplier);
		}
	}
}

void AOWDVehiclePawn::CycleCameraMode()
{
	const uint8 NextMode = (static_cast<uint8>(CurrentCameraMode) + 1) % 4;
	SetCameraMode(static_cast<EOWDVehicleCameraMode>(NextMode));
}

void AOWDVehiclePawn::SetCameraMode(EOWDVehicleCameraMode NewMode)
{
	CurrentCameraMode = NewMode;
	ExteriorCamera->SetActive(false);
	InteriorCamera->SetActive(false);
	HoodCamera->SetActive(false);

	switch (CurrentCameraMode)
	{
	case EOWDVehicleCameraMode::ExteriorChase:
		ExteriorSpringArm->TargetArmLength = 540.0f;
		ExteriorSpringArm->SocketOffset = FVector(0.0f, 0.0f, 165.0f);
		ExteriorCamera->SetActive(true);
		break;
	case EOWDVehicleCameraMode::ExteriorClose:
		ExteriorSpringArm->TargetArmLength = 390.0f;
		ExteriorSpringArm->SocketOffset = FVector(0.0f, 0.0f, 130.0f);
		ExteriorCamera->SetActive(true);
		break;
	case EOWDVehicleCameraMode::InteriorCockpit:
		InteriorCamera->SetActive(true);
		break;
	case EOWDVehicleCameraMode::HoodCam:
		HoodCamera->SetActive(true);
		break;
	}
}

FOWDVehicleTelemetry AOWDVehiclePawn::GetTelemetry() const
{
	FOWDVehicleTelemetry Out;
	Out.bEngineRunning = bEngineRunning;
	Out.bManualTransmission = bManualTransmission;
	Out.bHandbrakeActive = bHandbrakeDown;
	Out.SteeringNormalized = LastSteeringInput;
	Out.ThrottleNormalized = LastThrottleInput;

	if (const UChaosWheeledVehicleMovementComponent* Move = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
	{
		Out.SpeedKmh = FMath::Abs(Move->GetForwardSpeed()) * 0.036f;
		Out.EngineRPM = Move->GetEngineRotationSpeed();
		Out.MaxRPM = Move->GetEngineMaxRotationSpeed();
		Out.CurrentGear = Move->GetCurrentGear();
	}
	return Out;
}

void AOWDVehiclePawn::Input_Throttle(const FInputActionValue& Value)
{
	LastThrottleInput = bEngineRunning ? Value.Get<float>() : 0.0f;
	if (UChaosVehicleMovementComponent* Move = GetVehicleMovementComponent())
	{
		Move->SetThrottleInput(LastThrottleInput);
	}
}

void AOWDVehiclePawn::Input_Brake(const FInputActionValue& Value)
{
	if (UChaosVehicleMovementComponent* Move = GetVehicleMovementComponent())
	{
		Move->SetBrakeInput(Value.Get<float>());
	}
}

void AOWDVehiclePawn::Input_Steering(const FInputActionValue& Value)
{
	LastSteeringInput = Value.Get<float>();
	if (UChaosVehicleMovementComponent* Move = GetVehicleMovementComponent())
	{
		Move->SetSteeringInput(LastSteeringInput);
	}
}

void AOWDVehiclePawn::Input_HandbrakeStarted()
{
	bHandbrakeDown = true;
	if (UChaosVehicleMovementComponent* Move = GetVehicleMovementComponent())
	{
		Move->SetHandbrakeInput(true);
	}
}

void AOWDVehiclePawn::Input_HandbrakeCompleted()
{
	bHandbrakeDown = false;
	if (UChaosVehicleMovementComponent* Move = GetVehicleMovementComponent())
	{
		Move->SetHandbrakeInput(false);
	}
}

void AOWDVehiclePawn::Input_LookAround(const FInputActionValue& Value)
{
	const FVector2D Look = Value.Get<FVector2D>();
	if (CurrentCameraMode == EOWDVehicleCameraMode::InteriorCockpit)
	{
		FRotator CamRot = InteriorCamera->GetRelativeRotation();
		CamRot.Yaw = FMath::Clamp(CamRot.Yaw + Look.X, -85.0f, 85.0f);
		CamRot.Pitch = FMath::Clamp(CamRot.Pitch - Look.Y, -35.0f, 35.0f);
		InteriorCamera->SetRelativeRotation(CamRot);
	}
	else if (ExteriorSpringArm)
	{
		FRotator ArmRot = ExteriorSpringArm->GetRelativeRotation();
		ArmRot.Yaw += Look.X;
		ArmRot.Pitch = FMath::Clamp(ArmRot.Pitch - Look.Y, -45.0f, 15.0f);
		ExteriorSpringArm->SetRelativeRotation(ArmRot);
	}
}

void AOWDVehiclePawn::Input_RequestExit()
{
	for (const FOWDVehicleSeat& Seat : Seats)
	{
		if (Seat.Role == EOWDVehicleSeatRole::Driver && Seat.Occupant.IsValid())
		{
			OnExitRequested.Broadcast(Seat.Occupant.Get());
			return;
		}
	}
}

void AOWDVehiclePawn::HandleMeshHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	const float ImpactStrength = NormalImpulse.Size() * 0.0001f;
	if (ImpactStrength < 12.0f)
	{
		return;
	}

	const EOWDVehicleDamageZone Zone = DetermineDamageZone(Hit.ImpactPoint);
	float& Health = ZoneHealth.FindOrAdd(Zone, 100.0f);
	Health = FMath::Clamp(Health - ImpactStrength * 0.35f, 0.0f, 100.0f);
	OnVehicleDamaged.Broadcast(Zone, ImpactStrength, Health);
}

EOWDVehicleDamageZone AOWDVehiclePawn::DetermineDamageZone(const FVector& WorldImpactPoint) const
{
	const FVector LocalHit = GetActorTransform().InverseTransformPosition(WorldImpactPoint);
	if (LocalHit.Z > 110.0f)
	{
		return EOWDVehicleDamageZone::Roof;
	}
	if (FMath::Abs(LocalHit.X) >= FMath::Abs(LocalHit.Y))
	{
		return (LocalHit.X >= 0.0f) ? EOWDVehicleDamageZone::Front : EOWDVehicleDamageZone::Rear;
	}
	return (LocalHit.Y >= 0.0f) ? EOWDVehicleDamageZone::Right : EOWDVehicleDamageZone::Left;
}
