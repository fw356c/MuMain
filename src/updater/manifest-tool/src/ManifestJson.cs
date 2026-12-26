using System.Text.Encodings.Web;
using System.Text.Json;

namespace MuManifestTool;

/// <summary>Writes a manifest as the clients read it: UTF-8 without BOM, readable paths.</summary>
public static class ManifestJson
{
    private static readonly JsonWriterOptions Options = new()
    {
        Indented = true,
        // The manifests are never embedded in HTML; this keeps paths like "a+b" readable.
        Encoder = JavaScriptEncoder.UnsafeRelaxedJsonEscaping,
    };

    public static void Write(string path, Action<Utf8JsonWriter> writeBody)
    {
        using (var stream = File.Create(path))
        using (var writer = new Utf8JsonWriter(stream, Options))
        {
            writer.WriteStartObject();
            writeBody(writer);
            writer.WriteEndObject();
        }
    }

    public static void WriteFileEntry(Utf8JsonWriter writer, string relativePath, string fullPath)
    {
        writer.WriteString("path", relativePath);
        writer.WriteNumber("size", new FileInfo(fullPath).Length);
        writer.WriteString("sha256", FileHasher.Sha256Hex(fullPath));
    }
}
