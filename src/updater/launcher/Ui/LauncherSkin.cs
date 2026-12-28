using System.Runtime.InteropServices;

namespace MuLauncher.Ui;

/// <summary>
/// The site's pictures, from the launcher-skin folder of the client (<see cref="Core.OptionalPack.LauncherSkin"/> brings
/// them). They are licensed to the server's owner, so they
/// are not in the repository; a missing or broken picture is null and the launcher draws its own look instead.
/// </summary>
internal sealed class LauncherSkin : IDisposable
{
    public const string FolderName = "launcher-skin";
    private const string HeaderFile = "header.jpg";

    private readonly string _folder;

    private LauncherSkin(string folder)
    {
        _folder = folder;
        Header = LoadPicture(HeaderFile);
    }

    /// <summary>The art with the ornamented bar under it, 1370 x 528.</summary>
    public Image? Header { get; }

    public static LauncherSkin Load(string clientRoot) => new(Path.Combine(clientRoot, FolderName));

    public Image? LoadPicture(string fileName)
    {
        try
        {
            // A copy: Image.FromFile would keep the file locked, and the launcher could not update it.
            using var stream = new MemoryStream(File.ReadAllBytes(Path.Combine(_folder, fileName)));
            using var picture = Image.FromStream(stream);
            return new Bitmap(picture);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException or ArgumentException or ExternalException or OutOfMemoryException)
        {
            return null;
        }
    }

    public void Dispose() => Header?.Dispose();
}
