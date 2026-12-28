using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using MuLauncher.Core;

namespace MuLauncher.Tests;

/// <summary>An update channel in memory: files, a manifest signed with a test key, and the requests it got.</summary>
internal sealed class FakeChannel : HttpMessageHandler
{
    public static readonly Uri Url = new("http://update.test:8082/pc/");

    private readonly ECDsa _key = ECDsa.Create(ECCurve.NamedCurves.nistP256);
    private readonly Dictionary<string, byte[]> _files = new();

    private readonly string _folder;

    /// <summary>`folder` is the channel's folder on the server.</summary>
    public FakeChannel(string folder = "pc") => _folder = $"/{folder}/";

    public List<string> Requests { get; } = [];

    /// <summary>Paths whose next responses are this many times corrupted (one byte changed).</summary>
    public Dictionary<string, int> CorruptNext { get; } = new();

    public string? LauncherPath { get; set; }

    public string PublicKeyPem => _key.ExportSubjectPublicKeyInfoPem();

    public bool TamperSignature { get; set; }

    public static ManifestEntry EntryOf(string path, byte[] content) =>
        new(path, content.Length, Convert.ToHexStringLower(SHA256.HashData(content)));

    public void AddFile(string path, string content) => _files[path] = Encoding.UTF8.GetBytes(content);

    public void AddFile(string path, byte[] content) => _files[path] = content;

    protected override Task<HttpResponseMessage> SendAsync(HttpRequestMessage request, CancellationToken cancellationToken)
    {
        var requested = Uri.UnescapeDataString(request.RequestUri!.AbsolutePath);
        if (!requested.StartsWith(_folder, StringComparison.Ordinal))
        {
            return Task.FromResult(new HttpResponseMessage(HttpStatusCode.NotFound));
        }

        var path = requested[_folder.Length..];
        Requests.Add(path);
        var body = Body(path);
        var response = body is null
            ? new HttpResponseMessage(HttpStatusCode.NotFound)
            : new HttpResponseMessage(HttpStatusCode.OK) { Content = new ByteArrayContent(body) };
        return Task.FromResult(response);
    }

    private byte[]? Body(string path)
    {
        var manifest = ManifestBytes();
        if (path == UpdateChannel.ManifestFile)
        {
            return manifest;
        }

        if (path == UpdateChannel.SignatureFile)
        {
            var signed = TamperSignature ? Encoding.UTF8.GetBytes("{}") : manifest;
            return Encoding.ASCII.GetBytes(Convert.ToBase64String(_key.SignData(signed, HashAlgorithmName.SHA256, DSASignatureFormat.Rfc3279DerSequence)));
        }

        if (!path.StartsWith("files/", StringComparison.Ordinal) || !_files.TryGetValue(path["files/".Length..], out var content))
        {
            return null;
        }

        var relative = path["files/".Length..];
        if (CorruptNext.TryGetValue(relative, out var count) && count > 0)
        {
            CorruptNext[relative] = count - 1;
            var corrupted = (byte[])content.Clone();
            corrupted[0] ^= 0xFF;
            return corrupted;
        }

        return content;
    }

    private byte[] ManifestBytes()
    {
        var files = _files.Where(file => file.Key != LauncherPath).Select(file => EntryOf(file.Key, file.Value));
        var launcher = LauncherPath is null ? null : EntryOf(LauncherPath, _files[LauncherPath]);
        var json = new
        {
            version = "0.1.99",
            launcher = launcher is null ? null : new { path = launcher.Path, size = launcher.Size, sha256 = launcher.Sha256 },
            files = files.Select(file => new { path = file.Path, size = file.Size, sha256 = file.Sha256 }),
            launch = "Main.exe",
        };
        return JsonSerializer.SerializeToUtf8Bytes(json);
    }

    protected override void Dispose(bool disposing)
    {
        _key.Dispose();
        base.Dispose(disposing);
    }
}
