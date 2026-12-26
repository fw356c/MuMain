using System.Globalization;

namespace MuLauncher.Ui;

/// <summary>Sizes and speeds as players read them: "12,4 MB", "1,2 MB/s".</summary>
internal static class ByteFormat
{
    private static readonly CultureInfo Invariant = CultureInfo.InvariantCulture;
    private static readonly string[] Units = ["B", "KB", "MB", "GB"];
    private const double Step = 1024;

    public static string Size(double bytes)
    {
        var unit = 0;
        while (bytes >= Step && unit < Units.Length - 1)
        {
            bytes /= Step;
            unit++;
        }

        var text = unit == 0 ? bytes.ToString("0", Invariant) : bytes.ToString("0.0", Invariant);
        return text.Replace('.', ',') + " " + Units[unit];
    }

    public static string Speed(double bytesPerSecond) => Size(bytesPerSecond) + "/s";
}
