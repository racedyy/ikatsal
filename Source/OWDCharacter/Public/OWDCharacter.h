#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "OWDInteractionInterface.h"
#include "OWDVehiclePawn.h"
#include "OWDCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UAnimMontage;
class UOWDCharacterAppearanceComponent;
struct FInputActionValue;

UENUM(BlueprintType)
enum class EOWDLocomotionGait : uint8
{
	Walk,
	Run,
	Sprint,
	Crouch
};

UENUM(BlueprintType)
enum class EOWDVehicleTransitionState : uint8
{
	OnFoot,
	ApproachingDoor,
	EnteringVehicle,
	SeatedInVehicle,
	ExitingVehicle
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWDOnInteractableFocused, AActor*, TargetActor, const TArray<FOWDInteractionOption>&, Options);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOWDOnVehicleTransitionChanged, EOWDVehicleTransitionState, NewState);

/**
 * Playable on-foot character (GTA V / inZOI style):
 * - Walk, Run, Sprint (with stamina), Jump, Crouch, natural stair climbing
 * - Proximity interaction scanner for vehicles, doors, buildings, shops, NPCs
 * - Smooth animated vehicle entry/exit state machine (character stays visible inside seat)
 * - Modular appearance component for live clothing, hair, and morph customization
 */
UCLASS()
class OWDCHARACTER_API AOWDCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AOWDCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, Category = "OWD|Character|Vehicle")
	bool BeginEnterVehicle(AOWDVehiclePawn* Vehicle, EOWDVehicleSeatRole PreferredRole = EOWDVehicleSeatRole::Driver);

	UFUNCTION(BlueprintCallable, Category = "OWD|Character|Vehicle")
	bool BeginExitVehicle();

	UFUNCTION(BlueprintCallable, Category = "OWD|Character|Interaction")
	bool TriggerInteractionOption(int32 OptionIndex = 0);

	UFUNCTION(BlueprintPure, Category = "OWD|Character|Movement")
	EOWDLocomotionGait GetCurrentGait() const { return CurrentGait; }

	UFUNCTION(BlueprintPure, Category = "OWD|Character|Movement")
	float GetStaminaNormalized() const { return Stamina / FMath::Max(1.0f, MaxStamina); }

	UFUNCTION(BlueprintPure, Category = "OWD|Character|Vehicle")
	EOWDVehicleTransitionState GetVehicleTransitionState() const { return VehicleTransitionState; }

	UFUNCTION(BlueprintPure, Category = "OWD|Character|Vehicle")
	AOWDVehiclePawn* GetCurrentVehicle() const { return CurrentVehicle.Get(); }

	UFUNCTION(BlueprintPure, Category = "OWD|Character|Appearance")
	UOWDCharacterAppearanceComponent* GetAppearanceComponent() const { return AppearanceComponent; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Movement")
	float WalkSpeed = 220.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Movement")
	float RunSpeed = 460.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Movement")
	float SprintSpeed = 680.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Movement")
	float CrouchMoveSpeed = 190.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Movement")
	float MaxStamina = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Interaction")
	float InteractionScanRadius = 260.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|VehicleTransition")
	float EntryBlendDuration = 0.75f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|VehicleTransition")
	float ExitBlendDuration = 0.65f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|VehicleTransition")
	TObjectPtr<UAnimMontage> EnterVehicleMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|VehicleTransition")
	TObjectPtr<UAnimMontage> ExitVehicleMontage;

	// Enhanced Input Actions
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_Move;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_Look;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_Jump;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_Sprint;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_WalkToggle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_CrouchToggle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_Interact;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Events")
	FOWDOnInteractableFocused OnInteractableFocused;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Events")
	FOWDOnVehicleTransitionChanged OnVehicleTransitionChanged;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Appearance")
	TObjectPtr<UOWDCharacterAppearanceComponent> AppearanceComponent;

private:
	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_SprintStarted();
	void Input_SprintCompleted();
	void Input_ToggleWalk();
	void Input_ToggleCrouch();
	void Input_InteractPrimary();

	void UpdateGaitAndStamina(float DeltaSeconds);
	void ScanNearbyInteractables();
	void TickVehicleTransition(float DeltaSeconds);
	void FinishEnterVehicle();
	void FinishExitVehicle();

	UFUNCTION()
	void HandleVehicleExitRequested(AActor* Occupant);

	EOWDLocomotionGait CurrentGait = EOWDLocomotionGait::Run;
	bool bWalkModeToggled = false;
	bool bSprintHeld = false;
	float Stamina = 100.0f;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> FocusedInteractable;

	TArray<FOWDInteractionOption> FocusedOptions;

	// Vehicle transition state
	EOWDVehicleTransitionState VehicleTransitionState = EOWDVehicleTransitionState::OnFoot;
	TWeakObjectPtr<AOWDVehiclePawn> CurrentVehicle;
	int32 TargetSeatIndex = INDEX_NONE;
	float TransitionElapsed = 0.0f;
	FTransform TransitionStartTransform;
	FTransform TransitionTargetTransform;
};
