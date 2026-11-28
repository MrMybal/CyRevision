using System.Text.Json;
using CyRevision.Core.Updates;

namespace CyRevision.Core.Tests;
public sealed class ApplicationUpdateLauncherTests
{
    [Fact]
    public void WindowPlanUsesInstalledEngineAndSeparateArgumentsAndKeepsCallerOpen()
    {
        string root = Path.Combine(Path.GetTempPath(), "CyRevision space path", Guid.NewGuid().ToString("N"));
        try {
            string engine = Path.Combine(root, "_cyinstall"); Directory.CreateDirectory(engine);
            foreach (var name in OperatingSystem.IsWindows() ? new[] { "cyinstall.exe", "cyinstall-ui.exe" } : new[] { "cyinstall", "cyinstall-ui" }) File.WriteAllText(Path.Combine(engine, name), "fixture");
            File.WriteAllText(Path.Combine(engine, "app-install.json"), JsonSerializer.Serialize(new { app_id = ApplicationUpdateService.AppId }));
            using var service = new ApplicationUpdateService(root, ReleaseVersion.Parse("0.1.37"));
            var plan = service.CreateWindowPlan(4242);
            Assert.Equal(Path.Combine(engine, OperatingSystem.IsWindows() ? "cyinstall-ui.exe" : "cyinstall-ui"), plan.ExecutablePath);
            Assert.Equal(new[] { "update", "ui", "--wait-pid", "4242", "--relaunch" }, plan.Arguments);
            Assert.False(plan.ExitForRecovery); Assert.Throws<ArgumentOutOfRangeException>(() => service.CreateWindowPlan(0));
        } finally { if (Directory.Exists(root)) Directory.Delete(root, true); }
    }
}
