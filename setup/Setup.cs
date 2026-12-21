using System;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Security.Cryptography;
using System.Windows.Forms;
using Microsoft.Win32;
using System.Globalization;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Linq;
using System.Collections.Generic;
using System.Web.Script.Serialization;

internal static class Setup
{
    static readonly string Folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DiscordPresence");
    static readonly string App = Path.Combine(Folder, "DiscordPresence.exe");
    static readonly string Uninstaller = Path.Combine(Folder, "Desinstaller.exe");
    static readonly string Menu = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Programs), "Discord Presence.lnk");
    static readonly string Desktop = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), "GTA VI Discord Presence.lnk");
    static readonly string Startup = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Startup), "Discord Presence.lnk");
    const string Key = @"Software\Microsoft\Windows\CurrentVersion\Uninstall\DiscordPresence";
    static Form progress;
    static Label progressText;
    static bool French { get { return CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "fr"; } }
    static string L(string fr, string en) { return French ? fr : en; }
    static void SetProgress(string text)
    {
        if (progressText == null) return;
        progressText.Text = text;
        progressText.Refresh();
    }
    static Form MakeWindow(string title)
    {
        var form = new Form {
            Text = title, ClientSize = new Size(490, 250), StartPosition = FormStartPosition.CenterScreen,
            FormBorderStyle = FormBorderStyle.FixedDialog, MaximizeBox = false, MinimizeBox = false,
            BackColor = Color.FromArgb(25, 28, 40), ForeColor = Color.White,
            Font = new Font("Segoe UI", 10)
        };
        return form;
    }
    static readonly System.Collections.Generic.HashSet<string> Custom =
        new System.Collections.Generic.HashSet<string>(StringComparer.OrdinalIgnoreCase);
    static string SelectedLauncher = "";
    static string supportedHookHash;
    // Exact module digests extracted from backed-up, verified public MSI releases.
    static readonly HashSet<string> LegacyModuleHashes = new HashSet<string>(StringComparer.OrdinalIgnoreCase) {
        "59FF160DDC44C61519A39B8289520F65A1EE7413C252774EBFA42833113CACE7", // v2.4.44
        "42149DBAF793A0ECBCA0C4F067C5CFC07D87EAD1E126A86196109DFE4EF65AD8", // v2.4.43
        "A7170ABE211B1A5C7CEE572030BA49F77317B06BAA83875A9A379CC72CEAA05E", // v2.4.42
        "EDBBA8E996FB2484E322E10E1A284E8357142DB583C1F8D7E481BAB03E60D0FE", // v2.4.41
        "28FD5CF20DD2212822604E7F69E76D8335803081033057F0177D169C7AB1CBA7", // v2.4.40
        "A27CEAC1F18052A85884548D8B9AC57A8768211F6C058BD9C188BEFFCB374F6E", // v2.4.39
        "50479EBCB37D472EA0EF9A803E4B78165B51789DAC4D5A64E5D68B4282407482", // v2.4.38
        "8F443C817251FF14E46C814EDD8195FF007B4179C5982D5C81B2295204E3046C", // v2.4.37
        "5A24F8EB4331401CBEA95462559913C4A7A4D18F9CDA3AD92C91530605439A2A", // v2.4.36
        "09696599215E8580A512DCE6E8D1EE1248068DA7DD0ECF2932E228370C32106D", // v2.4.35
        "572D88BEBAA868E78C1817B87D458853B5838706C89004597A65F708A02DADF6", // v2.4.34
        "C3ED2D1BB07836DC0DF26DCFEA251EAB8FFC30607B0C083D11C3500C9FBAA374", // v2.4.33
        "2514A50328780F313CB8C990715028BB8D8B4B7896FB0B4A72CD809475C79C37", // v2.4.32
        "F7FC4362BE3E9006B6619053F5900828312CD26762C0B07F53830030AD7A2FE9", // v2.4.31
        "003A5133184F09B16E67F0ABBB692768C079FABB5FC7AD991BA856FFAD04D95C", // v2.4.30
        "443F65E7162594394F5E05CDCC567F774373592DD04702710BEA6D4EB2422C1D", // v2.4.29
        "89557E3B3C37CB89C519F1B198FFDE46A4BAFEADC7A50E429159B6A1C2CA3D0B", // v2.4.28
        "22A672A760C1F561B4036C3459E8DAAEAE48738B0FAFCB17534C69183D1D4FEC", // v2.4.27
        "B07DD1ECE882608215984EF64D1590C2E140805D08406665A38DF323FDE1A869", // v2.4.26
        "C000B8617316C159F3D13E798DC1294B5C7CCDF5EC9E7F72EC4C97BCEB86406C", // v2.4.25
        "B3B117F8D93FB1C3D67430093C5C2B0B97804D7D151E6B7ACA1B1D785C5AB8D3", // v2.4.24
        "4997E3F149EF5AB19AA960EC0606487154181142B9196291A6A84CF565B24E1A", // v2.4.23
        "55155B86AAC056B893C0FA2E2FADBD165ACA08E5CE296ECF9361C7BEEFEE963E", // v2.4.22
        "79F37D27BCD1EEF8C593734C0EA4117AA50AFC49CAB58A5E680AEA39D1DB7E0D", // v2.4.21
        "B4C406819BF1F862A764DD0ACAF929163D182F0DA3532712AC359D49204B94D8", // v2.4.20
        "C32CC98A38C88853574687FF7D208F5EB7039D964E7A24844D948663DC6EB68C", // v2.4.19
        "EE46217636449641434F97FD0A6429760C649F23DBE4F615DAAA0CE7FEC9E911", // v2.4.18
        "A10FCB5C98D476FD367E7931D3122EAC85A3A5AB8F06DCBE961D26D9C43B8182", // v2.4.17
        "DBB5AFAFD43344736BE13CE38530D0F28159F330241661BEEDF526C2E7FD504B", // v2.4.16
        "F681BB63941A512A4A05FB78EC65ACE984923EA67732C36E0A7608355ECC1D59", // v2.4.15
        "F99549A7BA6477142AAD571F75B864E67E1BDB3AD4C0352BE4D45829192F372E", // v2.4.14
        "21EDCB19EC40A2C3B3D0F8F3F9302A9365D5450C4658A0F0ECEE4153993390CB", // v2.4.13
        "EC15F6ABC91A17A5BBB18A324DDF60396938CBAC3315DC54B9C3C179736D2C19", // v2.4.12
        "16E77A4A9A21E839CBBD2B6DB1CB54774319A3AFCBDC20E676310005A778F6E9", // v2.4.11
        "01EEFA2C81032565DD089155555C03155E0B35FFB745CE19EEC23FD24620D564", // v2.4.10
        "7082025501A0A2E52C1ADC6EB4423A24E07177506C4F2F239BB12EDA35528EF0", // v2.4.9
        "997CEA9B2537B9949CA8708B59FD88BFA740D3A70D28324AE63F0F82CEEB867A", // v2.4.8
        "EBDBBA53C41F7812B2BD119F7865627A1840A287DDE6496BBB21CD4CDD44C59B", // v2.4.7
        "F5C4706C59640163020ECEF8FD670AAB949AB4A765CA5C44E5F44945209644DF", // v2.4.6
        "37BB4695A1149914F71C34B7162F16A584A6D0820E7EA37DF0F244DD31A1F059", // v2.4.5
        "C39DAD07BA4F89A68F63EBAA99E454F1BD89282E2F557DD529D24B1F942DB4C5", // v2.4.4
        "8475655D2E3EEE7E37FCE0F71EB5124C7C2E31B7D5F4E3533CC056CE51522782", // v2.4.3
        "D906B51BE3E89463EFAED63042BD078D3D1B5E5ADE65B33151BC6B2500B552F9", // v3.0.0
        "0F2B08103F1DF5998903CC6F0DB257ECAB4946EB80F8E70406AC4FFDDC28FA9A", // v3.0.1
        "F1084D3AE7E5D7E3BAD4D5E601ECBB2E180CE3A90B797F2944CA72CF370E38B5", // v3.0.2
        "E45AD4494B06977FBB0DF15BD3F860DFECDB9A98EEAEA3317C4AB587C0E99286", // validated 3.1.0 test module
        "D3F83E705F2A4FECCD61459C1E007FC1BCD397502B24F733864B27EE999541B5", // validated 3.1.0 personalization candidate
        "B0FD28BBD18C2FDE55B04600474DF118A5E842CCA0DE5D51133A37CA6960E274", // tested 3.0.1 candidate
        "782D5456D65FBAACBC2B07B76BC5A97C948C3C308DC00DDE63AE2A16E444A928", // local workout diagnostic
    };
    static bool IsOwnedModule(string mods, byte[] module, Dictionary<string,string> records)
    {
        string recorded;
        return (records.TryGetValue(mods, out recorded) && recorded == Digest(module)) ||
            LegacyModuleHashes.Contains(HexDigest(module));
    }
    static bool CanConfigure(string mods)
    {
        string hook = Path.Combine(mods, "ViceHook.dll");
        try {
            string modulePath = Path.Combine(mods, "DiscordPresenceData.asi");
            if (File.Exists(modulePath)) {
                byte[] module = File.ReadAllBytes(modulePath);
                if (!IsOwnedModule(mods, module, ReadModuleRecords(Path.Combine(Folder, "module-install.txt"))) &&
                    !SameFile(modulePath, Resource("DiscordPresenceData.asi"))) return false;
            }
            if (!File.Exists(hook)) return LoaderDirectories.ContainsKey(mods) || NativeLoaderDirectories.Contains(mods);
            if (supportedHookHash == null) supportedHookHash = HexDigest(Resource("ViceHook.dll"));
            string hash = HexDigest(File.ReadAllBytes(hook));
            return hash == supportedHookHash || hash == "09A195F4CA558CF93AC284F2EFB161A5BD6958C11A4FDE89C2E689F049151541";
        }
        catch (IOException) { return false; }
        catch (UnauthorizedAccessException) { return false; }
    }
    static string LauncherLabel(string mods)
    {
        string name;
        if (LauncherNames.TryGetValue(mods, out name)) return name;
        var parent = Directory.GetParent(mods);
        if (parent == null) return mods;
        if ((parent.Name.Equals("runtime", StringComparison.OrdinalIgnoreCase) ||
             parent.Name.Equals("engine", StringComparison.OrdinalIgnoreCase) ||
             parent.Name.Equals("bin", StringComparison.OrdinalIgnoreCase)) && parent.Parent != null)
            parent = parent.Parent;
        return parent.Name;
    }
    static bool ConfirmInstall(bool configure = false)
    {
        ShowProgress(L("Recherche des lanceurs", "Searching for launchers"));
        var candidates = FindMods();
        CloseProgress();
        using (var form = MakeWindow("Discord Presence"))
        {
            form.ClientSize = new Size(760, 480);
            var title = new Label { Text = L("Choisir un lanceur", "Choose a launcher"), Font = new Font("Segoe UI", 22, FontStyle.Bold),
                AutoSize = true, Left = 24, Top = 20 };
            var description = new Label {
                Text = configure
                    ? L("Choisissez le lanceur que vous souhaitez ajouter. Les autres installations sont conservées.",
                        "Choose the launcher you want to add. Existing installations are kept.")
                    : L("Choisissez votre lanceur. Vous pouvez aussi indiquer son exécutable ou son dossier.",
                        "Choose your launcher. You can also browse to its executable or folder."),
                Left = 26, Top = 72, Width = 700, Height = 46, ForeColor = Color.FromArgb(215, 218, 234)
            };
            var list = new ListView { Left = 26, Top = 124, Width = 708, Height = 187,
                View = View.Details, MultiSelect = false, FullRowSelect = true, HideSelection = false,
                BackColor = Color.FromArgb(35, 38, 53), ForeColor = Color.White };
            list.Columns.Add(L("Lanceur", "Launcher"), 190);
            list.Columns.Add(L("Compatibilité", "Compatibility"), 154);
            list.Columns.Add(L("Dossier", "Folder"), 360);
            var selection = new Label { Left = 26, Top = 318, Width = 708, Height = 44,
                ForeColor = Color.FromArgb(215, 218, 234), AutoEllipsis = true };
            string selectionFile = Path.Combine(Folder, "selected-launcher.txt");
            string previousSelection = File.Exists(selectionFile) ? File.ReadAllText(selectionFile).Trim() : null;
            var install = new Button { Text = configure ? L("Configurer", "Configure") : L("Continuer", "Continue"),
                Left = 610, Top = 426, Width = 124, Height = 34, FlatStyle = FlatStyle.Flat,
                BackColor = Color.FromArgb(93, 82, 205), ForeColor = Color.White, Enabled = false };
            Action showSelection = delegate {
                string path = list.SelectedItems.Count == 1 ? (string)list.SelectedItems[0].Tag : "";
                bool ready = path.Length > 0 && CanConfigure(path);
                install.Enabled = ready;
                selection.Text = path.Length == 0 ? L("Sélectionnez un lanceur disponible dans la liste.", "Select an available launcher from the list.")
                    : ready ? path : L("Chargeur ou module incompatible. Vérifiez le dossier du lanceur.", "Loader or module incompatible. Check the launcher folder.") + "\n" + path;
            };
            Action<string, bool> add = delegate(string path, bool select) {
                var existing = list.Items.Cast<ListViewItem>().FirstOrDefault(item =>
                    String.Equals((string)item.Tag, path, StringComparison.OrdinalIgnoreCase));
                if (existing != null) {
                    if (select) { existing.Selected = true; existing.EnsureVisible(); }
                    return;
                }
                bool ready = CanConfigure(path);
                var row = new ListViewItem(LauncherLabel(path)) { Tag = path };
                row.SubItems.Add(ready ? L("Prêt", "Ready") : L("À vérifier", "Check loader"));
                row.SubItems.Add(path);
                list.Items.Add(row);
                if (select) { row.Selected = true; row.EnsureVisible(); }
            };
            Action refresh = delegate {
                string keep = list.SelectedItems.Count == 1 ? (string)list.SelectedItems[0].Tag : previousSelection;
                list.BeginUpdate();
                try {
                    list.Items.Clear();
                    foreach (string path in candidates.OrderByDescending(CanConfigure).ThenBy(p => LauncherLabel(p), StringComparer.OrdinalIgnoreCase))
                        add(path, String.Equals(keep, path, StringComparison.OrdinalIgnoreCase));
                    var ready = list.Items.Cast<ListViewItem>().Where(item => CanConfigure((string)item.Tag)).ToArray();
                    var active = ready.Where(item => RunningLauncherFolders.Contains((string)item.Tag)).ToArray();
                    if (list.SelectedItems.Count == 0 && active.Length == 1) active[0].Selected = true;
                    else if (list.SelectedItems.Count == 0 && ready.Length == 1) ready[0].Selected = true;
                } finally { list.EndUpdate(); }
                showSelection();
            };
            list.SelectedIndexChanged += delegate { showSelection(); };
            var browse = new Button { Text = L("Choisir un dossier…", "Choose folder…"), Left = 26, Top = 373, Width = 174, Height = 34 };
            browse.Click += delegate {
                using (var picker = new FolderBrowserDialog()) {
                    picker.Description = L("Sélectionnez le dossier du lanceur ou son dossier mods.", "Select the launcher folder or its mods folder.");
                    if (picker.ShowDialog(form) != DialogResult.OK) return;
                    foreach (string path in RegisterManualSelection(picker.SelectedPath).OrderBy(CanConfigure)) {
                        Custom.Add(path); candidates.Add(path); add(path, true);
                    }
                    refresh();
                }
            };
            var executable = new Button { Text = L("Choisir un launcher…", "Choose launcher…"), Left = 210, Top = 373, Width = 174, Height = 34 };
            executable.Click += delegate {
                using (var picker = new OpenFileDialog()) {
                    picker.Title = L("Sélectionnez l’exécutable du lanceur", "Select the launcher executable");
                    picker.Filter = L("Applications (*.exe)|*.exe", "Applications (*.exe)|*.exe");
                    picker.CheckFileExists = true;
                    if (picker.ShowDialog(form) != DialogResult.OK) return;
                    foreach (string path in RegisterManualSelection(picker.FileName).OrderBy(CanConfigure)) {
                        Custom.Add(path); candidates.Add(path); add(path, true);
                    }
                    refresh();
                }
            };
            var rescan = new Button { Text = L("Actualiser la liste", "Rescan launchers"), Left = 394, Top = 373, Width = 162, Height = 34 };
            rescan.Click += delegate { candidates.UnionWith(FindMods()); refresh(); };
            install.Click += delegate {
                if (!install.Enabled || list.SelectedItems.Count != 1) return;
                SelectedLauncher = (string)list.SelectedItems[0].Tag;
                if (CanConfigure(SelectedLauncher)) form.DialogResult = DialogResult.OK;
            };
            list.DoubleClick += delegate { if (install.Enabled) install.PerformClick(); };
            var skip = new Button { Text = L("Continuer sans lanceur", "Continue without launcher"), Left = 26, Top = 426, Width = 200, Height = 34, Visible = !configure };
            skip.Click += delegate { SelectedLauncher = ""; form.DialogResult = DialogResult.OK; };
            var cancel = new Button { Text = L("Annuler", "Cancel"), DialogResult = DialogResult.Cancel,
                Left = 502, Top = 426, Width = 98, Height = 34 };
            form.Controls.AddRange(new Control[] { title, description, list, selection, browse, executable, rescan, skip, install, cancel });
            form.AcceptButton = install; form.CancelButton = cancel;
            SelectedLauncher = "";
            form.Shown += delegate { refresh(); };
            return form.ShowDialog() == DialogResult.OK;
        }
    }
    static void ShowProgress(string title)
    {
        progress = MakeWindow(title);
        progress.ClientSize = new Size(490, 130);
        progress.ControlBox = false;
        progressText = new Label { Text = title, Left = 24, Top = 22, Width = 440, Height = 35 };
        var bar = new ProgressBar { Left = 24, Top = 72, Width = 440, Height = 16, Style = ProgressBarStyle.Marquee };
        progress.Controls.Add(progressText); progress.Controls.Add(bar);
        progress.Show(); progress.Refresh();
    }
    static void CloseProgress()
    {
        if (progress != null) { progress.Close(); progress.Dispose(); progress = null; progressText = null; }
    }
    static void ShowInstalled(bool moduleReady)
    {
        using (var form = MakeWindow("Discord Presence"))
        {
            var title = new Label { Text = L("Application installée", "Application installed"),
                Font = new Font("Segoe UI", 19, FontStyle.Bold), AutoSize = true, Left = 24, Top = 20 };
            string message = moduleReady
                ? L("Les modules compatibles ont été configurés.", "Compatible modules have been configured.")
                : L("Aucun module compatible n’a pu être configuré pour tous les lanceurs. La présence générale reste disponible.",
                    "A compatible module could not be configured for every launcher. General presence remains available.");
            var text = new Label { Text = message + "\n\n" + L("Discord Presence va s’ouvrir.", "Discord Presence will open."),
                Left = 26, Top = 76, Width = 440, Height = 105 };
            var done = new Button { Text = L("Terminer", "Finish"), DialogResult = DialogResult.OK,
                Left = 330, Top = 198, Width = 134, Height = 34, FlatStyle = FlatStyle.Flat };
            form.Controls.AddRange(new Control[] { title, text, done }); form.AcceptButton = done;
            form.ShowDialog();
        }
    }
    static void Log(string message)
    {
        try
        {
            Directory.CreateDirectory(Folder);
            File.AppendAllText(Path.Combine(Folder, "install-log.txt"),
                DateTime.Now.ToString("s") + " " + message + Environment.NewLine);
        }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
    }
    static bool WaitForGameExit()
    {
        if (!GameIsRunning()) return true;
        using (var form = new Form())
        using (var timer = new System.Windows.Forms.Timer())
        {
            form.Text = "Discord Presence · Mise à jour";
            form.ClientSize = new Size(440, 125);
            form.StartPosition = FormStartPosition.CenterScreen;
            form.FormBorderStyle = FormBorderStyle.FixedDialog;
            form.MaximizeBox = false;
            var label = new Label { Text = "Fermez GTA VI pour continuer automatiquement.\nClose GTA VI to continue automatically.", AutoSize = true, Left = 16, Top = 18 };
            var cancel = new Button { Text = "Annuler / Cancel", Left = 302, Top = 78, Width = 120, DialogResult = DialogResult.Cancel };
            form.Controls.Add(label); form.Controls.Add(cancel); form.CancelButton = cancel;
            timer.Interval = 1500;
            timer.Tick += delegate { if (!GameIsRunning()) { timer.Stop(); form.DialogResult = DialogResult.OK; } };
            timer.Start();
            return form.ShowDialog() == DialogResult.OK;
        }
    }
    static void OpenApp()
    {
        if (!File.Exists(App)) return;
        Process.Start(new ProcessStartInfo { FileName = App, WorkingDirectory = Folder, UseShellExecute = true });
    }
    static bool IsOurDesktopShortcut()
    {
        return IsOurShortcut(Desktop);
    }
    static bool IsOurShortcut(string path)
    {
        if (!File.Exists(path)) return false;
        try
        {
            Type shellType = Type.GetTypeFromProgID("WScript.Shell");
            if (shellType == null) return false;
            dynamic shell = Activator.CreateInstance(shellType);
            dynamic shortcut = shell.CreateShortcut(path);
            return String.Equals((string)shortcut.TargetPath, App, StringComparison.OrdinalIgnoreCase);
        }
        catch (Exception) { return false; }
    }
    static byte[] Resource(string name)
    {
        using (var stream = Assembly.GetExecutingAssembly().GetManifestResourceStream(name + ".gz"))
        using (var buffer = new MemoryStream())
        {
            if (stream == null) {
                string payload = name == "DiscordPresence.exe" ? Path.Combine(AppDomain.CurrentDomain.BaseDirectory, name) : Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "payload", name);
                if (!File.Exists(payload)) throw new InvalidOperationException("Ressource absente : " + name);
                return File.ReadAllBytes(payload);
            }
            using (var compressed = new GZipStream(stream, CompressionMode.Decompress)) compressed.CopyTo(buffer);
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
        return name.StartsWith("vodka") || name.StartsWith("victory") || name.StartsWith("v1ctory") ||
            name.StartsWith("americas") || name.StartsWith("revive") || name.StartsWith("kerosene") ||
            name.StartsWith("nerr") ||
            name.StartsWith("shadder") || name.StartsWith("bandaid") || name.StartsWith("minixs") ||
            name.StartsWith("gimzzy") || name.StartsWith("oceandrive") || name.StartsWith("foxhound") ||
            name.StartsWith("larp") || name.StartsWith("darner") || name.StartsWith("tequila") ||
            name.StartsWith("gimmzy") || name.StartsWith("cnf") || name.StartsWith("linkoarts") ||
            name.StartsWith("kestrel") || name.StartsWith("sixmoon") || name.StartsWith("vesper") ||
            name.StartsWith("jaxe") || name.StartsWith("ravana") || name.StartsWith("tequesta") ||
            name.StartsWith("nvictory") || name.StartsWith("port-gellhorn") || name.StartsWith("portgellhorn") ||
            name.StartsWith("sixth-star") || name.StartsWith("sixthstar") || name.StartsWith("victoryx") ||
            name.StartsWith("minivi") || name.StartsWith("vividia") || name.StartsWith("victibard");
    }
    static readonly System.Collections.Generic.Dictionary<string,string> LoaderDirectories =
        new System.Collections.Generic.Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
    // Documented ViceHook layer layouts load DLL/ASI files from their mods directory.
    static readonly HashSet<string> NativeLoaderDirectories = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
    static readonly HashSet<string> RunningLauncherFolders = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
    static bool HasDocumentedNativeLoader(string name)
    {
        string lower = name.ToLowerInvariant();
        return lower.StartsWith("victory") || lower.StartsWith("v1ctory") ||
            lower.StartsWith("foxhound") || lower.StartsWith("darner") ||
            lower.StartsWith("larp") || lower.StartsWith("vodka") || lower.StartsWith("nerr") ||
            lower.StartsWith("tequila") || lower.StartsWith("oceandrive") || lower.StartsWith("minixs") ||
            lower.StartsWith("shadder") || lower.Equals("ravana") || lower.StartsWith("ravana-");
    }
    static readonly System.Collections.Generic.Dictionary<string,string> LauncherNames =
        new System.Collections.Generic.Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
    static IEnumerable<string> ManualModsCandidates(string selection)
    {
        string full = Path.GetFullPath(selection);
        if (!String.Equals(full, Path.GetPathRoot(full), StringComparison.OrdinalIgnoreCase))
            full = full.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
        bool executable = File.Exists(full) && Path.GetExtension(full).Equals(".exe", StringComparison.OrdinalIgnoreCase);
        string directory = executable ? Path.GetDirectoryName(full) : full;
        if (String.Equals(Path.GetFileName(directory), "mods", StringComparison.OrdinalIgnoreCase)) {
            yield return directory;
            yield break;
        }
        string preferred = executable ? ResolveLauncherMods(directory, Path.GetFileNameWithoutExtension(full))
            : ResolveModsSelection(directory);
        var choices = new System.Collections.Generic.HashSet<string>(StringComparer.OrdinalIgnoreCase) { preferred };
        foreach (string layout in new[] {"mods", "runtime\\mods", "engine\\mods", "bin\\mods"}) {
            string path = Path.Combine(directory, layout);
            if (Directory.Exists(path)) choices.Add(path);
        }
        foreach (string path in choices) yield return path;
    }
    static IEnumerable<string> RegisterManualSelection(string selection)
    {
        var candidates = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        if (File.Exists(selection)) AddLauncherCandidate(candidates, selection);
        else {
            string directory = Path.GetFullPath(selection);
            bool mods = Path.GetFileName(directory.TrimEnd('\\')).Equals("mods", StringComparison.OrdinalIgnoreCase);
            if (mods) {
                var parent = Directory.GetParent(directory);
                if (parent != null) InspectLauncherDirectory(parent.FullName, candidates);
                if (parent != null && parent.Parent != null) InspectLauncherDirectory(parent.Parent.FullName, candidates);
                candidates.Clear(); // The user selected this exact mods directory.
            } else InspectLauncherDirectory(directory, candidates);
        }
        foreach (string path in ManualModsCandidates(selection)) candidates.Add(path);
        return candidates;
    }
    static void AddLauncherCandidate(System.Collections.Generic.HashSet<string> candidates, string executable, bool running = false)
    {
        try
        {
            if (String.IsNullOrEmpty(executable) || !File.Exists(executable)) return;
            string directory = Path.GetDirectoryName(Path.GetFullPath(executable));
            string name = Path.GetFileNameWithoutExtension(executable);
            bool known = KnownLauncher(name);
            bool needsOptionalLoader = directory.IndexOf("gimzzy", StringComparison.OrdinalIgnoreCase) >= 0 ||
                directory.IndexOf("gimmzy", StringComparison.OrdinalIgnoreCase) >= 0 ||
                name.StartsWith("gimzzy", StringComparison.OrdinalIgnoreCase) || name.StartsWith("gimmzy", StringComparison.OrdinalIgnoreCase) ||
                name.StartsWith("bandaid", StringComparison.OrdinalIgnoreCase);
            string[] paths = ManualModsCandidates(executable).ToArray();
            if (known || paths.Any(p => File.Exists(Path.Combine(p, "ViceHook.dll"))))
            {
                foreach (string path in paths)
                    if (known || File.Exists(Path.Combine(path, "ViceHook.dll"))) {
                        candidates.Add(path);
                        LauncherNames[path] = name;
                        if (running) RunningLauncherFolders.Add(path);
                        if (!needsOptionalLoader && HasDocumentedNativeLoader(name) &&
                            (!name.StartsWith("tequila", StringComparison.OrdinalIgnoreCase) || File.Exists(Path.Combine(Path.GetDirectoryName(path), "tequila.exe"))) &&
                            String.Equals(path, ResolveLauncherMods(directory, name), StringComparison.OrdinalIgnoreCase))
                            NativeLoaderDirectories.Add(path);
                    }
                // GIMZZY and bandaid require the optional loader in their documented layouts.
                if (needsOptionalLoader)
                {
                    bool bandaid = name.StartsWith("bandaid", StringComparison.OrdinalIgnoreCase);
                    string program = bandaid || File.Exists(Path.Combine(directory, "larp.exe")) ? directory : Path.Combine(directory, "bin");
                    if (bandaid || File.Exists(Path.Combine(program, "larp.exe")))
                    {
                        string mods = Path.Combine(program, "mods");
                        candidates.Add(mods);
                        LoaderDirectories[mods] = program;
                        LauncherNames[mods] = name;
                        if (running) RunningLauncherFolders.Add(mods);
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
    // Search only launcher executables in known installation locations.
    // Never install into a game directory merely because it contains the game.
    static void InspectLauncherDirectory(string directory, System.Collections.Generic.HashSet<string> candidates)
    {
        if (String.IsNullOrEmpty(directory) || !Directory.Exists(directory)) return;
        try
        {
            foreach (string sub in new string[] { "", "bin", "launcher" })
            {
                string path = Path.Combine(directory, sub);
                if (!Directory.Exists(path) || (File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0) continue;
                bool compatibleFolder = false;
                foreach (string layout in new[] {"mods", "runtime\\mods", "engine\\mods", "bin\\mods"}) {
                    string mods = Path.Combine(path, layout);
                    if (File.Exists(Path.Combine(mods, "ViceHook.dll"))) {
                        compatibleFolder = true;
                        candidates.Add(mods);
                    }
                }
                foreach (string exe in Directory.GetFiles(path, "*.exe"))
                    if (KnownLauncher(Path.GetFileNameWithoutExtension(exe)) || compatibleFolder)
                        AddLauncherCandidate(candidates, exe);
            }
        }
        catch (IOException) { }
        catch (UnauthorizedAccessException) { }
        catch (ArgumentException) { }
    }
    static void FindInstalledLaunchers(System.Collections.Generic.HashSet<string> candidates)
    {
        foreach (RegistryHive hive in new RegistryHive[] { RegistryHive.CurrentUser, RegistryHive.LocalMachine })
        foreach (RegistryView view in new RegistryView[] { RegistryView.Registry64, RegistryView.Registry32 })
        {
            try
            {
                using (var root = RegistryKey.OpenBaseKey(hive, view))
                using (var uninstall = root.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Uninstall"))
                {
                    if (uninstall == null) continue;
                    foreach (string name in uninstall.GetSubKeyNames())
                        using (var entry = uninstall.OpenSubKey(name))
                            if (entry != null) InspectLauncherDirectory(entry.GetValue("InstallLocation") as string, candidates);
                }
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
        }
        foreach (Environment.SpecialFolder folder in new Environment.SpecialFolder[] {
            Environment.SpecialFolder.ProgramFiles, Environment.SpecialFolder.ProgramFilesX86,
            Environment.SpecialFolder.LocalApplicationData, Environment.SpecialFolder.DesktopDirectory })
        {
            string root = Environment.GetFolderPath(folder);
            if (String.IsNullOrEmpty(root) || !Directory.Exists(root)) continue;
            try
            {
                foreach (string directory in Directory.GetDirectories(root))
                {
                    string name = Path.GetFileName(directory).ToLowerInvariant();
                    if (KnownLauncher(name) || name.StartsWith("vodka") || name.StartsWith("gimzzy"))
                        InspectLauncherDirectory(directory, candidates);
                }
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
        }
    }
    static void FindPortableLaunchers(string root, System.Collections.Generic.HashSet<string> candidates)
    {
        if (String.IsNullOrEmpty(root) || !Directory.Exists(root)) return;
        var pending = new System.Collections.Generic.Queue<System.Tuple<string, int>>();
        pending.Enqueue(System.Tuple.Create(root, 0));
        int visited = 0;
        while (pending.Count > 0 && visited++ < 180) {
            var item = pending.Dequeue();
            try {
                if ((File.GetAttributes(item.Item1) & FileAttributes.ReparsePoint) != 0) continue;
                InspectLauncherDirectory(item.Item1, candidates);
                if (item.Item2 >= 4) continue;
                foreach (string path in Directory.GetDirectories(item.Item1)) {
                    if (pending.Count >= 180) break;
                    string name = Path.GetFileName(path);
                    if (name.StartsWith(".") || name.Equals("node_modules", StringComparison.OrdinalIgnoreCase) ||
                        name.Equals("mods", StringComparison.OrdinalIgnoreCase)) continue;
                    pending.Enqueue(System.Tuple.Create(path, item.Item2 + 1));
                }
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
        }
    }
    static System.Collections.Generic.HashSet<string> FindMods()
    {
        var candidates = new System.Collections.Generic.HashSet<string>(StringComparer.OrdinalIgnoreCase);
        RunningLauncherFolders.Clear();
        foreach (Process p in Process.GetProcesses())
        {
            using (p)
            {
                try { AddLauncherCandidate(candidates, p.MainModule.FileName, true); }
                catch { }
            }
        }
        FindShortcutCandidates(candidates);
        FindInstalledLaunchers(candidates);
        string tequila = ReadTequilaEngine(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "app.tequila.launcher", "launcher-config.json"));
        if (tequila != null) AddLauncherCandidate(candidates, tequila);
        foreach (string root in new[] {
            Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory),
            Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Downloads"),
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Games") })
            FindPortableLaunchers(root, candidates);
        string customFile = Path.Combine(Folder, "custom-locations.txt");
        if (File.Exists(customFile))
            foreach (string custom in File.ReadAllLines(customFile))
                if (Path.IsPathRooted(custom) && Directory.Exists(custom))
                    foreach (string path in RegisterManualSelection(custom)) candidates.Add(path);
        string selectionFile = Path.Combine(Folder, "selected-launcher.txt");
        if (File.Exists(selectionFile)) {
            string saved = File.ReadAllText(selectionFile).Trim();
            if (Path.IsPathRooted(saved) && Directory.Exists(saved)) candidates.Add(saved);
        }
        foreach (string managed in ReadModuleRecords(Path.Combine(Folder, "module-install.txt")).Keys)
            if (Path.IsPathRooted(managed) && Directory.Exists(managed)) candidates.Add(managed);
        string local = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (!String.IsNullOrEmpty(local))
        {
            foreach (string layer in new string[] { "victory", "darner", "larp", "VODKA", "Ravana" })
            {
                string home = Path.Combine(local, layer);
                if (Directory.Exists(home)) {
                    string mods = Path.Combine(home, "mods");
                    candidates.Add(mods);
                    NativeLoaderDirectories.Add(mods);
                }
            }
        }
        foreach (string variable in new string[] { "DARNER_HOME", "LARP_MODS_DIR", "VICTORY_HOME" })
        {
            string value = Environment.GetEnvironmentVariable(variable);
            if (String.IsNullOrEmpty(value) || !Path.IsPathRooted(value)) continue;
            string mods = variable == "LARP_MODS_DIR" ? Path.GetFullPath(value) : Path.Combine(value, "mods");
            if (variable == "LARP_MODS_DIR" || Directory.Exists(value)) {
                candidates.Add(mods);
                NativeLoaderDirectories.Add(mods);
            }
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
    static void InstallOptionalLoader(string mods, bool quiet)
    {
        string program;
        if (!LoaderDirectories.TryGetValue(mods, out program)) return;
        string target = Path.Combine(program, "xinput1_4.dll");
        byte[] loader = Resource("ViceHookLoader.dll");
        if (File.Exists(target))
        {
            if (!SameFile(target, loader))
            {
                Log("Existing loader preserved: " + program);
                if (!quiet) MessageBox.Show("Chargeur existant conservé. Vérifiez la compatibilité dans " + program, "Discord Presence");
            }
            return;
        }
        using (var file = new FileStream(target, FileMode.CreateNew)) file.Write(loader, 0, loader.Length);
    }
    static string ResolveLauncherMods(string directory, string name)
    {
        string lower = (name ?? "").ToLowerInvariant();
        string localData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (lower.StartsWith("tequila")) {
            string engine = Path.Combine(directory, "tequila.exe");
            if (!File.Exists(engine)) engine = ReadTequilaEngine(Path.Combine(directory, "launcher-config.json")) ??
                ReadTequilaEngine(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "app.tequila.launcher", "launcher-config.json"));
            return Path.Combine(engine != null && File.Exists(engine) ? Path.GetDirectoryName(engine) : directory, "mods");
        }
        if (lower.Equals("ravana") || lower.StartsWith("ravana-")) {
            string beside = Path.Combine(directory, "mods");
            string userMods = Path.Combine(localData, "Ravana", "mods");
            return Directory.Exists(userMods) && !Directory.Exists(beside) ? userMods : beside;
        }
        if (lower.StartsWith("victory") || lower.StartsWith("v1ctory") || lower.StartsWith("foxhound") || lower.StartsWith("oceandrive"))
        {
            string home = Environment.GetEnvironmentVariable("VICTORY_HOME");
            if (String.IsNullOrEmpty(home) || !Path.IsPathRooted(home)) home = Path.Combine(localData, "victory");
            return Path.Combine(home, "mods");
        }
        if (lower.StartsWith("nerr") && Directory.Exists(Path.Combine(directory, "runtime")))
            return Path.Combine(directory, "runtime", "mods");
        if (lower.StartsWith("shadder") && Directory.Exists(Path.Combine(directory, "engine")))
            return Path.Combine(directory, "engine", "mods");
        if (lower.StartsWith("minixs")) return Path.Combine(localData, "larp", "mods");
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
    static string ReadTequilaEngine(string config)
    {
        try {
            if (!File.Exists(config) || new FileInfo(config).Length > 1024 * 1024) return null;
            var root = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(File.ReadAllText(config));
            object value;
            if (root == null || !root.TryGetValue("paths", out value)) return null;
            var paths = value as Dictionary<string, object>;
            if (paths == null || !paths.TryGetValue("larpExe", out value)) return null;
            string engine = value as string;
            return engine != null && Path.IsPathRooted(engine) && Path.GetFileName(engine).Equals("tequila.exe", StringComparison.OrdinalIgnoreCase) && File.Exists(engine)
                ? Path.GetFullPath(engine) : null;
        } catch (IOException) { return null; }
        catch (UnauthorizedAccessException) { return null; }
        catch (ArgumentException) { return null; }
        catch (InvalidOperationException) { return null; }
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
    static readonly System.Collections.Generic.Dictionary<int, string> GameProductCache =
        new System.Collections.Generic.Dictionary<int, string>();
    static bool GameIsRunning()
    {
        var seen = new System.Collections.Generic.HashSet<int>();
        foreach (Process p in Process.GetProcesses())
        {
            using (p)
            {
                try
                {
                    seen.Add(p.Id);
                    string name = p.ProcessName.ToLowerInvariant();
                    if (name.StartsWith("game_scarlett_master") || name == "gta6" || name == "gtavi" ||
                        name.StartsWith("gta6_") || name.StartsWith("gtavi_") || name.StartsWith("larp-image"))
                        return true;
                    string window = p.MainWindowTitle ?? "";
                    if (KnownLauncher(name) &&
                        ((window.IndexOf("fps", StringComparison.OrdinalIgnoreCase) >= 0 &&
                          (window.IndexOf("ms/frame", StringComparison.OrdinalIgnoreCase) >= 0 ||
                           window.IndexOf("draws/frame", StringComparison.OrdinalIgnoreCase) >= 0)) ||
                         window.Equals("Grand Theft Auto VI", StringComparison.OrdinalIgnoreCase) ||
                         window.Equals("GTA VI", StringComparison.OrdinalIgnoreCase)))
                        return true;
                    string product;
                    string cached;
                    if (!GameProductCache.TryGetValue(p.Id, out cached) || !cached.StartsWith(name + ":", StringComparison.Ordinal))
                    {
                        product = p.MainModule.FileVersionInfo.ProductName ?? "";
                        GameProductCache[p.Id] = name + ":" + product;
                    }
                    else product = cached.Substring(name.Length + 1);
                    if (
                        product.IndexOf("Grand Theft Auto VI", StringComparison.OrdinalIgnoreCase) >= 0 ||
                        product.IndexOf("Grand Theft Auto 6", StringComparison.OrdinalIgnoreCase) >= 0)
                    return true;
                }
                catch { }
            }
        }
        foreach (int id in new System.Collections.Generic.List<int>(GameProductCache.Keys))
            if (!seen.Contains(id)) GameProductCache.Remove(id);
        return false;
    }
    static System.Collections.Generic.HashSet<string> UpdateTargets(
        System.Collections.Generic.Dictionary<string,string> previous,
        System.Collections.Generic.HashSet<string> detected)
    {
        var targets = new System.Collections.Generic.HashSet<string>(detected, StringComparer.OrdinalIgnoreCase);
        foreach (string path in previous.Keys) targets.Add(path);
        return targets;
    }
    static void KeepSelected(System.Collections.Generic.HashSet<string> targets, string selected)
    {
        foreach (string path in targets.ToArray())
            if (!String.Equals(path, selected, StringComparison.OrdinalIgnoreCase)) targets.Remove(path);
    }
    static void RememberFeedSource(string mods)
    {
        string path = Path.Combine(Folder, "feed-sources.txt");
        var sources = new System.Collections.Generic.HashSet<string>(StringComparer.OrdinalIgnoreCase);
        if (File.Exists(path)) foreach (string line in File.ReadAllLines(path))
            if (!String.IsNullOrWhiteSpace(line)) sources.Add(line);
        sources.Add(mods);
        File.WriteAllLines(path, sources.ToArray());
    }
    static bool InstallModule(bool update, bool quiet = false, string only = null)
    {
        if (GameIsRunning()) { Log("Game started during installation; module not updated."); return false; }
        string record = Path.Combine(Folder, "module-install.txt");
        var previous = ReadModuleRecords(record);
        var targets = only != null
            ? new System.Collections.Generic.HashSet<string>(StringComparer.OrdinalIgnoreCase) { only }
            : update
            ? UpdateTargets(previous, FindMods())
            : FindMods();
        if (!update) foreach (string known in previous.Keys) if (Directory.Exists(known)) targets.Add(known);
        string selection = Path.Combine(Folder, "selected-launcher.txt");
        if (only == null && File.Exists(selection)) {
            string selected = File.ReadAllText(selection).Trim();
            KeepSelected(targets, selected);
            if (Path.IsPathRooted(selected) && Directory.Exists(selected) &&
                String.Equals(Path.GetFileName(selected), "mods", StringComparison.OrdinalIgnoreCase) &&
                CanConfigure(selected)) targets.Add(selected);
            if (update)
                foreach (string existingPath in previous.Keys)
                    if (Directory.Exists(existingPath)) targets.Add(existingPath);
        }
        if (targets.Count == 0) { Log("No launcher folder found."); return false; }
        bool complete = true;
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
                string hookPath = Path.Combine(mods, "ViceHook.dll"), modulePath = Path.Combine(mods, "DiscordPresenceData.asi");
                if (!File.Exists(hookPath) && !LoaderDirectories.ContainsKey(mods) && !NativeLoaderDirectories.Contains(mods))
                {
                    Log("Compatible provider not found; shared files left unchanged: " + mods);
                    complete = false;
                    continue;
                }
                Directory.CreateDirectory(mods);
                bool upgradeHook = File.Exists(hookPath) && !SameFile(hookPath, hook) &&
                    HexDigest(File.ReadAllBytes(hookPath)) == "09A195F4CA558CF93AC284F2EFB161A5BD6958C11A4FDE89C2E689F049151541";
                if (File.Exists(hookPath) && !SameFile(hookPath, hook) && !upgradeHook)
                {
                    if (!quiet) MessageBox.Show("ViceHook incompatible conservé : " + mods, "Discord Presence");
                    complete = false; Log("Existing ViceHook preserved: " + mods); continue;
                }
                bool replace = false;
                if (File.Exists(modulePath)) RememberFeedSource(mods);
                if (File.Exists(modulePath) && !SameFile(modulePath, module))
                {
                    replace = IsOwnedModule(mods, File.ReadAllBytes(modulePath), previous);
                    if (!replace) { if (!quiet) MessageBox.Show("Module existant conservé : " + mods, "Discord Presence"); complete = false; Log("Existing module preserved: " + mods); continue; }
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
                RememberFeedSource(mods);
                InstallOptionalLoader(mods, quiet);
                Log("Module installed: " + mods);
            }
            catch (IOException e) { complete = false; Log(e.Message); if (!quiet) MessageBox.Show(mods + "\n" + e.Message, "Discord Presence"); }
            catch (UnauthorizedAccessException e) { complete = false; Log(e.Message); if (!quiet) MessageBox.Show(mods + "\n" + e.Message, "Discord Presence"); }
        }
        var lines = new System.Collections.Generic.List<string>();
        foreach (var item in installed) { lines.Add(item.Key); lines.Add(item.Value); }
        File.WriteAllLines(record, lines.ToArray());
        File.WriteAllBytes(Path.Combine(Folder, "ViceHook-LICENSE.txt"), Resource("ViceHook-LICENSE.txt"));
        File.WriteAllBytes(Path.Combine(Folder, "ViceHook-NOTICE.md"), Resource("ViceHook-NOTICE.md"));
        return complete;
    }

    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    static extern IntPtr FindWindow(string className, string title);
    [DllImport("user32.dll")]
    static extern uint GetWindowThreadProcessId(IntPtr window, out uint pid);
    [DllImport("user32.dll")]
    static extern bool PostMessage(IntPtr window, uint message, IntPtr wparam, IntPtr lparam);
    static void StopPresence()
    {
        IntPtr window = FindWindow("DiscordPresenceWebHost", null);
        if (window == IntPtr.Zero) return;
        uint pid;
        GetWindowThreadProcessId(window, out pid);
        using (var process = Process.GetProcessById((int)pid))
        {
            if (!String.Equals(process.MainModule.FileName, App, StringComparison.OrdinalIgnoreCase))
                throw new IOException("Une autre application utilise cette fenêtre.");
            // DiscordPresenceWebHost handles WM_APP + 2 as its explicit quit command.
            if (!PostMessage(window, 0x8002, IntPtr.Zero, IntPtr.Zero) || !process.WaitForExit(10000))
                throw new IOException("Fermez Discord Presence avant de désinstaller.");
        }
    }
    static void StartUninstallWorker()
    {
        string dir = Path.Combine(Path.GetTempPath(), "DiscordPresence-Uninstall-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(dir);
        string worker = Path.Combine(dir, "Desinstaller.exe");
        File.Copy(Assembly.GetExecutingAssembly().Location, worker);
        Process.Start(new ProcessStartInfo {
            FileName = worker, Arguments = "--uninstall-worker " + Process.GetCurrentProcess().Id,
            UseShellExecute = false, CreateNoWindow = true
        });
    }
    static void UninstallWorker(string[] args)
    {
        int parent;
        if (args.Length != 2 || !Int32.TryParse(args[1], out parent)) return;
        try { using (var p = Process.GetProcessById(parent)) if (!p.WaitForExit(15000)) return; }
        catch (ArgumentException) { }
        using (var form = MakeWindow("Désinstaller Discord Presence"))
        {
            var title = new Label { Text = L("Désinstaller Discord Presence", "Uninstall Discord Presence"), Font = new Font("Segoe UI", 18, FontStyle.Bold),
                AutoSize = true, Left = 24, Top = 20 };
            var text = new Label { Text = L("L’application, ses raccourcis et son module seront retirés.\n\nVos autres mods et les chargeurs partagés seront conservés.",
                "The app, shortcuts and its module will be removed.\n\nOther mods and shared loaders will be kept."),
                Left = 26, Top = 72, Width = 440, Height = 95 };
            var ok = new Button { Text = L("Désinstaller", "Uninstall"), DialogResult = DialogResult.OK,
                Left = 324, Top = 198, Width = 140, Height = 34, FlatStyle = FlatStyle.Flat };
            var cancel = new Button { Text = L("Annuler", "Cancel"), DialogResult = DialogResult.Cancel,
                Left = 214, Top = 198, Width = 100, Height = 34 };
            form.Controls.AddRange(new Control[] { title, text, ok, cancel });
            form.CancelButton = cancel;
            if (form.ShowDialog() != DialogResult.OK) return;
        }
        if (!WaitForGameExit()) return;
        using (var mutex = new System.Threading.Mutex(false, @"Local\DiscordPresenceModuleSync"))
        {
            if (!mutex.WaitOne(15000)) throw new IOException("Synchronisation en cours. Réessayez.");
            try
            {
                StopPresence();
                ShowProgress("Désinstallation");
                string record = Path.Combine(Folder, "module-install.txt");
                var records = ReadModuleRecords(record);
                foreach (var item in records)
                {
                    if (!Path.IsPathRooted(item.Key) ||
                        !String.Equals(Path.GetFileName(item.Key.TrimEnd('\\')), "mods", StringComparison.OrdinalIgnoreCase)) continue;
                    string module = Path.Combine(item.Key, "DiscordPresenceData.asi");
                    if (File.Exists(module) && Digest(File.ReadAllBytes(module)) == item.Value) File.Delete(module);
                }
                foreach (string link in new string[] { Menu, Desktop, Startup })
                    if (IsOurShortcut(link)) File.Delete(link);
                foreach (string name in new string[] {
                    "DiscordPresence.exe", "DiscordPresence.exe.previous", "DiscordPresence.exe.new",
                    "presence-desktop.ini", "presence-data.ini", "presence-position.ini", "language.txt",
            "module-install.txt", "custom-locations.txt", "selected-launcher.txt", "feed-sources.txt", "update-status.txt",
                    "ViceHook-LICENSE.txt", "ViceHook-NOTICE.md", "Desinstaller.exe" })
                {
                    string file = Path.Combine(Folder, name);
                    if (File.Exists(file)) File.Delete(file);
                }
                using (var root = Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Uninstall", true))
                    if (root != null) root.DeleteSubKeyTree("DiscordPresence", false);
            }
            finally { mutex.ReleaseMutex(); }
        }
        CloseProgress();
        MessageBox.Show("Discord Presence a été désinstallé. Les autres mods et chargeurs ont été conservés.", "Discord Presence");
    }
    static void SaveLauncherSelection()
    {
        Directory.CreateDirectory(Folder);
        string customFile = Path.Combine(Folder, "custom-locations.txt");
        if (File.Exists(customFile))
            foreach (string path in File.ReadAllLines(customFile)) Custom.Add(path);
        File.WriteAllLines(customFile, Custom.ToArray());
        File.WriteAllText(Path.Combine(Folder, "selected-launcher.txt"), SelectedLauncher);
    }
    static void ConfigureAnotherLauncher(bool firstRun = false)
    {
        if (!ConfirmInstall(!firstRun) || String.IsNullOrEmpty(SelectedLauncher)) return;
        if (!WaitForGameExit()) return;
        using (var mutex = new System.Threading.Mutex(false, @"Local\DiscordPresenceModuleSync")) {
            if (!mutex.WaitOne(15000)) throw new IOException(L("Synchronisation en cours. Réessayez.", "Sync in progress. Try again."));
            try {
                ShowProgress(L("Configuration du lanceur", "Configuring launcher"));
                bool ok = InstallModule(true, true, SelectedLauncher);
                if (ok) SaveLauncherSelection();
                CloseProgress();
                if (!firstRun) MessageBox.Show(ok
                    ? L("Le lanceur a été configuré. Les autres installations sont conservées.", "Launcher configured. Other installations were kept.")
                    : L("Configuration impossible. Vérifiez le chargeur et le journal d’installation.", "Configuration failed. Check the loader and installation log."),
                    "Discord Presence");
            } finally { mutex.ReleaseMutex(); }
        }
    }
    static void MsiCleanModules()
    {
        if (!WaitForGameExit()) { Environment.ExitCode = 1; return; }
        StopPresence();
        using (var mutex = new System.Threading.Mutex(false, @"Local\DiscordPresenceModuleSync")) {
            if (!mutex.WaitOne(15000)) throw new IOException("Module synchronization is running.");
            try {
                string record = Path.Combine(Folder, "module-install.txt");
                CleanOwnedModules(ReadModuleRecords(record));
                CleanLocalProjectData();
            } finally { mutex.ReleaseMutex(); }
        }
    }

    static bool OrdinaryFile(string path)
    {
        return File.Exists(path) && (File.GetAttributes(path) & FileAttributes.ReparsePoint) == 0;
    }
    static bool OrdinaryDirectory(string path)
    {
        return Directory.Exists(path) && (File.GetAttributes(path) & FileAttributes.ReparsePoint) == 0;
    }
    static void DeleteProjectFile(string path)
    {
        if (OrdinaryFile(path)) File.Delete(path);
    }
    static void CleanOwnedModules(Dictionary<string, string> records)
    {
        foreach (var item in records) {
            if (!Path.IsPathRooted(item.Key) || !OrdinaryDirectory(item.Key) ||
                !String.Equals(Path.GetFileName(item.Key.TrimEnd('\\')), "mods", StringComparison.OrdinalIgnoreCase)) continue;
            foreach (string name in new[] { "DiscordPresenceData.asi", "DiscordPresenceData.asi.previous", "DiscordPresenceData.asi.new" }) {
                string path = Path.Combine(item.Key, name);
                if (OrdinaryFile(path) && IsOwnedModule(item.Key, File.ReadAllBytes(path), records)) File.Delete(path);
            }
            foreach (string name in new[] { "discord_presence.json", "discord_presence.json.tmp" }) {
                string path = Path.Combine(item.Key, name);
                if (!OrdinaryFile(path) || new FileInfo(path).Length > 65536) continue;
                try {
                    var feed = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(File.ReadAllText(path));
                    object source;
                    if (feed != null && feed.TryGetValue("provider", out source) && (source as string) == "DiscordPresenceData") File.Delete(path);
                } catch (ArgumentException) { }
                catch (InvalidOperationException) { }
            }
        }
    }
    static void DeleteGeneratedTree(string path)
    {
        if (!OrdinaryDirectory(path)) return;
        foreach (string file in Directory.GetFiles(path)) DeleteProjectFile(file);
        foreach (string child in Directory.GetDirectories(path)) DeleteGeneratedTree(child);
        if (!Directory.EnumerateFileSystemEntries(path).Any()) Directory.Delete(path);
    }
    static void CleanLocalProjectData()
    {
        if (OrdinaryDirectory(Folder)) {
            foreach (string name in new[] { "DiscordPresence.exe.previous", "DiscordPresence.exe.new", "presence-desktop.ini",
                "presence-data.ini", "presence-position.ini", "preferences.ini", "language.txt", "module-install.txt",
                "custom-locations.txt", "selected-launcher.txt", "feed-sources.txt", "update-status.txt", "install-log.txt",
                "ViceHook-LICENSE.txt", "ViceHook-NOTICE.md", "interior-names-v1.tsv", "interior-names-v2.tsv" })
                DeleteProjectFile(Path.Combine(Folder, name));
        }
        string web = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DiscordPresenceWeb");
        if (OrdinaryDirectory(web)) {
            DeleteGeneratedTree(Path.Combine(web, "EBWebView"));
            foreach (string dir in Directory.GetDirectories(web, "ui-*")) {
                if (!OrdinaryDirectory(dir) || !System.Text.RegularExpressions.Regex.IsMatch(Path.GetFileName(dir), @"^ui-\d+\.\d+\.\d+$")) continue;
                foreach (string name in new[] { "index.html", "gta-vi.png", "jason.png", "lucia.png" }) DeleteProjectFile(Path.Combine(dir, name));
                if (!Directory.EnumerateFileSystemEntries(dir).Any()) Directory.Delete(dir);
            }
            foreach (string file in Directory.GetFiles(web, "PresenceUpdater-*.exe"))
                if (System.Text.RegularExpressions.Regex.IsMatch(Path.GetFileName(file), @"^PresenceUpdater-\d+\.\d+\.\d+\.exe$")) DeleteProjectFile(file);
            if (!Directory.EnumerateFileSystemEntries(web).Any()) Directory.Delete(web);
        }
        DeleteProjectFile(Path.Combine(Path.GetTempPath(), "DiscordPresence-timing.log"));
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
                foreach (string name in new string[] { "larp", "darner", "victory", "vodka-launcher", "gimzzy", "nerr", "shadder", "bandaid", "minixs", "foxhound", "tequila-launcher", "oceandrive", "kestrel", "linkoarts" })
                    if (!KnownLauncher(name)) throw new InvalidDataException("Launcher detection");
                var records = ParseModuleRecords(new string[] { "first", "hash1", "second", "hash2", "incomplete" });
                if (records.Count != 2 || records["FIRST"] != "hash1" || records["second"] != "hash2")
                    throw new InvalidDataException("Multiple launcher records");
                var targets = UpdateTargets(records, new System.Collections.Generic.HashSet<string>(StringComparer.OrdinalIgnoreCase) { "FIRST", "third" });
                if (targets.Count != 3 || !targets.Contains("second") || !targets.Contains("third"))
                    throw new InvalidDataException("Update launcher discovery");
                KeepSelected(targets, "THIRD");
                if (targets.Count != 1 || !targets.Contains("third"))
                    throw new InvalidDataException("Launcher selection persistence");
                KeepSelected(targets, "");
                if (targets.Count != 0) throw new InvalidDataException("No launcher selected");
                string launcher = Path.Combine(Path.GetTempPath(), "ExampleLauncher");
                string expectedMods = Path.Combine(launcher, "mods");
                if (!String.Equals(ResolveModsSelection(launcher), expectedMods, StringComparison.OrdinalIgnoreCase) ||
                    !String.Equals(ResolveModsSelection(expectedMods), expectedMods, StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Mods folder selection");
                var testFolder = Path.Combine(Path.GetTempPath(), "presence-launcher-" + Guid.NewGuid().ToString("N"));
                try {
                    string engineMods = Path.Combine(testFolder, "engine", "mods");
                    Directory.CreateDirectory(engineMods);
                    string testExe = Path.Combine(testFolder, "PortableLauncher.exe");
                    File.WriteAllText(testExe, "fixture");
                    File.WriteAllBytes(Path.Combine(engineMods, "ViceHook.dll"), Resource("ViceHook.dll"));
                    var discovered = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                    AddLauncherCandidate(discovered, testExe);
                    if (!discovered.Contains(engineMods) || !CanConfigure(engineMods) ||
                        !ManualModsCandidates(testFolder).Contains(engineMods) ||
                        !ManualModsCandidates(testExe).Contains(engineMods) ||
                        LauncherLabel(engineMods) != "PortableLauncher")
                        throw new InvalidDataException("Portable launcher discovery");
                    if (!ManualModsCandidates(Path.GetPathRoot(testFolder)).Any())
                        throw new InvalidDataException("Custom drive-root selection");
                    if (!LegacyModuleHashes.Contains("2514A50328780F313CB8C990715028BB8D8B4B7896FB0B4A72CD809475C79C37") ||
                        IsOwnedModule(engineMods, new byte[] {1,2,3}, new Dictionary<string,string>()))
                        throw new InvalidDataException("Legacy module ownership");
                    string nerr = Path.Combine(testFolder, "nerr.exe");
                    File.WriteAllText(nerr, "fixture");
                    Directory.CreateDirectory(Path.Combine(testFolder, "runtime"));
                    var fresh = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                    AddLauncherCandidate(fresh, nerr, true);
                    string expected = Path.Combine(testFolder, "runtime", "mods");
                    if (!fresh.Contains(expected) || !NativeLoaderDirectories.Contains(expected) ||
                        !RunningLauncherFolders.Contains(expected) || !CanConfigure(expected))
                        throw new InvalidDataException("Automatic documented launcher setup");
                    string tequilaRoot = Path.Combine(testFolder, "Custom engine folder");
                    string launcherRoot = Path.Combine(testFolder, "Custom front end");
                    Directory.CreateDirectory(tequilaRoot);
                    Directory.CreateDirectory(launcherRoot);
                    string tequilaExe = Path.Combine(tequilaRoot, "tequila.exe");
                    string frontend = Path.Combine(launcherRoot, "tequila-launcher.exe");
                    string tequilaMods = Path.Combine(tequilaRoot, "mods");
                    File.WriteAllText(tequilaExe, "fixture");
                    File.WriteAllText(frontend, "fixture");
                    string configPath = Path.Combine(launcherRoot, "launcher-config.json");
                    File.WriteAllText(configPath, new JavaScriptSerializer().Serialize(new { paths = new { larpExe = tequilaExe } }));
                    if (ReadTequilaEngine(configPath) != tequilaExe || !RegisterManualSelection(frontend).Contains(tequilaMods) ||
                        !RegisterManualSelection(tequilaRoot).Contains(tequilaMods) || !CanConfigure(tequilaMods))
                        throw new InvalidDataException("Tequila custom engine selection");
                    Directory.CreateDirectory(tequilaMods);
                    if (!RegisterManualSelection(tequilaMods).Contains(tequilaMods) || !CanConfigure(tequilaMods))
                        throw new InvalidDataException("Tequila manual mods selection");
                    string ravanaRoot = Path.Combine(testFolder, "Custom Ravana folder");
                    Directory.CreateDirectory(ravanaRoot);
                    string ravanaExe = Path.Combine(ravanaRoot, "ravana.exe");
                    File.WriteAllText(ravanaExe, "fixture");
                    string ravanaMods = Path.Combine(ravanaRoot, "mods");
                    Directory.CreateDirectory(ravanaMods);
                    if (!RegisterManualSelection(ravanaExe).Contains(ravanaMods) || !CanConfigure(ravanaMods))
                        throw new InvalidDataException("Documented Ravana mod directory");
                    string tequestaRoot = Path.Combine(testFolder, "Tequesta custom folder");
                    Directory.CreateDirectory(tequestaRoot);
                    string tequestaExe = Path.Combine(tequestaRoot, "tequesta.exe");
                    File.WriteAllText(tequestaExe, "fixture");
                    var unverified = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                    AddLauncherCandidate(unverified, tequestaExe);
                    string tequestaMods = Path.Combine(tequestaRoot, "mods");
                    if (!unverified.Contains(tequestaMods) || NativeLoaderDirectories.Contains(tequestaMods))
                        throw new InvalidDataException("Unverified launcher discovery should not assume mod loading");
                } finally {
                    // This is a private, uniquely named test fixture.
                    if (Directory.Exists(testFolder)) Directory.Delete(testFolder, true);
                }
            }
            catch { Environment.ExitCode = 1; }
            return;
        }
        Application.EnableVisualStyles();
        if (Array.Exists(args, a => a == "--disable-startup")) {
            try { if (IsOurShortcut(Startup)) File.Delete(Startup); }
            catch (Exception e) { Log("Startup cleanup failed: " + e.Message); Environment.ExitCode = 1; }
            return;
        }
        if (Array.Exists(args, a => a == "--sync-modules"))
        {
            using (var mutex = new System.Threading.Mutex(false, @"Local\DiscordPresenceModuleSync"))
            {
                if (!mutex.WaitOne(0)) return;
                try {
                    if (GameIsRunning() || !InstallModule(true, true)) Environment.ExitCode = 1;
                }
                catch (Exception e) { Environment.ExitCode = 1; Log("Module synchronization failed: " + e.Message); }
                finally { mutex.ReleaseMutex(); }
            }
            return;
        }
        bool remove = Array.Exists(args, a => a == "--uninstall");
        bool update = Array.Exists(args, a => a == "--update");
        bool worker = Array.Exists(args, a => a == "--uninstall-worker");
        try
        {
            if (Array.Exists(args, a => a == "--msi-clean")) { MsiCleanModules(); return; }
            if (Array.Exists(args, a => a == "--msi-first-run")) {
                ConfigureAnotherLauncher(true);
                Directory.CreateDirectory(Folder);
                string selection = Path.Combine(Folder, "selected-launcher.txt");
                if (!File.Exists(selection)) File.WriteAllText(selection, "");
                OpenApp(); return;
            }
            if (Array.Exists(args, a => a == "--configure-launchers")) { ConfigureAnotherLauncher(); return; }
            if (worker) { UninstallWorker(args); return; }
            if (remove)
            {
                StartUninstallWorker();
                return;
            }
            Log(update ? "Update started." : "Installation started.");
            if (update && !WaitForGameExit()) { Log("Update cancelled while waiting for game."); return; }
            if (!update && GameIsRunning())
            {
                MessageBox.Show("Fermez GTA VI avant de lancer ou poursuivre l’installation. Aucun fichier n’a été modifié.\n\nClose GTA VI before installing. No files have been changed.",
                    "Discord Presence", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }
            if (!update && !ConfirmInstall()) return;
            ShowProgress(update ? "Mise à jour de Discord Presence" : "Installation de Discord Presence");
            string language = "auto";
            if (language == null) return;
            Directory.CreateDirectory(Folder);
            if (!update) SaveLauncherSelection();
            SetProgress("Installation de l’application et des raccourcis…");
            if (!update) File.WriteAllText(Path.Combine(Folder, "language.txt"), language);
            if (File.Exists(App)) File.Copy(App, App + ".previous", true);
            using (Stream input = new MemoryStream(Resource("DiscordPresence.exe")))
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
            if (IsOurShortcut(Startup)) File.Delete(Startup);
            using (var key = Registry.CurrentUser.CreateSubKey(Key))
            {
                key.SetValue("DisplayName", "Discord Presence");
                key.SetValue("DisplayVersion", BuildVersion.Display);
                key.SetValue("UninstallString", "\"" + Uninstaller + "\" --uninstall");
                key.SetValue("NoModify", 1, RegistryValueKind.DWord);
                key.SetValue("NoRepair", 1, RegistryValueKind.DWord);
            }
            SetProgress("Recherche des lanceurs compatibles…");
            bool moduleReady = InstallModule(update);
            File.WriteAllText(Path.Combine(Folder, "update-status.txt"), "current:v" + BuildVersion.Value);
            Log(moduleReady ? "Application and module updated." : "Application installed; module setup incomplete.");
            if (update && !moduleReady)
                MessageBox.Show("Application mise à jour. Certains modules restent à vérifier. Consultez install-log.txt.",
                    "Discord Presence", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            if (!update) { CloseProgress(); ShowInstalled(moduleReady); OpenApp(); }
        }
        catch (Exception e)
        {
            if (Array.Exists(args, a => a == "--msi-clean")) Environment.ExitCode = 1;
            Log("Installation failed: " + e.Message);
            MessageBox.Show("L’opération n’a pas pu être terminée. Fermez Discord Presence puis réessayez.\n\n" + e.Message, "Discord Presence", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
        finally
        {
            CloseProgress();
            if (update)
            {
                try { OpenApp(); Log("Application restart requested."); }
                catch (Exception e) { Log("Restart failed: " + e.Message); }
            }
        }
    }
}

