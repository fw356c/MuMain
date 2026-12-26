using System.Text;
using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class UpdateSessionTests
{
    private static async Task<UpdateResult> RunAsync(FakeChannel channel, string root, string exePath, bool afterSelfUpdate = false)
    {
        using var http = new HttpClient(channel, disposeHandler: false);
        using var verifier = UpdateSignatureVerifier.FromPem(channel.PublicKeyPem)!;
        var session = new UpdateSession(http, FakeChannel.Url, verifier, root, exePath, new UpdateProgress());
        return await session.RunAsync(afterSelfUpdate, CancellationToken.None);
    }

    [Test]
    public async Task DownloadsWhatIsMissingOrChangedAndLeavesPlayerFiles()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel();
        channel.AddFile("Main.exe", "new main");
        channel.AddFile("Data/Local/Por/Text.bmd", "texto");
        channel.AddFile("Data/same.bmd", "same");
        channel.AddFile("config.ini", "from the server");
        folder.Write("Main.exe", "old main");
        folder.Write("Data/same.bmd", "same");
        folder.Write("config.ini", "mine");
        folder.Write("Screenshots/a.jpg", "photo");
        var exe = folder.Write("MuLauncher.exe", "launcher");

        var result = await RunAsync(channel, folder.Path, exe);

        Assert.That(result.LauncherReplaced, Is.False);
        Assert.That(result.SkippedFiles, Is.EqualTo(new[] { "config.ini" }));
        Assert.That(File.ReadAllText(Path.Combine(folder.Path, "Main.exe")), Is.EqualTo("new main"));
        Assert.That(File.ReadAllText(Path.Combine(folder.Path, "Data/Local/Por/Text.bmd")), Is.EqualTo("texto"));
        Assert.That(File.ReadAllText(Path.Combine(folder.Path, "config.ini")), Is.EqualTo("mine"));
        Assert.That(File.ReadAllText(Path.Combine(folder.Path, "Screenshots/a.jpg")), Is.EqualTo("photo"));
        Assert.That(channel.Requests, Has.No.Member("files/Data/same.bmd"));
        Assert.That(channel.Requests, Has.No.Member("files/config.ini"));
        Assert.That(InstalledVersion.Read(folder.Path), Is.EqualTo("0.1.99"));
    }

    [Test]
    public async Task ASecondRunDownloadsNothing()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel();
        channel.AddFile("Main.exe", "main");
        var exe = folder.Write("MuLauncher.exe", "launcher");
        await RunAsync(channel, folder.Path, exe);
        channel.Requests.Clear();

        await RunAsync(channel, folder.Path, exe);

        Assert.That(channel.Requests, Is.EqualTo(new[] { UpdateChannel.ManifestFile, UpdateChannel.SignatureFile }));
    }

    [Test]
    public async Task RetriesACorruptDownload()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel();
        channel.AddFile("Main.exe", "main");
        channel.CorruptNext["Main.exe"] = UpdateDownloader.MaxAttempts - 1;
        var exe = folder.Write("MuLauncher.exe", "launcher");

        await RunAsync(channel, folder.Path, exe);

        Assert.That(File.ReadAllText(Path.Combine(folder.Path, "Main.exe")), Is.EqualTo("main"));
    }

    [Test]
    public void GivesUpAfterTheLastAttemptAndKeepsTheOldFile()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel();
        channel.AddFile("Main.exe", "main");
        channel.CorruptNext["Main.exe"] = UpdateDownloader.MaxAttempts;
        folder.Write("Main.exe", "old");
        var exe = folder.Write("MuLauncher.exe", "launcher");

        var exception = Assert.ThrowsAsync<UpdateException>(() => RunAsync(channel, folder.Path, exe));

        Assert.That(exception!.Failure, Is.EqualTo(UpdateFailure.HashMismatch));
        Assert.That(File.ReadAllText(Path.Combine(folder.Path, "Main.exe")), Is.EqualTo("old"));
        Assert.That(InstalledVersion.Read(folder.Path), Is.Null);
    }

    [Test]
    public void RefusesAManifestWithAWrongSignature()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel();
        channel.AddFile("Main.exe", "main");
        channel.TamperSignature = true;
        var exe = folder.Write("MuLauncher.exe", "launcher");

        var exception = Assert.ThrowsAsync<UpdateException>(() => RunAsync(channel, folder.Path, exe));

        Assert.That(exception!.Failure, Is.EqualTo(UpdateFailure.InvalidSignature));
        Assert.That(File.Exists(Path.Combine(folder.Path, "Main.exe")), Is.False);
    }

    [Test]
    public void AnUnreachableServerIsReported()
    {
        using var folder = new TempFolder();
        using var http = new HttpClient(new FailingHandler());
        using var channel = new FakeChannel();
        using var verifier = UpdateSignatureVerifier.FromPem(channel.PublicKeyPem)!;
        var session = new UpdateSession(http, FakeChannel.Url, verifier, folder.Path, Path.Combine(folder.Path, "MuLauncher.exe"), new UpdateProgress());

        var exception = Assert.ThrowsAsync<UpdateException>(() => session.RunAsync(false, CancellationToken.None));

        Assert.That(exception!.Failure, Is.EqualTo(UpdateFailure.ServerUnavailable));
    }

    [Test]
    public async Task ReplacesTheLauncherFirst()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel();
        channel.AddFile("MuLauncher.exe", "launcher v2");
        channel.AddFile("Main.exe", "main");
        channel.LauncherPath = "MuLauncher.exe";
        var exe = folder.Write("MuLauncher.exe", "launcher v1");

        var result = await RunAsync(channel, folder.Path, exe);

        Assert.That(result.LauncherReplaced, Is.True);
        Assert.That(File.ReadAllText(exe), Is.EqualTo("launcher v2"));
        Assert.That(File.ReadAllText(SelfUpdate.OldPath(exe)), Is.EqualTo("launcher v1"));
        Assert.That(File.Exists(Path.Combine(folder.Path, "Main.exe")), Is.False, "the new launcher updates the client");

        Assert.That(SelfUpdate.TryCleanUp(exe), Is.True);
        Assert.That(File.Exists(SelfUpdate.OldPath(exe)), Is.False);
        var second = await RunAsync(channel, folder.Path, exe, afterSelfUpdate: true);
        Assert.That(second.LauncherReplaced, Is.False);
        Assert.That(File.ReadAllText(Path.Combine(folder.Path, "Main.exe")), Is.EqualTo("main"));
    }

    [Test]
    public void ALauncherThatStillDiffersAfterRestartingStops()
    {
        using var folder = new TempFolder();
        using var channel = new FakeChannel();
        channel.AddFile("MuLauncher.exe", "launcher v2");
        channel.LauncherPath = "MuLauncher.exe";
        var exe = folder.Write("MuLauncher.exe", "launcher v1");

        var exception = Assert.ThrowsAsync<UpdateException>(() => RunAsync(channel, folder.Path, exe, afterSelfUpdate: true));

        Assert.That(exception!.Failure, Is.EqualTo(UpdateFailure.LauncherMismatch));
    }

    [Test]
    public void SelfUpdatePathsSitNextToTheLauncher()
    {
        var exe = Path.Combine("games", "mu", "MuLauncher.exe");

        Assert.That(SelfUpdate.NewPath(exe), Is.EqualTo(Path.Combine("games", "mu", "MuLauncher.new.exe")));
        Assert.That(SelfUpdate.OldPath(exe), Is.EqualTo(Path.Combine("games", "mu", "MuLauncher.old.exe")));
    }

    private sealed class FailingHandler : HttpMessageHandler
    {
        protected override Task<HttpResponseMessage> SendAsync(HttpRequestMessage request, CancellationToken cancellationToken) =>
            throw new HttpRequestException("connection refused");
    }
}
