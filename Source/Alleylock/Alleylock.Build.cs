using UnrealBuildTool;

public class Alleylock : ModuleRules
{
	public Alleylock(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Lets us write #include "Characters/Hero.h" from anywhere in the module.
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",     // input actions / mapping contexts
			"AIModule",          // SimpleMoveToLocation (top-down click-to-move)
			"NavigationSystem",  // nav mesh pathfinding
			"AudioMixer",        // the limiter on the sound output
			"Niagara",           // ability visual effects
			"ProceduralMeshComponent", // lightning bolts built in code
			"UMG",               // HUD widgets (Rayyan)
			"RenderCore",        // GWhiteTexture for shapes drawn on the HUD canvas
			"Slate",
			"SlateCore"
		});
	}
}
