#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OWDInteractionInterface.h"
#include "OWDCharacterItemDataAsset.h"
#include "OWDCharacterCreatorStudio.generated.h"

class USpringArmComponent;
class UCameraComponent;
class AOWDCharacter;

UENUM(BlueprintType)
enum class EOWDCreatorCameraFocus : uint8
{
	FullBody,
	FaceCloseUp,
	UpperBody,
	LowerBody,
	Shoes
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOWDOnCreatorSessionChanged, AOWDCharacter*, ActiveCharacter);

/**
 * inZOI-style Character Creator & Wardrobe Studio actor.
 * Placeable inside clothing stores, houses, or apartments.
 * Provides camera focus presets (Full Body, Face, Outfit, Shoes), smooth character rotation,
 * and live preview/purchase/save of morphs, hair, colors, clothing, and accessories.
 */
UCLASS()
class OWDCHARACTER_API AOWDCharacterCreatorStudio : public AActor, public IOWDInteractable
{
	GENERATED_BODY()

public:
	AOWDCharacterCreatorStudio();

	virtual void GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const override;
	virtual bool ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId) override;
	virtual FVector GetInteractionPromptLocation_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterCreator")
	bool OpenStudio(AOWDCharacter* Character);

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterCreator")
	void CloseStudio(bool bSaveChanges);

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterCreator")
	void SetCameraFocus(EOWDCreatorCameraFocus Focus);

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterCreator")
	void RotateCharacterPreview(float DeltaYaw);

	UFUNCTION(BlueprintCallable, Category = "OWD|CharacterCreator")
	bool PurchaseAndEquipItem(UOWDCharacterItemDataAsset* ItemAsset);

	UFUNCTION(BlueprintPure, Category = "OWD|CharacterCreator")
	AOWDCharacter* GetActiveCharacter() const { return ActiveCharacter.Get(); }

	UPROPERTY(BlueprintAssignable, Category = "OWD|CharacterCreator")
	FOWDOnCreatorSessionChanged OnStudioOpened;

	UPROPERTY(BlueprintAssignable, Category = "OWD|CharacterCreator")
	FOWDOnCreatorSessionChanged OnStudioClosed;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|CharacterCreator")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|CharacterCreator")
	TObjectPtr<USceneComponent> CharacterStandPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|CharacterCreator")
	TObjectPtr<USpringArmComponent> StudioSpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OWD|CharacterCreator")
	TObjectPtr<UCameraComponent> StudioCamera;

private:
	TWeakObjectPtr<AOWDCharacter> ActiveCharacter;
	FTransform SavedPreStudioTransform;
	FOWDCharacterAppearanceSaveData SnapshotBeforeEdit;
};
