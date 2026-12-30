using UnrealBuildTool;
public class WrestlingPhysicsEditorTarget : TargetRules
{
    public WrestlingPhysicsEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("WrestlingPhysics");
    }
}
