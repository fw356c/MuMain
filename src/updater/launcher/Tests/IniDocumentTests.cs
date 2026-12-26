using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class IniDocumentTests
{
    private const string Sample = "[Client]\r\n; a comment\r\nName=\r\n[Window]\r\nWidth=1024\r\nHeight = 768\r\n\r\n; before Audio\r\n[Audio]\r\nSoundVolume=5\r\n";

    [Test]
    public void UnchangedTextComesBackTheSame()
    {
        Assert.That(IniDocument.Parse(Sample).ToString(), Is.EqualTo(Sample));
        Assert.That(IniDocument.Parse("a=1").ToString(), Is.EqualTo("a=1"));
        Assert.That(IniDocument.Parse(string.Empty).ToString(), Is.EqualTo(string.Empty));
    }

    [Test]
    public void ReadsIgnoringCaseAndBlanks()
    {
        var ini = IniDocument.Parse(Sample);

        Assert.That(ini.Get("window", "HEIGHT"), Is.EqualTo("768"));
        Assert.That(ini.Get("Client", "Name"), Is.EqualTo(string.Empty));
        Assert.That(ini.Get("Window", "Missing"), Is.Null);
        Assert.That(ini.Get("Missing", "Width"), Is.Null);
    }

    [Test]
    public void ChangesAKeyInItsLine()
    {
        var ini = IniDocument.Parse(Sample);

        ini.Set("WINDOW", "height", "1080");

        Assert.That(ini.ToString(), Is.EqualTo(Sample.Replace("Height = 768", "Height=1080")));
    }

    [Test]
    public void AddsANewKeyAfterTheLastKeyOfItsSection()
    {
        var ini = IniDocument.Parse(Sample);

        ini.Set("Window", "Mode", "Borderless");

        Assert.That(ini.ToString(), Is.EqualTo(Sample.Replace("Height = 768\r\n", "Height = 768\r\nMode=Borderless\r\n")));
    }

    [Test]
    public void AddsAMissingSectionAtTheEnd()
    {
        var ini = IniDocument.Parse("[A]\nx=1\n");

        ini.Set("Render", "VSync", "0");

        Assert.That(ini.ToString(), Is.EqualTo("[A]\nx=1\n[Render]\nVSync=0\n"));
    }

    [Test]
    public void TheFirstSectionAndKeyWin()
    {
        var ini = IniDocument.Parse("[A]\nx=1\nx=2\n[a]\nx=3\n");

        Assert.That(ini.Get("A", "x"), Is.EqualTo("1"));
        ini.Set("a", "X", "9");
        Assert.That(ini.ToString(), Is.EqualTo("[A]\nx=9\nx=2\n[a]\nx=3\n"));
    }

    [Test]
    public void CommentsAreNotKeys()
    {
        var ini = IniDocument.Parse("[A]\n;x=1\n#y=2\n");

        Assert.That(ini.Get("A", "x"), Is.Null);
        Assert.That(ini.Get("A", "y"), Is.Null);
    }

    [Test]
    public void KeysBeforeAnySectionAreInTheEmptySection()
    {
        var ini = IniDocument.Parse("UpdateUrl=http://a/\n[Launcher]\nSiteUrl=http://b/\n");

        Assert.That(ini.Get(string.Empty, "UpdateUrl"), Is.EqualTo("http://a/"));
        Assert.That(ini.Get("Launcher", "UpdateUrl"), Is.Null);
    }
}
