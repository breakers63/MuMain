using System.Buffers.Binary;
using System.Reflection.PortableExecutable;
using System.Security.Cryptography;

// Run with .NET 10 on the Windows release workstation.
if (!OperatingSystem.IsWindows()) throw new PlatformNotSupportedException();
const string releaseKey = "ParisProject.ClientIntegrity.Release.v1";
if (args.Length == 1 && args[0] == "public-key")
{
    if (!CngKey.Exists(releaseKey))
    {
        using var created = CngKey.Create(CngAlgorithm.ECDsaP256, releaseKey, new CngKeyCreationParameters { ExportPolicy = CngExportPolicies.None });
    }
    using var key = CngKey.Open(releaseKey);
    Console.WriteLine(Convert.ToHexString(key.Export(CngKeyBlobFormat.EccPublicBlob).AsSpan(8)));
    return;
}

if (args.Length != 3 || (args[0] != "sign" && args[0] != "test-sign" && args[0] != "test-code-mismatch") || args[1] is not ("OpenGL" or "Vulkan"))
    throw new ArgumentException("Use public-key, or sign OpenGL|Vulkan <staged release folder>.");

var folder = Path.GetFullPath(args[2]);
var renderer = args[1] == "OpenGL" ? (byte)1 : (byte)2;
var main = File.ReadAllBytes(Path.Combine(folder, "Main.exe"));
using var image = new PEReader(new MemoryStream(main));
var header = image.PEHeaders;
var pe = header.PEHeader ?? throw new InvalidDataException("Missing PE header.");
var code = header.SectionHeaders.Single(s => s.Name == ".text");
if (!code.SectionCharacteristics.HasFlag(SectionCharacteristics.MemExecute)
    || code.SectionCharacteristics.HasFlag(SectionCharacteristics.MemWrite)) throw new InvalidDataException("Expected read-only executable code.");
int length = Math.Min(code.VirtualSize, code.SizeOfRawData);
if (length <= 0 || length > 128 * 1024 * 1024) throw new InvalidDataException("Unexpected code size.");
var stable = main.AsSpan(code.PointerToRawData, length).ToArray();
var skips = new SortedDictionary<int, int>();
var reloc = pe.BaseRelocationTableDirectory;
if (reloc.Size > 0)
{
    var data = image.GetSectionData(reloc.RelativeVirtualAddress).GetContent(0, reloc.Size).AsSpan();
    for (int p = 0; p < data.Length;)
    {
        int page = BinaryPrimitives.ReadInt32LittleEndian(data[p..]);
        int size = BinaryPrimitives.ReadInt32LittleEndian(data[(p+4)..]);
        if (size < 8 || (size & 1) != 0 || size > data.Length - p) throw new InvalidDataException("Invalid relocation block.");
        for (int i = p + 8; i < p + size; i += 2)
        {
            int entry = BinaryPrimitives.ReadUInt16LittleEndian(data[i..]);
            int rva = checked(page + (entry & 4095));
            int type = entry >> 12;
            if (type == 0 || rva < code.VirtualAddress || rva >= code.VirtualAddress + length) continue;
            int width = type switch { 3 => 4, 10 => 8, _ => throw new InvalidDataException("Unsupported code relocation.") };
            int offset = rva - code.VirtualAddress;
            skips.Add(offset, width);
            if (width > length - offset) throw new InvalidDataException("Partial code relocation.");
        }
        p += size;
    }
}

using var payload = new MemoryStream();
using var writer = new BinaryWriter(payload);
writer.Write("PCI1"u8.ToArray());
writer.Write(renderer);
writer.Write(SHA256.HashData(main));
foreach (var name in new[] { "Jugar.exe", "MUnique.Client.Library.dll" })
{
    using var file = File.OpenRead(Path.Combine(folder, name));
    writer.Write(SHA256.HashData(file));
}
var codeHash = SHA256.HashData(stable);
if (args[0] == "test-code-mismatch") codeHash[0] ^= 1;
writer.Write(codeHash);
writer.Write(code.VirtualAddress);
writer.Write(length);
writer.Write(pe.ImageBase);
writer.Write(skips.Count);
foreach (var (offset, width) in skips) writer.Write(checked((uint)offset * 2 + (width == 8 ? 1u : 0u)));
writer.Flush();

bool test = args[0] != "sign";
using var signer = test ? new ECDsaCng(256) : new ECDsaCng(CngKey.Open(releaseKey));
if (!test && Convert.ToHexString(signer.Key.Export(CngKeyBlobFormat.EccPublicBlob).AsSpan(8)) != "0CDB7D2E730F2A82AE49F3007AA8C546B07E12AC63E99878E2DC162E044FD4DFBC11546777D6A57DB6B52384553021BDC3A16FCEB0F7BE2867AA2CD47FB323A0") throw new InvalidOperationException("Release signing key does not match these clients.");
if (test) File.WriteAllBytes(Path.Combine(folder, "fixture.pub"), signer.Key.Export(CngKeyBlobFormat.EccPublicBlob)[8..]);
byte[] signature = signer.SignData(payload.ToArray(), HashAlgorithmName.SHA256, DSASignatureFormat.IeeeP1363FixedFieldConcatenation);
writer.Write(signature);
var output = Path.Combine(folder, "ParisIntegrity.bin");
var temp = output + "." + Guid.NewGuid().ToString("N") + ".tmp";
try { File.WriteAllBytes(temp, payload.ToArray()); File.Move(temp, output, true); }
finally { File.Delete(temp); }
Console.WriteLine($"Signed {args[1]}: {length} bytes of code, {skips.Count} loader relocations.");
