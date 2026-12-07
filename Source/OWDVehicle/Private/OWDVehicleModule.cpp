#include "OWDVehicleModule.h"

DEFINE_LOG_CATEGORY(LogOWDVehicle);

void FOWDVehicleModule::StartupModule()
{
	UE_LOG(LogOWDVehicle, Log, TEXT("OWDVehicle module started."));
}

void FOWDVehicleModule::ShutdownModule()
{
}

IMPLEMENT_MODULE(FOWDVehicleModule, OWDVehicle)
