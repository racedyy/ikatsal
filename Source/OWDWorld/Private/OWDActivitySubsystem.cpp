#include "OWDActivitySubsystem.h"
#include "OWDVehiclePawn.h"
#include "OWDSaveSubsystem.h"
#include "Engine/GameInstance.h"

TStatId UOWDActivitySubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UOWDActivitySubsystem, STATGROUP_Tickables);
}

void UOWDActivitySubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (ActiveType == EOWDActivityType::None)
	{
		return;
	}

	AOWDVehiclePawn* Vehicle = ActiveVehicle.Get();
	if (!Vehicle)
	{
		CancelActiveActivity();
		return;
	}

	ElapsedSeconds += DeltaTime;

	const FOWDVehicleTelemetry Telemetry = Vehicle->GetTelemetry();
	PeakSpeedKmh = FMath::Max(PeakSpeedKmh, Telemetry.SpeedKmh);

	if (ActiveType == EOWDActivityType::DriftChallenge)
	{
		UpdateDriftTelemetry(DeltaTime, Vehicle);
	}
}

bool UOWDActivitySubsystem::StartActivity(FName ActivityId, EOWDActivityType Type, AOWDVehiclePawn* Participant, int32 TotalCheckpoints, int32 TotalLaps, int64 BaseReward)
{
	if (!Participant || Type == EOWDActivityType::None)
	{
		return false;
	}

	ActiveActivityId = ActivityId;
	ActiveType = Type;
	ActiveVehicle = Participant;
	NumCheckpoints = FMath::Max(1, TotalCheckpoints);
	NumLaps = FMath::Max(1, TotalLaps);
	ExpectedCheckpointIndex = 0;
	CurrentLap = 1;
	ActiveBaseReward = BaseReward;
	ElapsedSeconds = 0.0f;
	PeakSpeedKmh = 0.0f;
	CurrentDriftCombo = 0.0f;
	TotalDriftScore = 0.0f;
	DriftMultiplier = 1.0f;
	DriftGraceTimer = 0.0f;

	OnActivityStarted.Broadcast(ActiveActivityId, ActiveType);
	return true;
}

void UOWDActivitySubsystem::NotifyCheckpointPassed(int32 CheckpointIndex, AOWDVehiclePawn* Vehicle)
{
	if (ActiveType == EOWDActivityType::None || Vehicle != ActiveVehicle.Get())
	{
		return;
	}

	if (CheckpointIndex != ExpectedCheckpointIndex)
	{
		return;
	}

	OnCheckpointReached.Broadcast(CheckpointIndex, CurrentLap);
	ExpectedCheckpointIndex++;

	if (ExpectedCheckpointIndex >= NumCheckpoints)
	{
		if (ActiveType == EOWDActivityType::CircuitRace && CurrentLap < NumLaps)
		{
			CurrentLap++;
			ExpectedCheckpointIndex = 0;
		}
		else
		{
			// Bank any active drift combo at finish line
			TotalDriftScore += CurrentDriftCombo * DriftMultiplier;
			CurrentDriftCombo = 0.0f;
			CompleteActiveActivity(true);
		}
	}
}

void UOWDActivitySubsystem::TriggerSpeedTrap(FName TrapId, AOWDVehiclePawn* Vehicle, float TargetSpeedKmh, int64 Reward)
{
	if (!Vehicle)
	{
		return;
	}

	const float SpeedKmh = Vehicle->GetTelemetry().SpeedKmh;
	const bool bPassed = SpeedKmh >= TargetSpeedKmh;

	FOWDActivityResult Result;
	Result.ActivityId = TrapId;
	Result.Type = EOWDActivityType::SpeedTrap;
	Result.PeakSpeedKmh = SpeedKmh;
	Result.bCompleted = bPassed;
	Result.CurrencyReward = bPassed ? Reward : 0;

	if (bPassed && GetWorld() && GetWorld()->GetGameInstance())
	{
		if (UOWDSaveSubsystem* SaveSys = GetWorld()->GetGameInstance()->GetSubsystem<UOWDSaveSubsystem>())
		{
			SaveSys->AddCurrency(Result.CurrencyReward);
		}
	}

	OnActivityFinished.Broadcast(Result);
}

void UOWDActivitySubsystem::CancelActiveActivity()
{
	if (ActiveType != EOWDActivityType::None)
	{
		CompleteActiveActivity(false);
	}
}

void UOWDActivitySubsystem::UpdateDriftTelemetry(float DeltaTime, AOWDVehiclePawn* Vehicle)
{
	const FVector Velocity = Vehicle->GetVelocity();
	const float SpeedCmPerSec = Velocity.Size2D();
	const float SpeedKmh = SpeedCmPerSec * 0.036f;

	if (SpeedKmh > 28.0f)
	{
		const FVector VelDir = Velocity.GetSafeNormal2D();
		const FVector FwdDir = Vehicle->GetActorForwardVector().GetSafeNormal2D();
		const float CosAngle = FMath::Clamp(FVector::DotProduct(VelDir, FwdDir), -1.0f, 1.0f);
		const float SlipDegrees = FMath::RadiansToDegrees(FMath::Acos(CosAngle));

		// Realistic drift slip window: 14 to 78 degrees
		if (SlipDegrees >= 14.0f && SlipDegrees <= 78.0f)
		{
			DriftGraceTimer = 1.25f;
			const float PointsPerSec = (SpeedKmh * 1.8f) * (SlipDegrees / 30.0f);
			CurrentDriftCombo += PointsPerSec * DeltaTime;
			DriftMultiplier = FMath::Clamp(1.0f + (CurrentDriftCombo / 2500.0f), 1.0f, 5.0f);
			OnDriftScoreUpdated.Broadcast(CurrentDriftCombo, TotalDriftScore, DriftMultiplier);
			return;
		}
	}

	if (CurrentDriftCombo > 0.0f)
	{
		DriftGraceTimer -= DeltaTime;
		if (DriftGraceTimer <= 0.0f)
		{
			TotalDriftScore += CurrentDriftCombo * DriftMultiplier;
			CurrentDriftCombo = 0.0f;
			DriftMultiplier = 1.0f;
			OnDriftScoreUpdated.Broadcast(CurrentDriftCombo, TotalDriftScore, DriftMultiplier);
		}
	}
}

void UOWDActivitySubsystem::CompleteActiveActivity(bool bSuccess)
{
	FOWDActivityResult Result;
	Result.ActivityId = ActiveActivityId;
	Result.Type = ActiveType;
	Result.ElapsedSeconds = ElapsedSeconds;
	Result.DriftScore = TotalDriftScore;
	Result.PeakSpeedKmh = PeakSpeedKmh;
	Result.bCompleted = bSuccess;

	if (bSuccess)
	{
		const int64 DriftBonus = (ActiveType == EOWDActivityType::DriftChallenge)
			? static_cast<int64>(TotalDriftScore * 0.25f)
			: 0;
		Result.CurrencyReward = ActiveBaseReward + DriftBonus;

		if (GetWorld() && GetWorld()->GetGameInstance())
		{
			if (UOWDSaveSubsystem* SaveSys = GetWorld()->GetGameInstance()->GetSubsystem<UOWDSaveSubsystem>())
			{
				SaveSys->AddCurrency(Result.CurrencyReward);
			}
		}
	}

	ActiveActivityId = NAME_None;
	ActiveType = EOWDActivityType::None;
	ActiveVehicle.Reset();

	OnActivityFinished.Broadcast(Result);
}
