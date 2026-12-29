using UnrealBuildTool;
public class WrestlingPhysicsEditorTarget : TargetRules
{
    public WrestlingPhysicsEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("WrestlingPhysics");
    }
}
