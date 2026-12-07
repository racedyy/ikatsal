using UnrealBuildTool;

public class OWDCharacter : ModuleRules
{
	public OWDCharacter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"EnhancedInput",
			"OWDCore",
			"OWDVehicle"
		});
	}
}
