#include "OWDGarageWidget.h"
#include "OWDGarageStation.h"
#include "OWDVehiclePawn.h"
#include "OWDVehicleCustomizationComponent.h"
#include "OWDContentRegistrySubsystem.h"
#include "OWDSaveSubsystem.h"
#include "Engine/GameInstance.h"

void UOWDGarageWidget::BindToGarageStation(AOWDGarageStation* Station)
{
	ActiveStation = Station;
}

TArray<UOWDVehiclePartDataAsset*> UOWDGarageWidget::GetPartsForSlot(FGameplayTag SlotTag) const
{
	TArray<UOWDVehiclePartDataAsset*> Result;
	UGameInstance* GI = GetGameInstance();
	UOWDContentRegistrySubsystem* Registry = GI ? GI->GetSubsystem<UOWDContentRegistrySubsystem>() : nullptr;
	if (!Registry)
	{
		return Result;
	}

	const TArray<FPrimaryAssetId> Ids = Registry->GetAssetIdsByType(UOWDContentRegistrySubsystem::Type_VehiclePart);
	for (const FPrimaryAssetId& Id : Ids)
	{
		if (UOWDVehiclePartDataAsset* Part = Cast<UOWDVehiclePartDataAsset>(Registry->LoadAssetSync(Id)))
		{
			if (!SlotTag.IsValid() || Part->SlotTag == SlotTag)
			{
				Result.Add(Part);
			}
		}
	}
	return Result;
}

bool UOWDGarageWidget::PurchaseAndEquipPart(UOWDVehiclePartDataAsset* PartAsset)
{
	AOWDGarageStation* Station = ActiveStation.Get();
	AOWDVehiclePawn* Vehicle = Station ? Station->GetCurrentVehicle() : nullptr;
	if (!Vehicle || !PartAsset)
	{
		return false;
	}

	if (UOWDSaveSubsystem* SaveSys = GetGameInstance() ? GetGameInstance()->GetSubsystem<UOWDSaveSubsystem>() : nullptr)
	{
		if (UOWDSaveGame* Save = SaveSys->GetCurrentSave())
		{
			const FPrimaryAssetId PartId = PartAsset->GetPrimaryAssetId();
			if (!Save->UnlockedVehicleParts.Contains(PartId))
			{
				if (!SaveSys->SpendCurrency(PartAsset->Price))
				{
					return false;
				}
				Save->UnlockedVehicleParts.Add(PartId);
			}
		}
	}

	if (UOWDVehicleCustomizationComponent* Custom = Vehicle->GetCustomizationComponent())
	{
		return Custom->EquipPart(PartAsset);
	}
	return false;
}

void UOWDGarageWidget::ApplyPaint(FLinearColor PrimaryColor, FLinearColor SecondaryColor, EOWDPaintFinish Finish)
{
	if (AOWDGarageStation* Station = ActiveStation.Get())
	{
		if (AOWDVehiclePawn* Vehicle = Station->GetCurrentVehicle())
		{
			if (UOWDVehicleCustomizationComponent* Custom = Vehicle->GetCustomizationComponent())
			{
				Custom->SetPaint(PrimaryColor, SecondaryColor, Finish);
			}
		}
	}
}

void UOWDGarageWidget::ApplyNeon(bool bEnabled, FLinearColor Color)
{
	if (AOWDGarageStation* Station = ActiveStation.Get())
	{
		if (AOWDVehiclePawn* Vehicle = Station->GetCurrentVehicle())
		{
			if (UOWDVehicleCustomizationComponent* Custom = Vehicle->GetCustomizationComponent())
			{
				Custom->SetNeonUnderglow(bEnabled, Color);
			}
		}
	}
}

void UOWDGarageWidget::ApplyWindowTint(float Tint)
{
	if (AOWDGarageStation* Station = ActiveStation.Get())
	{
		if (AOWDVehiclePawn* Vehicle = Station->GetCurrentVehicle())
		{
			if (UOWDVehicleCustomizationComponent* Custom = Vehicle->GetCustomizationComponent())
			{
				Custom->SetWindowTint(Tint);
			}
		}
	}
}

void UOWDGarageWidget::ApplyRideHeight(float OffsetCm)
{
	if (AOWDGarageStation* Station = ActiveStation.Get())
	{
		if (AOWDVehiclePawn* Vehicle = Station->GetCurrentVehicle())
		{
			if (UOWDVehicleCustomizationComponent* Custom = Vehicle->GetCustomizationComponent())
			{
				Custom->SetRideHeightOffset(OffsetCm);
			}
		}
	}
}

void UOWDGarageWidget::SaveAndExitGarage()
{
	AOWDGarageStation* Station = ActiveStation.Get();
	if (!Station)
	{
		return;
	}

	if (AOWDVehiclePawn* Vehicle = Station->GetCurrentVehicle())
	{
		if (UOWDSaveSubsystem* SaveSys = GetGameInstance() ? GetGameInstance()->GetSubsystem<UOWDSaveSubsystem>() : nullptr)
		{
			if (UOWDSaveGame* Save = SaveSys->GetCurrentSave())
			{
				if (Save->OwnedVehicles.IsValidIndex(Save->ActiveVehicleIndex) && Vehicle->GetCustomizationComponent())
				{
					Save->OwnedVehicles[Save->ActiveVehicleIndex] = Vehicle->GetCustomizationComponent()->GetCustomizationData();
				}
				SaveSys->SaveGame();
			}
		}
	}

	Station->ExitGarage(GetOwningPlayer());
}
