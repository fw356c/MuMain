using System.Security.Cryptography;
using System.Text;

namespace MuLauncher.Core;

/// <summary>
/// One launcher per client folder: two would write to the same work folder. Held until disposed, by the thread that
/// got it; a launcher that dies frees it too.
/// </summary>
public sealed class SingleInstance : IDisposable
{
    private readonly Mutex _mutex;

    private SingleInstance(Mutex mutex) => _mutex = mutex;

    /// <summary>Null when another launcher of this folder still runs after `wait`.</summary>
    public static SingleInstance? TryAcquire(string clientRoot, TimeSpan wait)
    {
        Mutex mutex;
        try
        {
            mutex = new Mutex(initiallyOwned: false, NameFor(clientRoot));
        }
        catch (UnauthorizedAccessException)
        {
            // The other one runs as administrator.
            return null;
        }

        try
        {
            if (!mutex.WaitOne(wait))
            {
                mutex.Dispose();
                return null;
            }
        }
        catch (AbandonedMutexException)
        {
            // The other one died: the mutex is this launcher's now.
        }

        return new SingleInstance(mutex);
    }

    public void Dispose()
    {
        _mutex.ReleaseMutex();
        _mutex.Dispose();
    }

    // A hash, because a mutex name can't hold a path's backslashes.
    private static string NameFor(string clientRoot)
    {
        var folder = Path.TrimEndingDirectorySeparator(Path.GetFullPath(clientRoot)).ToUpperInvariant();
        return @"Local\MuLauncher-" + Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(folder)))[..32];
    }
}
