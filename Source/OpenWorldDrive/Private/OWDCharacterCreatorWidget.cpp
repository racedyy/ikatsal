#include "OWDCharacterCreatorWidget.h"
#include "OWDCharacter.h"
#include "OWDCharacterAppearanceComponent.h"
#include "OWDContentRegistrySubsystem.h"
#include "Engine/GameInstance.h"

void UOWDCharacterCreatorWidget::BindToStudio(AOWDCharacterCreatorStudio* Studio)
{
	ActiveStudio = Studio;
}

TArray<UOWDCharacterItemDataAsset*> UOWDCharacterCreatorWidget::GetItemsForSlot(FGameplayTag SlotTag) const
{
	TArray<UOWDCharacterItemDataAsset*> Result;
	UGameInstance* GI = GetGameInstance();
	UOWDContentRegistrySubsystem* Registry = GI ? GI->GetSubsystem<UOWDContentRegistrySubsystem>() : nullptr;
	if (!Registry)
	{
		return Result;
	}

	const TArray<FPrimaryAssetId> Ids = Registry->GetAssetIdsByType(UOWDContentRegistrySubsystem::Type_CharacterItem);
	for (const FPrimaryAssetId& Id : Ids)
	{
		if (UOWDCharacterItemDataAsset* Item = Cast<UOWDCharacterItemDataAsset>(Registry->LoadAssetSync(Id)))
		{
			if (!SlotTag.IsValid() || Item->SlotTag == SlotTag)
			{
				Result.Add(Item);
			}
		}
	}
	return Result;
}

bool UOWDCharacterCreatorWidget::SelectItem(UOWDCharacterItemDataAsset* ItemAsset)
{
	if (AOWDCharacterCreatorStudio* Studio = ActiveStudio.Get())
	{
		return Studio->PurchaseAndEquipItem(ItemAsset);
	}
	return false;
}

void UOWDCharacterCreatorWidget::SetMorphSlider(FName MorphName, float Value)
{
	if (AOWDCharacterCreatorStudio* Studio = ActiveStudio.Get())
	{
		if (AOWDCharacter* Char = Studio->GetActiveCharacter())
		{
			if (UOWDCharacterAppearanceComponent* Appearance = Char->GetAppearanceComponent())
			{
				Appearance->SetMorphTargetValue(MorphName, Value);
			}
		}
	}
}

void UOWDCharacterCreatorWidget::SetColors(FLinearColor SkinTone, FLinearColor HairColor, FLinearColor EyeColor)
{
	if (AOWDCharacterCreatorStudio* Studio = ActiveStudio.Get())
	{
		if (AOWDCharacter* Char = Studio->GetActiveCharacter())
		{
			if (UOWDCharacterAppearanceComponent* Appearance = Char->GetAppearanceComponent())
			{
				Appearance->SetSkinTone(SkinTone);
				Appearance->SetHairColor(HairColor);
				Appearance->SetEyeColor(EyeColor);
			}
		}
	}
}

void UOWDCharacterCreatorWidget::SetCameraFocus(EOWDCreatorCameraFocus Focus)
{
	if (AOWDCharacterCreatorStudio* Studio = ActiveStudio.Get())
	{
		Studio->SetCameraFocus(Focus);
	}
}

void UOWDCharacterCreatorWidget::FinishAndSave(bool bSaveChanges)
{
	if (AOWDCharacterCreatorStudio* Studio = ActiveStudio.Get())
	{
		Studio->CloseStudio(bSaveChanges);
	}
}
