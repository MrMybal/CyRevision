using System.Diagnostics;
using System.Reflection;
using System.Text.Json;

namespace CyRevision.Core.Updates;

public sealed record ApplicationUpdateInfo(ReleaseVersion CurrentVersion, ReleaseVersion LatestVersion,
    Uri ReleasePage, string ReleaseNotes, bool IsUpdateAvailable, bool HasCompatiblePackage,
    string Status, string Severity, bool Mandatory, bool Cached, string Message);

public sealed record CyInstallerResult(int ExitCode, JsonElement Result, string StandardError = "");
public sealed record CyInstallerLaunchPlan(string ExecutablePath, IReadOnlyList<string> Arguments,
    int ParentProcessId, bool ExitForRecovery = false);

public interface ICyInstallerProcess
{
    Task<CyInstallerResult> RunAsync(string executable, IReadOnlyList<string> arguments, CancellationToken token);
}

public sealed class CyInstallerProcess : ICyInstallerProcess
{
    public async Task<CyInstallerResult> RunAsync(string executable, IReadOnlyList<string> arguments, CancellationToken token)
    {
        var start = new ProcessStartInfo(executable) { WorkingDirectory = Path.GetDirectoryName(executable)!,
            UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true };
        foreach (var argument in arguments) start.ArgumentList.Add(argument);
        using var process = Process.Start(start) ?? throw new IOException("CyInstaller could not start.");
        var output = process.StandardOutput.ReadToEndAsync(token);
        var errors = process.StandardError.ReadToEndAsync(token);
        try { await process.WaitForExitAsync(token); }
        catch { if (!process.HasExited) process.Kill(entireProcessTree: true); throw; }
        var stdout = await output; var stderr = await errors;
        JsonElement? result = null, lastError = null;
        foreach (var line in stdout.Split('\n', StringSplitOptions.RemoveEmptyEntries))
        {
            try { using var document = JsonDocument.Parse(line);
                if (document.RootElement.TryGetProperty("type", out var type) && type.GetString() == "result")
                    result = document.RootElement.Clone();
                else if (document.RootElement.TryGetProperty("type", out type) && type.GetString() == "error")
                    lastError = document.RootElement.Clone();
            } catch (JsonException) { /* Only the final result event is part of the contract. */ }
        }
        return new(process.ExitCode, result ?? lastError ?? JsonSerializer.SerializeToElement(new { message = stderr.Trim() }), stderr);
    }
}

public readonly record struct ReleaseVersion(
    int Major,
    int Minor,
    int Patch,
    string? PreRelease = null) : IComparable<ReleaseVersion>
{
    public int CompareTo(ReleaseVersion other)
    {
        int coreComparison = Major.CompareTo(other.Major);
        if (coreComparison == 0)
        {
            coreComparison = Minor.CompareTo(other.Minor);
        }

        if (coreComparison == 0)
        {
            coreComparison = Patch.CompareTo(other.Patch);
        }

        if (coreComparison != 0)
        {
            return coreComparison;
        }

        bool thisIsStable = string.IsNullOrWhiteSpace(PreRelease);
        bool otherIsStable = string.IsNullOrWhiteSpace(other.PreRelease);
        if (thisIsStable || otherIsStable)
        {
            return thisIsStable.CompareTo(otherIsStable);
        }

        string[] leftParts = PreRelease!.Split('.');
        string[] rightParts = other.PreRelease!.Split('.');
        for (int index = 0; index < Math.Max(leftParts.Length, rightParts.Length); index++)
        {
            if (index >= leftParts.Length)
            {
                return -1;
            }

            if (index >= rightParts.Length)
            {
                return 1;
            }

            string left = leftParts[index];
            string right = rightParts[index];
            bool leftIsNumber = int.TryParse(left, out int leftNumber);
            bool rightIsNumber = int.TryParse(right, out int rightNumber);
            int comparison = leftIsNumber && rightIsNumber
                ? leftNumber.CompareTo(rightNumber)
                : leftIsNumber != rightIsNumber
                    ? (leftIsNumber ? -1 : 1)
                    : string.Compare(left, right, StringComparison.OrdinalIgnoreCase);
            if (comparison != 0)
            {
                return comparison;
            }
        }

        return 0;
    }

    public override string ToString() =>
        string.IsNullOrWhiteSpace(PreRelease)
            ? $"{Major}.{Minor}.{Patch}"
            : $"{Major}.{Minor}.{Patch}-{PreRelease}";

    public static ReleaseVersion Parse(string value)
    {
        if (!TryParse(value, out ReleaseVersion version))
        {
            throw new FormatException($"Invalid release version: {value}");
        }

        return version;
    }

    public static bool TryParse(string? value, out ReleaseVersion version)
    {
        version = default;
        if (string.IsNullOrWhiteSpace(value))
        {
            return false;
        }

        string normalized = value.Trim().TrimStart('v', 'V');
        int buildSeparator = normalized.IndexOf('+');
        if (buildSeparator >= 0)
        {
            normalized = normalized[..buildSeparator];
        }

        string? preRelease = null;
        int preReleaseSeparator = normalized.IndexOf('-');
        if (preReleaseSeparator >= 0)
        {
            preRelease = normalized[(preReleaseSeparator + 1)..];
            normalized = normalized[..preReleaseSeparator];
            if (string.IsNullOrWhiteSpace(preRelease))
            {
                return false;
            }
        }

        string[] parts = normalized.Split('.');
        if (parts.Length < 2 || parts.Length > 3 ||
            !int.TryParse(parts[0], out int major) || major < 0 ||
            !int.TryParse(parts[1], out int minor) || minor < 0 ||
            (parts.Length > 2 && (!int.TryParse(parts[2], out _) || int.Parse(parts[2]) < 0)))
        {
            return false;
        }

        int patch = parts.Length > 2 ? int.Parse(parts[2]) : 0;
        version = new ReleaseVersion(major, minor, patch, preRelease);
        return true;
    }
}

/// <summary>One process adapter. CyInstaller owns release selection, trust, download, replacement and rollback.</summary>
public sealed class ApplicationUpdateService : IDisposable
{
    public const string AppId = "mrmybal.cyrevision";
    private readonly ICyInstallerProcess _process;
    private readonly SemaphoreSlim _gate = new(1, 1);
    private readonly CancellationTokenSource _lifetime = new();
    private bool _startupSucceeded;
    private int _windowLauncher;
    public bool IsWindowRunning => CyInstallerWindowProcesses.IsRunning(_windowLauncher);
    public void TrackWindow(int launcherId) { if (launcherId <= 0) throw new ArgumentOutOfRangeException(nameof(launcherId)); _windowLauncher = launcherId; }
    public string InstallationRoot { get; }
    public ReleaseVersion CurrentVersion { get; }
    public int OwnerProcessId { get; }
    public bool AutomaticChecksEnabled { get; }
    public Uri RepositoryUri { get; } = new("https://github.com/MrMybal/CyRevision");
    public string EngineDirectory => Path.Combine(InstallationRoot, "_cyinstall");
    public string EnginePath => Path.Combine(EngineDirectory, OperatingSystem.IsWindows() ? "cyinstall.exe" : "cyinstall");
    public string WindowPath => Path.Combine(EngineDirectory, OperatingSystem.IsWindows() ? "cyinstall-ui.exe" : "cyinstall-ui");
    public bool HasInstallationMetadata => Directory.Exists(EngineDirectory);

    public ApplicationUpdateService(string installationRoot, ReleaseVersion currentVersion,
        ICyInstallerProcess? process = null, int? ownerProcessId = null, bool automaticChecksEnabled = true)
    {
        InstallationRoot = Path.GetFullPath(installationRoot); CurrentVersion = currentVersion;
        _process = process ?? new CyInstallerProcess(); OwnerProcessId = ownerProcessId ?? Environment.ProcessId;
        if (OwnerProcessId <= 0) throw new ArgumentOutOfRangeException(nameof(ownerProcessId));
        AutomaticChecksEnabled = automaticChecksEnabled;
    }

    private void RequireManagedInstallation()
    {
        if (!File.Exists(EnginePath) || !File.Exists(WindowPath) || !File.Exists(Path.Combine(EngineDirectory, "app-install.json")))
            throw new InvalidOperationException("Install or repair CyRevision with its CyInstaller setup. Existing settings and projects are preserved.");
        using var receipt = JsonDocument.Parse(File.ReadAllText(Path.Combine(EngineDirectory, "app-install.json")));
        if (!receipt.RootElement.TryGetProperty("app_id", out var id) || id.GetString() != AppId)
            throw new InvalidDataException("The CyInstaller installation belongs to a different application. Repair CyRevision with its setup.");
        if (receipt.RootElement.TryGetProperty("install_dir", out var directory) && directory.GetString() is { } installed &&
            Path.IsPathRooted(installed) && !string.Equals(Path.GetFullPath(installed).TrimEnd(Path.DirectorySeparatorChar),
                InstallationRoot.TrimEnd(Path.DirectorySeparatorChar), OperatingSystem.IsWindows() ? StringComparison.OrdinalIgnoreCase : StringComparison.Ordinal))
            throw new InvalidDataException("This engine receipt belongs to another installation. Use this copy's complete portable archive or repair its setup.");
        if (receipt.RootElement.TryGetProperty("portable", out var portable) && portable.ValueKind == JsonValueKind.True &&
            Configuration.ApplicationPaths.ReadPortable(InstallationRoot) is null)
            throw new InvalidDataException("Restore this portable copy from its complete CyRevision portable archive.");
    }

    private async Task<CyInstallerResult> RunAsync(string command, CancellationToken token, params string[] extra)
    {
        RequireManagedInstallation();
        using var cancellation = CancellationTokenSource.CreateLinkedTokenSource(token, _lifetime.Token);
        await _gate.WaitAsync(cancellation.Token);
        try { return await _process.RunAsync(EnginePath, new[] { "--json", command }.Concat(extra).ToArray(), cancellation.Token); }
        finally { _gate.Release(); }
    }
    private static string Text(JsonElement value, string name, string fallback = "") =>
        value.TryGetProperty(name, out var item) && item.ValueKind == JsonValueKind.String ? item.GetString() ?? fallback : fallback;
    private static bool Flag(JsonElement value, string name) => value.TryGetProperty(name, out var item) && item.ValueKind == JsonValueKind.True;
    private static void RequireResult(CyInstallerResult result, params int[] allowed)
    {
        if (!allowed.Contains(result.ExitCode) || Text(result.Result, "type") != "result" ||
            !result.Result.TryGetProperty("code", out var code) || code.GetInt32() != result.ExitCode)
            throw new InvalidOperationException($"CyInstaller ({result.ExitCode}): {Text(result.Result, "message", result.StandardError.Trim())}");
    }
    public async Task<ApplicationUpdateInfo> CheckAsync(CancellationToken cancellationToken = default, bool automatic = false)
    {
        if (IsWindowRunning) throw new InvalidOperationException("Use the already open CyInstaller window, or close it before checking again.");
        var result = await RunAsync("check", cancellationToken, automatic ? new[] { "--auto" } : Array.Empty<string>());
        RequireResult(result, 0, 100, 102);
        var value = result.Result;
        var notes = value.TryGetProperty("changelog", out var changes) && changes.ValueKind == JsonValueKind.Array
            ? string.Join("\n\n", changes.EnumerateArray().Select(entry => Text(entry, "notes"))) : "";
        var release = Text(value, "release_url");
        var releasePage = Uri.TryCreate(release, UriKind.Absolute, out var uri) && uri.Scheme == "https" ? uri : new Uri(RepositoryUri, "CyRevision/releases");
        return new(CurrentVersion, ReleaseVersion.Parse(Text(value, "latest_version", CurrentVersion.ToString())),
            releasePage, notes, result.ExitCode is 100 or 102, !value.TryGetProperty("warning", out _),
            Text(value, "status"), Text(value, "severity"), Flag(value, "mandatory"), Flag(value, "cached"), Text(value, "message"));
    }
    public async Task<CyInstallerLaunchPlan?> StartupAsync(CancellationToken token = default)
    {
        if (!HasInstallationMetadata) return null;
        var result = await RunAsync("startup", token); RequireResult(result, 0, 103);
        _startupSucceeded = result.ExitCode == 0;
        return result.ExitCode == 103 ? CreateWindowPlan(OwnerProcessId, recovery: true) : null;
    }
    public async Task ConfirmAsync(CancellationToken token = default)
    {
        if (!_startupSucceeded) return;
        var result = await RunAsync("confirm", token); RequireResult(result, 0);
    }
    public CyInstallerLaunchPlan CreateWindowPlan(int? processId = null, bool recovery = false)
    {
        RequireManagedInstallation();
        if (IsWindowRunning) throw new InvalidOperationException("The CyInstaller window is already open.");
        var owner = processId ?? OwnerProcessId;
        if (owner <= 0) throw new ArgumentOutOfRangeException(nameof(processId));
        return new(WindowPath, recovery ? new[] { "startup", "--wait-pid", owner.ToString(System.Globalization.CultureInfo.InvariantCulture), "--relaunch" }
            : new[] { "update", "ui", "--wait-pid", owner.ToString(System.Globalization.CultureInfo.InvariantCulture), "--relaunch" }, owner, recovery);
    }
    public void Dispose() { _lifetime.Cancel(); _lifetime.Dispose(); }

    public static ReleaseVersion ReadCurrentVersion(Assembly assembly)
    {
        ArgumentNullException.ThrowIfNull(assembly);
        string? informationalVersion = assembly
            .GetCustomAttribute<AssemblyInformationalVersionAttribute>()?
            .InformationalVersion;
        if (ReleaseVersion.TryParse(informationalVersion, out ReleaseVersion version))
        {
            return version;
        }

        Version? assemblyVersion = assembly.GetName().Version;
        return new ReleaseVersion(
            Math.Max(0, assemblyVersion?.Major ?? 0),
            Math.Max(0, assemblyVersion?.Minor ?? 0),
            Math.Max(0, assemblyVersion?.Build ?? 0));
    }

}
