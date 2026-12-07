#include "OWDSaveSubsystem.h"
#include "OWDCoreModule.h"
#include "Kismet/GameplayStatics.h"

void UOWDSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadGame();
}

bool UOWDSaveSubsystem::SaveGame(const FString& SlotName)
{
	if (!CurrentSave)
	{
		CurrentSave = Cast<UOWDSaveGame>(UGameplayStatics::CreateSaveGameObject(UOWDSaveGame::StaticClass()));
	}

	const bool bSaved = UGameplayStatics::SaveGameToSlot(CurrentSave, SlotName, 0);
	UE_LOG(LogOWDCore, Log, TEXT("SaveGame slot '%s': %s"), *SlotName, bSaved ? TEXT("Success") : TEXT("Failed"));
	return bSaved;
}

UOWDSaveGame* UOWDSaveSubsystem::LoadGame(const FString& SlotName)
{
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		CurrentSave = Cast<UOWDSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	}

	if (!CurrentSave)
	{
		CurrentSave = Cast<UOWDSaveGame>(UGameplayStatics::CreateSaveGameObject(UOWDSaveGame::StaticClass()));
	}

	OnSaveLoaded.Broadcast(CurrentSave);
	return CurrentSave;
}

bool UOWDSaveSubsystem::SpendCurrency(int64 Amount)
{
	if (!CurrentSave || Amount < 0 || CurrentSave->Currency < Amount)
	{
		return false;
	}
	CurrentSave->Currency -= Amount;
	return true;
}

void UOWDSaveSubsystem::AddCurrency(int64 Amount)
{
	if (CurrentSave && Amount > 0)
	{
		CurrentSave->Currency += Amount;
	}
}
