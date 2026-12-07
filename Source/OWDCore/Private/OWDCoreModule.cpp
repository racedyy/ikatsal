#include "OWDCoreModule.h"

DEFINE_LOG_CATEGORY(LogOWDCore);

void FOWDCoreModule::StartupModule()
{
	UE_LOG(LogOWDCore, Log, TEXT("OWDCore module started."));
}

void FOWDCoreModule::ShutdownModule()
{
}

IMPLEMENT_MODULE(FOWDCoreModule, OWDCore)
