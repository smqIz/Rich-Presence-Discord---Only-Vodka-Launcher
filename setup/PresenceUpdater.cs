using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Net;
using System.Security.Cryptography;
using System.Web.Script.Serialization;
using System.Windows.Forms;
using System.Runtime.InteropServices;
using System.Text.RegularExpressions;

internal static class PresenceUpdater
{
#if LEGACY_BRIDGE
    const string Current = "0.0.0";
#else
    const string Current = BuildVersion.Display;
#endif
    const string Repo = "https://api.github.com/repos/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases?per_page=30";
    static readonly string Folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DiscordPresence");
    static readonly string Status = Path.Combine(Folder, "update-status.txt");
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr FindWindow(string cls, string title);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr hwnd, uint msg, IntPtr wp, IntPtr lp);
    static WebClient Client()
    {
        var c = new WebClient();
        c.Headers[HttpRequestHeader.UserAgent] = "DiscordPresence-Updater";
        c.Headers[HttpRequestHeader.Accept] = "application/vnd.github+json";
        return c;
    }
    static int CompareTags(string left, string right)
    {
        const string pattern = @"^[vV]?(\d+\.\d+\.\d+)(?:-([0-9A-Za-z.-]+))?$";
        Match a = Regex.Match(left, pattern), b = Regex.Match(right, pattern);
        if (!a.Success || !b.Success) throw new InvalidDataException("Invalid release version.");
        int core = Version.Parse(a.Groups[1].Value).CompareTo(Version.Parse(b.Groups[1].Value));
        if (core != 0) return core;
        string x = a.Groups[2].Value, y = b.Groups[2].Value;
        if (x == y) return 0;
        if (x.Length == 0) return 1;
        if (y.Length == 0) return -1;
        string[] xs = x.Split('.'), ys = y.Split('.');
        for (int i=0; i<Math.Min(xs.Length, ys.Length); ++i)
        {
            ulong xn, yn;
            bool nx = UInt64.TryParse(xs[i], out xn), ny = UInt64.TryParse(ys[i], out yn);
            int c = nx && ny ? xn.CompareTo(yn) : nx ? -1 : ny ? 1 : String.CompareOrdinal(xs[i], ys[i]);
            if (c != 0) return c;
        }
        return xs.Length.CompareTo(ys.Length);
    }
    static string Hash(byte[] bytes)
    {
        using (var h = SHA256.Create()) return BitConverter.ToString(h.ComputeHash(bytes)).Replace("-", "").ToLowerInvariant();
    }
    sealed class Release
    {
        internal string Tag, Url, Digest, AssetName;
        internal bool Newer;
    }
    static Release ParseRelease(string body)
    {
        var json = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(body);
        var release = new Release { Tag = (string)json["tag_name"] };
        release.Newer = CompareTags(release.Tag, Current) > 0;
        foreach (object item in (System.Collections.IEnumerable)json["assets"])
        {
            var asset = (Dictionary<string, object>)item;
            string name = (string)asset["name"];
            if (name != "DiscordPresence-Setup.exe" && name != "DiscordPresence-Setup.msi") continue;
            if (release.AssetName == "DiscordPresence-Setup.msi") continue;
            release.AssetName = name;
            release.Url = (string)asset["browser_download_url"];
            object d; if (asset.TryGetValue("digest", out d)) release.Digest = d as string;
        }
        return release;
    }
    static Release LatestRelease(string body)
    {
        var items = (System.Collections.IEnumerable)new JavaScriptSerializer().DeserializeObject(body);
        Release best = null;
        bool includeCandidates = Current.Contains("-");
        foreach (object item in items)
        {
            var data = item as Dictionary<string, object>;
            if (data == null || (data.ContainsKey("draft") && (bool)data["draft"])) continue;
            string tag = data["tag_name"] as string;
            if (String.IsNullOrEmpty(tag) || (!includeCandidates && tag.Contains("-"))) continue;
            try
            {
                if (CompareTags(tag, Current) <= 0 || (best != null && CompareTags(tag, best.Tag) <= 0)) continue;
                best = ParseRelease(new JavaScriptSerializer().Serialize(data));
            }
            catch (InvalidDataException) { }
            catch (FormatException) { }
        }
        return best ?? new Release { Tag = Current, Newer = false };
    }
    static void ValidateAsset(Release release)
    {
        if (release.Url == null || release.Digest == null || !release.Digest.StartsWith("sha256:", StringComparison.OrdinalIgnoreCase) || release.Digest.Length != 71)
            throw new InvalidDataException("The release must include a setup with a GitHub SHA-256 digest.");
        if (!release.Url.StartsWith("https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/download/", StringComparison.OrdinalIgnoreCase) &&
            !release.Url.StartsWith("https://github.com/smqIz/GTA-VI-Discord-Presence/releases/download/", StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Unexpected download location.");
    }
    static void SelfTest()
    {
        var bytes = new byte[] { 1, 2, 3 };
        string digest = Hash(bytes);
        string body = "{\"tag_name\":\"v999.0.0\",\"assets\":[{\"name\":\"DiscordPresence-Setup.exe\",\"browser_download_url\":\"https://github.com/smqIz/Rich-Presence-Discord---Only-Vodka-Launcher/releases/download/v999.0.0/DiscordPresence-Setup.exe\",\"digest\":\"sha256:" + digest + "\"}]}";
        Release release = ParseRelease(body);
        ValidateAsset(release);
        if (!release.Newer || release.Digest.Substring(7) != Hash(bytes) ||
            release.Digest.Substring(7) == Hash(new byte[] { 3, 2, 1 }) ||
            ParseRelease(body.Replace("v999.0.0", "v" + Current)).Newer) throw new Exception("Update test failed.");
        if (CompareTags("v2.3.0", "v2.3.0-rc.2") <= 0 ||
            CompareTags("v2.3.0-rc.10", "v2.3.0-rc.2") <= 0 ||
            !LatestRelease("[" + body + "]").Newer) throw new Exception("Release channel test failed.");
        Release msi = ParseRelease(body.Replace("DiscordPresence-Setup.exe", "DiscordPresence-Setup.msi"));
        ValidateAsset(msi);
        if (msi.AssetName != "DiscordPresence-Setup.msi") throw new Exception("MSI test failed.");
        bool rejected = false;
        try { release.Url = "https://example.com/setup.exe"; ValidateAsset(release); }
        catch (InvalidDataException) { rejected = true; }
        if (!rejected) throw new Exception("Invalid asset accepted.");
    }
    [STAThread] static void Main(string[] args)
    {
        if (Array.Exists(args, x => x == "--self-test"))
        {
            try { SelfTest(); } catch { Environment.ExitCode = 1; }
            return;
        }
        bool interactive = Array.Exists(args, x => x == "--install" || x == "--update");
        try
        {
            Directory.CreateDirectory(Folder);
            bool forceProbe = Array.Exists(args, x => x == "--probe-now");
            if (!interactive && !forceProbe && File.Exists(Status) && DateTime.UtcNow - File.GetLastWriteTimeUtc(Status) < TimeSpan.FromMinutes(4)) return;
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
            using (var c = Client())
            {
                Release release = LatestRelease(c.DownloadString(Repo));
                string tag = release.Tag;
                bool newer = release.Newer;
                File.WriteAllText(Status, newer ? "available:" + tag : "current:" + tag);
                if (!interactive) return;
                if (!newer) { MessageBox.Show("Discord Presence is up to date / est à jour.", "Discord Presence"); return; }
                ValidateAsset(release);
#if LEGACY_BRIDGE
                if (release.AssetName != "DiscordPresence-Setup.msi")
                    throw new InvalidDataException("This release has no MSI package.");
#endif
                if (MessageBox.Show("Install update / Installer la mise à jour " + tag + " ?", "Discord Presence", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
                byte[] bytes = c.DownloadData(release.Url);
                if (!String.Equals(Hash(bytes), release.Digest.Substring(7), StringComparison.OrdinalIgnoreCase)) throw new InvalidDataException("SHA-256 mismatch.");
                string dir = Path.Combine(Path.GetTempPath(), "DiscordPresence-" + Guid.NewGuid().ToString("N"));
                Directory.CreateDirectory(dir);
                string file = Path.Combine(dir, release.AssetName);
                File.WriteAllBytes(file, bytes);
                bool hostClosed = false;
                IntPtr window = FindWindow("DiscordPresenceWebHost", null);
                if (window != IntPtr.Zero)
                {
                    PostMessage(window, 0x8002, IntPtr.Zero, IntPtr.Zero);
                    for (int i=0; i<100 && FindWindow("DiscordPresenceWebHost", null) != IntPtr.Zero; i++) System.Threading.Thread.Sleep(100);
                    if (FindWindow("DiscordPresenceWebHost", null) != IntPtr.Zero) throw new IOException("Please close Discord Presence and retry.");
                    hostClosed = true;
                }
                bool restartAfter = hostClosed;
#if LEGACY_BRIDGE
                restartAfter = true;
#endif
                try
                {
                    bool isMsi = release.AssetName == "DiscordPresence-Setup.msi";
                    using (Process setup = isMsi
                        ? Process.Start("msiexec.exe", "/i \"" + file + "\" /passive")
                        : Process.Start(file, "--update"))
                    {
                        if (setup == null) throw new IOException("Could not start the installer.");
                        setup.WaitForExit();
                        if (isMsi && setup.ExitCode != 0 && setup.ExitCode != 3010)
                            throw new IOException("Windows Installer returned " + setup.ExitCode);
                    }
                }
                finally
                {
                    // Recover the visible window even if the installer exits early.
                    if (restartAfter)
                    {
                        for (int i=0; i<50 && FindWindow("DiscordPresenceWebHost", null) == IntPtr.Zero; i++)
                            System.Threading.Thread.Sleep(100);
                        if (FindWindow("DiscordPresenceWebHost", null) == IntPtr.Zero)
                        {
                            string app = Path.Combine(Folder, "DiscordPresence.exe");
                            if (File.Exists(app)) Process.Start(new ProcessStartInfo {
                                FileName = app, WorkingDirectory = Folder, UseShellExecute = true
                            });
                        }
                    }
                }
            }
        }
        catch (Exception e)
        {
            try { Directory.CreateDirectory(Folder); File.WriteAllText(Status, "error"); } catch { }
            if (interactive) MessageBox.Show("Update failed / Mise à jour impossible.\n\n" + e.Message, "Discord Presence", MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
    }
}
