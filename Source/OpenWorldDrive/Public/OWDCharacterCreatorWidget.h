#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "OWDCharacterItemDataAsset.h"
#include "OWDCharacterCreatorStudio.h"
#include "OWDCharacterCreatorWidget.generated.h"

/**
 * UMG Base Widget for the inZOI-style Character Creator & Wardrobe UI.
 * Subclass in Blueprint (WBP_CharacterCreator) to bind sliders, color wheels, and clothing grids.
 */
UCLASS(Abstract, Blueprintable)
class OPENWORLDDRIVE_API UOWDCharacterCreatorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "OWD|UI|CharacterCreator")
	void BindToStudio(AOWDCharacterCreatorStudio* Studio);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|CharacterCreator")
	TArray<UOWDCharacterItemDataAsset*> GetItemsForSlot(FGameplayTag SlotTag) const;

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|CharacterCreator")
	bool SelectItem(UOWDCharacterItemDataAsset* ItemAsset);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|CharacterCreator")
	void SetMorphSlider(FName MorphName, float Value);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|CharacterCreator")
	void SetColors(FLinearColor SkinTone, FLinearColor HairColor, FLinearColor EyeColor);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|CharacterCreator")
	void SetCameraFocus(EOWDCreatorCameraFocus Focus);

	UFUNCTION(BlueprintCallable, Category = "OWD|UI|CharacterCreator")
	void FinishAndSave(bool bSaveChanges);

protected:
	UPROPERTY(BlueprintReadOnly, Category = "OWD|UI|CharacterCreator")
	TWeakObjectPtr<AOWDCharacterCreatorStudio> ActiveStudio;
};
