namespace MuLauncher.Core;

/// <summary>Where a running update is, for the window's status line.</summary>
public enum UpdatePhase
{
    FetchingManifest,
    UpdatingLauncher,
    Scanning,
    Downloading,
    Finished,
}
