using System.Text;
using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class GameSettingsStoreTests
{
    private const string Template = "[LOGIN]\nRememberMe=0\nLanguage=Eng\nEncryptedPassword=\n[Window]\nWidth=1024\nHeight=768\nMode=Windowed\n[Audio]\nSoundVolume=5\n[Render]\nVSync=1\n";

    private static GameSetting Setting(string key) => GameSettingsCatalog.All.Single(setting => setting.Key == key);

    [TestCase("Mode", "borderless", "Borderless")]
    [TestCase("Mode", "Wide", "Windowed")]
    [TestCase("VSync", "7", "1")]
    [TestCase("VSync", "0", "0")]
    [TestCase("VSync", "yes", "1")]
    [TestCase("SoundVolume", "42", "10")]
    [TestCase("SoundVolume", "-3", "0")]
    [TestCase("RenderScale", "10", "50")]
    [TestCase("Locale", "ZH-cn", "zh-CN")]
    [TestCase("FpsCap", "-1", "-1")]
    [TestCase("FpsCap", "75", "-1")]
    public void NormalizesAsTheClientReads(string key, string value, string expected)
    {
        Assert.That(GameSettingsStore.Normalize(Setting(key), value), Is.EqualTo(expected));
    }

    [Test]
    public void EveryDefaultIsValid()
    {
        foreach (var setting in GameSettingsCatalog.All)
        {
            Assert.That(GameSettingsStore.Normalize(setting, setting.Default), Is.EqualTo(setting.Default), setting.Key);
        }
    }

    [Test]
    public void TheCatalogNeverTouchesLoginOrServerKeys()
    {
        var forbidden = new[] { "RememberMe", "SavePassword", "EncryptedUsername", "EncryptedPassword", "ServerIP", "ServerPort", "Relay" };

        Assert.That(GameSettingsCatalog.All.Select(setting => setting.Key), Has.None.AnyOf(forbidden));
    }

    [Test]
    public void AMissingConfigStartsFromTheDefaultsAndSavesOnlyChanges()
    {
        using var folder = new TempFolder();
        var path = Path.Combine(folder.Path, "user", "config.ini");
        var store = GameSettingsStore.Open(path, Path.Combine(folder.Path, "config.ini"), Template);

        store.Set(Setting("VSync"), "0");
        store.SetResolution(1920, 1080);
        store.Save();

        var expected = Template.Replace("VSync=1", "VSync=0").Replace("Width=1024", "Width=1920").Replace("Height=768", "Height=1080");
        Assert.That(File.ReadAllText(path), Is.EqualTo(expected));
    }

    [Test]
    public void AConfigNextToTheGameIsCopied()
    {
        using var folder = new TempFolder();
        var legacy = folder.Write("config.ini", "[Window]\nWidth=1280\nHeight=720\n");

        var store = GameSettingsStore.Open(Path.Combine(folder.Path, "user", "config.ini"), legacy, Template);

        Assert.That(store.GetResolution(), Is.EqualTo((1280, 720)));
    }

    [Test]
    public void KeepsUnknownKeysCommentsAndTheEncoding()
    {
        using var folder = new TempFolder();
        var original = "; mine\r\n[LOGIN]\r\nEncryptedPassword=AbC==\r\n[Render]\r\nBloom=1\r\nMyKey=ção\r\n";
        var path = Path.Combine(folder.Path, "config.ini");
        File.WriteAllBytes(path, Encoding.Latin1.GetBytes(original));

        var store = GameSettingsStore.Open(path, null, null);
        store.Set(Setting("Bloom"), "0");
        store.Save();

        Assert.That(File.ReadAllBytes(path), Is.EqualTo(Encoding.Latin1.GetBytes(original.Replace("Bloom=1", "Bloom=0"))));
    }

    [Test]
    public void KeepsAUtf16File()
    {
        using var folder = new TempFolder();
        var path = Path.Combine(folder.Path, "config.ini");
        File.WriteAllText(path, "[Audio]\r\nMusicVolume=3\r\n", new UnicodeEncoding(false, true));

        var store = GameSettingsStore.Open(path, null, null);
        Assert.That(store.Get(Setting("MusicVolume")), Is.EqualTo("3"));
        store.Set(Setting("MusicVolume"), "8");
        store.Save();

        var bytes = File.ReadAllBytes(path);
        Assert.That(bytes[..2], Is.EqualTo(new byte[] { 0xFF, 0xFE }));
        Assert.That(Encoding.Unicode.GetString(bytes, 2, bytes.Length - 2), Is.EqualTo("[Audio]\r\nMusicVolume=8\r\n"));
    }

    [Test]
    public void OnlyTheKeysThatTurnSomethingOffAreInverted()
    {
        var inverted = GameSettingsCatalog.All.Where(setting => setting.Inverted).Select(setting => setting.Key);

        Assert.That(inverted, Is.EquivalentTo(GameSettingsCatalog.All.Select(setting => setting.Key).Where(key => key.StartsWith("Disable"))));
    }

    [Test]
    public void DefaultsComeFromTheTemplateThenTheCatalog()
    {
        using var folder = new TempFolder();
        var path = folder.Write("config.ini", "[Window]\nWidth=1920\nHeight=1080\nMode=Fullscreen\n[Render]\nVSync=0\nBloom=0\n[LOGIN]\nEncryptedPassword=keep\n");
        var store = GameSettingsStore.Open(path, null, null);

        store.CopyFrom(GameSettingsStore.FromText(Template));

        Assert.That(store.GetResolution(), Is.EqualTo((1024, 768)));
        Assert.That(store.Get(Setting("Mode")), Is.EqualTo("Windowed"));
        Assert.That(store.Get(Setting("VSync")), Is.EqualTo("1"));
        Assert.That(store.Get(Setting("Bloom")), Is.EqualTo("1"));
        store.Save();
        Assert.That(File.ReadAllText(path), Does.Contain("EncryptedPassword=keep"));
    }

    [Test]
    public void ResolutionsAreTheDisplayModesAndTheCurrentOne()
    {
        var list = ResolutionList.Build([(1920, 1080), (640, 480), (1280, 720), (1920, 1080)], (1366, 768));

        Assert.That(list, Is.EqualTo(new[] { (1280, 720), (1366, 768), (1920, 1080) }));
    }
}
