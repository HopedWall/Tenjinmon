namespace Tenjinmon.Launcher;

/// <summary>Per-user folder for the launcher's settings and save backups.</summary>
public static class AppPaths
{
    public static string DataFolder
    {
        get
        {
            string folder = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Tenjinmon");
            Directory.CreateDirectory(folder);
            return folder;
        }
    }
}
