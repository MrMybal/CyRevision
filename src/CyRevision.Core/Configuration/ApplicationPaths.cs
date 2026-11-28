namespace CyRevision.Core.Configuration;

public sealed record ApplicationPaths(
    string ConfigurationDirectory,
    string DataDirectory,
    string CacheDirectory)
{
    public string ProjectCatalogPath => Path.Combine(ConfigurationDirectory, "projects.json");

    public string ManagedSyncthingDirectory => Path.Combine(DataDirectory, "syncthing");

    public string VpnDirectory => Path.Combine(DataDirectory, "vpn");

    public string TeamChatDirectory => Path.Combine(DataDirectory, "team-chat");

    public string DiscordDirectory => Path.Combine(ConfigurationDirectory, "discord");

    public string DiscordControlDirectory => Path.Combine(ConfigurationDirectory, "discord-control");

    public string BackupDirectory => Path.Combine(DataDirectory, "backups");

    public string LfsManagementDirectory => Path.Combine(ConfigurationDirectory, "lfs-management");

    public string RemoteBuildDirectory => Path.Combine(ConfigurationDirectory, "remote-build");

    public string LogsDirectory { get; init; } = Path.Combine(DataDirectory, "logs");
    public bool IsPortable { get; init; }

    public static ApplicationPaths CreateDefault()
    {
        if (ReadPortable(AppContext.BaseDirectory) is { } portable) return portable;
        string configurationRoot = Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData);
        string dataRoot = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);

        if (string.IsNullOrWhiteSpace(configurationRoot) || string.IsNullOrWhiteSpace(dataRoot))
        {
            string fallbackRoot = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),
                ".cyrevision");
            return new ApplicationPaths(
                Path.Combine(fallbackRoot, "config"),
                Path.Combine(fallbackRoot, "data"),
                Path.Combine(fallbackRoot, "cache"));
        }

        return new ApplicationPaths(
            Path.Combine(configurationRoot, "CyRevision"),
            Path.Combine(dataRoot, "CyRevision"),
            Path.Combine(dataRoot, "CyRevision", "cache"));
    }

    /// <summary>Read the engine-created identity and relative data paths of this portable copy.</summary>
    public static ApplicationPaths? ReadPortable(string applicationRoot)
    {
        string root = Path.GetFullPath(applicationRoot);
        string engine = Path.Combine(root, "_cyinstall");
        string marker = Path.Combine(engine, "portable.json");
        if (!File.Exists(marker))
        {
            string receiptPath = Path.Combine(engine, "app-install.json");
            if (File.Exists(receiptPath))
            {
                using var partial = System.Text.Json.JsonDocument.Parse(File.ReadAllText(receiptPath));
                if (partial.RootElement.TryGetProperty("portable", out var flag) && flag.ValueKind == System.Text.Json.JsonValueKind.True)
                    throw new InvalidDataException("Restore the missing portable marker from this copy's complete archive.");
            }
            return null;
        }
        string Resolve(string relative)
        {
            if (string.IsNullOrWhiteSpace(relative) || Path.IsPathRooted(relative) || relative.Contains(':') ||
                relative.Split('/', '\\').Any(part => part is ".." or "."))
                throw new InvalidDataException("Invalid portable data path. Restore this copy from its portable archive.");
            string result = Path.GetFullPath(Path.Combine(root, relative.Replace('/', Path.DirectorySeparatorChar)));
            if (!result.StartsWith(root.TrimEnd(Path.DirectorySeparatorChar) + Path.DirectorySeparatorChar,
                OperatingSystem.IsWindows() ? StringComparison.OrdinalIgnoreCase : StringComparison.Ordinal))
                throw new InvalidDataException("Portable data must stay inside this application copy.");
            for (DirectoryInfo? current = new(result); current is not null && current.FullName != root; current = current.Parent)
                if (current.Exists && current.LinkTarget is not null && current.ResolveLinkTarget(true) is { } target &&
                    !target.FullName.StartsWith(root.TrimEnd(Path.DirectorySeparatorChar) + Path.DirectorySeparatorChar,
                        OperatingSystem.IsWindows() ? StringComparison.OrdinalIgnoreCase : StringComparison.Ordinal))
                    throw new InvalidDataException("A portable directory link escapes this application copy.");
            return result;
        }
        _ = Resolve("_cyinstall");
        using var identity = System.Text.Json.JsonDocument.Parse(File.ReadAllText(marker));
        using var receipt = System.Text.Json.JsonDocument.Parse(File.ReadAllText(Path.Combine(engine, "app-install.json")));
        var id = identity.RootElement; var data = receipt.RootElement;
        if (id.GetProperty("portable_format").GetInt32() != 1 || id.GetProperty("app_id").GetString() != "mrmybal.cyrevision" ||
            data.GetProperty("app_id").GetString() != "mrmybal.cyrevision" || !data.GetProperty("portable").GetBoolean() ||
            data.GetProperty("install_dir").GetString() != ".")
            throw new InvalidDataException("The portable receipt does not belong to this CyRevision copy.");
        var paths = data.GetProperty("paths");
        return new(Resolve(paths.GetProperty("config").GetString()!), Resolve(paths.GetProperty("data").GetString()!),
            Resolve(paths.GetProperty("cache").GetString()!)) { IsPortable = true, LogsDirectory = Resolve(paths.GetProperty("logs").GetString()!) };
    }
}
