using System.Diagnostics;
using System.Text;

namespace Tenjinmon.Launcher;

/// <summary>Main launcher window: settings tabs plus the Play button.</summary>
public sealed class MainForm : Form
{
    private const string GameExeName = "DOA3.exe";  // the USA release's; GameRelease has every release's

    private static readonly (string Label, string Value)[] DisplayModes =
    {
        ("Borderless window (recommended)", "borderless"),
        ("Fullscreen", "fullscreen"),
        ("Windowed", "windowed"),
    };

    private static readonly (string Label, int Width, int Height)[] Resolutions =
    {
        ("Desktop resolution", 0, 0),
        ("1280 x 720", 1280, 720),
        ("1600 x 900", 1600, 900),
        ("1920 x 1080", 1920, 1080),
        ("2560 x 1440", 2560, 1440),
        ("3840 x 2160", 3840, 2160),
    };

    private static readonly (string Label, int Value)[] RenderOptions =
    {
        ("50% (faster)", 50),
        ("75%", 75),
        ("100% (output resolution)", 100),
        ("150% (supersampling)", 150),
        ("200% (supersampling)", 200),
    };

    private static readonly (string Label, int Value)[] FpsOptions =
    {
        ("60 FPS (the game's speed)", 60),
        ("Unlimited", 0),
    };

    private static readonly (string Label, int Value)[] AnisotropicOptions =
    {
        ("Game default", 0),
        ("2x", 2),
        ("4x", 4),
        ("8x", 8),
        ("16x", 16),
    };

    private readonly Settings _settings;
    private bool _loading;

    // Graphics
    private readonly ComboBox _displayMode = Combo();
    private readonly ComboBox _resolution = Combo();
    private readonly ComboBox _render = Combo();
    private readonly ComboBox _fps = Combo();
    private readonly ComboBox _anisotropic = Combo();
    private readonly CheckBox _vsync = new() { Text = "VSync (recommended)", AutoSize = true };

    // Game
    private readonly TextBox _dataFolder = new() { Width = 280 };
    private readonly TextBox _gameFolder = new() { Width = 280 };
    private readonly TextBox _gameExe = new() { Width = 280 };

    // Controls
    private readonly ControlsPage _controls = new();

    // Cheats
    private readonly CheckBox _unlockEin = new() { Text = "Unlock Ein", AutoSize = true };
    private readonly CheckBox _oneHitKo = new() { Text = "Opponent goes down in one hit (F5 toggles it while playing)", AutoSize = true };
    private readonly CheckBox _fullHealth = new() { Text = "Player 1 always at full health", AutoSize = true };
    private readonly CheckBox _playGenra = new() { Text = "Play as Genra: the random (dice) choice picks him", AutoSize = true };
    private readonly CheckBox _omegaStage = new() { Text = "Fight on Omega's stage", AutoSize = true };
    private readonly CheckBox _styleCostumes = new() { Text = "Alternative styles as separate costumes", AutoSize = true };
    private readonly Label _releaseLabel = new() { AutoSize = true };
    private readonly Button _booster = new() { Text = "Install the booster disc's costumes...", AutoSize = true };
    private readonly CheckBox _unlockCostumes = new() { Text = "Unlock all costumes", AutoSize = true };
    private readonly CheckBox _backupSave = new() { Text = "Back up the save data before launching with cheats", AutoSize = true };

    // Advanced
    private readonly CheckBox _debugLog = new() { Text = "Detailed log (for bug reports; the last 3 runs are kept in logs)", AutoSize = true };
    private readonly CheckBox _captures = new() { Text = "Frame captures: F3 saves the current frame (for bug reports)", AutoSize = true };
    private readonly TextBox _extraArgs = new() { Width = 460 };
    private readonly TextBox _commandPreview = new()
    {
        Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical,
        Width = 460, Height = 150, Font = new Font(FontFamily.GenericMonospace, 8.5f),
    };

    public MainForm()
    {
        _settings = Settings.Load();

        Text = "Tenjinmon - Dead or Alive 3 Launcher";
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        AutoScaleMode = AutoScaleMode.Dpi;
        ClientSize = new Size(560, 540);
        Font = new Font("Segoe UI", 9f);

        var tabs = new TabControl { Location = new Point(10, 10), Size = new Size(540, 475) };
        tabs.TabPages.Add(BuildGraphicsTab());
        tabs.TabPages.Add(BuildGameTab());
        tabs.TabPages.Add(_controls);
        tabs.TabPages.Add(BuildCheatsTab());
        tabs.TabPages.Add(BuildAdvancedTab());
        tabs.SelectedIndexChanged += (_, _) => UpdatePreview();
        _controls.Changed += (_, _) => UpdatePreview();
        Controls.Add(tabs);

        var play = new Button { Text = "Play", Size = new Size(110, 32), Location = new Point(440, 498) };
        play.Font = new Font(Font, FontStyle.Bold);
        play.Click += (_, _) => Launch();
        var save = new Button { Text = "Save settings", Size = new Size(110, 32), Location = new Point(320, 498) };
        save.Click += (_, _) => { ReadControls(); TrySave(); };
        var reset = new Button { Text = "Defaults", Size = new Size(90, 32), Location = new Point(10, 498) };
        reset.Click += (_, _) => ResetDefaults();
        Controls.AddRange(new Control[] { play, save, reset });
        AcceptButton = play;

        LoadControls(_settings);
        FormClosing += (_, _) => { ReadControls(); TrySave(); };
        Shown += (_, _) => AskForGameIfMissing();
    }

    // ---------------------------------------------------------------- layout

    private static ComboBox Combo() => new() { DropDownStyle = ComboBoxStyle.DropDownList, Width = 290 };

    private static TableLayoutPanel Grid()
    {
        var grid = new TableLayoutPanel
        {
            Dock = DockStyle.Fill, Padding = new Padding(10), ColumnCount = 2, AutoScroll = true,
        };
        grid.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
        grid.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
        return grid;
    }

    private static void AddRow(TableLayoutPanel grid, string? label, Control control)
    {
        int row = grid.RowCount++;
        grid.RowStyles.Add(new RowStyle(SizeType.AutoSize));
        if (label != null)
        {
            grid.Controls.Add(new Label
            {
                Text = label, AutoSize = true, Anchor = AnchorStyles.Left, Margin = new Padding(3, 8, 10, 3),
            }, 0, row);
            control.Margin = new Padding(3, 4, 3, 4);
            grid.Controls.Add(control, 1, row);
        }
        else
        {
            control.Margin = new Padding(3, 6, 3, 2);
            grid.Controls.Add(control, 0, row);
            grid.SetColumnSpan(control, 2);
        }
    }

    private static Label Note(string text) => new()
    {
        Text = text, AutoSize = true, MaximumSize = new Size(440, 0), ForeColor = SystemColors.GrayText,
    };

    private static Control PathPicker(TextBox box, bool folder, string filter = "")
    {
        var panel = new FlowLayoutPanel { AutoSize = true, WrapContents = false, Margin = Padding.Empty };
        box.Margin = new Padding(0, 2, 4, 0);
        var browse = new Button { Text = "...", Width = 32, Height = box.Height + 2, Margin = Padding.Empty };
        browse.Click += (_, _) =>
        {
            if (folder)
            {
                using var dialog = new FolderBrowserDialog { SelectedPath = box.Text, UseDescriptionForTitle = true };
                if (dialog.ShowDialog() == DialogResult.OK) box.Text = dialog.SelectedPath;
            }
            else
            {
                using var dialog = new OpenFileDialog { Filter = filter, FileName = box.Text };
                if (dialog.ShowDialog() == DialogResult.OK) box.Text = dialog.FileName;
            }
        };
        panel.Controls.Add(box);
        panel.Controls.Add(browse);
        return panel;
    }

    /// <summary>Path box whose browse button picks either a disc image or a folder.</summary>
    private static Control GamePicker(TextBox box)
    {
        var panel = new FlowLayoutPanel { AutoSize = true, WrapContents = false, Margin = Padding.Empty };
        box.Margin = new Padding(0, 2, 4, 0);
        var browse = new Button { Text = "...", Width = 32, Height = box.Height + 2, Margin = Padding.Empty };
        var menu = new ContextMenuStrip();
        menu.Items.Add("Disc image (.iso)...", null, (_, _) => BrowseIso(box));
        menu.Items.Add("Folder with the game files...", null, (_, _) =>
        {
            using var dialog = new FolderBrowserDialog
            {
                SelectedPath = Directory.Exists(box.Text) ? box.Text : "", UseDescriptionForTitle = true,
                Description = "Folder with the game files (it contains default.xbe)",
            };
            if (dialog.ShowDialog() == DialogResult.OK) box.Text = dialog.SelectedPath;
        });
        browse.Click += (_, _) => menu.Show(browse, new Point(0, browse.Height));
        panel.Controls.Add(box);
        panel.Controls.Add(browse);
        return panel;
    }

    private static bool BrowseIso(TextBox box)
    {
        using var dialog = new OpenFileDialog
        {
            Title = "Select your Dead or Alive 3 disc image",
            Filter = "Xbox disc image (*.iso)|*.iso|All files|*.*",
            FileName = File.Exists(box.Text) ? box.Text : "",
        };
        if (dialog.ShowDialog() != DialogResult.OK) return false;
        box.Text = dialog.FileName;
        return true;
    }

    /// <summary>First start without a game: ask for the player's own copy.</summary>
    private void AskForGameIfMissing()
    {
        if (IsGamePath(EffectiveGameFolder())) return;
        var answer = MessageBox.Show(this,
            "Tenjinmon needs your own copy of Dead or Alive 3 for the original Xbox (a disc image, .iso, " +
            "or the folder with the game files).\n\nSelect a disc image now? You can change it later in the Game tab.",
            Text, MessageBoxButtons.YesNo, MessageBoxIcon.Information);
        if (answer == DialogResult.Yes && BrowseIso(_gameFolder))
        {
            ReadControls();
            TrySave();
        }
    }

    private TabPage BuildGraphicsTab()
    {
        var page = new TabPage("Graphics");
        var grid = Grid();

        foreach (var option in DisplayModes) _displayMode.Items.Add(option.Label);
        foreach (var option in Resolutions) _resolution.Items.Add(option.Label);
        foreach (var option in RenderOptions) _render.Items.Add(option.Label);
        foreach (var option in FpsOptions) _fps.Items.Add(option.Label);
        foreach (var option in AnisotropicOptions) _anisotropic.Items.Add(option.Label);

        AddRow(grid, "Display mode", _displayMode);
        AddRow(grid, "Resolution", _resolution);
        AddRow(grid, "Internal resolution", _render);
        AddRow(grid, "Frame rate", _fps);
        AddRow(grid, "Texture filtering", _anisotropic);
        AddRow(grid, null, _vsync);
        AddRow(grid, null, Note(
            "The internal resolution is the size the game renders at, in percent of the resolution " +
            "(the Xbox renders at 640 x 480). Higher values look sharper but need a faster GPU. " +
            "The game is made for 60 FPS: unlimited only helps with a high refresh rate display."));

        page.Controls.Add(grid);
        return page;
    }

    private TabPage BuildGameTab()
    {
        var page = new TabPage("Game");
        var grid = Grid();

        _dataFolder.PlaceholderText = DefaultDataFolder();
        _gameFolder.PlaceholderText = DefaultGameFolder() ?? "Disc image (.iso) or folder";
        _gameExe.PlaceholderText = DefaultGameExecutable() ?? GameExeName;

        AddRow(grid, "Game (ISO or folder)", GamePicker(_gameFolder));
        AddRow(grid, "", _releaseLabel);
        _gameFolder.TextChanged += (_, _) => UpdateRelease();
        AddRow(grid, "Data folder", PathPicker(_dataFolder, folder: true));
        var openData = new LinkLabel { Text = "Open data folder", AutoSize = true };
        openData.LinkClicked += (_, _) => OpenFolder(EffectiveDataFolder());
        AddRow(grid, "", openData);
        AddRow(grid, "Game executable", PathPicker(_gameExe, folder: false, $"{GameExeName}|{GameExeName}|Executables|*.exe"));
        AddRow(grid, null, Note(
            "Leave a path empty to use the default shown in grey. The game can be the disc image (.iso) " +
            "itself or the folder with the game files (default.xbe and the .afs and .sfd files). The data " +
            "folder holds the game's settings, the saves (in hdd), the logs and the frame captures; it is " +
            "created on first launch."));
        _booster.Click += (_, _) => InstallBoosterDisc();
        AddRow(grid, "", _booster);
        AddRow(grid, null, Note(
            "For the USA release: adds the 25 costumes of the Dead or Alive 3 booster disc from your copy of it " +
            "(its disc image, or default.xbe in the folder with its files). They follow each character's own " +
            "costumes. The European release and DOA3++ have them already."));

        var mod = new Button { Text = "Set up the DOA3++ mod...", AutoSize = true };
        mod.Click += async (_, _) => await SetUpPlusMod();
        AddRow(grid, "", mod);
        AddRow(grid, null, Note(
            "DOA3++ replaces three files of the game. Extract its archive to a folder, then choose its " +
            "default.xbe here: the other files are added to that folder from your European game and the " +
            "folder becomes the game. It has its own executable (DOA3PP.exe) and its own save."));

        UpdateRelease();
        page.Controls.Add(grid);
        return page;
    }

    private TabPage BuildCheatsTab()
    {
        var page = new TabPage("Cheats");
        var grid = Grid();

        AddRow(grid, null, _unlockEin);
        AddRow(grid, null, Note(
            "Makes Ein selectable in every mode but Story, as entering EIN as Hayate's name in the Survival " +
            "or Time Attack ranking does."));
        AddRow(grid, null, _unlockCostumes);
        AddRow(grid, null, Note(
            "Every costume of every character is selectable, as after clearing the modes that unlock them."));
        AddRow(grid, null, _backupSave);
        AddRow(grid, null, Note(
            "The game writes these two unlocks into the save the next time it saves, so they become " +
            "permanent: turning a cheat off later does not lock anything again. The backup (a copy of the " +
            "save data) lets you go back."));
        var openBackups = new LinkLabel { Text = "Open backup folder", AutoSize = true };
        openBackups.LinkClicked += (_, _) => OpenFolder(BackupRoot());
        AddRow(grid, null, openBackups);
        AddRow(grid, null, _oneHitKo);
        AddRow(grid, null, Note(
            "Player 2 is always one hit from losing the round: the quick way to the final boss of Story " +
            "mode. Press F5 in the game to turn it off (and on again), for example to fight the boss."));
        AddRow(grid, null, _fullHealth);
        AddRow(grid, null, Note("Player 1's health goes back to full after every hit."));
        AddRow(grid, null, _playGenra);
        AddRow(grid, null, Note(
            "Choose the dice on the character select screen to play as Genra, the final boss, who is not " +
            "on the select screen. His spells work only on Omega's stage (the option below). Some modes " +
            "may not expect him (for example Story mode's ending)."));
        AddRow(grid, null, _omegaStage);
        AddRow(grid, null, Note("Every fight takes place on the final boss's stage, which the select screen never offers."));
        AddRow(grid, null, _styleCostumes);
        AddRow(grid, null, Note(
            "The styles of a costume (hair and the like, X and Y on the select screen) each become a costume of " +
            "their own, so the costume choice and the random pick go through all of them."));

        page.Controls.Add(grid);
        return page;
    }

    private TabPage BuildAdvancedTab()
    {
        var page = new TabPage("Advanced");
        var grid = Grid();

        _debugLog.CheckedChanged += (_, _) => UpdatePreview();
        _captures.CheckedChanged += (_, _) => UpdatePreview();
        _extraArgs.TextChanged += (_, _) => UpdatePreview();
        AddRow(grid, null, _debugLog);
        AddRow(grid, null, _captures);
        AddRow(grid, null, new Label { Text = "Extra command line options:", AutoSize = true });
        AddRow(grid, null, _extraArgs);
        AddRow(grid, null, new Label { Text = "Command line that will be used:", AutoSize = true });
        AddRow(grid, null, _commandPreview);

        page.Controls.Add(grid);
        return page;
    }

    // ------------------------------------------------------- settings <-> UI

    private static int IndexOf<T>((string Label, T Value)[] options, T value, int fallback)
    {
        for (int i = 0; i < options.Length; i++)
        {
            if (EqualityComparer<T>.Default.Equals(options[i].Value, value)) return i;
        }
        return fallback;
    }

    private void LoadControls(Settings s)
    {
        // Change events fire while the controls are filled: don't read them back half loaded.
        _loading = true;
        try
        {
            _displayMode.SelectedIndex = IndexOf(DisplayModes, s.DisplayMode, 0);
            int resolution = Array.FindIndex(Resolutions, r => r.Width == s.Width && r.Height == s.Height);
            _resolution.SelectedIndex = resolution >= 0 ? resolution : 0;
            _render.SelectedIndex = IndexOf(RenderOptions, s.RenderPercent, 2);
            _fps.SelectedIndex = IndexOf(FpsOptions, s.FpsCap, 0);
            _anisotropic.SelectedIndex = IndexOf(AnisotropicOptions, s.Anisotropic, 0);
            _vsync.Checked = s.VSync;

            _dataFolder.Text = s.DataFolder;
            _gameFolder.Text = s.GameFolder;
            _gameExe.Text = s.GameExecutable;
            _controls.LoadFrom(s);

            _unlockEin.Checked = s.UnlockEin;
            _oneHitKo.Checked = s.OneHitKo;
            _fullHealth.Checked = s.FullHealth;
            _playGenra.Checked = s.PlayGenra;
            _omegaStage.Checked = s.OmegaStage;
            _styleCostumes.Checked = s.StyleCostumes;
            _unlockCostumes.Checked = s.UnlockCostumes;
            _backupSave.Checked = s.BackupSaveBeforeCheats;

            _debugLog.Checked = s.DebugLog;
            _captures.Checked = s.FrameCaptures;
            _extraArgs.Text = s.ExtraArguments;
        }
        finally
        {
            _loading = false;
        }
        UpdatePreview();
    }

    private void ReadControls()
    {
        var s = _settings;
        s.DisplayMode = DisplayModes[_displayMode.SelectedIndex].Value;
        s.Width = Resolutions[_resolution.SelectedIndex].Width;
        s.Height = Resolutions[_resolution.SelectedIndex].Height;
        s.RenderPercent = RenderOptions[_render.SelectedIndex].Value;
        s.FpsCap = FpsOptions[_fps.SelectedIndex].Value;
        s.Anisotropic = AnisotropicOptions[_anisotropic.SelectedIndex].Value;
        s.VSync = _vsync.Checked;

        s.DataFolder = _dataFolder.Text.Trim();
        s.GameFolder = _gameFolder.Text.Trim();
        s.GameExecutable = _gameExe.Text.Trim();
        _controls.SaveTo(s);

        s.UnlockEin = _unlockEin.Checked;
        s.OneHitKo = _oneHitKo.Checked;
        s.FullHealth = _fullHealth.Checked;
        s.PlayGenra = _playGenra.Checked;
        s.OmegaStage = _omegaStage.Checked;
        s.StyleCostumes = _styleCostumes.Checked;
        s.UnlockCostumes = _unlockCostumes.Checked;
        s.BackupSaveBeforeCheats = _backupSave.Checked;

        s.DebugLog = _debugLog.Checked;
        s.FrameCaptures = _captures.Checked;
        s.ExtraArguments = _extraArgs.Text.Trim();
    }

    private void ResetDefaults()
    {
        ReadControls();
        var s = _settings;
        // The paths and the controls (they have their own reset) are kept.
        LoadControls(new Settings
        {
            DataFolder = s.DataFolder, GameFolder = s.GameFolder, GameExecutable = s.GameExecutable,
            KeyboardControls = s.KeyboardControls, PadBinds = new(s.PadBinds), KeyBinds = new(s.KeyBinds),
        });
    }

    private void TrySave()
    {
        try
        {
            _settings.Save();
        }
        catch (Exception e)
        {
            MessageBox.Show(this, $"Could not save the settings:\n{e.Message}", Text,
                            MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
    }

    private void UpdatePreview()
    {
        if (_loading || _resolution.SelectedIndex < 0) return;
        ReadControls();
        string exe = EffectiveGameExecutable() ?? GameExeName;
        var text = new StringBuilder($"\"{exe}\" {BuildArguments()}");
        foreach (var (name, value) in Environment()) text.Append($"\r\n{name}={value}");
        _commandPreview.Text = text.ToString();
    }

    // ------------------------------------------------------------- defaults

    private static string DefaultDataFolder() =>
        Path.Combine(System.Environment.GetFolderPath(System.Environment.SpecialFolder.MyDocuments), "Tenjinmon");

    /// <summary>
    /// Looks for <paramref name="relative"/> next to the launcher and in its parent folders, which covers both a
    /// packaged release and a source checkout.
    /// </summary>
    private static string? FindUpwards(params string[] relative)
    {
        var dir = new DirectoryInfo(AppContext.BaseDirectory);
        for (int depth = 0; dir != null && depth < 8; depth++, dir = dir.Parent)
        {
            foreach (string candidate in relative)
            {
                string path = Path.Combine(dir.FullName, candidate);
                if (File.Exists(path) || Directory.Exists(path)) return path;
            }
        }
        return null;
    }

    /// <summary>The runtime built into release launchers, or a local build of the project.</summary>
    private static string? DefaultGameExecutable()
    {
        var candidates = new List<string>();
        foreach (GameRelease release in GameRelease.All)
        {
            candidates.Add(release.Executable);
            candidates.Add(Path.Combine("out", "build", "release", release.Executable));
        }
        return FindUpwards(candidates.ToArray());
    }

    /// <summary>An assets folder with default.xbe next to the launcher or above it (a source checkout).</summary>
    private static string? DefaultGameFolder()
    {
        string? xbe = FindUpwards(Array.ConvertAll(GameRelease.All, release => Path.Combine(release.AssetsFolder, "default.xbe")));
        return xbe != null ? Path.GetDirectoryName(xbe) : null;
    }

    /// <summary>A disc image file, or a folder containing default.xbe.</summary>
    private static bool IsGamePath(string? path) =>
        path != null && (File.Exists(path) || File.Exists(Path.Combine(path, "default.xbe")));

    private string EffectiveDataFolder() =>
        string.IsNullOrWhiteSpace(_settings.DataFolder) ? DefaultDataFolder() : _settings.DataFolder;

    private string? EffectiveGameFolder() =>
        string.IsNullOrWhiteSpace(_settings.GameFolder) ? DefaultGameFolder() : _settings.GameFolder;

    /// <summary>
    /// The executable found or set, or the one of the game's release beside it: each release of the game has its
    /// own (DOA3.exe for the USA one, DOA3EU.exe for the European one).
    /// </summary>
    private string? EffectiveGameExecutable()
    {
        string? exe = string.IsNullOrWhiteSpace(_settings.GameExecutable) ? DefaultGameExecutable() : _settings.GameExecutable;
        GameRelease? release = ReleaseOfGame();
        if (exe == null || release == null) return exe;
        string name = Path.GetFileName(exe);
        bool ours = Array.Exists(GameRelease.All, r => name.Equals(r.Executable, StringComparison.OrdinalIgnoreCase));
        return ours ? Path.Combine(Path.GetDirectoryName(exe) ?? "", release.Executable) : exe;
    }

    private string? _releaseGame;
    private GameRelease? _release;

    /// <summary>Shows which release the game in the Game box is; the booster disc is for the USA one only.</summary>
    private void UpdateRelease()
    {
        string text = _gameFolder.Text.Trim();
        string? game = text.Length > 0 ? text : DefaultGameFolder();
        GameRelease? release = GameRelease.Of(game);
        if (release != null)
        {
            _releaseLabel.Text = $"Found: Dead or Alive 3 ({release.Name}), played with {release.Executable}";
            _releaseLabel.ForeColor = SystemColors.ControlText;
        }
        else
        {
            _releaseLabel.Text = game == null ? "No game set" : "No supported release of the game found there";
            _releaseLabel.ForeColor = SystemColors.GrayText;
        }
        _booster.Enabled = release == null || release == GameRelease.Usa;
    }

    /// <summary>
    /// Completes the folder of the extracted DOA3++ mod with the files of the European game and makes it the game.
    /// </summary>
    private async Task SetUpPlusMod()
    {
        using var pickMod = new OpenFileDialog
        {
            Title = "DOA3++: the default.xbe extracted from the mod's archive",
            Filter = "default.xbe|default.xbe|All files|*.*",
        };
        if (pickMod.ShowDialog(this) != DialogResult.OK) return;
        string folder = Path.GetDirectoryName(Path.GetFullPath(pickMod.FileName))!;
        if (GameRelease.Of(folder) != GameRelease.Plus)
        {
            MessageBox.Show(this, "That default.xbe is not the DOA3++ mod's.", Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return;
        }

        // the European game: the one in the Game box, or asked for
        string current = _gameFolder.Text.Trim();
        string? europe = current.Length > 0 ? current : DefaultGameFolder();
        if (GameRelease.Of(europe) != GameRelease.Europe)
        {
            using var pickGame = new OpenFileDialog
            {
                Title = "Your European Dead or Alive 3: its disc image, or default.xbe in the folder with its files",
                Filter = "Disc image or default.xbe|*.iso;default.xbe|All files|*.*",
            };
            if (pickGame.ShowDialog(this) != DialogResult.OK) return;
            europe = pickGame.FileName.EndsWith(".iso", StringComparison.OrdinalIgnoreCase)
                ? pickGame.FileName
                : Path.GetDirectoryName(Path.GetFullPath(pickGame.FileName));
            if (GameRelease.Of(europe) != GameRelease.Europe)
            {
                MessageBox.Show(this, "That is not the European release of the game.", Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
        }

        string title = Text;
        try
        {
            Enabled = false;
            var progress = new Progress<string>(name => Text = $"{title} - copying {name}");
            int added = await Task.Run(() => ModFolder.Complete(folder, europe!, progress));
            _gameFolder.Text = folder;
            MessageBox.Show(this, $"DOA3++ is set up in{System.Environment.NewLine}{folder}{System.Environment.NewLine}" +
                                  $"({added} files added from the European game). It is now the game.",
                            title, MessageBoxButtons.OK, MessageBoxIcon.Information);
        }
        catch (Exception e) when (e is IOException or InvalidDataException or UnauthorizedAccessException)
        {
            MessageBox.Show(this, e.Message, title, MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
        finally
        {
            Text = title;
            Enabled = true;
        }
    }

    /// <summary>The release of the game set in the Game tab (read from its default.xbe once per path).</summary>
    private GameRelease? ReleaseOfGame()
    {
        string? game = EffectiveGameFolder();
        if (game != _releaseGame) (_releaseGame, _release) = (game, GameRelease.Of(game));
        return _release;
    }

    /// <summary>Copies the booster disc's costumes into the game's title data, where the game looks for them.</summary>
    private void InstallBoosterDisc()
    {
        GameRelease? release = ReleaseOfGame();
        if (release != null && release != GameRelease.Usa) return;  // the later releases have the costumes already
        using var dialog = new OpenFileDialog
        {
            Title = "Booster disc: its disc image, or default.xbe in the folder with its files",
            Filter = "Disc image or default.xbe|*.iso;default.xbe|All files|*.*",
        };
        if (dialog.ShowDialog(this) != DialogResult.OK) return;
        string titleData = Path.Combine(SaveFolder(), "TDATA", GameRelease.Usa.TitleFolder);
        try
        {
            UseWaitCursor = true;
            int count = BoosterDisc.Install(dialog.FileName, titleData);
            MessageBox.Show(this, $"{count} costumes installed in{System.Environment.NewLine}{titleData}", Text, MessageBoxButtons.OK,
                            MessageBoxIcon.Information);
        }
        catch (Exception e) when (e is IOException or InvalidDataException or UnauthorizedAccessException)
        {
            MessageBox.Show(this, e.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
        finally
        {
            UseWaitCursor = false;
        }
    }

    private static string BackupRoot() => Path.Combine(AppPaths.DataFolder, "save_backups");

    /// <summary>The game's saves: the Xbox hard disk's data partition in the data folder.</summary>
    private string SaveFolder() => Path.Combine(EffectiveDataFolder(), "hdd", "E");

    // --------------------------------------------------------------- launch

    private static string Quote(string value) => $"\"{value.TrimEnd('\\')}\"";

    private string BuildArguments()
    {
        var args = new List<string> { $"--data_dir={Quote(EffectiveDataFolder())}" };
        string? game = EffectiveGameFolder();
        if (game != null) args.Add($"--game={Quote(game)}");
        if (!string.IsNullOrWhiteSpace(_settings.ExtraArguments)) args.Add(_settings.ExtraArguments);
        return string.Join(' ', args);
    }

    /// <summary>Diagnostics the runtime takes from environment variables.</summary>
    private IEnumerable<(string Name, string Value)> Environment()
    {
        if (_settings.DebugLog) yield return ("XBE_LOG", "1");
        if (_settings.FrameCaptures) yield return ("XBE_CAPTURE_DIR", "captures");
    }

    private void Launch()
    {
        ReadControls();
        TrySave();

        string? exe = EffectiveGameExecutable();
        if (exe == null || !File.Exists(exe))
        {
            string name = exe != null ? Path.GetFileName(exe) : GameExeName;
            MessageBox.Show(this, $"The game executable ({name}) was not found. Build it from your copy of the game " +
                                  "(README, Building from source) or set \"Game executable\" in the Game tab.",
                            Text, MessageBoxButtons.OK, MessageBoxIcon.Error);
            return;
        }
        if (!IsGamePath(EffectiveGameFolder()))
        {
            MessageBox.Show(this, "The game was not found. In the Game tab, set \"Game\" to the disc image (.iso) " +
                                  "or to the folder with the game files (with default.xbe).",
                            Text, MessageBoxButtons.OK, MessageBoxIcon.Error);
            return;
        }
        if (Array.Exists(GameRelease.All, r => Process.GetProcessesByName(Path.GetFileNameWithoutExtension(r.Executable)).Length > 0))
        {
            MessageBox.Show(this, "The game is already running.", Text, MessageBoxButtons.OK, MessageBoxIcon.Information);
            return;
        }

        string data = EffectiveDataFolder();
        try
        {
            Directory.CreateDirectory(data);
            File.WriteAllText(Path.Combine(data, "settings.toml"), _settings.GameToml());
        }
        catch (Exception e)
        {
            MessageBox.Show(this, $"Could not write the game's settings to {data}:\n{e.Message}", Text,
                            MessageBoxButtons.OK, MessageBoxIcon.Error);
            return;
        }

        if ((_settings.UnlockEin || _settings.UnlockCostumes) && _settings.BackupSaveBeforeCheats)
        {
            try
            {
                BackupSave();
            }
            catch (Exception e)
            {
                var answer = MessageBox.Show(this, $"The save backup failed:\n{e.Message}\n\nLaunch anyway?",
                                             Text, MessageBoxButtons.YesNo, MessageBoxIcon.Warning);
                if (answer != DialogResult.Yes) return;
            }
        }

        try
        {
            var start = new ProcessStartInfo
            {
                FileName = exe,
                Arguments = BuildArguments(),
                WorkingDirectory = Path.GetDirectoryName(exe)!,
                UseShellExecute = false,
            };
            foreach (var (name, value) in Environment()) start.Environment[name] = value;
            Process.Start(start);
            Close();
        }
        catch (Exception e)
        {
            MessageBox.Show(this, $"Could not start the game:\n{e.Message}", Text,
                            MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    /// <summary>Copies the save data into a timestamped folder. Does nothing when there is no save yet.</summary>
    private void BackupSave()
    {
        var source = new DirectoryInfo(SaveFolder());
        if (!source.Exists) return;
        string target = Path.Combine(BackupRoot(), DateTime.Now.ToString("yyyy-MM-dd_HH-mm-ss"));
        CopyDirectory(source, new DirectoryInfo(target));
        File.WriteAllText(Path.Combine(target, "restore.txt"), RestoreNote(source.FullName));
    }

    private static string RestoreNote(string saveFolder)
    {
        var text = new StringBuilder();
        text.AppendLine("Save data backup made by the Tenjinmon launcher before launching with cheats.");
        text.AppendLine("To restore it, close the game and copy the content of this folder into:");
        text.AppendLine(saveFolder);
        return text.ToString();
    }

    private static void CopyDirectory(DirectoryInfo source, DirectoryInfo target)
    {
        target.Create();
        foreach (var file in source.EnumerateFiles()) file.CopyTo(Path.Combine(target.FullName, file.Name), true);
        foreach (var dir in source.EnumerateDirectories())
        {
            CopyDirectory(dir, new DirectoryInfo(Path.Combine(target.FullName, dir.Name)));
        }
    }

    // ---------------------------------------------------------------- misc

    private void OpenFolder(string path)
    {
        if (!Directory.Exists(path))
        {
            MessageBox.Show(this, $"The folder does not exist yet:\n{path}", Text, MessageBoxButtons.OK, MessageBoxIcon.Information);
            return;
        }
        Process.Start(new ProcessStartInfo { FileName = path, UseShellExecute = true });
    }
}
