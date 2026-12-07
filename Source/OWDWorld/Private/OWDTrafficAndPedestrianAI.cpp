#include "OWDTrafficAndPedestrianAI.h"
#include "OWDVehiclePawn.h"
#include "ChaosVehicleMovementComponent.h"
#include "Components/SplineComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"

AOWDTrafficSplineRoad::AOWDTrafficSplineRoad()
{
	PrimaryActorTick.bCanEverTick = false;
	LaneSpline = CreateDefaultSubobject<USplineComponent>(TEXT("LaneSpline"));
	SetRootComponent(LaneSpline);
}

AOWDTrafficAIController::AOWDTrafficAIController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AOWDTrafficAIController::AssignRoadSpline(AOWDTrafficSplineRoad* Road, float InitialDistance)
{
	CurrentRoad = Road;
	DistanceAlongSpline = InitialDistance;
}

void AOWDTrafficAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AOWDVehiclePawn* Vehicle = Cast<AOWDVehiclePawn>(GetPawn());
	AOWDTrafficSplineRoad* Road = CurrentRoad.Get();
	if (!Vehicle || !Road || !Road->LaneSpline)
	{
		return;
	}

	UChaosVehicleMovementComponent* Move = Vehicle->GetVehicleMovementComponent();
	if (!Move)
	{
		return;
	}

	const float SplineLength = Road->LaneSpline->GetSplineLength();
	const FVector VehicleLoc = Vehicle->GetActorLocation();
	const float ClosestKey = Road->LaneSpline->FindInputKeyClosestToWorldLocation(VehicleLoc);
	DistanceAlongSpline = Road->LaneSpline->GetDistanceAlongSplineAtSplineInputKey(ClosestKey);

	// Advance to next connected lane when reaching the end
	if (DistanceAlongSpline >= SplineLength - 300.0f && !Road->NextConnectedLanes.IsEmpty())
	{
		if (Road->EndSignalState == EOWDTrafficSignalState::Red)
		{
			Move->SetThrottleInput(0.0f);
			Move->SetBrakeInput(1.0f);
			return;
		}
		const int32 NextIdx = FMath::RandRange(0, Road->NextConnectedLanes.Num() - 1);
		if (Road->NextConnectedLanes[NextIdx])
		{
			CurrentRoad = Road->NextConnectedLanes[NextIdx];
			DistanceAlongSpline = 0.0f;
			return;
		}
	}

	// Look ahead along the spline to compute steering angle
	const float LookAheadDist = FMath::Min(DistanceAlongSpline + 650.0f, SplineLength);
	const FVector TargetPoint = Road->LaneSpline->GetLocationAtDistanceAlongSpline(LookAheadDist, ESplineCoordinateSpace::World);
	const FVector ToTarget = (TargetPoint - VehicleLoc).GetSafeNormal();
	const float RightDot = FVector::DotProduct(Vehicle->GetActorRightVector(), ToTarget);
	Move->SetSteeringInput(FMath::Clamp(RightDot * 2.2f, -1.0f, 1.0f));

	// Forward obstacle sweep (respects other cars and pedestrians)
	FHitResult Hit;
	const FVector TraceStart = VehicleLoc + FVector(0.0f, 0.0f, 90.0f) + Vehicle->GetActorForwardVector() * 240.0f;
	const FVector TraceEnd = TraceStart + Vehicle->GetActorForwardVector() * ObstacleCheckDistanceCm;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Vehicle);

	const bool bBlockedAhead = GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params);
	const float CurrentKmh = FMath::Abs(Move->GetForwardSpeed()) * 0.036f;
	const float TargetKmh = Road->SpeedLimitKmh * DriverAggressionFactor;

	if (bBlockedAhead)
	{
		Move->SetThrottleInput(0.0f);
		Move->SetBrakeInput(0.85f);
	}
	else if (CurrentKmh < TargetKmh)
	{
		Move->SetBrakeInput(0.0f);
		Move->SetThrottleInput(FMath::Clamp((TargetKmh - CurrentKmh) / 30.0f, 0.15f, 0.75f));
	}
	else
	{
		Move->SetThrottleInput(0.0f);
		Move->SetBrakeInput(0.15f);
	}
}

AOWDPedestrianCharacter::AOWDPedestrianCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	GetCharacterMovement()->MaxWalkSpeed = 165.0f;
}

void AOWDPedestrianCharacter::BeginPlay()
{
	Super::BeginPlay();
	PickNextDestination();
}

void AOWDPedestrianCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	DecisionTimer -= DeltaSeconds;
	if (DecisionTimer <= 0.0f)
	{
		DecisionTimer = FMath::FRandRange(6.0f, 14.0f);
		if (CurrentState == EOWDPedestrianState::ReactingToDanger)
		{
			CurrentState = EOWDPedestrianState::Walking;
			GetCharacterMovement()->MaxWalkSpeed = 165.0f;
		}
		PickNextDestination();
	}

	LODCheckTimer -= DeltaSeconds;
	if (LODCheckTimer <= 0.0f)
	{
		LODCheckTimer = 1.5f;
		UpdateDistanceLOD();
	}
}

void AOWDPedestrianCharacter::ReactToDanger(FVector DangerOrigin)
{
	CurrentState = EOWDPedestrianState::ReactingToDanger;
	GetCharacterMovement()->MaxWalkSpeed = 420.0f;
	DecisionTimer = 6.0f;

	if (AAIController* AIC = Cast<AAIController>(GetController()))
	{
		const FVector FleeDir = (GetActorLocation() - DangerOrigin).GetSafeNormal2D();
		AIC->MoveToLocation(GetActorLocation() + FleeDir * 1200.0f);
	}
}

void AOWDPedestrianCharacter::PickNextDestination()
{
	AAIController* AIC = Cast<AAIController>(GetController());
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!AIC || !NavSys)
	{
		return;
	}

	FNavLocation RandomPoint;
	if (NavSys->GetRandomReachablePointInRadius(GetActorLocation(), WanderRadius, RandomPoint))
	{
		CurrentState = EOWDPedestrianState::Walking;
		AIC->MoveToLocation(RandomPoint.Location, 50.0f);
	}
}

void AOWDPedestrianCharacter::UpdateDistanceLOD()
{
	const APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	const APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;
	if (!PlayerPawn)
	{
		return;
	}

	const float DistSq = FVector::DistSquared(GetActorLocation(), PlayerPawn->GetActorLocation());
	// Reduce tick frequency for distant pedestrians to preserve open-world performance
	if (DistSq > FMath::Square(15000.0f))
	{
		SetActorTickInterval(0.5f);
	}
	else if (DistSq > FMath::Square(7500.0f))
	{
		SetActorTickInterval(0.15f);
	}
	else
	{
		SetActorTickInterval(0.0f);
	}
}
