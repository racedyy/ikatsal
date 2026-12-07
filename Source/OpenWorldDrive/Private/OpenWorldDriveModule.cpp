#include "OpenWorldDriveModule.h"

DEFINE_LOG_CATEGORY(LogOpenWorldDrive);

void FOpenWorldDriveModule::StartupModule()
{
	UE_LOG(LogOpenWorldDrive, Log, TEXT("OpenWorldDrive primary game module started."));
}

void FOpenWorldDriveModule::ShutdownModule()
{
}

IMPLEMENT_PRIMARY_GAME_MODULE(FOpenWorldDriveModule, OpenWorldDrive, "OpenWorldDrive");
