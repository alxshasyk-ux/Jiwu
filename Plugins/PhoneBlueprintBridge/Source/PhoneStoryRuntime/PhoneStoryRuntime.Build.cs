using UnrealBuildTool;
public class PhoneStoryRuntime : ModuleRules {
 public PhoneStoryRuntime(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","UMG","Slate","SlateCore","InputCore"});
 }
}
