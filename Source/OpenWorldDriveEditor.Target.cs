using UnrealBuildTool;
using System.Collections.Generic;

public class OpenWorldDriveEditorTarget : TargetRules
{
	public OpenWorldDriveEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.AddRange(new string[]
		{
			"OWDCore",
			"OWDVehicle",
			"OWDCharacter",
			"OWDWorld",
			"OpenWorldDrive"
		});
	}
}
