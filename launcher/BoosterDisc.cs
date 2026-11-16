using System.Text;

namespace Tenjinmon.Launcher;

/// <summary>
/// Installs the costumes of the Dead or Alive 3 booster disc the way the disc's own installer does: each costume is
/// two files of the disc's loadfile.afs, copied to the game's title data folder as &lt;name&gt;&lt;number&gt;.xpr and
/// .cat. The game looks for T:\&lt;name&gt;??.* at boot and offers what it finds after a character's own costumes.
/// The list (character, number, the two archive entries and their sizes) is a table in the disc's default.xbe.
/// </summary>
public static class BoosterDisc
{
    // in the booster disc's default.xbe (doa3b.exe)
    private const uint CostumeTable = 0x2DFEF8, CostumeSize = 0x14, CostumeCount = 25;
    private const uint NamePointers = 0x2DFEA8, NameIndex = 0x2DCB20;  // name = pointers[index[character]]
    private const uint CatExtension = 0x21E030, XprExtension = 0x21E034;
    private const int Sector = 2048;

    /// <summary>A file of the disc: a range of a stream.</summary>
    internal sealed record DiscFile(Stream Stream, long Offset, long Length)
    {
        public byte[] Read(long offset, int count)
        {
            var data = new byte[count];
            int available = (int)Math.Max(0, Math.Min(count, Length - offset));
            Stream.Position = Offset + offset;
            Stream.ReadExactly(data, 0, available);  // the rest stays zero, as the end of a disc sector
            return data;
        }
    }

    /// <summary>Copies the costumes into <paramref name="titleData"/> and returns how many there are.</summary>
    /// <param name="source">The disc image (.iso), or a file of the extracted disc (its default.xbe).</param>
    public static int Install(string source, string titleData)
    {
        var streams = new List<Stream>();
        try
        {
            Func<string, DiscFile> open = source.EndsWith(".iso", StringComparison.OrdinalIgnoreCase)
                ? OpenImage(source, streams)
                : name =>
                {
                    string path = Path.Combine(Path.GetDirectoryName(Path.GetFullPath(source))!, name);
                    if (!File.Exists(path)) throw new InvalidDataException($"{name} is not beside {Path.GetFileName(source)}.");
                    var stream = File.OpenRead(path);
                    streams.Add(stream);
                    return new DiscFile(stream, 0, stream.Length);
                };

            var xbe = new Xbe(open("default.xbe"));
            if (xbe.Text(CatExtension) != "cat" || xbe.Text(XprExtension) != "xpr")
                throw new InvalidDataException("This is not the Dead or Alive 3 booster disc.");

            DiscFile afs = open("loadfile.afs");
            byte[] header = afs.Read(0, 8);
            if (Encoding.ASCII.GetString(header, 0, 3) != "AFS") throw new InvalidDataException("loadfile.afs is not an AFS archive.");
            uint entries = BitConverter.ToUInt32(header, 4);

            Directory.CreateDirectory(titleData);
            for (uint i = 0; i < CostumeCount; i++)
            {
                byte[] costume = xbe.Read(CostumeTable + i * CostumeSize, (int)CostumeSize);
                byte character = costume[0], number = costume[2];
                string name = xbe.Text(xbe.U32(NamePointers + 4u * xbe.Read(NameIndex + character, 1)[0]));
                // the texture file, then the model catalogue: archive entry and size in whole sectors
                foreach (var (entryAt, sizeAt, extension) in new[] { (4, 12, "xpr"), (8, 16, "cat") })
                {
                    uint entry = BitConverter.ToUInt32(costume, entryAt);
                    int size = BitConverter.ToInt32(costume, sizeAt);
                    if (entry >= entries || size <= 0 || size % Sector != 0)
                        throw new InvalidDataException("The booster disc's costume list is not as expected.");
                    long offset = BitConverter.ToUInt32(afs.Read(8 + 8L * entry, 4), 0);
                    File.WriteAllBytes(Path.Combine(titleData, $"{name}{number:X2}.{extension}"), afs.Read(offset, size));
                }
            }
            return (int)CostumeCount;
        }
        finally
        {
            foreach (Stream stream in streams) stream.Dispose();
        }
    }

    /// <summary>A file in the root folder of an Xbox disc image, by name.</summary>
    internal static Func<string, DiscFile> OpenImage(string path, List<Stream> streams)
    {
        Dictionary<string, DiscFile> files = ReadImage(path, streams);
        return name => files.TryGetValue(name, out DiscFile? file)
            ? file
            : throw new InvalidDataException($"{name} is not on the disc.");
    }

    /// <summary>The files in the root folder of an Xbox disc image (XDVDFS).</summary>
    internal static Dictionary<string, DiscFile> ReadImage(string path, List<Stream> streams)
    {
        var image = File.OpenRead(path);
        streams.Add(image);
        // the game partition starts the image, or follows the video partition of a full disc dump
        long start = -1;
        foreach (long candidate in new[] { 0L, 0x18300000L, 0xFD90000L, 0x2080000L })
        {
            if (candidate + 0x10000 + 0x20 > image.Length) continue;
            image.Position = candidate + 0x10000;
            var magic = new byte[20];
            image.ReadExactly(magic);
            if (Encoding.ASCII.GetString(magic) == "MICROSOFT*XBOX*MEDIA") { start = candidate; break; }
        }
        if (start < 0) throw new InvalidDataException("This is not an Xbox disc image.");
        var volume = new byte[8];
        image.ReadExactly(volume);
        long root = start + (long)BitConverter.ToUInt32(volume, 0) * Sector;
        uint rootSize = BitConverter.ToUInt32(volume, 4);

        var files = new Dictionary<string, DiscFile>(StringComparer.OrdinalIgnoreCase);
        void Walk(uint at)  // a binary tree of entries, offsets in units of four bytes
        {
            if (at >= rootSize) return;
            image.Position = root + at;
            var entry = new byte[14];
            image.ReadExactly(entry);
            ushort left = BitConverter.ToUInt16(entry, 0), right = BitConverter.ToUInt16(entry, 2);
            if (left == 0xFFFF) return;
            var name = new byte[entry[13]];
            image.ReadExactly(name);
            if ((entry[12] & 0x10) == 0)  // not a folder
                files[Encoding.ASCII.GetString(name)] = new DiscFile(
                    image, start + (long)BitConverter.ToUInt32(entry, 4) * Sector, BitConverter.ToUInt32(entry, 8));
            if (left != 0) Walk(left * 4u);
            if (right != 0) Walk(right * 4u);
        }
        Walk(0);
        return files;
    }

    /// <summary>An Xbox executable, read by virtual address.</summary>
    internal sealed class Xbe
    {
        private readonly DiscFile _file;
        private readonly List<(uint Address, uint Size, uint Raw, uint RawSize)> _sections = new();
        private readonly uint _certificate;  // file offset: the headers are loaded at the image base

        public Xbe(DiscFile file)
        {
            _file = file;
            byte[] header = file.Read(0, 0x180);
            if (Encoding.ASCII.GetString(header, 0, 4) != "XBEH") throw new InvalidDataException("default.xbe is not an Xbox executable.");
            uint imageBase = BitConverter.ToUInt32(header, 0x104);
            _certificate = BitConverter.ToUInt32(header, 0x118) - imageBase;
            uint count = BitConverter.ToUInt32(header, 0x11C), table = BitConverter.ToUInt32(header, 0x120) - imageBase;
            if (count > 64) throw new InvalidDataException("default.xbe is not as expected.");
            for (uint i = 0; i < count; i++)
            {
                byte[] s = file.Read(table + i * 0x38, 0x38);
                _sections.Add((BitConverter.ToUInt32(s, 4), BitConverter.ToUInt32(s, 8), BitConverter.ToUInt32(s, 12),
                               BitConverter.ToUInt32(s, 16)));
            }
        }

        public byte[] Read(uint address, int count)
        {
            foreach (var s in _sections)
                if (address >= s.Address && address + count <= s.Address + Math.Min(s.Size, s.RawSize))
                    return _file.Read(s.Raw + (address - s.Address), count);
            throw new InvalidDataException("This is not the Dead or Alive 3 booster disc.");
        }

        public uint U32(uint address) => BitConverter.ToUInt32(Read(address, 4), 0);

        /// <summary>The title ID in the executable's certificate.</summary>
        public uint TitleId => BitConverter.ToUInt32(_file.Read(_certificate + 8, 4), 0);

        public string Text(uint address)
        {
            byte[] data = Read(address, 8);
            int length = Array.IndexOf(data, (byte)0);
            return Encoding.ASCII.GetString(data, 0, length < 0 ? data.Length : length);
        }
    }
}
