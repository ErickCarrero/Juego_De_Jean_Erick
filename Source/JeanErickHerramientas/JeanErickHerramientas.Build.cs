// Herramientas del editor (no van en el juego): arman los assets de animacion de Filo desde C++.

using UnrealBuildTool;

public class JeanErickHerramientas : ModuleRules
{
	public JeanErickHerramientas(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"UnrealEd",
			"AnimGraph",
			"AnimGraphRuntime",
			"PoseSearch", "PoseSearchEditor", "BlendStack", "BlendStackEditor",
			"BlueprintGraph",
			"AssetTools",
			"AssetRegistry",
			"AnimationBlueprintLibrary",
			"MotionWarping",
			"Niagara", "NiagaraCore", "NiagaraEditor", "Json", "JsonUtilities", "EditorScriptingUtilities",
			"EnhancedInput",
			"InputCore",
			"JeanErick"
		});
	}
}
