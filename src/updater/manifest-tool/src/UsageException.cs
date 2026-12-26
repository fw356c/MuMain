namespace MuManifestTool;

/// <summary>A command line the tool can't run; the message says what is wrong.</summary>
public sealed class UsageException(string message) : Exception(message);
