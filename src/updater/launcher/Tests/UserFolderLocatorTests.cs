using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class UserFolderLocatorTests
{
    // Hashes computed independently (FNV-1a 64 over the UTF-8 path, low 32 bits), as Core/Platform/UserFolder.cpp does.
    [TestCase(@"C:\mu\MuMainS2", "MuMainS2-4c4cd8a8")]
    [TestCase(@"C:\Jogos\MU Online\", "MU Online-1b81656b")]
    [TestCase(@"C:\", "MuMain-b5a742b8")]
    [TestCase(@"D:\Mú Ação", "M__ A____o-55473b3b")]
    public void NamesAnInstallAsTheClientDoes(string folder, string expected)
    {
        Assert.That(UserFolderLocator.InstallFolderName(folder), Is.EqualTo(expected));
    }

    [Test]
    public void CutsLongFolderNames()
    {
        var name = UserFolderLocator.InstallFolderName(@"C:\" + new string('a', 40));

        Assert.That(name, Does.StartWith(new string('a', 32) + "-"));
        Assert.That(name, Has.Length.EqualTo(32 + 9));
    }

    [TestCase("[Client]\nName=My Server\n", "My Server")]
    [TestCase("[client]\r\n name = S2-Brasil_1.0 \r\n", "S2-Brasil_1.0")]
    [TestCase("[Client]\nName=\n", null)]
    [TestCase("[Client]\nName=../evil\n", null)]
    [TestCase("[Client]\nName=.hidden\n", null)]
    [TestCase("[Other]\nName=Nope\n", null)]
    [TestCase(null, null)]
    public void ReadsTheDistributorsName(string? template, string? expected)
    {
        Assert.That(UserFolderLocator.ClientNameFromDefaults(template), Is.EqualTo(expected));
    }

    [Test]
    public void TheVariableWinsThenTheTemplateThenTheInstall()
    {
        var appData = Path.Combine("home", "AppData", "Roaming");

        Assert.That(UserFolderLocator.Resolve(@"C:\mu\MuMainS2", "/tmp/mine", appData, null), Is.EqualTo("/tmp/mine"));
        Assert.That(UserFolderLocator.Resolve(@"C:\mu\MuMainS2", null, appData, "[Client]\nName=S2\n"), Is.EqualTo(Path.Combine(appData, "MuMain", "S2")));
        Assert.That(UserFolderLocator.Resolve(@"C:\mu\MuMainS2", "", appData, "[Client]\nName=\n"), Is.EqualTo(Path.Combine(appData, "MuMain", "MuMainS2-4c4cd8a8")));
    }
}
