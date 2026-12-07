using UnrealBuildTool;

public class OWDVehicle : ModuleRules
{
	public OWDVehicle(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"EnhancedInput",
			"ChaosVehicles",
			"PhysicsCore",
			"OWDCore"
		});
	}
}
