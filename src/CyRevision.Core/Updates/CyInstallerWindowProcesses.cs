using System.Diagnostics;
using System.Runtime.InteropServices;

namespace CyRevision.Core.Updates;

/// <summary>Tracks the installed UI launcher and the UI copy it relocates to on Windows.</summary>
public static class CyInstallerWindowProcesses
{
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    private struct Entry
    {
        public uint Size, Usage, Id; public UIntPtr Heap; public uint Module, Threads, Parent;
        public int Priority; public uint Flags;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 260)] public string Name;
    }
    [DllImport("kernel32.dll", SetLastError = true)] private static extern IntPtr CreateToolhelp32Snapshot(uint flags, uint id);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] private static extern bool Process32FirstW(IntPtr snapshot, ref Entry entry);
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] private static extern bool Process32NextW(IntPtr snapshot, ref Entry entry);
    [DllImport("kernel32.dll")] private static extern bool CloseHandle(IntPtr handle);

    public static bool IsRunning(int launcherId)
    {
        if (launcherId <= 0) return false;
        try { using var process = Process.GetProcessById(launcherId); if (!process.HasExited) return true; }
        catch (ArgumentException) { }
        if (!OperatingSystem.IsWindows()) return false;
        var snapshot = CreateToolhelp32Snapshot(2, 0);
        if (snapshot == new IntPtr(-1)) return false;
        try
        {
            var entry = new Entry { Size = (uint)Marshal.SizeOf<Entry>() };
            var parents = new List<(uint Id, uint Parent)>();
            if (Process32FirstW(snapshot, ref entry)) do {
                if (string.Equals(entry.Name, "cyinstall-ui.exe", StringComparison.OrdinalIgnoreCase)) parents.Add((entry.Id, entry.Parent));
            } while (Process32NextW(snapshot, ref entry));
            var family = new HashSet<uint> { (uint)launcherId }; bool changed;
            do { changed = false; foreach (var item in parents) if (family.Contains(item.Parent)) changed |= family.Add(item.Id); } while (changed);
            return parents.Any(item => item.Id != (uint)launcherId && family.Contains(item.Id));
        }
        finally { CloseHandle(snapshot); }
    }
}
