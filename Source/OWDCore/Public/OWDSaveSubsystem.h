#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OWDSaveGame.h"
#include "OWDSaveSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOWDOnSaveLoaded, UOWDSaveGame*, LoadedSave);

UCLASS()
class OWDCORE_API UOWDSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "OWD|Save")
	bool SaveGame(const FString& SlotName = TEXT("OWD_Slot_0"));

	UFUNCTION(BlueprintCallable, Category = "OWD|Save")
	UOWDSaveGame* LoadGame(const FString& SlotName = TEXT("OWD_Slot_0"));

	UFUNCTION(BlueprintPure, Category = "OWD|Save")
	UOWDSaveGame* GetCurrentSave() const { return CurrentSave; }

	UFUNCTION(BlueprintCallable, Category = "OWD|Save")
	bool SpendCurrency(int64 Amount);

	UFUNCTION(BlueprintCallable, Category = "OWD|Save")
	void AddCurrency(int64 Amount);

	UPROPERTY(BlueprintAssignable, Category = "OWD|Save")
	FOWDOnSaveLoaded OnSaveLoaded;

private:
	UPROPERTY()
	TObjectPtr<UOWDSaveGame> CurrentSave;
};
