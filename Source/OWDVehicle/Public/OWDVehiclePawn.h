#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "OWDInteractionInterface.h"
#include "OWDVehiclePawn.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UOWDVehicleCustomizationComponent;
struct FInputActionValue;

UENUM(BlueprintType)
enum class EOWDVehicleCameraMode : uint8
{
	ExteriorChase,
	ExteriorClose,
	InteriorCockpit,
	HoodCam
};

UENUM(BlueprintType)
enum class EOWDVehicleSeatRole : uint8
{
	Driver,
	FrontPassenger,
	RearLeft,
	RearRight
};

UENUM(BlueprintType)
enum class EOWDVehicleDamageZone : uint8
{
	Front,
	Rear,
	Left,
	Right,
	Roof
};

USTRUCT(BlueprintType)
struct OWDVEHICLE_API FOWDVehicleSeat
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seat")
	EOWDVehicleSeatRole Role = EOWDVehicleSeatRole::Driver;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seat")
	FName SeatSocketName = TEXT("Seat_Driver");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seat")
	FName EntryPointSocketName = TEXT("Entry_Driver");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seat")
	FName DoorName = TEXT("Door_FL");

	UPROPERTY(BlueprintReadOnly, Category = "Seat")
	bool bDoorOpen = false;

	UPROPERTY(BlueprintReadOnly, Category = "Seat")
	float DoorOpenAlpha = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Seat")
	TWeakObjectPtr<AActor> Occupant;
};

USTRUCT(BlueprintType)
struct OWDVEHICLE_API FOWDVehicleTelemetry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float SpeedKmh = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float EngineRPM = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float MaxRPM = 8000.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	int32 CurrentGear = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	bool bManualTransmission = false;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	bool bEngineRunning = false;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	bool bHandbrakeActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float SteeringNormalized = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Telemetry")
	float ThrottleNormalized = 0.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOWDOnVehicleDamaged, EOWDVehicleDamageZone, Zone, float, ImpactStrength, float, RemainingZoneHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWDOnVehicleDoorStateChanged, FName, PanelName, bool, bIsOpen);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOWDOnVehicleExitRequested, AActor*, Occupant);

/**
 * Base realistic Chaos Vehicle Pawn supporting:
 * - Automatic & Manual transmission, handbrake/drift, weather/surface grip modifiers
 * - Animated doors, hood, trunk, and multi-seat occupancy
 * - Exterior Chase, Close, Interior Cockpit (for animated dash & mirrors), and Hood cameras
 * - Zone-based collision damage and real-time 3D customization
 */
UCLASS()
class OWDVEHICLE_API AOWDVehiclePawn : public AWheeledVehiclePawn, public IOWDInteractable
{
	GENERATED_BODY()

public:
	AOWDVehiclePawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// IOWDInteractable
	virtual void GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const override;
	virtual bool ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId) override;
	virtual FVector GetInteractionPromptLocation_Implementation() const override;

	// Seat & Panel Controls
	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Seats")
	int32 FindAvailableSeatIndex(EOWDVehicleSeatRole PreferredRole) const;

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Seats")
	bool AssignOccupantToSeat(AActor* Occupant, int32 SeatIndex);

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Seats")
	void VacateSeat(AActor* Occupant);

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Seats")
	bool SwitchOccupantSeat(AActor* Occupant, int32 TargetSeatIndex);

	UFUNCTION(BlueprintPure, Category = "OWD|Vehicle|Seats")
	FTransform GetSeatWorldTransform(int32 SeatIndex) const;

	UFUNCTION(BlueprintPure, Category = "OWD|Vehicle|Seats")
	FTransform GetEntryPointWorldTransform(int32 SeatIndex) const;

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Panels")
	void SetDoorOpen(int32 SeatIndex, bool bOpen);

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Panels")
	void ToggleTrunk();

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Panels")
	void ToggleHood();

	// Engine & Driving
	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Driving")
	void SetEngineRunning(bool bRunning);

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Driving")
	void ToggleTransmissionMode();

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Driving")
	void ShiftGearUp();

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Driving")
	void ShiftGearDown();

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Driving")
	void SetEnvironmentGripMultiplier(float Multiplier);

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Camera")
	void CycleCameraMode();

	UFUNCTION(BlueprintCallable, Category = "OWD|Vehicle|Camera")
	void SetCameraMode(EOWDVehicleCameraMode NewMode);

	UFUNCTION(BlueprintPure, Category = "OWD|Vehicle|Telemetry")
	FOWDVehicleTelemetry GetTelemetry() const;

	UFUNCTION(BlueprintPure, Category = "OWD|Vehicle|Customization")
	UOWDVehicleCustomizationComponent* GetCustomizationComponent() const { return CustomizationComponent; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OWD|Vehicle|Seats")
	TArray<FOWDVehicleSeat> Seats;

	UPROPERTY(BlueprintReadOnly, Category = "OWD|Vehicle|Panels")
	bool bTrunkOpen = false;

	UPROPERTY(BlueprintReadOnly, Category = "OWD|Vehicle|Panels")
	float TrunkOpenAlpha = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "OWD|Vehicle|Panels")
	bool bHoodOpen = false;

	UPROPERTY(BlueprintReadOnly, Category = "OWD|Vehicle|Panels")
	float HoodOpenAlpha = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "OWD|Vehicle|Damage")
	TMap<EOWDVehicleDamageZone, float> ZoneHealth;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Vehicle|Events")
	FOWDOnVehicleDamaged OnVehicleDamaged;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Vehicle|Events")
	FOWDOnVehicleDoorStateChanged OnDoorStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "OWD|Vehicle|Events")
	FOWDOnVehicleExitRequested OnExitRequested;

	// Enhanced Input Actions (assigned in Vehicle Blueprint)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_Throttle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_Brake;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_Steering;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_Handbrake;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_LookAround;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_CycleCamera;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_ShiftUp;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_ShiftDown;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_ToggleTransmission;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OWD|Input")
	TObjectPtr<UInputAction> IA_ExitVehicle;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleMeshHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Camera")
	TObjectPtr<USpringArmComponent> ExteriorSpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Camera")
	TObjectPtr<UCameraComponent> ExteriorCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Camera")
	TObjectPtr<UCameraComponent> InteriorCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Camera")
	TObjectPtr<UCameraComponent> HoodCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|Customization")
	TObjectPtr<UOWDVehicleCustomizationComponent> CustomizationComponent;

private:
	void Input_Throttle(const FInputActionValue& Value);
	void Input_Brake(const FInputActionValue& Value);
	void Input_Steering(const FInputActionValue& Value);
	void Input_HandbrakeStarted();
	void Input_HandbrakeCompleted();
	void Input_LookAround(const FInputActionValue& Value);
	void Input_RequestExit();

	void UpdatePanelAnimations(float DeltaSeconds);
	EOWDVehicleDamageZone DetermineDamageZone(const FVector& WorldImpactPoint) const;

	EOWDVehicleCameraMode CurrentCameraMode = EOWDVehicleCameraMode::ExteriorChase;
	bool bEngineRunning = false;
	bool bManualTransmission = false;
	bool bHandbrakeDown = false;
	float LastThrottleInput = 0.0f;
	float LastSteeringInput = 0.0f;
	float EnvironmentGripMultiplier = 1.0f;
};
