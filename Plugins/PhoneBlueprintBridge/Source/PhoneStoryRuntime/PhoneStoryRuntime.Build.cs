using UnrealBuildTool;
public class PhoneStoryRuntime : ModuleRules {
 public PhoneStoryRuntime(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
<<<<<<< Updated upstream
  PrivateDependencyModuleNames.AddRange(new string[]{"MediaAssets","AudioMixer","LevelSequence","MovieScene"});
=======
  PrivateDependencyModuleNames.AddRange(new string[]{"MediaAssets","LevelSequence","MovieScene","AudioMixer"});
>>>>>>> Stashed changes
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","UMG","Slate","SlateCore","InputCore"});
 }
}


