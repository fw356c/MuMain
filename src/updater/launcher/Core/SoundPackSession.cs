namespace MuLauncher.Core;

/// <summary>
/// The sounds and the music, which are not part of the client's builds: the server's owner puts them on the update
/// server (sounds/ beside the PC channel), signed with the update key. Optional: the game runs without them, so a
/// failure here (an <see cref="UpdateException"/>) never keeps the player from playing.
/// </summary>
public sealed class SoundPackSession
{
    private const string ChannelFolder = "../sounds/";
    private const string HashCacheFile = "sound-hashes.json";
    private static readonly string[] Folders = ["Data/Sound/", "Data/Music/"];

    private readonly HttpClient _http;
    private readonly Uri _channelUrl;
    private readonly UpdateSignatureVerifier _verifier;
    private readonly string _root;
    private volatile UpdatePhase _phase;

    /// <summary>`clientChannelUrl` is the PC channel's address.</summary>
    public SoundPackSession(HttpClient http, Uri clientChannelUrl, UpdateSignatureVerifier verifier, string root, UpdateProgress progress)
    {
        _http = http;
        _channelUrl = new Uri(clientChannelUrl, ChannelFolder);
        _verifier = verifier;
        _root = root;
        Progress = progress;
    }

    public UpdatePhase Phase => _phase;

    public UpdateProgress Progress { get; }

    public async Task RunAsync(CancellationToken cancellation)
    {
        _phase = UpdatePhase.FetchingManifest;
        var manifest = await UpdateChannel.FetchManifestAsync(_http, _channelUrl, _verifier, cancellation).ConfigureAwait(false);
        if (manifest.Files.FirstOrDefault(entry => !IsSoundFile(entry.Path)) is { } foreign)
        {
            throw new UpdateException(UpdateFailure.InvalidManifest, $"not a sound or music file: {foreign.Path}");
        }

        var downloader = new UpdateDownloader(_http, _channelUrl, _root, Progress);
        await ClientFiles.UpdateAsync(_root, HashCacheFile, manifest.Files, downloader, Progress, phase => _phase = phase, cancellation).ConfigureAwait(false);
        _phase = UpdatePhase.Finished;
    }

    private static bool IsSoundFile(string path) =>
        Folders.Any(folder => path.StartsWith(folder, StringComparison.OrdinalIgnoreCase));
}
