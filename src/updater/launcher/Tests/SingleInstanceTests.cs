using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class SingleInstanceTests
{
    private static readonly TimeSpan LongWait = TimeSpan.FromSeconds(20);

    // A mutex belongs to a thread: another launcher is another thread here.
    private static bool AnotherLauncherGetsIt(string root, TimeSpan wait)
    {
        var got = false;
        var thread = new Thread(() =>
        {
            using var instance = SingleInstance.TryAcquire(root, wait);
            got = instance is not null;
        });
        thread.Start();
        thread.Join();
        return got;
    }

    [Test]
    public void OnlyOneLauncherPerFolder()
    {
        using var folder = new TempFolder();
        using var other = new TempFolder();

        using (var first = SingleInstance.TryAcquire(folder.Path, TimeSpan.Zero))
        {
            Assert.That(first, Is.Not.Null);
            Assert.That(AnotherLauncherGetsIt(folder.Path, TimeSpan.Zero), Is.False);
            Assert.That(AnotherLauncherGetsIt(folder.Path + Path.DirectorySeparatorChar, TimeSpan.Zero), Is.False);
            Assert.That(AnotherLauncherGetsIt(other.Path, TimeSpan.Zero), Is.True);
        }

        Assert.That(AnotherLauncherGetsIt(folder.Path, TimeSpan.Zero), Is.True);
    }

    [Test]
    public void TheNewLauncherWaitsForTheOldOneToClose()
    {
        using var folder = new TempFolder();
        var held = new ManualResetEventSlim();
        var close = new ManualResetEventSlim();
        var old = new Thread(() =>
        {
            using var instance = SingleInstance.TryAcquire(folder.Path, TimeSpan.Zero);
            held.Set();
            close.Wait();
        });
        old.Start();
        held.Wait();
        Assert.That(AnotherLauncherGetsIt(folder.Path, TimeSpan.Zero), Is.False);

        using var closing = new Timer(_ => close.Set(), null, 300, Timeout.Infinite);

        Assert.That(AnotherLauncherGetsIt(folder.Path, LongWait), Is.True);
        old.Join();
    }

    [Test]
    public void ALauncherThatDiedDoesNotKeepTheNextOneOut()
    {
        using var folder = new TempFolder();
        var dead = new Thread(() => SingleInstance.TryAcquire(folder.Path, TimeSpan.Zero));
        dead.Start();
        dead.Join();

        Assert.That(AnotherLauncherGetsIt(folder.Path, LongWait), Is.True);
    }
}
