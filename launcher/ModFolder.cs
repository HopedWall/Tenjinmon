namespace Tenjinmon.Launcher;

/// <summary>
/// Makes a game folder out of a mod that replaces some files of the disc (DOA3++: default.xbe, loadfile.afs and the
/// opening movie): the files the mod's folder lacks are taken from the game it is made for.
/// </summary>
public static class ModFolder
{
    /// <summary>
    /// Adds to <paramref name="folder"/> every file of <paramref name="game"/> (a disc image, or the folder with its
    /// files) that is not there yet, and returns how many it added. Files of a folder on the same drive are hard
    /// links, which take no space; the others are copied.
    /// </summary>
    public static int Complete(string folder, string game, IProgress<string> progress)
    {
        var existing = new HashSet<string>(
            Directory.EnumerateFiles(folder).Select(file => Path.GetFileName(file)!), StringComparer.OrdinalIgnoreCase);
        int added = 0;
        if (File.Exists(game))
        {
            var streams = new List<Stream>();
            try
            {
                foreach (var (name, file) in BoosterDisc.ReadImage(game, streams))
                {
                    if (existing.Contains(name)) continue;
                    progress.Report(name);
                    using var output = File.Create(Path.Combine(folder, name));
                    file.Stream.Position = file.Offset;
                    var buffer = new byte[1 << 20];
                    for (long left = file.Length; left > 0;)
                    {
                        int read = file.Stream.Read(buffer, 0, (int)Math.Min(buffer.Length, left));
                        if (read <= 0) throw new EndOfStreamException($"{name} ends before its size on the disc.");
                        output.Write(buffer, 0, read);
                        left -= read;
                    }
                    added++;
                }
            }
            finally
            {
                foreach (Stream stream in streams) stream.Dispose();
            }
        }
        else
        {
            foreach (string source in Directory.EnumerateFiles(game))
            {
                string name = Path.GetFileName(source);
                if (existing.Contains(name)) continue;
                progress.Report(name);
                string target = Path.Combine(folder, name);
                if (!CreateHardLink(target, source, IntPtr.Zero)) File.Copy(source, target);
                added++;
            }
        }
        return added;
    }

    [System.Runtime.InteropServices.DllImport("kernel32.dll", CharSet = System.Runtime.InteropServices.CharSet.Unicode, SetLastError = true)]
    private static extern bool CreateHardLink(string fileName, string existingFileName, IntPtr securityAttributes);
}
