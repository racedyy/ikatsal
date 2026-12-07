#include "OWDGameMode.h"
#include "OWDCharacter.h"
#include "OWDCharacterAppearanceComponent.h"
#include "OWDPlayerController.h"
#include "OWDSaveSubsystem.h"
#include "OWDTimeAndWeatherSubsystem.h"
#include "Engine/GameInstance.h"

AOWDGameMode::AOWDGameMode()
{
	DefaultPawnClass = AOWDCharacter::StaticClass();
	PlayerControllerClass = AOWDPlayerController::StaticClass();
}

void AOWDGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UOWDSaveSubsystem* SaveSys = GI->GetSubsystem<UOWDSaveSubsystem>())
		{
			if (const UOWDSaveGame* Save = SaveSys->GetCurrentSave())
			{
				if (UOWDTimeAndWeatherSubsystem* EnvSys = GetWorld()->GetSubsystem<UOWDTimeAndWeatherSubsystem>())
				{
					EnvSys->SetTimeOfDay(Save->WorldTimeHours);
				}
			}
		}
	}
}

void AOWDGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (AOWDCharacter* Char = Cast<AOWDCharacter>(NewPlayer ? NewPlayer->GetPawn() : nullptr))
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UOWDSaveSubsystem* SaveSys = GI->GetSubsystem<UOWDSaveSubsystem>())
			{
				if (const UOWDSaveGame* Save = SaveSys->GetCurrentSave())
				{
					if (UOWDCharacterAppearanceComponent* Appearance = Char->GetAppearanceComponent())
					{
						Appearance->ApplyAppearanceData(Save->CharacterAppearance);
					}
				}
			}
		}
	}
}
