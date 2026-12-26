// <copyright file="ConnectionManager.Http.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.Client.Library;

using System;
using System.IO;
using System.Net;
using System.Net.Http;
using System.Runtime.InteropServices;
using System.Threading;

/// <summary>
/// Plain HTTP downloads for the client, on every platform the library runs on (the phone has no libcurl).
/// </summary>
public unsafe partial class ConnectionManager
{
    /// <summary>
    /// The largest body a download may have; anything larger counts as failed.
    /// </summary>
    private const int MaximumBodyBytes = 1024 * 1024;

    /// <summary>
    /// What a failed download reports as its status: no answer from the server, or an answer that could not be read.
    /// </summary>
    private const int NoResponseStatus = 0;

    /// <summary>
    /// How much of the body is read at a time.
    /// </summary>
    private const int ReadChunkBytes = 16 * 1024;

    /// <summary>
    /// The client every download goes through; it keeps its connections between downloads.
    /// </summary>
    private static readonly HttpClient Http = new(new SocketsHttpHandler { AllowAutoRedirect = true });

    /// <summary>
    /// Downloads <paramref name="urlPtr"/> and returns when the answer has arrived or the time is up. Blocks the
    /// calling thread: call it from a thread of your own, never the game's.
    /// </summary>
    /// <param name="urlPtr">The address, a UTF-16 string.</param>
    /// <param name="ifNoneMatchPtr">The entity tag of the copy the caller holds (sent as <c>If-None-Match</c>), or
    /// null or empty for none.</param>
    /// <param name="timeoutMilliseconds">How long the whole download may take.</param>
    /// <param name="onResponse">Called once before this returns, unless the download failed: the context, the HTTP
    /// status, the body and its length (valid only during the call), and the answer's <c>ETag</c> (UTF-16, empty
    /// for none).</param>
    /// <param name="context">Passed back to <paramref name="onResponse"/>.</param>
    /// <returns>The HTTP status, or 0 when no answer came.</returns>
    [UnmanagedCallersOnly(EntryPoint = "ConnectionManager_HttpGet")]
    public static int HttpGet(
        IntPtr urlPtr,
        IntPtr ifNoneMatchPtr,
        int timeoutMilliseconds,
        delegate* unmanaged<void*, int, byte*, int, char*, void> onResponse,
        void* context)
    {
        var url = NativeInterop.PtrToWideString(urlPtr);
        if (string.IsNullOrEmpty(url) || onResponse == null)
        {
            return NoResponseStatus;
        }

        try
        {
            using var request = new HttpRequestMessage(HttpMethod.Get, url);
            var ifNoneMatch = NativeInterop.PtrToWideString(ifNoneMatchPtr);
            if (!string.IsNullOrEmpty(ifNoneMatch))
            {
                request.Headers.TryAddWithoutValidation("If-None-Match", ifNoneMatch);
            }

            using var cancel = new CancellationTokenSource(timeoutMilliseconds);
            using var response = Http.Send(request, HttpCompletionOption.ResponseHeadersRead, cancel.Token);
            var body = ReadBody(response, cancel.Token);
            var etag = response.Headers.ETag?.ToString() ?? string.Empty;
            fixed (byte* bodyPtr = body)
            {
                fixed (char* etagPtr = etag)
                {
                    onResponse(context, (int)response.StatusCode, bodyPtr, body.Length, etagPtr);
                }
            }

            return (int)response.StatusCode;
        }
        catch (Exception ex) when (ex is HttpRequestException or OperationCanceledException or IOException
                                       or InvalidOperationException or UriFormatException)
        {
            ManagedLog.Write(ManagedLog.Level.Debug, $"HTTP GET {url} failed: {ex.Message}");
            return NoResponseStatus;
        }
    }

    /// <summary>
    /// The body of a 200 answer, at most <see cref="MaximumBodyBytes"/>; empty for any other status.
    /// </summary>
    /// <param name="response">The answer.</param>
    /// <param name="cancel">Ends the read when the download's time is up.</param>
    /// <returns>The body.</returns>
    private static byte[] ReadBody(HttpResponseMessage response, CancellationToken cancel)
    {
        if (response.StatusCode != HttpStatusCode.OK)
        {
            return Array.Empty<byte>();
        }

        if (response.Content.Headers.ContentLength > MaximumBodyBytes)
        {
            throw new InvalidOperationException("the body is too large");
        }

        using var stream = response.Content.ReadAsStream(cancel);
        using var buffer = new MemoryStream();
        var chunk = new byte[ReadChunkBytes];
        int read;
        while ((read = stream.Read(chunk, 0, chunk.Length)) > 0)
        {
            if (buffer.Length + read > MaximumBodyBytes)
            {
                throw new InvalidOperationException("the body is too large");
            }

            buffer.Write(chunk, 0, read);
        }

        return buffer.ToArray();
    }
}
