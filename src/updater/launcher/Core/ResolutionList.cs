namespace MuLauncher.Core;

/// <summary>The resolutions the options window offers: the display's modes from 800x600 up, and the current one.</summary>
public static class ResolutionList
{
    private const int MinWidth = 800;
    private const int MinHeight = 600;

    public static IReadOnlyList<(int Width, int Height)> Build(IEnumerable<(int Width, int Height)> displayModes, (int Width, int Height) current)
    {
        return displayModes
            .Where(mode => mode.Width >= MinWidth && mode.Height >= MinHeight)
            .Append(current)
            .Distinct()
            .OrderBy(mode => mode.Width)
            .ThenBy(mode => mode.Height)
            .ToList();
    }
}
