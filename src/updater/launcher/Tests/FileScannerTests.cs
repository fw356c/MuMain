using System.Security.Cryptography;
using System.Text;
using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class FileScannerTests
{
    private static ManifestEntry Entry(string path, string content) =>
        new(path, Encoding.UTF8.GetByteCount(content), Convert.ToHexStringLower(SHA256.HashData(Encoding.UTF8.GetBytes(content))));

    [Test]
    public void DecidesFromTheSizeFirst()
    {
        var entry = new ManifestEntry("a", 10, new string('0', 64));

        Assert.That(FileScanner.Decide(false, 0, entry), Is.EqualTo(ScanDecision.Missing));
        Assert.That(FileScanner.Decide(true, 9, entry), Is.EqualTo(ScanDecision.SizeDiffers));
        Assert.That(FileScanner.Decide(true, 10, entry), Is.EqualTo(ScanDecision.CompareHash));
    }

    [Test]
    public void FindsMissingAndChangedFiles()
    {
        using var folder = new TempFolder();
        folder.Write("same.txt", "hello");
        folder.Write("Data/longer.txt", "hello world");
        folder.Write("Data/same-size.txt", "HELLO");
        var entries = new[]
        {
            Entry("same.txt", "hello"),
            Entry("Data/longer.txt", "hello"),
            Entry("Data/same-size.txt", "hello"),
            Entry("Data/missing.txt", "hello"),
        };
        var scanner = new FileScanner(folder.Path, HashCache.Load(Path.Combine(folder.Path, "cache.json")));

        var outdated = scanner.FindOutdated(entries, null, CancellationToken.None).Select(entry => entry.Path);

        Assert.That(outdated, Is.EqualTo(new[] { "Data/longer.txt", "Data/same-size.txt", "Data/missing.txt" }));
    }

    [Test]
    public void ACachedHashIsUsedUntilTheFileChanges()
    {
        using var folder = new TempFolder();
        var file = folder.Write("a.txt", "hello");
        var cachePath = Path.Combine(folder.Path, "cache.json");
        var entry = Entry("a.txt", "hello");
        var first = HashCache.Load(cachePath);
        Assert.That(new FileScanner(folder.Path, first).FindOutdated([entry], null, CancellationToken.None), Is.Empty);
        first.Save();

        // Same size and time: the cached hash answers, so a content change the cache can't see goes unnoticed...
        var time = File.GetLastWriteTimeUtc(file);
        File.WriteAllText(file, "HELLO");
        File.SetLastWriteTimeUtc(file, time);
        Assert.That(new FileScanner(folder.Path, HashCache.Load(cachePath)).FindOutdated([entry], null, CancellationToken.None), Is.Empty);

        // ...and a new time makes it hash the file again.
        File.SetLastWriteTimeUtc(file, time.AddMinutes(1));
        Assert.That(new FileScanner(folder.Path, HashCache.Load(cachePath)).FindOutdated([entry], null, CancellationToken.None), Has.Count.EqualTo(1));
    }

    [Test]
    public void ABrokenCacheIsEmpty()
    {
        using var folder = new TempFolder();
        var cachePath = folder.Write("cache.json", "{not json");

        Assert.That(HashCache.Load(cachePath).TryGet("a", 1, 1, out _), Is.False);
    }
}
