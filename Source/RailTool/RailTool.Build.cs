using UnrealBuildTool;

public class RailTool : ModuleRules
{
	public RailTool(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"CouchGameA3",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Blutility",
			"UnrealEd",
			"EditorSubsystem",
			"Slate",
			"SlateCore",
			"SequencerCore"
		});
	}
}