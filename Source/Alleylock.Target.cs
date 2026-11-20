using UnrealBuildTool;
using System.Collections.Generic;

public class AlleylockTarget : TargetRules
{
	public AlleylockTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Alleylock");
	}
}
