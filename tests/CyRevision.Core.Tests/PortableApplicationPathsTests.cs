using System.Text.Json;
using CyRevision.Core.Configuration;

namespace CyRevision.Core.Tests;

public sealed class PortableApplicationPathsTests : IDisposable
{
    private readonly string _root = Path.Combine(Path.GetTempPath(), "CyRevision portable paths " + Guid.NewGuid().ToString("N"));
    private void Create(string folder, string config = "UserData/config", string id = "mrmybal.cyrevision")
    {
        string engine = Path.Combine(folder, "_cyinstall"); Directory.CreateDirectory(engine);
        File.WriteAllText(Path.Combine(engine, "portable.json"), JsonSerializer.Serialize(new { portable_format = 1, app_id = id }));
        File.WriteAllText(Path.Combine(engine, "app-install.json"), JsonSerializer.Serialize(new { app_id = id, portable = true,
            install_dir = ".", paths = new { config, data = "UserData/data", cache = "UserData/cache", logs = "UserData/logs" } }));
    }
    [Fact]
    public void MovedPortableCopiesResolveTheirOwnDataWithoutTouchingOtherCopies()
    {
        Create(_root); var original = ApplicationPaths.ReadPortable(_root)!;
        Directory.CreateDirectory(original.ConfigurationDirectory); File.WriteAllText(original.ProjectCatalogPath, "[]");
        string moved = _root + " moved"; Directory.Move(_root, moved);
        try {
            var paths = ApplicationPaths.ReadPortable(moved)!; Assert.True(paths.IsPortable);
            Assert.StartsWith(moved, paths.ConfigurationDirectory); Assert.StartsWith(moved, paths.CacheDirectory);
            Assert.Equal("[]", File.ReadAllText(paths.ProjectCatalogPath));
            Create(_root); Assert.NotEqual(ApplicationPaths.ReadPortable(_root)!.DataDirectory, paths.DataDirectory);
        } finally { Directory.Delete(moved, true); }
    }
    [Theory]
    [InlineData("../other-copy/config")]
    [InlineData("C:/other-copy/config")]
    [InlineData("/other-copy/config")]
    public void EscapingDataPathsAreRejected(string config)
    {
        Create(_root, config); Assert.Throws<InvalidDataException>(() => ApplicationPaths.ReadPortable(_root));
    }
    [Fact]
    public void ForeignPortableIdentityIsRejected()
    {
        Create(_root, id: "different.application"); Assert.Throws<InvalidDataException>(() => ApplicationPaths.ReadPortable(_root));
    }
    [Fact]
    public void APortableReceiptWithoutItsMarkerCannotFallBackToInstalledUserData()
    {
        Create(_root); File.Delete(Path.Combine(_root, "_cyinstall", "portable.json"));
        Assert.Throws<InvalidDataException>(() => ApplicationPaths.ReadPortable(_root));
    }
    public void Dispose() { if (Directory.Exists(_root)) Directory.Delete(_root, true); }
}
