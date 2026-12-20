using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;
using System.Globalization;

internal static class InteriorCatalog
{
    const string Source = "https://raw.githubusercontent.com/ragetools/vi-data/83e3ab27f58fd6afef54bd1ba0d0a09052468b33/interiors.json";
    const string Fingerprint = "E5EB57EC58BBE17D797EE9C5601AB4AA752477E2C0F8584064FA6F9DF6B41771";
    const int MaxBytes = 1024 * 1024;
    internal const string FileName = "interior-names-v2.tsv";

    internal sealed class Entry
    {
        internal string Name;
        internal string Origin;
    }

    static string Origin(Dictionary<string, object> entry)
    {
        object pos;
        if (!entry.TryGetValue("pos", out pos)) return "";
        var xyz = pos as object[];
        if (xyz == null || xyz.Length != 3) return "";
        var coordinates = new string[3];
        for (int i = 0; i < 3; ++i) {
            double coordinate;
            if (!Double.TryParse(Convert.ToString(xyz[i], CultureInfo.InvariantCulture), NumberStyles.Float,
                                 CultureInfo.InvariantCulture, out coordinate) ||
                Double.IsNaN(coordinate) || Double.IsInfinity(coordinate) || Math.Abs(coordinate) > 100000) return "";
            coordinates[i] = coordinate.ToString("R", CultureInfo.InvariantCulture);
        }
        return String.Join("\t", coordinates);
    }

    internal static SortedDictionary<string, Entry> Parse(string json)
    {
        var serializer = new JavaScriptSerializer { MaxJsonLength = MaxBytes };
        var root = serializer.DeserializeObject(json) as Dictionary<string, object>;
        if (root == null || !root.ContainsKey("build") || (string)root["build"] != "xboxsx-930")
            throw new InvalidDataException("Unexpected interior catalogue build.");
        var entries = root["interiors"] as object[];
        if (entries == null || entries.Length > 4096) throw new InvalidDataException("Invalid catalogue size.");
        var names = new SortedDictionary<string, Entry>(StringComparer.OrdinalIgnoreCase);
        var ambiguous = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (object value in entries)
        {
            var entry = value as Dictionary<string, object>;
            object hash, display;
            if (entry == null || !entry.TryGetValue("hash", out hash) || !entry.TryGetValue("displayName", out display)) continue;
            string key = hash as string, name = display as string;
            uint id;
            if (key == null || key.Length != 10 || !key.StartsWith("0x", StringComparison.OrdinalIgnoreCase) ||
                !UInt32.TryParse(key.Substring(2), System.Globalization.NumberStyles.HexNumber, null, out id) || id == 0 ||
                String.IsNullOrWhiteSpace(name) || name.Length >= 100 || name.IndexOfAny(new[] {'\t', '\r', '\n', '\0'}) >= 0)
                continue;
            key = "0x" + id.ToString("X8");
            Entry previous;
            if (names.TryGetValue(key, out previous) && previous.Name != name.Trim())
            {
                names.Remove(key);
                ambiguous.Add(key);
            }
            if (!ambiguous.Contains(key)) names[key] = new Entry { Name = name.Trim(), Origin = Origin(entry) };
        }
        return names;
    }

    // Retrieve only the reference catalogue, independently of the game.
    // Its extracted game data is not bundled or republished with the MSI.
    internal static void Ensure(string folder)
    {
        string target = Path.Combine(folder, FileName);
        if (File.Exists(target)) return;
        string temporary = target + ".new";
        try
        {
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;
            var request = (HttpWebRequest)WebRequest.Create(Source);
            request.Timeout = 4000;
            request.ReadWriteTimeout = 4000;
            byte[] data;
            using (var response = request.GetResponse())
            using (var input = response.GetResponseStream())
            using (var buffer = new MemoryStream())
            {
                byte[] chunk = new byte[8192];
                int count;
                while ((count = input.Read(chunk, 0, chunk.Length)) > 0)
                {
                    if (buffer.Length + count > MaxBytes) return;
                    buffer.Write(chunk, 0, count);
                }
                data = buffer.ToArray();
            }
            using (var sha = SHA256.Create())
                if (BitConverter.ToString(sha.ComputeHash(data)).Replace("-", "") != Fingerprint) return;
            var names = Parse(new UTF8Encoding(false, true).GetString(data));
            if (names.Count == 0) return;
            Directory.CreateDirectory(folder);
            using (var file = new StreamWriter(temporary, false, Encoding.Unicode))
                foreach (var item in names) file.WriteLine("{0}\t{1}\t{2}", item.Key, item.Value.Name, item.Value.Origin);
            if (!File.Exists(target)) File.Move(temporary, target);
        }
        catch (Exception) { /* Network failure must not prevent the presence from operating. */ }
        finally {
            try { if (File.Exists(temporary)) File.Delete(temporary); }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
        }
    }
}
