using UnrealBuildTool;
public class FaceCapBlendshapeInspector : ModuleRules {
 public FaceCapBlendshapeInspector(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage=PCHUsageMode.NoPCHs;
  PrivateDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","UnrealEd","LiveLinkInterface","LiveLinkAnimationCore","Slate","SlateCore","ToolMenus","Json","InputCore"});
 }
}
