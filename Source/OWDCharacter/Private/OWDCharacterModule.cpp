#include "OWDCharacterModule.h"

DEFINE_LOG_CATEGORY(LogOWDCharacter);

void FOWDCharacterModule::StartupModule()
{
	UE_LOG(LogOWDCharacter, Log, TEXT("OWDCharacter module started."));
}

void FOWDCharacterModule::ShutdownModule()
{
}

IMPLEMENT_MODULE(FOWDCharacterModule, OWDCharacter)
