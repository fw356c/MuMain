namespace MuLauncher.Core;

/// <summary>Why an update stopped; the launcher shows a message per kind and keeps Jogar locked.</summary>
public enum UpdateFailure
{
    /// <summary>No real public key is embedded in this launcher (a developer build).</summary>
    NotConfigured,
    /// <summary>The update server could not be reached or answered with an error.</summary>
    ServerUnavailable,
    /// <summary>manifest.json.sig is missing or does not match manifest.json.</summary>
    InvalidSignature,
    /// <summary>manifest.json is signed but not a valid manifest (a broken build).</summary>
    InvalidManifest,
    /// <summary>A downloaded file kept a wrong size or SHA-256 after every attempt.</summary>
    HashMismatch,
    /// <summary>A file of the client could not be replaced: the game is open or the folder is read-only.</summary>
    FileInUse,
    /// <summary>The launcher replaced itself and still does not match the manifest.</summary>
    LauncherMismatch,
}
