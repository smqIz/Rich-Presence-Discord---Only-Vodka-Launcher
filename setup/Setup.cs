using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Security.Cryptography;
using System.Windows.Forms;
using Microsoft.Win32;
using System.Globalization;
using System.Drawing;
using System.Runtime.InteropServices;

internal static class Setup
{
    static readonly string Folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DiscordPresence");
    static readonly string App = Path.Combine(Folder, "DiscordPresence.exe");
    static readonly string Uninstaller = Path.Combine(Folder, "Desinstaller.exe");
    static readonly string Menu = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Programs), "Discord Presence.lnk");
    static readonly string Desktop = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), "GTA VI Discord Presence.lnk");
    static readonly string Startup = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Startup), "Discord Presence.lnk");
    const string Key = @"Software\Microsoft\Windows\CurrentVersion\Uninstall\DiscordPresence";
    static bool IsOurDesktopShortcut()
    {
        if (!File.Exists(Desktop)) return false;
        try
        {
            Type shellType = Type.GetTypeFromProgID("WScript.Shell");
            if (shellType == null) return false;
            dynamic shell = Activator.CreateInstance(shellType);
            dynamic shortcut = shell.CreateShortcut(Desktop);
            return String.Equals((string)shortcut.TargetPath, App, StringComparison.OrdinalIgnoreCase);
        }
        catch (Exception) { return false; }
    }
    static string ChooseLanguage()
    {
        string path = Path.Combine(Folder, "language.txt");
        string current = File.Exists(path) ? File.ReadAllText(path).Trim() : "auto";
        using (var form = new Form())
        using (var combo = new ComboBox())
        {
            form.Text = "Discord Presence — Language / Langue";
            form.ClientSize = new Size(390, 135);
            form.FormBorderStyle = FormBorderStyle.FixedDialog;
            form.StartPosition = FormStartPosition.CenterScreen;
            form.MaximizeBox = false; form.MinimizeBox = false;
            combo.DropDownStyle = ComboBoxStyle.DropDownList;
            combo.SetBounds(18, 20, 354, 28);
            combo.Items.Add("Auto — Windows");
            combo.Items.AddRange(Languages.Names);
            int index = Array.IndexOf(Languages.Codes, current);
            combo.SelectedIndex = index < 0 ? 0 : index + 1;
            var ok = new Button { Text = "OK", DialogResult = DialogResult.OK };
            ok.SetBounds(272, 75, 100, 30);
            form.Controls.Add(combo); form.Controls.Add(ok); form.AcceptButton = ok;
            return form.ShowDialog() == DialogResult.OK
                ? (combo.SelectedIndex == 0 ? "auto" : Languages.Codes[combo.SelectedIndex - 1]) : null;
        }
    }

    static byte[] Resource(string name)
    {
        using (var stream = Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
        using (var buffer = new MemoryStream())
        {
            if (stream == null) throw new InvalidOperationException("Ressource absente : " + name);
            stream.CopyTo(buffer);
            return buffer.ToArray();
        }
    }
    static bool SameFile(string path, byte[] bytes)
    {
        if (!File.Exists(path)) return false;
        using (var hash = SHA256.Create())
        {
            byte[] a = hash.ComputeHash(File.ReadAllBytes(path)), b = hash.ComputeHash(bytes);
            return Convert.ToBase64String(a) == Convert.ToBase64String(b);
        }
    }
    static bool KnownLauncher(string name)
    {
        name = name.ToLowerInvariant();
        return name == "vodka" || name == "vodka-launcher" || name == "victory" ||
            name.StartsWith("vodka-rdna") || name.StartsWith("nerr") ||
            name.StartsWith("shadder") || name.StartsWith("bandaid") || name.StartsWith("minixs") ||
            name.StartsWith("gimzzy") || name.StartsWith("oceandrive") ||
            name.StartsWith("larp") || name.StartsWith("darner");
    }
    static void AddLauncherCandidate(System.Collections.Generic.HashSet<string> candidates, string executable)
    {
        try
        {
            if (String.IsNullOrEmpty(executable) || !File.Exists(executable)) return;
            string directory = Path.GetDirectoryName(Path.GetFullPath(executable));
            string name = Path.GetFileNameWithoutExtension(executable);
            string mods = ResolveLauncherMods(directory, name);
            if (KnownLauncher(name) || (Directory.Exists(mods) && File.Exists(Path.Combine(mods, "ViceHook.dll"))))
                candidates.Add(mods);
        }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
        catch (ArgumentException) { }
    }
    static void FindShortcutCandidates(System.Collections.Generic.HashSet<string> candidates)
    {
        object shell = null;
        try
        {
            Type shellType = Type.GetTypeFromProgID("WScript.Shell");
            if (shellType == null) return;
            shell = Activator.CreateInstance(shellType);
            foreach (Environment.SpecialFolder folder in new Environment.SpecialFolder[] {
                Environment.SpecialFolder.DesktopDirectory, Environment.SpecialFolder.Programs,
                Environment.SpecialFolder.CommonDesktopDirectory, Environment.SpecialFolder.CommonPrograms })
            {
                string directory = Environment.GetFolderPath(folder);
                if (String.IsNullOrEmpty(directory) || !Directory.Exists(directory)) continue;
                var pending = new System.Collections.Generic.Queue<string>();
                pending.Enqueue(directory);
                int visited = 0;
                while (pending.Count > 0 && visited++ < 250)
                {
                    string current = pending.Dequeue();
                    try
                    {
                        foreach (string sub in Directory.GetDirectories(current))
                            if ((File.GetAttributes(sub) & FileAttributes.ReparsePoint) == 0) pending.Enqueue(sub);
                        foreach (string link in Directory.GetFiles(current, "*.lnk"))
                        {
                            object shortcut = null;
                            try
                            {
                                shortcut = shellType.InvokeMember("CreateShortcut", BindingFlags.InvokeMethod, null, shell, new object[] { link });
                                string target = shortcut.GetType().InvokeMember("TargetPath", BindingFlags.GetProperty, null, shortcut, null) as string;
                                AddLauncherCandidate(candidates, target);
                            }
                            catch (Exception) { }
                            finally { if (shortcut != null && Marshal.IsComObject(shortcut)) Marshal.ReleaseComObject(shortcut); }
                        }
                    }
                    catch (IOException) { }
                    catch (UnauthorizedAccessException) { }
                }
            }
        }
        catch (Exception) { }
        finally { if (shell != null && Marshal.IsComObject(shell)) Marshal.ReleaseComObject(shell); }
    }
    static string FindMods()
    {
        var candidates = new System.Collections.Generic.HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (Process p in Process.GetProcesses())
        {
            using (p)
            {
                try
                {
                    AddLauncherCandidate(candidates, p.MainModule.FileName);
                }
                catch { }
            }
        }
        FindShortcutCandidates(candidates);
        if (candidates.Count == 0) return null;
        if (candidates.Count > 1)
        {
            using (var form = new Form())
            using (var list = new ListBox())
            using (var ok = new Button())
            using (var browse = new Button())
            {
                form.Text = "Mods folder / Dossier mods";
                form.ClientSize = new Size(620, 250);
                form.StartPosition = FormStartPosition.CenterScreen;
                form.FormBorderStyle = FormBorderStyle.FixedDialog;
                form.MaximizeBox = false;
                var label = new Label { Text = "Select your launcher / Choisissez votre lanceur" };
                label.SetBounds(14, 12, 585, 22);
                list.SetBounds(14, 38, 590, 150);
                foreach (string candidate in candidates) list.Items.Add(candidate);
                list.SelectedIndex = 0;
                ok.Text = "OK"; ok.DialogResult = DialogResult.OK;
                ok.SetBounds(510, 205, 94, 30);
                browse.Text = "Other folder / Autre dossier";
                browse.DialogResult = DialogResult.Cancel;
                browse.SetBounds(14, 205, 190, 30);
                form.Controls.Add(label); form.Controls.Add(list);
                form.Controls.Add(ok); form.Controls.Add(browse);
                form.AcceptButton = ok;
                return form.ShowDialog() == DialogResult.OK ? list.SelectedItem as string : null;
            }
        }
        foreach (string candidate in candidates) return candidate;
        return null;
    }
    static string Digest(byte[] bytes)
    {
        using (var h = SHA256.Create()) return Convert.ToBase64String(h.ComputeHash(bytes));
    }
    static void AddOptionalMods()
    {
        string record = Path.Combine(Folder, "module-install.txt");
        if (!File.Exists(record)) return;
        string mods = File.ReadAllLines(record)[0];
        if (!Directory.Exists(mods)) return;
        if (MessageBox.Show("Add optional .asi or .dll mods to the detected mods folder?\nAjouter des mods .asi ou .dll au dossier détecté ?", "Discord Presence", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
        using (var picker = new OpenFileDialog())
        {
            picker.Title = "Select mods / Sélectionner des mods";
            picker.Filter = "Mods (*.asi;*.dll)|*.asi;*.dll";
            picker.Multiselect = true;
            if (picker.ShowDialog() != DialogResult.OK) return;
            foreach (string source in picker.FileNames)
            {
                string ext = Path.GetExtension(source).ToLowerInvariant();
                if (ext != ".asi" && ext != ".dll") continue;
                string target = Path.Combine(mods, Path.GetFileName(source));
                if (File.Exists(target)) { MessageBox.Show("Existing mod kept / Mod existant conservé : " + Path.GetFileName(source), "Discord Presence"); continue; }
                File.Copy(source, target, false);
            }
        }
    }
    static string ResolveLauncherMods(string directory, string name)
    {
        string lower = (name ?? "").ToLowerInvariant();
        if (lower.StartsWith("nerr") && Directory.Exists(Path.Combine(directory, "runtime")))
            return Path.Combine(directory, "runtime", "mods");
        if (lower.StartsWith("shadder") && Directory.Exists(Path.Combine(directory, "engine")))
            return Path.Combine(directory, "engine", "mods");
        if (lower.StartsWith("darner"))
        {
            string home = Environment.GetEnvironmentVariable("DARNER_HOME");
            if (!String.IsNullOrEmpty(home) && Path.IsPathRooted(home) && Directory.Exists(home))
                return Path.Combine(home, "mods");
            string local = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "darner");
            if (Directory.Exists(local)) return Path.Combine(local, "mods");
        }
        return Path.Combine(directory, "mods");
    }
    static string ResolveModsSelection(string selected)
    {
        string full = Path.GetFullPath(selected);
        string name = Path.GetFileName(full.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar));
        if (String.Equals(name, "mods", StringComparison.OrdinalIgnoreCase)) return full;
        if (name.StartsWith("nerr", StringComparison.OrdinalIgnoreCase) && Directory.Exists(Path.Combine(full, "runtime")))
            return Path.Combine(full, "runtime", "mods");
        if (name.StartsWith("shadder", StringComparison.OrdinalIgnoreCase) && Directory.Exists(Path.Combine(full, "engine")))
            return Path.Combine(full, "engine", "mods");
        return Path.Combine(full, "mods");
    }
    static void InstallModule(bool update)
    {
        foreach (Process p in Process.GetProcesses())
        {
            using (p)
            {
                try
                {
                    string name = p.ProcessName.ToLowerInvariant();
                    string product = p.MainModule.FileVersionInfo.ProductName ?? "";
                    if (name.StartsWith("game_scarlett_master") || name == "gta6" || name == "gtavi" || name.StartsWith("larp-image") ||
                        product.IndexOf("Grand Theft Auto VI", StringComparison.OrdinalIgnoreCase) >= 0 ||
                        product.IndexOf("Grand Theft Auto 6", StringComparison.OrdinalIgnoreCase) >= 0)
                    { MessageBox.Show("Fermez le jeu puis relancez le setup pour installer le module. L’application reste installée.", "Discord Presence"); return; }
                }
                catch { }
            }
        }
        string record = Path.Combine(Folder, "module-install.txt");
        string mods = update && File.Exists(record) ? File.ReadAllLines(record)[0] : FindMods();
        if (update && mods == null) return;
        if (mods == null)
        {
            using (var picker = new FolderBrowserDialog())
            {
                picker.Description = "Choose the launcher folder or its mods folder / Choisissez le dossier du lanceur ou son dossier mods.";
                if (picker.ShowDialog() != DialogResult.OK) return;
                mods = ResolveModsSelection(picker.SelectedPath);
            }
        }
        if (Path.GetFileName(mods.TrimEnd(Path.DirectorySeparatorChar)).ToLowerInvariant() != "mods")
        { MessageBox.Show("Le dossier choisi doit s’appeler mods. Le module n’a pas été installé.", "Discord Presence"); return; }
        Directory.CreateDirectory(mods);
        byte[] hook = Resource("ViceHook.dll"), module = Resource("DiscordPresenceData.asi");
        string hookPath = Path.Combine(mods, "ViceHook.dll"), modulePath = Path.Combine(mods, "DiscordPresenceData.asi");
        if (File.Exists(hookPath) && !SameFile(hookPath, hook))
        { MessageBox.Show("Une autre version de ViceHook est déjà présente. Elle a été conservée. Le module n’a pas été installé.", "Discord Presence"); return; }
        bool replace = false;
        if (File.Exists(modulePath) && !SameFile(modulePath, module))
        {
            string[] old = File.Exists(record) ? File.ReadAllLines(record) : new string[0];
            replace = old.Length >= 2 && String.Equals(old[0], mods, StringComparison.OrdinalIgnoreCase) &&
                      old[1] == Digest(File.ReadAllBytes(modulePath));
            if (!replace) { MessageBox.Show("Un autre module DiscordPresenceData existe déjà. Il a été conservé.", "Discord Presence"); return; }
        }
        if (!File.Exists(hookPath)) using (var file = new FileStream(hookPath, FileMode.CreateNew)) file.Write(hook, 0, hook.Length);
        if (replace)
        {
            string temp = modulePath + ".new";
            File.WriteAllBytes(temp, module);
            File.Replace(temp, modulePath, modulePath + ".previous");
        }
        else if (!File.Exists(modulePath)) using (var file = new FileStream(modulePath, FileMode.CreateNew)) file.Write(module, 0, module.Length);
        File.WriteAllLines(record, new string[] { mods, Digest(module) });
        File.WriteAllBytes(Path.Combine(Folder, "ViceHook-LICENSE.txt"), Resource("ViceHook-LICENSE.txt"));
        File.WriteAllBytes(Path.Combine(Folder, "ViceHook-NOTICE.md"), Resource("ViceHook-NOTICE.md"));
    }

    [STAThread]
    static void Main(string[] args)
    {
        if (Array.Exists(args, a => a == "--self-test"))
        {
            try
            {
                foreach (string name in new string[] { "DiscordPresence.exe", "DiscordPresenceData.asi", "ViceHook.dll", "ViceHook-LICENSE.txt", "ViceHook-NOTICE.md" })
                    if (Resource(name).Length == 0) throw new InvalidDataException(name);
                if (Languages.Codes.Length != Languages.Names.Length || Languages.Codes.Length < 20) throw new InvalidDataException("Languages");
                foreach (string name in new string[] { "larp", "darner", "victory", "vodka-launcher", "gimzzy", "nerr", "shadder", "bandaid", "minixs" })
                    if (!KnownLauncher(name)) throw new InvalidDataException("Launcher detection");
                string launcher = Path.Combine(Path.GetTempPath(), "ExampleLauncher");
                string expectedMods = Path.Combine(launcher, "mods");
                if (!String.Equals(ResolveModsSelection(launcher), expectedMods, StringComparison.OrdinalIgnoreCase) ||
                    !String.Equals(ResolveModsSelection(expectedMods), expectedMods, StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Mods folder selection");
            }
            catch { Environment.ExitCode = 1; }
            return;
        }
        Application.EnableVisualStyles();
        bool remove = Array.Exists(args, a => a == "--uninstall");
        try
        {
            if (remove)
            {
                if (MessageBox.Show("Supprimer Discord Presence et ses raccourcis ? Les fichiers du jeu et vos mods seront conservés.", "Désinstallation", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
                if (File.Exists(App)) File.Delete(App);
                if (File.Exists(Menu)) File.Delete(Menu);
                if (IsOurDesktopShortcut()) File.Delete(Desktop);
                if (File.Exists(Startup)) File.Delete(Startup);
                using (var root = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Uninstall", true))
                    if (root != null) root.DeleteSubKeyTree("DiscordPresence", false);
                MessageBox.Show("Application désinstallée. Vos mods sont conservés.", "Discord Presence");
                return;
            }
            bool update = Array.Exists(args, a => a == "--update");
            string language = update ? "auto" : ChooseLanguage();
            if (language == null) return;
            if (!update && MessageBox.Show("Install Discord Presence for this Windows account and add the module to the launcher mods folder? Close the game first. No administrator rights are needed.\n\nInstaller Discord Presence pour ce compte Windows et ajouter le module au dossier mods ? Fermez le jeu avant l’installation.", "Discord Presence", MessageBoxButtons.OKCancel, MessageBoxIcon.Information) != DialogResult.OK) return;
            Directory.CreateDirectory(Folder);
            if (!update) File.WriteAllText(Path.Combine(Folder, "language.txt"), language);
            if (File.Exists(App)) File.Copy(App, App + ".previous", true);
            using (Stream input = Assembly.GetExecutingAssembly().GetManifestResourceStream("DiscordPresence.exe"))
            {
                if (input == null) throw new InvalidOperationException("Application absente du programme d’installation.");
                string temp = App + ".new";
                using (var output = File.Create(temp)) input.CopyTo(output);
                if (File.Exists(App)) File.Replace(temp, App, null); else File.Move(temp, App);
            }
            string self = Assembly.GetExecutingAssembly().Location;
            if (!String.Equals(self, Uninstaller, StringComparison.OrdinalIgnoreCase)) File.Copy(self, Uninstaller, true);
            Type shellType = Type.GetTypeFromProgID("WScript.Shell");
            if (shellType == null) throw new InvalidOperationException("Création de raccourci indisponible.");
            dynamic shell = Activator.CreateInstance(shellType);
            dynamic shortcut = shell.CreateShortcut(Menu);
            shortcut.TargetPath = App;
            shortcut.WorkingDirectory = Folder;
            shortcut.Save();
            if (!File.Exists(Desktop) || IsOurDesktopShortcut())
            {
                dynamic desktopShortcut = shell.CreateShortcut(Desktop);
                desktopShortcut.TargetPath = App;
                desktopShortcut.WorkingDirectory = Folder;
                desktopShortcut.IconLocation = App + ",0";
                desktopShortcut.Save();
            }
            dynamic startup = shell.CreateShortcut(Startup);
            startup.TargetPath = App; startup.WorkingDirectory = Folder;
            startup.Arguments = "--background"; startup.Save();
            using (var key = Registry.CurrentUser.CreateSubKey(Key))
            {
                key.SetValue("DisplayName", "Discord Presence");
                key.SetValue("DisplayVersion", BuildVersion.Display);
                key.SetValue("UninstallString", "\"" + Uninstaller + "\" --uninstall");
                key.SetValue("NoModify", 1, RegistryValueKind.DWord);
                key.SetValue("NoRepair", 1, RegistryValueKind.DWord);
            }
            InstallModule(update);
            if (!update) AddOptionalMods();
            if (update) Process.Start(App, "--background");
            else if (MessageBox.Show("Installation terminée. Ouvrir Discord Presence ?", "Discord Presence", MessageBoxButtons.YesNo, MessageBoxIcon.Information) == DialogResult.Yes)
                Process.Start(App);
        }
        catch (Exception e)
        {
            MessageBox.Show("L’opération n’a pas pu être terminée. Fermez Discord Presence puis réessayez.\n\n" + e.Message, "Discord Presence", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }
}
