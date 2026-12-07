#include "OWDVehicleCustomizationComponent.h"
#include "OWDVehicleModule.h"
#include "OWDContentRegistrySubsystem.h"
#include "WheeledVehiclePawn.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/GameInstance.h"

UOWDVehicleCustomizationComponent::UOWDVehicleCustomizationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UOWDVehicleCustomizationComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureDynamicMaterials();
	RecalculatePerformance();
}

void UOWDVehicleCustomizationComponent::EnsureDynamicMaterials()
{
	AWheeledVehiclePawn* Vehicle = Cast<AWheeledVehiclePawn>(GetOwner());
	if (!Vehicle || !Vehicle->GetMesh())
	{
		return;
	}

	USkeletalMeshComponent* Mesh = Vehicle->GetMesh();
	if (!BodyPaintMID && BodyPaintMaterialIndex < Mesh->GetNumMaterials())
	{
		BodyPaintMID = Mesh->CreateDynamicMaterialInstance(BodyPaintMaterialIndex);
	}
	if (!WindowGlassMID && WindowGlassMaterialIndex < Mesh->GetNumMaterials())
	{
		WindowGlassMID = Mesh->CreateDynamicMaterialInstance(WindowGlassMaterialIndex);
	}
	if (!InteriorMID && InteriorMaterialIndex < Mesh->GetNumMaterials())
	{
		InteriorMID = Mesh->CreateDynamicMaterialInstance(InteriorMaterialIndex);
	}
}

void UOWDVehicleCustomizationComponent::ApplyCustomizationData(const FOWDVehicleCustomizationSaveData& Data)
{
	CurrentData = Data;
	EnsureDynamicMaterials();
	UpdatePaintMaterials();
	UpdateGlassMaterial();
	UpdateInteriorMaterial();
	UpdateNeonLights();

	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UOWDContentRegistrySubsystem* Registry = GI->GetSubsystem<UOWDContentRegistrySubsystem>())
		{
			for (const TPair<FGameplayTag, FPrimaryAssetId>& Entry : Data.EquippedParts)
			{
				if (UOWDVehiclePartDataAsset* Part = Cast<UOWDVehiclePartDataAsset>(Registry->LoadAssetSync(Entry.Value)))
				{
					EquipPart(Part);
				}
			}
		}
	}

	SetRideHeightOffset(CurrentData.RideHeightOffsetCm);
	RecalculatePerformance();
	OnCustomizationChanged.Broadcast();
}

void UOWDVehicleCustomizationComponent::SetPaint(FLinearColor PrimaryColor, FLinearColor SecondaryColor, EOWDPaintFinish Finish)
{
	CurrentData.PrimaryColor = PrimaryColor;
	CurrentData.SecondaryColor = SecondaryColor;
	CurrentData.PaintFinish = Finish;
	EnsureDynamicMaterials();
	UpdatePaintMaterials();
	OnCustomizationChanged.Broadcast();
}

void UOWDVehicleCustomizationComponent::UpdatePaintMaterials()
{
	if (!BodyPaintMID)
	{
		return;
	}

	BodyPaintMID->SetVectorParameterValue(TEXT("PrimaryColor"), CurrentData.PrimaryColor);
	BodyPaintMID->SetVectorParameterValue(TEXT("SecondaryColor"), CurrentData.SecondaryColor);

	float Metallic = 0.2f;
	float Roughness = 0.15f;
	float ClearCoat = 1.0f;

	switch (CurrentData.PaintFinish)
	{
	case EOWDPaintFinish::Matte:
		Metallic = 0.05f;
		Roughness = 0.72f;
		ClearCoat = 0.0f;
		break;
	case EOWDPaintFinish::Gloss:
		Metallic = 0.10f;
		Roughness = 0.08f;
		ClearCoat = 1.0f;
		break;
	case EOWDPaintFinish::Metallic:
		Metallic = 0.85f;
		Roughness = 0.18f;
		ClearCoat = 1.0f;
		break;
	case EOWDPaintFinish::Chrome:
		Metallic = 1.0f;
		Roughness = 0.03f;
		ClearCoat = 0.5f;
		break;
	}

	BodyPaintMID->SetScalarParameterValue(TEXT("Metallic"), Metallic);
	BodyPaintMID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
	BodyPaintMID->SetScalarParameterValue(TEXT("ClearCoat"), ClearCoat);
}

void UOWDVehicleCustomizationComponent::SetNeonUnderglow(bool bEnabled, FLinearColor Color)
{
	CurrentData.bNeonEnabled = bEnabled;
	CurrentData.NeonColor = Color;
	UpdateNeonLights();
	OnCustomizationChanged.Broadcast();
}

void UOWDVehicleCustomizationComponent::UpdateNeonLights()
{
	AWheeledVehiclePawn* Vehicle = Cast<AWheeledVehiclePawn>(GetOwner());
	if (!Vehicle || !Vehicle->GetMesh())
	{
		return;
	}

	if (NeonLights.IsEmpty() && CurrentData.bNeonEnabled)
	{
		const TArray<FVector> Offsets = {
			FVector(120.f, 0.f, 18.f),
			FVector(-120.f, 0.f, 18.f),
			FVector(0.f, 80.f, 18.f),
			FVector(0.f, -80.f, 18.f)
		};

		for (const FVector& Offset : Offsets)
		{
			UPointLightComponent* Light = NewObject<UPointLightComponent>(Vehicle);
			Light->SetupAttachment(Vehicle->GetMesh());
			Light->SetRelativeLocation(Offset);
			Light->SetAttenuationRadius(260.f);
			Light->SetIntensity(3500.f);
			Light->SetCastShadows(false);
			Light->RegisterComponent();
			NeonLights.Add(Light);
		}
	}

	for (UPointLightComponent* Light : NeonLights)
	{
		if (Light)
		{
			Light->SetVisibility(CurrentData.bNeonEnabled);
			Light->SetLightColor(CurrentData.NeonColor);
		}
	}
}

void UOWDVehicleCustomizationComponent::SetWindowTint(float TintAmount)
{
	CurrentData.WindowTint = FMath::Clamp(TintAmount, 0.0f, 1.0f);
	EnsureDynamicMaterials();
	UpdateGlassMaterial();
	OnCustomizationChanged.Broadcast();
}

void UOWDVehicleCustomizationComponent::UpdateGlassMaterial()
{
	if (WindowGlassMID)
	{
		WindowGlassMID->SetScalarParameterValue(TEXT("Opacity"), FMath::Lerp(0.18f, 0.92f, CurrentData.WindowTint));
	}
}

void UOWDVehicleCustomizationComponent::SetInteriorStyle(FLinearColor PrimaryColor, FLinearColor AmbientLightColor)
{
	CurrentData.InteriorPrimaryColor = PrimaryColor;
	CurrentData.InteriorAmbientLightColor = AmbientLightColor;
	EnsureDynamicMaterials();
	UpdateInteriorMaterial();
	OnCustomizationChanged.Broadcast();
}

void UOWDVehicleCustomizationComponent::UpdateInteriorMaterial()
{
	if (InteriorMID)
	{
		InteriorMID->SetVectorParameterValue(TEXT("PrimaryColor"), CurrentData.InteriorPrimaryColor);
		InteriorMID->SetVectorParameterValue(TEXT("AmbientLightColor"), CurrentData.InteriorAmbientLightColor);
	}
}

void UOWDVehicleCustomizationComponent::SetRideHeightOffset(float OffsetCm)
{
	CurrentData.RideHeightOffsetCm = FMath::Clamp(OffsetCm, -10.0f, 10.0f);

	AWheeledVehiclePawn* Vehicle = Cast<AWheeledVehiclePawn>(GetOwner());
	if (!Vehicle)
	{
		return;
	}

	if (UChaosWheeledVehicleMovementComponent* Movement = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent()))
	{
		for (int32 i = 0; i < Movement->WheelSetups.Num(); ++i)
		{
			Movement->WheelSetups[i].AdditionalOffset.Z = CurrentData.RideHeightOffsetCm;
		}
	}

	OnCustomizationChanged.Broadcast();
}

bool UOWDVehicleCustomizationComponent::EquipPart(UOWDVehiclePartDataAsset* PartAsset)
{
	if (!PartAsset || !PartAsset->SlotTag.IsValid())
	{
		return false;
	}

	AWheeledVehiclePawn* Vehicle = Cast<AWheeledVehiclePawn>(GetOwner());
	if (!Vehicle || !Vehicle->GetMesh())
	{
		return false;
	}

	RemovePartFromSlot(PartAsset->SlotTag);

	CurrentData.EquippedParts.Add(PartAsset->SlotTag, PartAsset->GetPrimaryAssetId());
	LoadedPartAssets.Add(PartAsset->SlotTag, PartAsset);

	if (!PartAsset->PartMesh.IsNull())
	{
		if (UStaticMesh* MeshAsset = PartAsset->PartMesh.LoadSynchronous())
		{
			UStaticMeshComponent* PartComp = NewObject<UStaticMeshComponent>(Vehicle);
			PartComp->SetStaticMesh(MeshAsset);
			PartComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			PartComp->SetupAttachment(Vehicle->GetMesh(), PartAsset->AttachSocketName);

			if (!PartAsset->OptionalMaterialOverride.IsNull())
			{
				if (UMaterialInterface* Mat = PartAsset->OptionalMaterialOverride.LoadSynchronous())
				{
					PartComp->SetMaterial(0, Mat);
				}
			}
			else if (BodyPaintMID)
			{
				PartComp->SetMaterial(0, BodyPaintMID);
			}

			PartComp->RegisterComponent();
			AttachedPartMeshes.Add(PartAsset->SlotTag, PartComp);
		}
	}

	RecalculatePerformance();
	OnCustomizationChanged.Broadcast();
	return true;
}

void UOWDVehicleCustomizationComponent::RemovePartFromSlot(FGameplayTag SlotTag)
{
	if (TObjectPtr<UStaticMeshComponent>* ExistingComp = AttachedPartMeshes.Find(SlotTag))
	{
		if (*ExistingComp)
		{
			(*ExistingComp)->DestroyComponent();
		}
		AttachedPartMeshes.Remove(SlotTag);
	}

	LoadedPartAssets.Remove(SlotTag);
	CurrentData.EquippedParts.Remove(SlotTag);
	RecalculatePerformance();
	OnCustomizationChanged.Broadcast();
}

void UOWDVehicleCustomizationComponent::RecalculatePerformance()
{
	AWheeledVehiclePawn* Vehicle = Cast<AWheeledVehiclePawn>(GetOwner());
	if (!Vehicle)
	{
		return;
	}

	UChaosWheeledVehicleMovementComponent* Movement = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent());
	if (!Movement)
	{
		return;
	}

	if (!bBaseStatsCaptured)
	{
		CachedBasePeakTorque = Movement->EngineSetup.MaxTorque;
		CachedBaseMaxRPM = Movement->EngineSetup.MaxRPM;
		CachedBaseDrag = Movement->DragCoefficient;
		bBaseStatsCaptured = true;
	}

	float TorqueMult = 1.0f;
	float RPMBonus = 0.0f;
	float DownforceDelta = 0.0f;

	for (const TPair<FGameplayTag, TObjectPtr<UOWDVehiclePartDataAsset>>& Pair : LoadedPartAssets)
	{
		if (const UOWDVehiclePartDataAsset* Part = Pair.Value)
		{
			TorqueMult *= FMath::Max(0.1f, Part->PerformanceDelta.TorqueMultiplier);
			RPMBonus += Part->PerformanceDelta.MaxRPMBonus;
			DownforceDelta += Part->PerformanceDelta.AeroDownforceDelta;
		}
	}

	Movement->EngineSetup.MaxTorque = CachedBasePeakTorque * TorqueMult;
	Movement->EngineSetup.MaxRPM = CachedBaseMaxRPM + RPMBonus;
	Movement->DownforceCoefficient = FMath::Max(0.0f, Movement->DownforceCoefficient + DownforceDelta);
}
