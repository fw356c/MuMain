namespace MuLauncher.Core;

/// <summary>
/// A pack of files that is not part of the client's builds: the server's owner puts it on the update server, in its
/// own channel beside the PC channel. A manifest that lists anything outside the pack's folders is refused.
/// </summary>
public sealed class OptionalPack
{
    /// <summary>The game's sounds and music (src/updater/sounds).</summary>
    public static readonly OptionalPack Sounds = new("../sounds/", "sound-hashes.json", ["Data/Sound/", "Data/Music/"]);

    /// <summary>The launcher's pictures (src/updater/skin).</summary>
    public static readonly OptionalPack LauncherSkin = new("../launcher-skin/", "skin-hashes.json", ["launcher-skin/"]);

    private readonly string[] _folders;

    private OptionalPack(string channel, string hashCacheFile, string[] folders)
    {
        Channel = channel;
        HashCacheFile = hashCacheFile;
        _folders = folders;
    }

    /// <summary>The channel's address, relative to the PC channel's.</summary>
    public string Channel { get; }

    public string HashCacheFile { get; }

    public bool MayHold(string path) => _folders.Any(folder => path.StartsWith(folder, StringComparison.OrdinalIgnoreCase));
}
