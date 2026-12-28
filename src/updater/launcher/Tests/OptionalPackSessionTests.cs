using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class OptionalPackSessionTests
{
    private static async Task<bool> RunAsync(FakeChannel channel, string root, OptionalPack? pack = null)
    {
        using var http = new HttpClient(channel, disposeHandler: false);
        using var verifier = UpdateSignatureVerifier.FromPem(channel.PublicKeyPem)!;
        return await new OptionalPackSession(http, pack ?? OptionalPack.Sounds, FakeChannel.Url, verifier, root, new UpdateProgress()).RunAsync(CancellationToken.None);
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

    [Test]
    public async Task SaysWhetherThePicturesChanged()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel("launcher-skin");
        channel.AddFile("launcher-skin/header.jpg", "first");

        Assert.That(await RunAsync(channel, folder.Path, OptionalPack.LauncherSkin), Is.True);
        Assert.That(await RunAsync(channel, folder.Path, OptionalPack.LauncherSkin), Is.False);
        channel.AddFile("launcher-skin/header.jpg", "second");
        Assert.That(await RunAsync(channel, folder.Path, OptionalPack.LauncherSkin), Is.True);

        Assert.That(File.ReadAllText(Path.Combine(folder.Path, "launcher-skin/header.jpg")), Is.EqualTo("second"));
    }

    [TestCase("Main.exe")]
    [TestCase("Data/Sound/a.wav")]
    [TestCase("launcher-skin/../Main.exe")]
    public void RefusesPicturesOutsideTheirFolder(string path)
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel("launcher-skin");
        channel.AddFile("launcher-skin/header.jpg", "art");
        channel.AddFile(path, "other");

        var exception = Assert.ThrowsAsync<UpdateException>(() => RunAsync(channel, folder.Path, OptionalPack.LauncherSkin));

        Assert.That(exception!.Failure, Is.EqualTo(UpdateFailure.InvalidManifest));
        Assert.That(Directory.Exists(Path.Combine(folder.Path, "launcher-skin")), Is.False);
    }
}
