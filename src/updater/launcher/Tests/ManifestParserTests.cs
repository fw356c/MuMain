using System.Text;
using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class ManifestParserTests
{
    private const string Hash = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

    private static UpdateManifest Parse(string json) => ManifestParser.Parse(Encoding.UTF8.GetBytes(json));

    private static string Manifest(string files, string launch = "Main.exe") =>
        $$"""{"version":"0.1.42","launcher":{"path":"MuLauncher.exe","size":10,"sha256":"{{Hash}}"},"files":[{{files}}],"launch":"{{launch}}"}""";

    private static string File(string path, long size = 3, string hash = Hash) => $$"""{"path":"{{path}}","size":{{size}},"sha256":"{{hash}}"}""";

    [Test]
    public void ReadsAValidManifest()
    {
        var manifest = Parse(Manifest(File("Main.exe", 5) + "," + File("Data/Interface/Ok Button.ozj")));

        Assert.That(manifest.Version, Is.EqualTo("0.1.42"));
        Assert.That(manifest.Launch, Is.EqualTo("Main.exe"));
        Assert.That(manifest.Launcher, Is.EqualTo(new ManifestEntry("MuLauncher.exe", 10, Hash)));
        Assert.That(manifest.Files, Has.Count.EqualTo(2));
        Assert.That(manifest.Files[1].Path, Is.EqualTo("Data/Interface/Ok Button.ozj"));
    }

    [Test]
    public void LowercasesTheHash()
    {
        var manifest = Parse(Manifest(File("a.bin", hash: Hash.ToUpperInvariant())));

        Assert.That(manifest.Files[0].Sha256, Is.EqualTo(Hash));
    }

    [Test]
    public void TheLauncherEntryIsOptional()
    {
        var manifest = Parse($$"""{"version":"1","files":[],"launch":"Main.exe"}""");

        Assert.That(manifest.Launcher, Is.Null);
    }

    [TestCase("../outside.dll")]
    [TestCase("Data/../../outside.dll")]
    [TestCase("/etc/passwd")]
    [TestCase("C:/Windows/evil.dll")]
    [TestCase("Data\\\\evil.dll")]
    [TestCase("Data//evil.dll")]
    [TestCase("Data/./evil.dll")]
    public void RejectsPathsOutsideTheClient(string path)
    {
        var exception = Assert.Throws<UpdateException>(() => Parse(Manifest(File(path))));

        Assert.That(exception!.Failure, Is.EqualTo(UpdateFailure.InvalidManifest));
    }

    [Test]
    public void RejectsALaunchOutsideTheClient()
    {
        Assert.Throws<UpdateException>(() => Parse(Manifest(string.Empty, launch: "../cmd.exe")));
    }

    [Test]
    public void RejectsAFileListedTwice()
    {
        Assert.Throws<UpdateException>(() => Parse(Manifest(File("Data/a.bmd") + "," + File("data/A.bmd"))));
    }

    [TestCase("abc")]
    [TestCase("zz23456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef")]
    public void RejectsABadHash(string hash)
    {
        Assert.Throws<UpdateException>(() => Parse(Manifest(File("a.bin", hash: hash))));
    }

    [Test]
    public void RejectsANegativeSize()
    {
        Assert.Throws<UpdateException>(() => Parse(Manifest(File("a.bin", size: -1))));
    }

    [TestCase("")]
    [TestCase("[]")]
    [TestCase("not json")]
    [TestCase("""{"files":[],"launch":"Main.exe"}""")]
    [TestCase("""{"version":"1","launch":"Main.exe"}""")]
    public void RejectsMalformedManifests(string json)
    {
        var exception = Assert.Throws<UpdateException>(() => Parse(json));

        Assert.That(exception!.Failure, Is.EqualTo(UpdateFailure.InvalidManifest));
    }
}
