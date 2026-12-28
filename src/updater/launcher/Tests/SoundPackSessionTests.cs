using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class SoundPackSessionTests
{
    private static async Task RunAsync(FakeChannel channel, string root)
    {
        using var http = new HttpClient(channel, disposeHandler: false);
        using var verifier = UpdateSignatureVerifier.FromPem(channel.PublicKeyPem)!;
        await new SoundPackSession(http, FakeChannel.Url, verifier, root, new UpdateProgress()).RunAsync(CancellationToken.None);
    }

    [Test]
    public async Task DownloadsTheMissingSoundsFromTheirOwnFolder()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel("sounds");
        channel.AddFile("Data/Sound/a.wav", "a");
        channel.AddFile("Data/Sound/a\uCFE4\uB454.wav", "kundun");
        channel.AddFile("Data/Music/MuTheme.mp3", "theme");
        folder.Write("Data/Sound/a.wav", "a");

        await RunAsync(channel, folder.Path);

        Assert.That(File.ReadAllText(Path.Combine(folder.Path, "Data/Music/MuTheme.mp3")), Is.EqualTo("theme"));
        Assert.That(File.ReadAllText(Path.Combine(folder.Path, "Data/Sound/a\uCFE4\uB454.wav")), Is.EqualTo("kundun"));
        Assert.That(channel.Requests, Has.No.Member("files/Data/Sound/a.wav"));
        Assert.That(InstalledVersion.Read(folder.Path), Is.Null, "the client's version is not the pack's");
    }

    [Test]
    public void RefusesAPackWithAnythingButSounds()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel("sounds");
        channel.AddFile("Data/Sound/a.wav", "a");
        channel.AddFile("Main.exe", "other");

        var exception = Assert.ThrowsAsync<UpdateException>(() => RunAsync(channel, folder.Path));

        Assert.That(exception!.Failure, Is.EqualTo(UpdateFailure.InvalidManifest));
        Assert.That(File.Exists(Path.Combine(folder.Path, "Data/Sound/a.wav")), Is.False);
    }

    [Test]
    public void AServerWithoutAPackIsReported()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel("pc");

        var exception = Assert.ThrowsAsync<UpdateException>(() => RunAsync(channel, folder.Path));

        Assert.That(exception!.Failure, Is.EqualTo(UpdateFailure.ServerUnavailable));
    }

    [Test]
    public void RefusesAPackWithAWrongSignature()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel("sounds") { TamperSignature = true };
        channel.AddFile("Data/Sound/a.wav", "a");

        var exception = Assert.ThrowsAsync<UpdateException>(() => RunAsync(channel, folder.Path));

        Assert.That(exception!.Failure, Is.EqualTo(UpdateFailure.InvalidSignature));
    }
}
