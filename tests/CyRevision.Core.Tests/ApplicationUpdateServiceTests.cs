using System.Text.Json;
using CyRevision.Core.Updates;

namespace CyRevision.Core.Tests;

public sealed class ApplicationUpdateServiceTests : IDisposable
{
    private readonly string _root = Path.Combine(Path.GetTempPath(), "CyRevision Installer Tests", Guid.NewGuid().ToString("N"));
    private sealed class Engine : ICyInstallerProcess
    {
        public List<string[]> Calls { get; } = [];
        public int Code { get; set; } = 100;
        public string Status { get; set; } = "update_available";
        public Task<CyInstallerResult> RunAsync(string executable, IReadOnlyList<string> args, CancellationToken token)
        {
            Assert.Contains("_cyinstall", executable); Calls.Add(args.ToArray());
            return Task.FromResult(new CyInstallerResult(Code, JsonSerializer.SerializeToElement(new {
                type = "result", code = Code, status = Status, latest_version = "0.1.38", message = "Engine result",
                severity = "critical", mandatory = true, changelog = new[] { new { notes = "Signed notes" } } })));
        }
    }
    private void Managed(string id = ApplicationUpdateService.AppId)
    {
        var folder = Path.Combine(_root, "_cyinstall"); Directory.CreateDirectory(folder);
        File.WriteAllText(Path.Combine(folder, OperatingSystem.IsWindows() ? "cyinstall.exe" : "cyinstall"), "test");
        File.WriteAllText(Path.Combine(folder, OperatingSystem.IsWindows() ? "cyinstall-ui.exe" : "cyinstall-ui"), "test");
        File.WriteAllText(Path.Combine(folder, "app-install.json"), JsonSerializer.Serialize(new { app_id = id }));
    }
    [Theory]
    [InlineData(0, false)] [InlineData(100, true)] [InlineData(102, true)]
    public async Task EngineAloneDecidesAvailabilityAndSeverity(int code, bool available)
    {
        Managed(); var engine = new Engine { Code = code };
        using var service = new ApplicationUpdateService(_root, ReleaseVersion.Parse("0.1.37"), engine);
        var update = await service.CheckAsync(automatic: true);
        Assert.Equal(available, update.IsUpdateAvailable); Assert.True(update.Mandatory);
        Assert.Equal("critical", update.Severity); Assert.Equal("Signed notes", update.ReleaseNotes);
        Assert.Equal(new[] { "--json", "check", "--auto" }, engine.Calls.Single());
        await service.CheckAsync(); Assert.Equal(new[] { "--json", "check" }, engine.Calls.Last());
    }
    [Fact]
    public async Task ErrorsRemainErrorsInsteadOfUpToDate()
    {
        Managed(); var engine = new Engine { Code = 7 };
        using var service = new ApplicationUpdateService(_root, ReleaseVersion.Parse("0.1.37"), engine);
        var error = await Assert.ThrowsAsync<InvalidOperationException>(() => service.CheckAsync());
        Assert.Contains("7", error.Message); Assert.Contains("Engine result", error.Message);
    }
    [Fact]
    public async Task UnmanagedOrWrongIdentityNeverUsesGlobalOrLegacyUpdater()
    {
        var engine = new Engine(); using var service = new ApplicationUpdateService(_root, ReleaseVersion.Parse("0.1.37"), engine);
        await Assert.ThrowsAsync<InvalidOperationException>(() => service.CheckAsync()); Assert.Empty(engine.Calls);
        Managed("different.app"); await Assert.ThrowsAsync<InvalidDataException>(() => service.CheckAsync()); Assert.Empty(engine.Calls);
    }
    [Theory]
    [InlineData(0, false)] [InlineData(103, true)]
    public async Task StartupRecoveryAndConfirmationAreDelegated(int code, bool recovery)
    {
        Managed(); var engine = new Engine { Code = code };
        using var service = new ApplicationUpdateService(_root, ReleaseVersion.Parse("0.1.37"), engine, ownerProcessId: 123);
        var plan = await service.StartupAsync(); Assert.Equal(recovery, plan is not null);
        if (recovery) { Assert.True(plan!.ExitForRecovery); Assert.Contains("123", plan.Arguments); }
        engine.Code = 0; await service.ConfirmAsync(); Assert.Equal(recovery ? 1 : 2, engine.Calls.Count);
        Assert.Equal(new[] { "--json", "startup" }, engine.Calls[0]);
    }
    public void Dispose() { if (Directory.Exists(_root)) Directory.Delete(_root, true); }
}
