namespace MuManifestTool;

/// <summary>What a PC manifest build wrote.</summary>
public sealed record ClientManifestResult(string ManifestPath, string Version, int FileCount, int ExcludedCount,
                                          bool HasLauncher);
