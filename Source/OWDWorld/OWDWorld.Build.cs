using UnrealBuildTool;

public class OWDWorld : ModuleRules
{
	public OWDWorld(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"AIModule",
			"NavigationSystem",
			"OWDCore",
			"OWDVehicle"
		});
	}
}
