using System.Diagnostics;
using CyRevision.Core.Updates;

namespace CyRevision.Desktop.SystemIntegration;

internal static class ApplicationUpdateLauncher
{
    private static Process? _window;
    public static bool IsWindowRunning { get { try { return _window is not null && CyInstallerWindowProcesses.IsRunning(_window.Id); } catch (InvalidOperationException) { return false; } } }
    public static int Launch(CyInstallerLaunchPlan plan)
    {
        if (IsWindowRunning) return _window!.Id;
        var start = new ProcessStartInfo(plan.ExecutablePath) { WorkingDirectory = Path.GetDirectoryName(plan.ExecutablePath)!, UseShellExecute = false };
        foreach (var argument in plan.Arguments) start.ArgumentList.Add(argument);
        _window?.Dispose(); _window = Process.Start(start) ?? throw new IOException("The CyInstaller window could not start.");
        return _window.Id;
    }
}
