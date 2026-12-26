namespace MuLauncher.Core;

/// <summary>
/// The state of a running update, written by the download workers and read by the window's timer; every member is
/// safe from any thread.
/// </summary>
public sealed class UpdateProgress
{
    private long _totalBytes;
    private long _doneBytes;
    private int _totalFiles;
    private int _doneFiles;
    private string _currentFile = string.Empty;

    public long TotalBytes => Interlocked.Read(ref _totalBytes);

    public long DoneBytes => Interlocked.Read(ref _doneBytes);

    public int TotalFiles => Volatile.Read(ref _totalFiles);

    public int DoneFiles => Volatile.Read(ref _doneFiles);

    public string CurrentFile => Volatile.Read(ref _currentFile);

    public void Start(int files, long bytes)
    {
        Interlocked.Exchange(ref _totalBytes, bytes);
        Interlocked.Exchange(ref _doneBytes, 0);
        Volatile.Write(ref _totalFiles, files);
        Volatile.Write(ref _doneFiles, 0);
    }

    public void SetCurrentFile(string path) => Volatile.Write(ref _currentFile, path);

    /// <summary>Bytes received; a failed attempt gives its bytes back with a negative count.</summary>
    public void AddBytes(long count) => Interlocked.Add(ref _doneBytes, count);

    public void FileDone() => Interlocked.Increment(ref _doneFiles);
}
