namespace Tenjinmon.Launcher;

/// <summary>
/// The releases of the game the port supports. Each is a different executable on the disc, so each has its own
/// recompiled executable: the launcher starts the one made from the game it is given.
/// </summary>
public sealed record GameRelease(string Name, uint TitleId, string Executable, string AssetsFolder)
{
    public static readonly GameRelease Usa = new("USA", 0x54430001, "DOA3.exe", "assets");
    public static readonly GameRelease Europe = new("Europe", 0x4D53002D, "DOA3EU.exe", "assets_eu");
    /// <summary>The DOA3++ mod: its executable is a modified Japanese one, hence the Japanese title ID.</summary>
    public static readonly GameRelease Plus = new("DOA3++ mod", 0x54430000, "DOA3PP.exe", "assets_pp");
    public static readonly GameRelease[] All = { Usa, Europe, Plus };

    /// <summary>The game's folder in the hard disk's TDATA and UDATA.</summary>
    public string TitleFolder => TitleId.ToString("x8");

    /// <summary>The release of a game (a disc image, or the folder with default.xbe), null when it is not one of them.</summary>
    public static GameRelease? Of(string? game)
    {
        if (string.IsNullOrWhiteSpace(game)) return null;
        var streams = new List<Stream>();
        try
        {
            BoosterDisc.DiscFile xbe;
            if (File.Exists(game))
            {
                xbe = BoosterDisc.OpenImage(game, streams)("default.xbe");
            }
            else
            {
                var stream = File.OpenRead(Path.Combine(game, "default.xbe"));
                streams.Add(stream);
                xbe = new BoosterDisc.DiscFile(stream, 0, stream.Length);
            }
            uint title = new BoosterDisc.Xbe(xbe).TitleId;
            return Array.Find(All, release => release.TitleId == title);
        }
        catch (Exception e) when (e is IOException or InvalidDataException or UnauthorizedAccessException)
        {
            return null;
        }
        finally
        {
            foreach (Stream stream in streams) stream.Dispose();
        }
    }
}
