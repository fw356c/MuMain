namespace MuLauncher.Core;

/// <summary>
/// The signed list of the PC channel (manifest.json): the client version, the launcher itself, every shipped file and
/// the program the Jogar button starts.
/// </summary>
public sealed record UpdateManifest(string Version, ManifestEntry? Launcher, IReadOnlyList<ManifestEntry> Files, string Launch);
