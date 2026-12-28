using System.Runtime.InteropServices;

namespace MuLauncher.Ui;

/// <summary>Whether to animate: not when Windows' animation effects are off, nor over a remote desktop.</summary>
internal static class MotionPreference
{
    private const uint GetClientAreaAnimation = 0x1042;

    public static bool Allowed => !SystemInformation.TerminalServerSession &&
        (!SystemParametersInfoW(GetClientAreaAnimation, 0, out var enabled, 0) || enabled);

    [DllImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool SystemParametersInfoW(uint action, uint parameter, [MarshalAs(UnmanagedType.Bool)] out bool value, uint update);
}
