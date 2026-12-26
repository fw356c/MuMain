using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class LauncherConfigTests
{
    [Test]
    public void ReadsTheLauncherSection()
    {
        var config = LauncherConfig.Load("[Launcher]\nUpdateUrl=http://203.0.113.10:8082/pc\nSiteUrl=https://example.com/\n", null, null);

        Assert.That(config.UpdateUrl, Is.EqualTo(new Uri("http://203.0.113.10:8082/pc/")));
        Assert.That(config.SiteUrl, Is.EqualTo(new Uri("https://example.com/")));
    }

    [Test]
    public void MissingKeysFallBackToTheCompiledAddresses()
    {
        var config = LauncherConfig.Load("[Launcher]\nSiteUrl=\n", "http://host:8082/pc/", "https://site/");

        Assert.That(config.UpdateUrl, Is.EqualTo(new Uri("http://host:8082/pc/")));
        Assert.That(config.SiteUrl, Is.EqualTo(new Uri("https://site/")));
    }

    [TestCase(null)]
    [TestCase("")]
    [TestCase("ftp://host/pc/")]
    [TestCase("file:///C:/pc/")]
    [TestCase("not a url")]
    public void RejectsWhatIsNotAnHttpAddress(string? text)
    {
        Assert.That(LauncherConfig.ParseUrl(text, asFolder: true), Is.Null);
    }

    [Test]
    public void FileUrlsEncodeEachSegment()
    {
        var url = UpdateDownloader.FileUrl(new Uri("http://host:8082/pc/"), "Data/Interface/Botão #1.ozj");

        Assert.That(url.AbsoluteUri, Is.EqualTo("http://host:8082/pc/files/Data/Interface/Bot%C3%A3o%20%231.ozj"));
    }

    [TestCase("config.ini", true)]
    [TestCase("CONFIG.INI", true)]
    [TestCase("MuError.log", true)]
    [TestCase("Screenshots/Screen(01).jpg", true)]
    [TestCase(".mu-update/hashes.json", true)]
    [TestCase("Data/config.ini.template", false)]
    [TestCase("config.ini.template", false)]
    [TestCase("Main.exe", false)]
    public void ProtectsPlayerFiles(string path, bool expected)
    {
        Assert.That(ProtectedFiles.IsProtected(path), Is.EqualTo(expected));
    }
}
