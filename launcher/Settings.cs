using System.Globalization;
using System.Text;
using System.Text.Json;

namespace Tenjinmon.Launcher;

/// <summary>Launcher settings, stored as JSON in the launcher's data folder.</summary>
public sealed class Settings
{
    // Graphics
    /// <summary>display_mode: fullscreen, borderless or windowed.</summary>
    public string DisplayMode { get; set; } = "borderless";
    /// <summary>width and height: 0 is the desktop resolution.</summary>
    public int Width { get; set; } = 0;
    public int Height { get; set; } = 0;
    /// <summary>render_percent: the internal resolution in percent of the output height.</summary>
    public int RenderPercent { get; set; } = 100;
    public bool VSync { get; set; } = true;
    /// <summary>fps_cap: 0 is unlimited.</summary>
    public int FpsCap { get; set; } = 60;
    /// <summary>anisotropic_filtering: 0 as the game asks, otherwise 2 to 16.</summary>
    public int Anisotropic { get; set; } = 0;

    // Game
    /// <summary>The game's settings, hard disk (saves), logs and captures; empty is Documents\Tenjinmon.</summary>
    public string DataFolder { get; set; } = "";
    /// <summary>The disc image (.iso) or the folder with default.xbe.</summary>
    public string GameFolder { get; set; } = "";
    public string GameExecutable { get; set; } = "";

    // Controls
    public bool KeyboardControls { get; set; } = true;
    /// <summary>padbind_* option -> physical controller control; only non-default entries.</summary>
    public Dictionary<string, string> PadBinds { get; set; } = new();
    /// <summary>keybind_* option -> key(s); only non-default entries.</summary>
    public Dictionary<string, string> KeyBinds { get; set; } = new();

    // Cheats
    public bool UnlockEin { get; set; } = false;
    /// <summary>cheat_one_hit_ko: player 2 goes down in one hit (F5 toggles it in the game).</summary>
    public bool OneHitKo { get; set; } = false;
    /// <summary>cheat_full_health: player 1 keeps full health.</summary>
    public bool FullHealth { get; set; } = false;
    /// <summary>cheat_play_genra: the character select dice picks Genra.</summary>
    public bool PlayGenra { get; set; } = false;
    /// <summary>cheat_omega_stage: every fight takes place on Omega's stage.</summary>
    public bool OmegaStage { get; set; } = false;
    /// <summary>cheat_style_costumes: every style of a costume is a costume of its own.</summary>
    public bool StyleCostumes { get; set; } = false;
    /// <summary>cheat_unlock_costumes: every costume of every character is unlocked in the save.</summary>
    public bool UnlockCostumes { get; set; } = false;
    public bool BackupSaveBeforeCheats { get; set; } = true;

    // Advanced
    public string ExtraArguments { get; set; } = "";
    /// <summary>Diagnostics for bug reports: every log line, frame captures with F3.</summary>
    public bool DebugLog { get; set; } = true;
    public bool FrameCaptures { get; set; } = false;

    /// <summary>Bumped when a default changes for existing settings: 1 turned the detailed log on.</summary>
    public int Version { get; set; } = 0;

    private static readonly JsonSerializerOptions JsonOptions = new() { WriteIndented = true };

    public static string FilePath => Path.Combine(AppPaths.DataFolder, "settings.json");

    public static Settings Load()
    {
        Settings s = new();
        try
        {
            if (File.Exists(FilePath))
            {
                s = JsonSerializer.Deserialize<Settings>(File.ReadAllText(FilePath), JsonOptions) ?? new Settings();
            }
        }
        catch (Exception)
        {
            // A corrupt settings file falls back to the defaults.
        }
        if (s.Version < 1)
        {
            s.DebugLog = true;
            s.Version = 1;
        }
        return s;
    }

    public void Save() => File.WriteAllText(FilePath, JsonSerializer.Serialize(this, JsonOptions));

    /// <summary>The game's settings.toml: what the runtime reads at start.</summary>
    public string GameToml()
    {
        var text = new StringBuilder();
        void Line(string key, string value) => text.Append(key).Append(" = ").Append(value).Append('\n');
        Line("display_mode", $"'{DisplayMode}'");
        Line("width", Width.ToString(CultureInfo.InvariantCulture));
        Line("height", Height.ToString(CultureInfo.InvariantCulture));
        Line("render_percent", RenderPercent.ToString(CultureInfo.InvariantCulture));
        Line("fps_cap", FpsCap.ToString(CultureInfo.InvariantCulture));
        Line("vsync", VSync ? "true" : "false");
        Line("anisotropic_filtering", Anisotropic.ToString(CultureInfo.InvariantCulture));
        Line("join_ip", "''");
        Line("cheat_unlock_ein", UnlockEin ? "true" : "false");
        Line("cheat_one_hit_ko", OneHitKo ? "true" : "false");
        Line("cheat_full_health", FullHealth ? "true" : "false");
        Line("cheat_play_genra", PlayGenra ? "true" : "false");
        Line("cheat_omega_stage", OmegaStage ? "true" : "false");
        Line("cheat_style_costumes", StyleCostumes ? "true" : "false");
        Line("cheat_unlock_costumes", UnlockCostumes ? "true" : "false");
        foreach (string line in ControlsPage.TomlLines(this)) text.Append(line).Append('\n');
        return text.ToString();
    }
}
