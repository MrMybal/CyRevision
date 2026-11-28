using Avalonia;
using Avalonia.Controls;
using Avalonia.Controls.ApplicationLifetimes;
using Avalonia.Threading;
using Avalonia.Markup.Xaml;
using System.Security;
using CyRevision.Core.Configuration;
using CyRevision.Core.Projects;
using CyRevision.Core.Updates;
using CyRevision.Code;
using CyRevision.Desktop.Localization;
using CyRevision.Desktop.Documentation;
using CyRevision.Desktop.Diagnostics;
using CyRevision.Desktop.Plugins;
using CyRevision.Desktop.SystemIntegration;
using CyRevision.Desktop.ViewModels;
using CyRevision.Desktop.Workspace;
using CyRevision.Desktop.Native;
using CyRevision.Diff;
using CyRevision.Discord;
using CyRevision.Discord.Control;
using CyRevision.Git;
using CyRevision.PullRequests;
using CyRevision.RemoteBuild;
using CyRevision.Sync;
using CyRevision.Vpn;

namespace CyRevision.Desktop;

public partial class App : Application
{
    private IClassicDesktopStyleApplicationLifetime? _desktop;
    private MainWindow? _mainWindow;
    private MainWindowViewModel? _viewModel;
    private LocalizationService? _localization;
    private DesktopBehaviorPreferencesStore? _desktopPreferencesStore;
    private ApplicationPreferencesStore? _applicationPreferencesStore;
    private StartupRegistrationService? _startupRegistration;
    private DesktopBehaviorPreferences _desktopPreferences = DesktopBehaviorPreferences.Default;
    private ApplicationPreferences _applicationPreferences = ApplicationPreferences.Default;
    private ApplicationLogService? _applicationLogService;
    private System.Runtime.InteropServices.PosixSignalRegistration? _terminationSignal;
    private bool _explicitExit;
    private bool _exitConfirmationActive;
    private bool _shutdownStarted;
    private bool _viewModelDisposalStarted;
    private TrayIcon _mainTrayIcon = null!;
    private NativeMenuItem _trayOpenItem = null!;
    private NativeMenuItem _trayHideItem = null!;
    private NativeMenuItem _trayRefreshItem = null!;
    private NativeMenuItem _trayStatusItem = null!;
    private NativeMenuItem _trayLaunchAtLoginItem = null!;
    private NativeMenuItem _trayStartHiddenItem = null!;
    private NativeMenuItem _trayCloseToTrayItem = null!;
    private NativeMenuItem _trayQuitItem = null!;

    public override void Initialize()
    {
        AvaloniaXamlLoader.Load(this);
    }

    public override void OnFrameworkInitializationCompleted()
    {
        if (ApplicationLifetime is IClassicDesktopStyleApplicationLifetime desktop)
        {
            ResolveTrayControls();
            _desktop = desktop;
            desktop.ShutdownMode = ShutdownMode.OnExplicitShutdown;
            ApplicationPaths defaultPaths = NativeBackendHost.ResolvePaths(desktop.Args);
            _applicationPreferencesStore = new ApplicationPreferencesStore(defaultPaths.ConfigurationDirectory);
            _applicationPreferences = _applicationPreferencesStore.Load();
            if (defaultPaths.IsPortable)
                _applicationPreferences = _applicationPreferences with { CacheDirectory = "", PendingCacheMoveSource = "" };
            string pendingCacheMove = _applicationPreferences.PendingCacheMoveSource;
            _applicationPreferences = ApplicationCacheService.CompletePendingMove(
                _applicationPreferences,
                defaultPaths.CacheDirectory,
                out _);
            if (!string.Equals(
                    pendingCacheMove,
                    _applicationPreferences.PendingCacheMoveSource,
                    StringComparison.Ordinal))
            {
                _applicationPreferencesStore.Save(_applicationPreferences);
            }
            ApplicationPaths paths = defaultPaths with
            {
                CacheDirectory = ApplicationPreferencesStore.ResolveCacheDirectory(
                    _applicationPreferences,
                    defaultPaths.CacheDirectory)
            };
            InterfaceThemeService.Apply(_applicationPreferences.ThemePreset);
            ApplicationLogService applicationLog = new(paths.DataDirectory, paths.LogsDirectory);
            _applicationLogService = applicationLog;
            AppDomain.CurrentDomain.UnhandledException += OnUnhandledException;
            TaskScheduler.UnobservedTaskException += OnUnobservedTaskException;
            applicationLog.Information("Application", "CyRevision starting.");
            LocalizationService localization = new();
            localization.Configure(paths.ConfigurationDirectory);
            _localization = localization;
            _desktopPreferencesStore = new DesktopBehaviorPreferencesStore(paths.ConfigurationDirectory);
            _desktopPreferences = _desktopPreferencesStore.Load();
            if (!_desktopPreferences.ShowTrayIcon)
            {
                _desktopPreferences = _desktopPreferences with
                {
                    StartHiddenAtLogin = false,
                    CloseToTray = false
                };
            }
            string nativeExecutable = Path.Combine(AppContext.BaseDirectory, "CyRevision.Native.exe");
            _startupRegistration = new StartupRegistrationService(
                OperatingSystem.IsWindows() && NativeBackendHost.IsRequested(desktop.Args) && File.Exists(nativeExecutable)
                    ? nativeExecutable : null);
            ApplyStartupRegistrationAtLaunch();
            OfflineDocumentationService documentation = new(
                Path.Combine(AppContext.BaseDirectory, "Documentation"));
            ApplicationUpdateService updates = new(
                AppContext.BaseDirectory,
                ApplicationUpdateService.ReadCurrentVersion(typeof(App).Assembly),
                ownerProcessId: NativeBackendHost.ResolveFrontendProcessId(desktop.Args),
                automaticChecksEnabled: desktop.Args?.Contains("--disable-update-check", StringComparer.Ordinal) != true);
            CyRevisionPluginManager pluginManager = new(
                AppContext.BaseDirectory,
                paths.ConfigurationDirectory,
                paths.DataDirectory,
                ApplicationUpdateService.ReadCurrentVersion(typeof(App).Assembly).ToString());
            JsonProjectCatalog catalog = new(paths.ProjectCatalogPath);
            GitCliRepositoryService gitService = new();
            GitHubPullRequestService pullRequests = new();
            GitHubActionsService ciWorkflows = new();
            JsonDiscordAgentStore discordStore = new(paths.DiscordDirectory);
            DiscordControlConnectionStore discordConnections = new(paths.DiscordControlDirectory);
            DiscordProjectAgent discordAgent = new(
                new GitDiscordProjectSnapshotProvider(gitService),
                discordStore,
                new DiscordWebhookClient());
            GitPeerExchangeService gitExchange = new();
            AssetDiffService assetDiff = new();
            JsonSyncthingProfileStore syncProfiles = new(paths.ManagedSyncthingDirectory);
            SyncthingRuntimeResolver syncRuntimeResolver = new(
                managedRoot: Path.Combine(paths.ManagedSyncthingDirectory, "runtime"));
            SyncthingIgnoreFileService syncIgnoreFiles = new();
            JsonVpnProfileStore vpnProfiles = new(paths.VpnDirectory);
            WireGuardConfigService vpnConfiguration = new(paths.VpnDirectory);
            ManagedWireGuardEngine vpnEngine = new(paths.VpnDirectory, vpnConfiguration);
            WireGuardRuntimeResolver vpnRuntimeResolver = new();
            VpnNetworkSetupService vpnNetworkSetup = new();
            VpnSyncExchangeService vpnSyncExchange = new();
            JsonSwarmProfileStore swarmProfiles = new(paths.VpnDirectory);
            SwarmSetupService swarmSetup = new(vpnNetworkSetup);
            JsonVpnFileExchangeProfileStore vpnFileProfiles = new(paths.VpnDirectory);
            VpnFileExchangeService vpnFileExchange = new();
            JsonTeamChatProfileStore teamChatProfiles = new(Path.Combine(paths.ConfigurationDirectory, "team-chat"));
            TeamChatService teamChat = new(paths.TeamChatDirectory);
            JsonLfsManagementProfileStore lfsManagementProfiles = new(paths.LfsManagementDirectory);
            LfsStorageManager lfsStorageManager = new();
            JsonRemoteBuildConnectionStore remoteBuildConnections = new(paths.RemoteBuildDirectory);
            RemoteBuildSnapshotBuilder remoteBuildSnapshots = new();
            string? initialProjectPath = ReadProjectArgument(desktop.Args);
            RepositoryConsoleService repositoryConsole = new(paths.ConfigurationDirectory);
            MainWindowViewModel viewModel = new(
                catalog, gitService, paths, syncProfiles, syncRuntimeResolver, syncIgnoreFiles, gitExchange, assetDiff,
                vpnProfiles, new WireGuardKeyService(), vpnConfiguration, vpnEngine, vpnRuntimeResolver,
                vpnNetworkSetup, vpnSyncExchange, swarmProfiles, swarmSetup, vpnFileProfiles, vpnFileExchange,
                teamChatProfiles, teamChat,
                lfsManagementProfiles, lfsStorageManager, remoteBuildConnections, remoteBuildSnapshots,
                localization, documentation, updates, discordStore, discordAgent, discordConnections,
                pluginManager, new CodeWorkspaceService(), pullRequests, ciWorkflows, applicationLog, repositoryConsole, initialProjectPath);
            if (desktop.Args is {} launchArgs && Array.IndexOf(launchArgs, "--cy-updated-from") is int from && from >= 0 && from + 1 < launchArgs.Length)
                applicationLog.Information("Application", "CyInstaller relaunched CyRevision with --cy-updated-from " + launchArgs[from + 1]);
            _viewModel = viewModel;
            var automationPreferences=new NativePreferencesActions(viewModel,defaultPaths,paths,_applicationPreferences,_desktopPreferences,SetApplicationPreferencesAsync,SetDesktopBehaviorPreferencesAsync,nativeTraySupported:OperatingSystem.IsWindows());
            viewModel.ConfigureAutomationPreferences(automationPreferences);

            if (NativeBackendHost.IsRequested(desktop.Args))
            {
                _mainTrayIcon.IsVisible = false;
                NativeBackendHost host = new(viewModel, desktop, applicationLog,paths.ConfigurationDirectory);
                host.Preferences=automationPreferences;
                desktop.Exit += (_, _) =>
                {
                    _mainTrayIcon.Dispose();
                    catalog.Dispose();
                    AppDomain.CurrentDomain.UnhandledException -= OnUnhandledException;
                    TaskScheduler.UnobservedTaskException -= OnUnobservedTaskException;
                    applicationLog.Dispose();
                };
                host.Start();
                base.OnFrameworkInitializationCompleted();
                return;
            }

            MainWindow mainWindow = new(viewModel, localization, paths.ConfigurationDirectory)
            {
                StartHidden = IsBackgroundStart(desktop.Args) && _desktopPreferences.StartHiddenAtLogin
            };
            _mainWindow = mainWindow;
            mainWindow.ExitRequested += OnExitRequested;
            mainWindow.UpdateInstallRequested += OnUpdateInstallRequested;
            mainWindow.Closing += OnMainWindowClosing;
            if (OperatingSystem.IsLinux())
                _terminationSignal = System.Runtime.InteropServices.PosixSignalRegistration.Create(
                    System.Runtime.InteropServices.PosixSignal.SIGTERM, context =>
                    {
                        context.Cancel = true;
                        Dispatcher.UIThread.Post(RequestExit);
                    });
            mainWindow.ConfigureDesktopBehavior(
                _desktopPreferences,
                ToggleDesktopBehaviorSetting,
                SetDesktopBehaviorPreferencesAsync);
            mainWindow.ConfigureApplicationPreferences(
                _applicationPreferences,
                paths.CacheDirectory,
                SetApplicationPreferencesAsync);
            viewModel.PropertyChanged += OnViewModelPropertyChanged;
            localization.LanguageChanged += OnLanguageChanged;
            desktop.MainWindow = mainWindow;
            ApplyDesktopPreferencesToUi();
            desktop.Exit += (_, _) =>
            {
                _explicitExit = true;
                _mainTrayIcon.IsVisible = false;
                _mainTrayIcon.Dispose();
                localization.LanguageChanged -= OnLanguageChanged;
                viewModel.PropertyChanged -= OnViewModelPropertyChanged;
                mainWindow.UpdateInstallRequested -= OnUpdateInstallRequested;
                if (!_viewModelDisposalStarted)
                {
                    _viewModelDisposalStarted = true;
                    try
                    {
                        bool completed = Task.Run(async () => await viewModel.DisposeAsync())
                            .Wait(TimeSpan.FromSeconds(3));
                        if (!completed)
                            applicationLog.Warning("Application", "Final service cleanup exceeded 3 seconds; process shutdown will continue.");
                    }
                    catch (Exception exception)
                    {
                        applicationLog.Error("Application", "Final service cleanup failed during shutdown.", exception);
                    }
                }
                catalog.Dispose();
                applicationLog.Information("Application", "CyRevision stopped normally.");
                AppDomain.CurrentDomain.UnhandledException -= OnUnhandledException;
                TaskScheduler.UnobservedTaskException -= OnUnobservedTaskException;
                applicationLog.Dispose();
                _applicationLogService = null;
            };
        }

        base.OnFrameworkInitializationCompleted();
    }

    private void OnUnhandledException(object sender, UnhandledExceptionEventArgs eventArgs)
    {
        if (eventArgs.ExceptionObject is Exception exception)
        {
            _applicationLogService?.Error("Unhandled", "An unhandled application exception occurred.", exception);
            PublishApplicationError("Unhandled application error", exception.Message);
        }
        else
        {
            _applicationLogService?.Error("Unhandled", $"Unhandled error: {eventArgs.ExceptionObject}");
            PublishApplicationError("Unhandled application error", eventArgs.ExceptionObject?.ToString() ?? "Unknown error");
        }
    }

    private void OnUnobservedTaskException(object? sender, UnobservedTaskExceptionEventArgs eventArgs)
    {
        _applicationLogService?.Error("Task", "An unobserved background task failed.", eventArgs.Exception);
        PublishApplicationError("Background task failed", eventArgs.Exception.GetBaseException().Message);
        eventArgs.SetObserved();
    }

    private void PublishApplicationError(string title, string detail) =>
        Dispatcher.UIThread.Post(() => _viewModel?.PublishApplicationError(title, detail));

    private void ApplyStartupRegistrationAtLaunch()
    {
        if (_startupRegistration is null || _desktopPreferencesStore is null || NativeBackendHost.IsIsolatedProfile(_desktop?.Args))
        {
            return;
        }

        try
        {
            _startupRegistration.SetEnabled(
                _desktopPreferences.LaunchAtLogin,
                _desktopPreferences.StartHiddenAtLogin);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException or InvalidOperationException or SecurityException)
        {
            _desktopPreferences = _desktopPreferences with { LaunchAtLogin = false };
            try
            {
                _desktopPreferencesStore.Save(_desktopPreferences);
            }
            catch (Exception saveException) when (saveException is IOException or UnauthorizedAccessException)
            {
                // The UI remains usable even if system integration settings are read-only.
            }
        }
    }

    private async void ToggleDesktopBehaviorSetting(DesktopBehaviorSetting setting)
    {
        DesktopBehaviorPreferences updated = setting switch
        {
            DesktopBehaviorSetting.LaunchAtLogin => _desktopPreferences with { LaunchAtLogin = !_desktopPreferences.LaunchAtLogin },
            DesktopBehaviorSetting.StartHiddenAtLogin => _desktopPreferences with { StartHiddenAtLogin = !_desktopPreferences.StartHiddenAtLogin },
            DesktopBehaviorSetting.CloseToTray => _desktopPreferences with { CloseToTray = !_desktopPreferences.CloseToTray },
            DesktopBehaviorSetting.ShowTrayIcon => _desktopPreferences with { ShowTrayIcon = !_desktopPreferences.ShowTrayIcon },
            _ => _desktopPreferences
        };
        await SetDesktopBehaviorPreferencesAsync(updated);
    }

    private async Task SetDesktopBehaviorPreferencesAsync(DesktopBehaviorPreferences updated)
    {
        if (_desktopPreferencesStore is null || _startupRegistration is null) return;
        DesktopBehaviorPreferences previous = _desktopPreferences;
        if (!updated.ShowTrayIcon)
            updated = updated with { CloseToTray = false, StartHiddenAtLogin = false };
        if (!updated.LaunchAtLogin)
            updated = updated with { StartHiddenAtLogin = false };

        try
        {
            if (!NativeBackendHost.IsIsolatedProfile(_desktop?.Args) && (updated.LaunchAtLogin || previous.LaunchAtLogin))
                _startupRegistration.SetEnabled(updated.LaunchAtLogin, updated.StartHiddenAtLogin);

            _desktopPreferencesStore.Save(updated);
            _desktopPreferences = updated;
            ApplyDesktopPreferencesToUi();
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException or InvalidOperationException or SecurityException)
        {
            _desktopPreferences = previous;
            ApplyDesktopPreferencesToUi();
            if (_mainWindow is not null)
                await _mainWindow.ShowSystemIntegrationErrorAsync(exception.Message);
            if (NativeBackendHost.IsRequested(_desktop?.Args)) throw;
        }
    }

    private Task SetApplicationPreferencesAsync(ApplicationPreferences preferences)
    {
        if (_applicationPreferencesStore is null) return Task.CompletedTask;
        ApplicationPreferences normalized = preferences.Normalize();
        _applicationPreferencesStore.Save(normalized);
        _applicationPreferences = normalized;
        InterfaceThemeService.Apply(normalized.ThemePreset);
        return Task.CompletedTask;
    }

    private void ApplyDesktopPreferencesToUi()
    {
        _mainTrayIcon.IsVisible = _desktopPreferences.ShowTrayIcon && !NativeBackendHost.IsRequested(_desktop?.Args);
        _trayLaunchAtLoginItem.IsChecked = _desktopPreferences.LaunchAtLogin;
        _trayStartHiddenItem.IsChecked = _desktopPreferences.StartHiddenAtLogin;
        _trayCloseToTrayItem.IsChecked = _desktopPreferences.CloseToTray;
        _trayStartHiddenItem.IsEnabled = _desktopPreferences.LaunchAtLogin && _desktopPreferences.ShowTrayIcon;
        _mainWindow?.ConfigureDesktopBehavior(
            _desktopPreferences,
            ToggleDesktopBehaviorSetting,
            SetDesktopBehaviorPreferencesAsync);
        UpdateTrayText();
    }

    private void UpdateTrayText()
    {
        if (_localization is null)
        {
            return;
        }

        _trayOpenItem.Header = _localization.Translate("Open CyRevision");
        _trayHideItem.Header = _localization.Translate("Hide window");
        _trayRefreshItem.Header = _localization.Translate("Refresh project");
        _trayLaunchAtLoginItem.Header = _localization.Translate("Launch at system login");
        _trayStartHiddenItem.Header = _localization.Translate("Start hidden in tray");
        _trayCloseToTrayItem.Header = _localization.Translate("Close window to tray");
        _trayQuitItem.Header = _localization.Translate("Quit CyRevision");
        UpdateTrayStatus();
    }

    private void UpdateTrayStatus()
    {
        if (_viewModel is null || _localization is null)
        {
            return;
        }

        bool hasProject = _viewModel.SelectedProject is not null;
        string status = hasProject
            ? $"{_viewModel.SelectedProject!.Name} · {_viewModel.CurrentBranch} · {_viewModel.ChangeSummary}"
            : _localization.Translate("No project selected");
        _trayStatusItem.Header = status.Length <= 96 ? status : status[..93] + "...";
        _trayRefreshItem.IsEnabled = hasProject;
        _mainTrayIcon.ToolTipText = hasProject
            ? $"CyRevision · {_viewModel.SelectedProject!.Name}"
            : "CyRevision Alpha";
    }

    private void OnViewModelPropertyChanged(object? sender, System.ComponentModel.PropertyChangedEventArgs e)
    {
        if (e.PropertyName is nameof(MainWindowViewModel.SelectedProject) or
            nameof(MainWindowViewModel.CurrentBranch) or
            nameof(MainWindowViewModel.ChangeSummary))
        {
            Dispatcher.UIThread.Post(UpdateTrayStatus);
        }
    }

    private void OnLanguageChanged(object? sender, EventArgs e) => UpdateTrayText();

    private void OnMainWindowClosing(object? sender, WindowClosingEventArgs e)
    {
        if (_explicitExit)
        {
            return;
        }

        e.Cancel = true;
        if (_desktopPreferences.CloseToTray && _desktopPreferences.ShowTrayIcon && !ApplicationUpdateLauncher.IsWindowRunning)
        {
            HideMainWindow();
            return;
        }

        RequestExit();
    }

    private void OnExitRequested(object? sender, EventArgs e) => RequestExit();

    private async void OnUpdateInstallRequested(
        object? sender,
        ApplicationUpdateInstallRequestedEventArgs e)
    {
        if (_shutdownStarted)
        {
            return;
        }

        try
        {
            int updater = ApplicationUpdateLauncher.Launch(e.Plan);
            _viewModel?.TrackUpdateWindow(updater);
            _applicationLogService?.Information(
                "Application",
                "CyInstaller window launched. It owns update verification and application.");
            if (e.Plan.ExitForRecovery) await ShutdownApplicationAsync();
        }
        catch (Exception exception)
        {
            _applicationLogService?.Error(
                "Application",
                "The CyInstaller window could not be opened.",
                exception);
            if (_mainWindow is not null)
            {
                _mainWindow.IsEnabled = true;
                ShowMainWindow();
                await _mainWindow.ShowUpdateLaunchErrorAsync(exception.Message);
            }
        }
    }

    private void OnTrayIconClicked(object? sender, EventArgs e)
    {
        if (_mainWindow?.IsVisible == true)
        {
            HideMainWindow();
        }
        else
        {
            ShowMainWindow();
        }
    }

    private void OnTrayOpenClick(object? sender, EventArgs e) => ShowMainWindow();

    private void OnTrayHideClick(object? sender, EventArgs e) => HideMainWindow();

    private async void OnTrayRefreshClick(object? sender, EventArgs e)
    {
        if (_viewModel?.SelectedProject is not null)
        {
            await _viewModel.RefreshAsync();
        }
    }

    private void OnTrayLaunchAtLoginClick(object? sender, EventArgs e) =>
        ToggleDesktopBehaviorSetting(DesktopBehaviorSetting.LaunchAtLogin);

    private void OnTrayStartHiddenClick(object? sender, EventArgs e) =>
        ToggleDesktopBehaviorSetting(DesktopBehaviorSetting.StartHiddenAtLogin);

    private void OnTrayCloseToTrayClick(object? sender, EventArgs e) =>
        ToggleDesktopBehaviorSetting(DesktopBehaviorSetting.CloseToTray);

    private void OnTrayQuitClick(object? sender, EventArgs e) => RequestExit();

    private void ShowMainWindow()
    {
        if (_mainWindow is null)
        {
            return;
        }

        _mainWindow.ShowInTaskbar = true;
        if (!_mainWindow.IsVisible)
        {
            _mainWindow.Show();
        }

        if (_mainWindow.WindowState == WindowState.Minimized)
        {
            _mainWindow.WindowState = WindowState.Normal;
        }

        _mainWindow.Activate();
    }

    private void HideMainWindow()
    {
        if (_mainWindow is null)
        {
            return;
        }

        _mainWindow.ShowInTaskbar = false;
        _mainWindow.Hide();
    }

    private async void RequestExit()
    {
        if (_explicitExit || _shutdownStarted || _exitConfirmationActive)
        {
            return;
        }

        _exitConfirmationActive = true;
        try
        {
            if (_mainWindow is not null)
            {
                ShowMainWindow();
                if (_applicationPreferences.ConfirmBeforeExit &&
                    !await _mainWindow.ShowExitConfirmationAsync())
                {
                    return;
                }
            }

            await ShutdownApplicationAsync();
        }
        finally
        {
            _exitConfirmationActive = false;
        }
    }

    private async Task ShutdownApplicationAsync()
    {
        if (_shutdownStarted)
        {
            return;
        }

        _shutdownStarted = true;
        _terminationSignal?.Dispose();
        _explicitExit = true;
        _mainTrayIcon.IsVisible = false;
        if (_mainWindow is not null)
        {
            _mainWindow.IsEnabled = false;
        }

        StartForcedExitWatchdog();
        if (_viewModel is not null && !_viewModelDisposalStarted)
        {
            _viewModelDisposalStarted = true;
            try
            {
                await _viewModel.DisposeAsync().AsTask().WaitAsync(TimeSpan.FromSeconds(10));
            }
            catch (TimeoutException)
            {
                _applicationLogService?.Warning(
                    "Application",
                    "Service cleanup exceeded 10 seconds. CyRevision will finish shutting down without waiting longer.");
            }
            catch (Exception exception)
            {
                _applicationLogService?.Error(
                    "Application",
                    "A service failed while CyRevision was shutting down. Process shutdown will continue.",
                    exception);
            }
        }

        _desktop?.Shutdown();
    }

    private static void StartForcedExitWatchdog()
    {
        Thread watchdog = new(() =>
        {
            Thread.Sleep(TimeSpan.FromSeconds(15));
            Environment.Exit(0);
        })
        {
            IsBackground = true,
            Name = "CyRevision exit watchdog"
        };
        watchdog.Start();
    }

    private void ResolveTrayControls()
    {
        TrayIcons? trayIcons = TrayIcon.GetIcons(this);
        _mainTrayIcon = trayIcons?.SingleOrDefault()
                        ?? throw new InvalidOperationException("The CyRevision tray icon is missing from App.axaml.");
        NativeMenu menu = _mainTrayIcon.Menu
                          ?? throw new InvalidOperationException("The CyRevision tray menu is missing from App.axaml.");
        _trayOpenItem = GetTrayItem(menu, 0);
        _trayHideItem = GetTrayItem(menu, 1);
        _trayRefreshItem = GetTrayItem(menu, 2);
        _trayStatusItem = GetTrayItem(menu, 4);
        _trayLaunchAtLoginItem = GetTrayItem(menu, 6);
        _trayStartHiddenItem = GetTrayItem(menu, 7);
        _trayCloseToTrayItem = GetTrayItem(menu, 8);
        _trayQuitItem = GetTrayItem(menu, 10);
    }

    private static NativeMenuItem GetTrayItem(NativeMenu menu, int index) =>
        menu.Items[index] as NativeMenuItem
        ?? throw new InvalidOperationException($"Tray menu item {index} has an unexpected type.");

    private static string? ReadProjectArgument(string[]? arguments)
    {
        if (arguments is null)
        {
            return null;
        }

        for (int index = 0; index < arguments.Length; index++)
        {
            string argument = arguments[index];
            if (argument.StartsWith("--project=", StringComparison.OrdinalIgnoreCase))
            {
                return argument["--project=".Length..].Trim('"');
            }

            if (string.Equals(argument, "--project", StringComparison.OrdinalIgnoreCase) && index + 1 < arguments.Length)
            {
                return arguments[index + 1].Trim('"');
            }
        }

        return null;
    }

    private static bool IsBackgroundStart(string[]? arguments) =>
        arguments?.Any(argument => string.Equals(argument, "--background", StringComparison.OrdinalIgnoreCase)) == true;
}
