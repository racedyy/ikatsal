#include "OWDDealershipStation.h"
#include "OWDVehiclePawn.h"
#include "OWDContentRegistrySubsystem.h"
#include "OWDSaveSubsystem.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameInstance.h"

AOWDDealershipStation::AOWDDealershipStation()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	TurntableAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("TurntableAnchor"));
	TurntableAnchor->SetupAttachment(Root);

	DeliverySpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("DeliverySpawnPoint"));
	DeliverySpawnPoint->SetupAttachment(Root);
	DeliverySpawnPoint->SetRelativeLocation(FVector(800.0f, 0.0f, 0.0f));

	ShowroomSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("ShowroomSpringArm"));
	ShowroomSpringArm->SetupAttachment(TurntableAnchor);
	ShowroomSpringArm->TargetArmLength = 520.0f;
	ShowroomSpringArm->SetRelativeRotation(FRotator(-12.0f, 40.0f, 0.0f));
	ShowroomSpringArm->bDoCollisionTest = false;

	ShowroomCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ShowroomCamera"));
	ShowroomCamera->SetupAttachment(ShowroomSpringArm, USpringArmComponent::SocketName);
}

void AOWDDealershipStation::GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const
{
	FOWDInteractionOption Opt;
	Opt.ActionId = TEXT("OpenDealership");
	Opt.DisplayLabel = NSLOCTEXT("OWD", "OpenDealership", "Visiter la concession automobile");
	OutOptions.Add(Opt);
}

bool AOWDDealershipStation::ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId)
{
	if (ActionId != TEXT("OpenDealership"))
	{
		return false;
	}

	APawn* Pawn = Cast<APawn>(Interactor);
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (PC)
	{
		OpenShowroom(PC);
		return true;
	}
	return false;
}

FVector AOWDDealershipStation::GetInteractionPromptLocation_Implementation() const
{
	return GetActorLocation() + FVector(0.0f, 0.0f, 140.0f);
}

void AOWDDealershipStation::OpenShowroom(APlayerController* PlayerController)
{
	if (!PlayerController)
	{
		return;
	}

	PreviousViewTarget = PlayerController->GetViewTarget();
	PlayerController->SetViewTargetWithBlend(this, 0.6f, EViewTargetBlendFunction::VTBlend_Cubic);
	PlayerController->bShowMouseCursor = true;

	const TArray<UOWDVehicleDefinitionDataAsset*> Catalog = GetAvailableVehicles();
	if (!Catalog.IsEmpty())
	{
		PreviewVehicle(Catalog[0]);
	}
}

void AOWDDealershipStation::CloseShowroom(APlayerController* PlayerController)
{
	if (SpawnedPreviewVehicle)
	{
		SpawnedPreviewVehicle->Destroy();
		SpawnedPreviewVehicle = nullptr;
	}

	if (PlayerController)
	{
		PlayerController->bShowMouseCursor = false;
		if (AActor* Prev = PreviousViewTarget.Get())
		{
			PlayerController->SetViewTargetWithBlend(Prev, 0.5f, EViewTargetBlendFunction::VTBlend_Cubic);
		}
	}
}

TArray<UOWDVehicleDefinitionDataAsset*> AOWDDealershipStation::GetAvailableVehicles() const
{
	TArray<UOWDVehicleDefinitionDataAsset*> Result;
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UOWDContentRegistrySubsystem* Registry = GI ? GI->GetSubsystem<UOWDContentRegistrySubsystem>() : nullptr;
	if (!Registry)
	{
		return Result;
	}

	const TArray<FPrimaryAssetId> Ids = Registry->GetAssetIdsByType(UOWDContentRegistrySubsystem::Type_VehicleDefinition);
	for (const FPrimaryAssetId& Id : Ids)
	{
		if (UOWDVehicleDefinitionDataAsset* Def = Cast<UOWDVehicleDefinitionDataAsset>(Registry->LoadAssetSync(Id)))
		{
			Result.Add(Def);
		}
	}
	return Result;
}

void AOWDDealershipStation::PreviewVehicle(UOWDVehicleDefinitionDataAsset* VehicleDef)
{
	if (SpawnedPreviewVehicle)
	{
		SpawnedPreviewVehicle->Destroy();
		SpawnedPreviewVehicle = nullptr;
	}

	if (!VehicleDef || VehicleDef->VehicleClass.IsNull())
	{
		return;
	}

	if (UClass* VehicleCls = VehicleDef->VehicleClass.LoadSynchronous())
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnedPreviewVehicle = GetWorld()->SpawnActor<AOWDVehiclePawn>(
			VehicleCls,
			TurntableAnchor->GetComponentTransform(),
			SpawnParams
		);
		if (SpawnedPreviewVehicle)
		{
			SpawnedPreviewVehicle->SetEngineRunning(false);
		}
	}

	OnVehicleSelected.Broadcast(VehicleDef);
}

bool AOWDDealershipStation::PurchaseVehicle(UOWDVehicleDefinitionDataAsset* VehicleDef)
{
	if (!VehicleDef)
	{
		return false;
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UOWDSaveSubsystem* SaveSys = GI ? GI->GetSubsystem<UOWDSaveSubsystem>() : nullptr;
	if (!SaveSys || !SaveSys->SpendCurrency(VehicleDef->PurchasePrice))
	{
		OnPurchaseResult.Broadcast(VehicleDef, false);
		return false;
	}

	if (UOWDSaveGame* Save = SaveSys->GetCurrentSave())
	{
		FOWDVehicleCustomizationSaveData NewOwned;
		NewOwned.VehicleDefinitionId = VehicleDef->GetPrimaryAssetId();
		Save->OwnedVehicles.Add(NewOwned);
		Save->ActiveVehicleIndex = Save->OwnedVehicles.Num() - 1;
		SaveSys->SaveGame();
	}

	// Deliver freshly bought vehicle outside the showroom
	if (!VehicleDef->VehicleClass.IsNull())
	{
		if (UClass* VehicleCls = VehicleDef->VehicleClass.LoadSynchronous())
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			GetWorld()->SpawnActor<AOWDVehiclePawn>(VehicleCls, DeliverySpawnPoint->GetComponentTransform(), SpawnParams);
		}
	}

	OnPurchaseResult.Broadcast(VehicleDef, true);
	return true;
}

void AOWDDealershipStation::OrbitShowroomCamera(float DeltaYaw, float DeltaPitch)
{
	FRotator Rot = ShowroomSpringArm->GetRelativeRotation();
	Rot.Yaw += DeltaYaw;
	Rot.Pitch = FMath::Clamp(Rot.Pitch + DeltaPitch, -45.0f, 5.0f);
	ShowroomSpringArm->SetRelativeRotation(Rot);
}
