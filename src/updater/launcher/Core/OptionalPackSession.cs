namespace MuLauncher.Core;

/// <summary>
/// Brings an <see cref="OptionalPack"/> up to date from its channel, signed with the update key. The game runs without
/// it, so a failure here (an <see cref="UpdateException"/>) never keeps the player from playing.
/// </summary>
public sealed class OptionalPackSession
{
    private readonly HttpClient _http;
    private readonly OptionalPack _pack;
    private readonly Uri _channelUrl;
    private readonly UpdateSignatureVerifier _verifier;
    private readonly string _root;
    private volatile UpdatePhase _phase;

    /// <summary>`clientChannelUrl` is the PC channel's address.</summary>
    public OptionalPackSession(HttpClient http, OptionalPack pack, Uri clientChannelUrl, UpdateSignatureVerifier verifier, string root, UpdateProgress progress)
    {
        _http = http;
        _pack = pack;
        _channelUrl = new Uri(clientChannelUrl, pack.Channel);
        _verifier = verifier;
        _root = root;
        Progress = progress;
    }

    public UpdatePhase Phase => _phase;

    public UpdateProgress Progress { get; }

    /// <summary>True when files were downloaded, false when the pack was already up to date.</summary>
    public async Task<bool> RunAsync(CancellationToken cancellation)
    {
        _phase = UpdatePhase.FetchingManifest;
        var manifest = await UpdateChannel.FetchManifestAsync(_http, _channelUrl, _verifier, cancellation).ConfigureAwait(false);
        if (manifest.Files.FirstOrDefault(entry => !_pack.MayHold(entry.Path)) is { } foreign)
        {
            throw new UpdateException(UpdateFailure.InvalidManifest, $"outside the pack's folders: {foreign.Path}");
        }

        var downloader = new UpdateDownloader(_http, _channelUrl, _root, Progress);
        var downloaded = await ClientFiles.UpdateAsync(_root, _pack.HashCacheFile, manifest.Files, downloader, Progress, phase => _phase = phase, cancellation).ConfigureAwait(false);
        _phase = UpdatePhase.Finished;
        return downloaded > 0;
    }
}
