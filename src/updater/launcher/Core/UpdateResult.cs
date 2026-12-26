namespace MuLauncher.Core;

/// <summary>
/// A finished update: the manifest it followed, whether the launcher replaced itself (then it restarts and the client
/// is checked by the new one), and the manifest's files the launcher refused to touch (player files).
/// </summary>
public sealed record UpdateResult(UpdateManifest Manifest, bool LauncherReplaced, IReadOnlyList<string> SkippedFiles);
