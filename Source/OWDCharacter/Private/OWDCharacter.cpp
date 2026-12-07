#include "OWDCharacter.h"
#include "OWDCharacterAppearanceComponent.h"
#include "OWDCharacterModule.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Engine/OverlapResult.h"

AOWDCharacter::AOWDCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = true;
	MoveComp->RotationRate = FRotator(0.0f, 520.0f, 0.0f);
	MoveComp->JumpZVelocity = 480.0f;
	MoveComp->AirControl = 0.25f;
	MoveComp->MaxWalkSpeed = RunSpeed;
	MoveComp->MaxWalkSpeedCrouched = CrouchMoveSpeed;
	MoveComp->NavAgentProps.bCanCrouch = true;
	MoveComp->MaxStepHeight = 45.0f;
	MoveComp->SetWalkableFloorAngle(48.0f);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 310.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 55.0f, 68.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 10.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	AppearanceComponent = CreateDefaultSubobject<UOWDCharacterAppearanceComponent>(TEXT("AppearanceComponent"));
}

void AOWDCharacter::BeginPlay()
{
	Super::BeginPlay();
	Stamina = MaxStamina;
}

void AOWDCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (VehicleTransitionState == EOWDVehicleTransitionState::OnFoot)
	{
		UpdateGaitAndStamina(DeltaSeconds);
		ScanNearbyInteractables();
	}
	else if (VehicleTransitionState != EOWDVehicleTransitionState::SeatedInVehicle)
	{
		TickVehicleTransition(DeltaSeconds);
	}
}

void AOWDCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		return;
	}

	if (IA_Move)
	{
		EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AOWDCharacter::Input_Move);
	}
	if (IA_Look)
	{
		EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AOWDCharacter::Input_Look);
	}
	if (IA_Jump)
	{
		EIC->BindAction(IA_Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
		EIC->BindAction(IA_Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
	if (IA_Sprint)
	{
		EIC->BindAction(IA_Sprint, ETriggerEvent::Started, this, &AOWDCharacter::Input_SprintStarted);
		EIC->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &AOWDCharacter::Input_SprintCompleted);
	}
	if (IA_WalkToggle)
	{
		EIC->BindAction(IA_WalkToggle, ETriggerEvent::Started, this, &AOWDCharacter::Input_ToggleWalk);
	}
	if (IA_CrouchToggle)
	{
		EIC->BindAction(IA_CrouchToggle, ETriggerEvent::Started, this, &AOWDCharacter::Input_ToggleCrouch);
	}
	if (IA_Interact)
	{
		EIC->BindAction(IA_Interact, ETriggerEvent::Started, this, &AOWDCharacter::Input_InteractPrimary);
	}
}

void AOWDCharacter::Input_Move(const FInputActionValue& Value)
{
	if (VehicleTransitionState != EOWDVehicleTransitionState::OnFoot || !Controller)
	{
		return;
	}

	const FVector2D MovementVector = Value.Get<FVector2D>();
	const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	const FVector ForwardDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDir, MovementVector.Y);
	AddMovementInput(RightDir, MovementVector.X);
}

void AOWDCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D LookAxis = Value.Get<FVector2D>();
	AddControllerYawInput(LookAxis.X);
	AddControllerPitchInput(LookAxis.Y);
}

void AOWDCharacter::Input_SprintStarted()
{
	bSprintHeld = true;
}

void AOWDCharacter::Input_SprintCompleted()
{
	bSprintHeld = false;
}

void AOWDCharacter::Input_ToggleWalk()
{
	bWalkModeToggled = !bWalkModeToggled;
}

void AOWDCharacter::Input_ToggleCrouch()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void AOWDCharacter::Input_InteractPrimary()
{
	TriggerInteractionOption(0);
}

void AOWDCharacter::UpdateGaitAndStamina(float DeltaSeconds)
{
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	const bool bIsMoving = GetVelocity().SizeSquared2D() > 100.0f;

	if (bIsCrouched)
	{
		CurrentGait = EOWDLocomotionGait::Crouch;
		Stamina = FMath::Min(MaxStamina, Stamina + 16.0f * DeltaSeconds);
		return;
	}

	if (bSprintHeld && bIsMoving && Stamina > 5.0f)
	{
		CurrentGait = EOWDLocomotionGait::Sprint;
		MoveComp->MaxWalkSpeed = SprintSpeed;
		Stamina = FMath::Max(0.0f, Stamina - 22.0f * DeltaSeconds);
	}
	else if (bWalkModeToggled)
	{
		CurrentGait = EOWDLocomotionGait::Walk;
		MoveComp->MaxWalkSpeed = WalkSpeed;
		Stamina = FMath::Min(MaxStamina, Stamina + 18.0f * DeltaSeconds);
	}
	else
	{
		CurrentGait = EOWDLocomotionGait::Run;
		MoveComp->MaxWalkSpeed = RunSpeed;
		Stamina = FMath::Min(MaxStamina, Stamina + 12.0f * DeltaSeconds);
	}
}

void AOWDCharacter::ScanNearbyInteractables()
{
	TArray<FOverlapResult> Overlaps;
	FCollisionShape Sphere = FCollisionShape::MakeSphere(InteractionScanRadius);
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	GetWorld()->OverlapMultiByChannel(Overlaps, GetActorLocation(), FQuat::Identity, ECC_WorldDynamic, Sphere, Params);

	AActor* BestActor = nullptr;
	float BestDistSq = FLT_MAX;

	for (const FOverlapResult& Res : Overlaps)
	{
		AActor* Candidate = Res.GetActor();
		if (Candidate && Candidate->Implements<UOWDInteractable>())
		{
			const float DistSq = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				BestActor = Candidate;
			}
		}
	}

	if (BestActor != FocusedInteractable.Get())
	{
		FocusedInteractable = BestActor;
		FocusedOptions.Reset();
		if (BestActor)
		{
			IOWDInteractable::Execute_GetInteractionOptions(BestActor, this, FocusedOptions);
		}
		OnInteractableFocused.Broadcast(BestActor, FocusedOptions);
	}
}

bool AOWDCharacter::TriggerInteractionOption(int32 OptionIndex)
{
	AActor* Target = FocusedInteractable.Get();
	if (!Target || !FocusedOptions.IsValidIndex(OptionIndex))
	{
		return false;
	}

	const FName ActionId = FocusedOptions[OptionIndex].ActionId;

	if (AOWDVehiclePawn* Vehicle = Cast<AOWDVehiclePawn>(Target))
	{
		if (ActionId == TEXT("EnterDriver"))
		{
			return BeginEnterVehicle(Vehicle, EOWDVehicleSeatRole::Driver);
		}
		if (ActionId == TEXT("EnterPassenger"))
		{
			return BeginEnterVehicle(Vehicle, EOWDVehicleSeatRole::FrontPassenger);
		}
	}

	return IOWDInteractable::Execute_ExecuteInteraction(Target, this, ActionId);
}

bool AOWDCharacter::BeginEnterVehicle(AOWDVehiclePawn* Vehicle, EOWDVehicleSeatRole PreferredRole)
{
	if (!Vehicle || VehicleTransitionState != EOWDVehicleTransitionState::OnFoot)
	{
		return false;
	}

	const int32 SeatIdx = Vehicle->FindAvailableSeatIndex(PreferredRole);
	if (SeatIdx == INDEX_NONE)
	{
		return false;
	}

	CurrentVehicle = Vehicle;
	TargetSeatIndex = SeatIdx;

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Step 1: Open vehicle door & smoothly blend character from current spot into seat
	Vehicle->SetDoorOpen(TargetSeatIndex, true);
	TransitionStartTransform = GetActorTransform();
	TransitionTargetTransform = Vehicle->GetSeatWorldTransform(TargetSeatIndex);
	TransitionElapsed = 0.0f;

	if (EnterVehicleMontage)
	{
		PlayAnimMontage(EnterVehicleMontage);
	}

	VehicleTransitionState = EOWDVehicleTransitionState::EnteringVehicle;
	OnVehicleTransitionChanged.Broadcast(VehicleTransitionState);
	return true;
}

bool AOWDCharacter::BeginExitVehicle()
{
	AOWDVehiclePawn* Vehicle = CurrentVehicle.Get();
	if (!Vehicle || VehicleTransitionState != EOWDVehicleTransitionState::SeatedInVehicle)
	{
		return false;
	}

	Vehicle->OnExitRequested.RemoveDynamic(this, &AOWDCharacter::HandleVehicleExitRequested);
	Vehicle->SetDoorOpen(TargetSeatIndex, true);
	Vehicle->VacateSeat(this);

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	TransitionStartTransform = GetActorTransform();
	TransitionTargetTransform = Vehicle->GetEntryPointWorldTransform(TargetSeatIndex);
	TransitionElapsed = 0.0f;

	if (ExitVehicleMontage)
	{
		PlayAnimMontage(ExitVehicleMontage);
	}

	VehicleTransitionState = EOWDVehicleTransitionState::ExitingVehicle;
	OnVehicleTransitionChanged.Broadcast(VehicleTransitionState);
	return true;
}

void AOWDCharacter::TickVehicleTransition(float DeltaSeconds)
{
	AOWDVehiclePawn* Vehicle = CurrentVehicle.Get();
	if (!Vehicle)
	{
		VehicleTransitionState = EOWDVehicleTransitionState::OnFoot;
		return;
	}

	const float Duration = (VehicleTransitionState == EOWDVehicleTransitionState::EnteringVehicle)
		? EntryBlendDuration
		: ExitBlendDuration;

	TransitionElapsed += DeltaSeconds;
	const float Alpha = FMath::Clamp(TransitionElapsed / FMath::Max(0.05f, Duration), 0.0f, 1.0f);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 2.0f);

	// Keep target transform updated if the vehicle moves slightly
	TransitionTargetTransform = (VehicleTransitionState == EOWDVehicleTransitionState::EnteringVehicle)
		? Vehicle->GetSeatWorldTransform(TargetSeatIndex)
		: Vehicle->GetEntryPointWorldTransform(TargetSeatIndex);

	FTransform Blended;
	Blended.Blend(TransitionStartTransform, TransitionTargetTransform, SmoothAlpha);
	SetActorTransform(Blended);

	if (Alpha >= 1.0f)
	{
		if (VehicleTransitionState == EOWDVehicleTransitionState::EnteringVehicle)
		{
			FinishEnterVehicle();
		}
		else if (VehicleTransitionState == EOWDVehicleTransitionState::ExitingVehicle)
		{
			FinishExitVehicle();
		}
	}
}

void AOWDCharacter::FinishEnterVehicle()
{
	AOWDVehiclePawn* Vehicle = CurrentVehicle.Get();
	if (!Vehicle)
	{
		return;
	}

	Vehicle->AssignOccupantToSeat(this, TargetSeatIndex);
	AttachToComponent(Vehicle->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, Vehicle->Seats[TargetSeatIndex].SeatSocketName);
	Vehicle->SetDoorOpen(TargetSeatIndex, false);

	Vehicle->OnExitRequested.AddDynamic(this, &AOWDCharacter::HandleVehicleExitRequested);

	VehicleTransitionState = EOWDVehicleTransitionState::SeatedInVehicle;
	OnVehicleTransitionChanged.Broadcast(VehicleTransitionState);

	if (Vehicle->Seats[TargetSeatIndex].Role == EOWDVehicleSeatRole::Driver)
	{
		if (AController* Ctrl = GetController())
		{
			Ctrl->Possess(Vehicle);
		}
	}
}

void AOWDCharacter::FinishExitVehicle()
{
	AOWDVehiclePawn* Vehicle = CurrentVehicle.Get();
	if (Vehicle)
	{
		Vehicle->SetDoorOpen(TargetSeatIndex, false);
		if (AController* VehicleCtrl = Vehicle->GetController())
		{
			VehicleCtrl->Possess(this);
		}
	}

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	CurrentVehicle.Reset();
	TargetSeatIndex = INDEX_NONE;
	VehicleTransitionState = EOWDVehicleTransitionState::OnFoot;
	OnVehicleTransitionChanged.Broadcast(VehicleTransitionState);
}

void AOWDCharacter::HandleVehicleExitRequested(AActor* Occupant)
{
	if (Occupant == this)
	{
		BeginExitVehicle();
	}
}
