#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "OWDGameMode.generated.h"

/**
 * Open World Driving & Lifestyle primary GameMode.
 * Configures default playable character and controller, restores saved appearance and world time.
 */
UCLASS()
class OPENWORLDDRIVE_API AOWDGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AOWDGameMode();

protected:
	virtual void BeginPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
};
