namespace MuLauncher.Core;

/// <summary>One file of the update channel: its path from the client root ('/' separators), size and SHA-256.</summary>
public sealed record ManifestEntry(string Path, long Size, string Sha256);
