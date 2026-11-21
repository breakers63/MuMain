using System.IO;
using System.Net;
using System.Net.Http;
using System.Net.Http.Headers;

namespace ParisLauncher.Core;

public sealed class BundleDownload(HttpClient http, string root)
{
    private const int MaximumAttempts = 3;
    private const int BufferBytes = 131072;

    public async Task<string> Fetch(Uri manifest, UpdateBundle bundle, Action<long> progress, CancellationToken cancellation)
    {
        string directory = Path.Combine(root, ".launcher-downloads");
        UpdatePaths.RejectLinks(root, directory);
        Directory.CreateDirectory(directory);
        string path = Path.Combine(directory, bundle.Sha256.ToLowerInvariant() + ".zip");
        UpdatePaths.RejectLinks(root, path);
        var file = new UpdateFile { Size = bundle.Size, Sha256 = bundle.Sha256 };
        if (await UpdateService.Matches(path, file, cancellation)) { progress(bundle.Size); return path; }
        if (File.Exists(path) && new FileInfo(path).Length >= bundle.Size) File.Delete(path);
        Uri uri = UpdatePaths.WithVersion(UpdatePaths.DownloadUri(manifest, bundle.Url), bundle.Sha256);
        for (int attempt = 0; attempt < MaximumAttempts; attempt++)
        {
            try
            {
                await Append(uri, path, bundle.Size, progress, cancellation);
                if (!await UpdateService.Matches(path, file, cancellation))
                {
                    File.Delete(path);
                    throw new InvalidDataException("El ZIP no pasó la verificación SHA-256.");
                }
                return path;
            }
            catch (Exception error) when (attempt + 1 < MaximumAttempts && error is HttpRequestException or IOException && !cancellation.IsCancellationRequested)
            { await Task.Delay(TimeSpan.FromSeconds(attempt + 1), cancellation); }
        }
        throw new IOException("No se pudo descargar el ZIP.");
    }

    private async Task Append(Uri uri, string path, long size, Action<long> progress, CancellationToken cancellation)
    {
        long offset = File.Exists(path) ? new FileInfo(path).Length : 0;
        using var request = new HttpRequestMessage(HttpMethod.Get, uri) { Version = http.DefaultRequestVersion, VersionPolicy = http.DefaultVersionPolicy };
        if (offset > 0) request.Headers.Range = new RangeHeaderValue(offset, null);
        using var response = await http.SendAsync(request, HttpCompletionOption.ResponseHeadersRead, cancellation);
        response.EnsureSuccessStatusCode();
        if (response.StatusCode == HttpStatusCode.PartialContent)
        {
            var range = response.Content.Headers.ContentRange;
            if (range?.From != offset || range.Length != size) throw new InvalidDataException("Rango del ZIP incorrecto.");
        }
        else offset = 0;
        if (response.Content.Headers.ContentLength is long length && length != size - offset) throw new InvalidDataException("Tamaño del ZIP incorrecto.");
        await using var output = new FileStream(path, offset > 0 ? FileMode.Append : FileMode.Create, FileAccess.Write, FileShare.None, BufferBytes, true);
        await using var input = await response.Content.ReadAsStreamAsync(cancellation);
        byte[] buffer = new byte[BufferBytes];
        int count;
        long received = offset, lastReport = 0;
        progress(received);
        while ((count = await input.ReadAsync(buffer, cancellation)) > 0)
        {
            received += count;
            if (received > size) throw new InvalidDataException("El ZIP supera el tamaño declarado.");
            await output.WriteAsync(buffer.AsMemory(0, count), cancellation);
            if (Environment.TickCount64 - lastReport < 150) continue;
            progress(received); lastReport = Environment.TickCount64;
        }
        if (received != size) throw new IOException("Descarga ZIP incompleta; se reanudará.");
        progress(received);
    }
}
