using UnrealBuildTool;
public class PhoneStoryRuntime : ModuleRules {
 public PhoneStoryRuntime(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PrivateDependencyModuleNames.AddRange(new string[] { "MediaAssets", "AudioMixer", "LevelSequence", "MovieScene" });
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","UMG","Slate","SlateCore","InputCore"});
 }
}
