using UnrealBuildTool;

public class OpenWorldDrive : ModuleRules
{
	public OpenWorldDrive(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UMG",
			"Slate",
			"SlateCore",
			"GameplayTags",
			"OWDCore",
			"OWDVehicle",
			"OWDCharacter",
			"OWDWorld"
		});
	}
}
