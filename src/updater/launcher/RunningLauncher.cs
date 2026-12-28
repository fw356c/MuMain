using System.ComponentModel;
using System.Diagnostics;
using System.Runtime.InteropServices;

namespace MuLauncher;

/// <summary>The launcher that already runs from the same .exe, for a second one to show instead of itself.</summary>
internal static class RunningLauncher
{
    private const int Restore = 9;

    /// <summary>Brings its window to the front; false when it has none this launcher may touch.</summary>
    public static bool BringToFront(string exePath)
    {
        foreach (var process in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(exePath)))
        {
            using (process)
            {
                if (process.Id != Environment.ProcessId && WindowOf(process, exePath) is var window && window != IntPtr.Zero)
                {
                    if (IsIconic(window))
                    {
                        ShowWindow(window, Restore);
                    }

                    return SetForegroundWindow(window);
                }
            }
        }

        return false;
    }

    // The options window when it is open, because the main one takes no input then. Not Process.MainWindowHandle: with the
    // options open it is the shadow that Windows draws under them, a window without a title.
    private static IntPtr InputWindowOf(int processId)
    {
        var found = IntPtr.Zero;
        EnumWindows((window, _) =>
        {
            GetWindowThreadProcessId(window, out var owner);
            if (owner != processId || !IsWindowVisible(window) || !IsWindowEnabled(window) || GetWindowTextLength(window) == 0)
            {
                return true;
            }

            found = window;
            return false;
        }, IntPtr.Zero);
        return found;
    }

    private static IntPtr WindowOf(Process process, string exePath)
    {
        try
        {
            return string.Equals(process.MainModule?.FileName, exePath, StringComparison.OrdinalIgnoreCase) ? InputWindowOf(process.Id) : IntPtr.Zero;
        }
        catch (Exception exception) when (exception is Win32Exception or InvalidOperationException)
        {
            // It runs as administrator, or has just ended.
            return IntPtr.Zero;
        }
    }

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool IsIconic(IntPtr window);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool ShowWindow(IntPtr window, int command);

    [return: MarshalAs(UnmanagedType.Bool)]
    private delegate bool WindowVisitor(IntPtr window, IntPtr parameter);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool EnumWindows(WindowVisitor visitor, IntPtr parameter);

    [DllImport("user32.dll")]
    private static extern uint GetWindowThreadProcessId(IntPtr window, out int processId);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool IsWindowVisible(IntPtr window);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool IsWindowEnabled(IntPtr window);

    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    private static extern int GetWindowTextLength(IntPtr window);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool SetForegroundWindow(IntPtr window);
}
