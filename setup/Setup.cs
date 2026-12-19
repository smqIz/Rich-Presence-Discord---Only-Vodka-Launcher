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
            name.StartsWith("gimzzy") || name.StartsWith("oceandrive") || name.StartsWith("foxhound") ||
            name.StartsWith("larp") || name.StartsWith("darner");
    }
    static readonly System.Collections.Generic.Dictionary<string,string> LoaderDirectories =
        new System.Collections.Generic.Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
    static void AddLauncherCandidate(System.Collections.Generic.HashSet<string> candidates, string executable)
    {
        try
        {
            if (String.IsNullOrEmpty(executable) || !File.Exists(executable)) return;
            string directory = Path.GetDirectoryName(Path.GetFullPath(executable));
            string name = Path.GetFileNameWithoutExtension(executable);
            string mods = ResolveLauncherMods(directory, name);
            if (KnownLauncher(name) || (Directory.Exists(mods) && File.Exists(Path.Combine(mods, "ViceHook.dll"))))
            {
                candidates.Add(mods);
                // Only GIMZZY's larp build is documented to require the optional loader.
                if (directory.IndexOf("gimzzy", StringComparison.OrdinalIgnoreCase) >= 0 ||
                    name.StartsWith("gimzzy", StringComparison.OrdinalIgnoreCase))
                {
                    string program = File.Exists(Path.Combine(directory, "larp.exe")) ? directory : Path.Combine(directory, "bin");
                    if (File.Exists(Path.Combine(program, "larp.exe")))
                    {
                        mods = Path.Combine(program, "mods");
                        candidates.Add(mods);
                        LoaderDirectories[mods] = program;
                    }
                }
            }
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
    static System.Collections.Generic.HashSet<string> FindMods()
    {
        var candidates = new System.Collections.Generic.HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (Process p in Process.GetProcesses())
        {
            using (p)
            {
                try { AddLauncherCandidate(candidates, p.MainModule.FileName); }
                catch { }
            }
        }
        FindShortcutCandidates(candidates);
        string local = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (!String.IsNullOrEmpty(local))
        {
            foreach (string layer in new string[] { "victory", "darner", "larp", "VODKA" })
            {
                string home = Path.Combine(local, layer);
                if (Directory.Exists(home)) candidates.Add(Path.Combine(home, "mods"));
            }
        }
        foreach (string variable in new string[] { "DARNER_HOME", "LARP_MODS_DIR", "VICTORY_HOME" })
        {
            string value = Environment.GetEnvironmentVariable(variable);
            if (String.IsNullOrEmpty(value) || !Path.IsPathRooted(value)) continue;
            if (variable == "LARP_MODS_DIR") candidates.Add(Path.GetFullPath(value));
            else if (Directory.Exists(value)) candidates.Add(Path.Combine(value, "mods"));
        }
        return candidates;
    }
    static System.Collections.Generic.Dictionary<string,string> ReadModuleRecords(string record)
    {
        return ParseModuleRecords(File.Exists(record) ? File.ReadAllLines(record) : new string[0]);
    }
    static System.Collections.Generic.Dictionary<string,string> ParseModuleRecords(string[] lines)
    {
        var result = new System.Collections.Generic.Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
        for (int i = 0; i + 1 < lines.Length; i += 2)
            if (!String.IsNullOrWhiteSpace(lines[i]) && !String.IsNullOrWhiteSpace(lines[i+1]))
                result[lines[i]] = lines[i+1];
        return result;
    }
    static string Digest(byte[] bytes)
    {
        using (var h = SHA256.Create()) return Convert.ToBase64String(h.ComputeHash(bytes));
    }
    static string HexDigest(byte[] bytes)
    {
        using (var h = SHA256.Create()) return BitConverter.ToString(h.ComputeHash(bytes)).Replace("-", "");
    }
    static void InstallOptionalLoader(string mods)
    {
        string program;
        if (!LoaderDirectories.TryGetValue(mods, out program)) return;
        string target = Path.Combine(program, "xinput1_4.dll");
        byte[] loader = Resource("ViceHookLoader.dll");
        if (File.Exists(target))
        {
            if (!SameFile(target, loader))
                MessageBox.Show("Chargeur existant conservé. Vérifiez la compatibilité dans " + program, "Discord Presence");
            return;
        }
        using (var file = new FileStream(target, FileMode.CreateNew)) file.Write(loader, 0, loader.Length);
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
        string localData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (lower.StartsWith("victory") || lower.StartsWith("foxhound"))
        {
            string home = Environment.GetEnvironmentVariable("VICTORY_HOME");
            if (String.IsNullOrEmpty(home) || !Path.IsPathRooted(home)) home = Path.Combine(localData, "victory");
            return Path.Combine(home, "mods");
        }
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
        if (lower.StartsWith("larp") || lower.StartsWith("vodka"))
        {
            string custom = Environment.GetEnvironmentVariable("LARP_MODS_DIR");
            if (!String.IsNullOrEmpty(custom) && Path.IsPathRooted(custom) && String.Equals(Path.GetFileName(custom.TrimEnd('\\')), "mods", StringComparison.OrdinalIgnoreCase))
                return Path.GetFullPath(custom);
            string parent = Directory.GetParent(directory) == null ? directory : Directory.GetParent(directory).FullName;
            foreach (string candidate in new string[] { Path.Combine(parent, "mods"), Path.Combine(directory, "mods"),
                Path.Combine(localData, lower.StartsWith("vodka") ? "VODKA" : "larp", "mods") })
                if (File.Exists(Path.Combine(candidate, "ViceHook.dll"))) return candidate;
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
        var previous = ReadModuleRecords(record);
        if (update) FindMods(); // Refresh loader-directory discovery for registered installations.
        var targets = update
            ? new System.Collections.Generic.HashSet<string>(previous.Keys, StringComparer.OrdinalIgnoreCase)
            : FindMods();
        if (!update) foreach (string known in previous.Keys) if (Directory.Exists(known)) targets.Add(known);
        if (targets.Count == 0 && !update)
        {
            using (var picker = new FolderBrowserDialog())
            {
                picker.Description = "Choose the launcher folder or its mods folder / Choisissez le dossier du lanceur ou son dossier mods.";
                if (picker.ShowDialog() != DialogResult.OK) return;
                targets.Add(ResolveModsSelection(picker.SelectedPath));
            }
        }
        if (targets.Count == 0) return;
        var installed = new System.Collections.Generic.Dictionary<string,string>(previous, StringComparer.OrdinalIgnoreCase);
        byte[] hook = Resource("ViceHook.dll"), module = Resource("DiscordPresenceData.asi");
        foreach (string mods in targets)
        {
            try
            {
                string custom = Environment.GetEnvironmentVariable("LARP_MODS_DIR");
                bool customMods = !String.IsNullOrEmpty(custom) && Path.IsPathRooted(custom) &&
                    String.Equals(Path.GetFullPath(custom).TrimEnd('\\'), mods.TrimEnd('\\'), StringComparison.OrdinalIgnoreCase);
                if (!customMods && !String.Equals(Path.GetFileName(mods.TrimEnd(Path.DirectorySeparatorChar)), "mods", StringComparison.OrdinalIgnoreCase)) continue;
                Directory.CreateDirectory(mods);
                string hookPath = Path.Combine(mods, "ViceHook.dll"), modulePath = Path.Combine(mods, "DiscordPresenceData.asi");
                bool upgradeHook = File.Exists(hookPath) && !SameFile(hookPath, hook) &&
                    HexDigest(File.ReadAllBytes(hookPath)) == "09A195F4CA558CF93AC284F2EFB161A5BD6958C11A4FDE89C2E689F049151541";
                if (File.Exists(hookPath) && !SameFile(hookPath, hook) && !upgradeHook)
                {
                    MessageBox.Show("ViceHook incompatible conservÃ© : " + mods, "Discord Presence");
                    continue;
                }
                bool replace = false;
                if (File.Exists(modulePath) && !SameFile(modulePath, module))
                {
                    string digest;
                    replace = previous.TryGetValue(mods, out digest) && digest == Digest(File.ReadAllBytes(modulePath));
                    if (!replace) { MessageBox.Show("Module existant conservÃ© : " + mods, "Discord Presence"); continue; }
                }
                if (upgradeHook)
                {
                    string tempHook = hookPath + ".new";
                    File.WriteAllBytes(tempHook, hook);
                    File.Replace(tempHook, hookPath, hookPath + ".previous");
                }
                else if (!File.Exists(hookPath)) using (var file = new FileStream(hookPath, FileMode.CreateNew)) file.Write(hook, 0, hook.Length);
                if (replace)
                {
                    string temp = modulePath + ".new";
                    File.WriteAllBytes(temp, module);
                    File.Replace(temp, modulePath, modulePath + ".previous");
                }
                else if (!File.Exists(modulePath)) using (var file = new FileStream(modulePath, FileMode.CreateNew)) file.Write(module, 0, module.Length);
                installed[mods] = Digest(module);
                InstallOptionalLoader(mods);
            }
            catch (IOException e) { MessageBox.Show(mods + "\n" + e.Message, "Discord Presence"); }
            catch (UnauthorizedAccessException e) { MessageBox.Show(mods + "\n" + e.Message, "Discord Presence"); }
        }
        var lines = new System.Collections.Generic.List<string>();
        foreach (var item in installed) { lines.Add(item.Key); lines.Add(item.Value); }
        File.WriteAllLines(record, lines.ToArray());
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
                foreach (string name in new string[] { "DiscordPresence.exe", "DiscordPresenceData.asi", "ViceHook.dll", "ViceHook-LICENSE.txt", "ViceHook-NOTICE.md", "ViceHookLoader.dll" })
                    if (Resource(name).Length == 0) throw new InvalidDataException(name);
                if (Languages.Codes.Length != Languages.Names.Length || Languages.Codes.Length < 20) throw new InvalidDataException("Languages");
                foreach (string name in new string[] { "larp", "darner", "victory", "vodka-launcher", "gimzzy", "nerr", "shadder", "bandaid", "minixs", "foxhound" })
                    if (!KnownLauncher(name)) throw new InvalidDataException("Launcher detection");
                var records = ParseModuleRecords(new string[] { "first", "hash1", "second", "hash2", "incomplete" });
                if (records.Count != 2 || records["FIRST"] != "hash1" || records["second"] != "hash2")
                    throw new InvalidDataException("Multiple launcher records");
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
            if (!update && MessageBox.Show("Install Discord Presence for this account and add the module to all detected compatible launcher mods folders? Close the game first.\n\nInstaller Discord Presence et ajouter le module aux dossiers mods des lanceurs compatibles détectés ? Fermez le jeu avant l’installation.", "Discord Presence", MessageBoxButtons.OKCancel, MessageBoxIcon.Information) != DialogResult.OK) return;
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
