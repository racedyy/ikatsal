#include "OWDWorldModule.h"

DEFINE_LOG_CATEGORY(LogOWDWorld);

void FOWDWorldModule::StartupModule()
{
	UE_LOG(LogOWDWorld, Log, TEXT("OWDWorld module started."));
}

void FOWDWorldModule::ShutdownModule()
{
}

IMPLEMENT_MODULE(FOWDWorldModule, OWDWorld)
