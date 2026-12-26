using System.Net.Http.Headers;

namespace MuLauncher.Core;

/// <summary>Fetches manifest.json and its signature from the PC channel and accepts it only when the signature matches.</summary>
public static class UpdateChannel
{
    public const string ManifestFile = "manifest.json";
    public const string SignatureFile = "manifest.json.sig";
    private static readonly TimeSpan RequestTimeout = TimeSpan.FromSeconds(30);

    public static async Task<UpdateManifest> FetchManifestAsync(HttpClient http, Uri channelUrl, UpdateSignatureVerifier verifier, CancellationToken cancellation)
    {
        var manifest = await FetchAsync(http, new Uri(channelUrl, ManifestFile), cancellation).ConfigureAwait(false);
        var signature = await FetchAsync(http, new Uri(channelUrl, SignatureFile), cancellation).ConfigureAwait(false);
        if (!verifier.Verify(manifest, System.Text.Encoding.ASCII.GetString(signature)))
        {
            throw new UpdateException(UpdateFailure.InvalidSignature, ManifestFile);
        }

        return ManifestParser.Parse(manifest);
    }

    private static async Task<byte[]> FetchAsync(HttpClient http, Uri url, CancellationToken cancellation)
    {
        using var timeout = CancellationTokenSource.CreateLinkedTokenSource(cancellation);
        timeout.CancelAfter(RequestTimeout);
        using var request = new HttpRequestMessage(HttpMethod.Get, url);
        request.Headers.CacheControl = new CacheControlHeaderValue { NoCache = true };
        try
        {
            using var response = await http.SendAsync(request, timeout.Token).ConfigureAwait(false);
            response.EnsureSuccessStatusCode();
            return await response.Content.ReadAsByteArrayAsync(timeout.Token).ConfigureAwait(false);
        }
        catch (Exception exception) when (exception is HttpRequestException || (exception is OperationCanceledException && !cancellation.IsCancellationRequested))
        {
            throw new UpdateException(UpdateFailure.ServerUnavailable, url.ToString(), exception);
        }
    }
}
