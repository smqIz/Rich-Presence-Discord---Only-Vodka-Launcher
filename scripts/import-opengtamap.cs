// Build with .NET Framework csc /reference:System.Web.Extensions.dll.
// Input is the OpenGTAMap Leonida GeoJSON gzip. See docs/OPENGTAMAP.md.
using System;
using System.IO;
using System.IO.Compression;
using System.Text;
using System.Collections.Generic;
using System.Collections;
using System.Web.Script.Serialization;
using System.Globalization;

class ImportOpenGTAMap {
    static IEnumerable<string> Features(StreamReader reader) {
        int c, depth = 0;
        bool started = false, quoted = false, escape = false;
        var b = new StringBuilder();
        while ((c = reader.Read()) >= 0) {
            char ch = (char)c;
            if (!started) { if (ch != '[') continue; started = true; continue; }
            if (depth == 0) {
                if (ch == ']') yield break;
                if (ch != '{') continue;
                depth = 1; b.Length = 0; b.Append(ch); continue;
            }
            b.Append(ch);
            if (quoted) {
                if (escape) escape = false;
                else if (ch == '\\') escape = true;
                else if (ch == '"') quoted = false;
            } else if (ch == '"') quoted = true;
            else if (ch == '{') depth++;
            else if (ch == '}' && --depth == 0) yield return b.ToString();
        }
    }
    static string Value(Dictionary<string,object> d, string key) {
        return d.ContainsKey(key) ? Convert.ToString(d[key], CultureInfo.InvariantCulture) : "";
    }
    static void Main(string[] args) {
        if (args.Length != 3) throw new ArgumentException("input.gz output.json output.h");
        var json = new JavaScriptSerializer { MaxJsonLength = Int32.MaxValue };
        var roads = new List<object>();
        var segments = new List<Tuple<int,int,int,int,string>>();
        using (var fs = File.OpenRead(args[0]))
        using (var gz = new GZipStream(fs, CompressionMode.Decompress))
        using (var sr = new StreamReader(gz, Encoding.UTF8)) {
            foreach (string feature in Features(sr)) {
                if (feature.IndexOf("\"name\"") < 0 || feature.IndexOf("\"highway\"") < 0) continue;
                var f = json.Deserialize<Dictionary<string,object>>(feature);
                var p = (Dictionary<string,object>)f["properties"];
                var g = (Dictionary<string,object>)f["geometry"];
                string name = Value(p, "name"), kind = Value(p, "highway");
                if (name.Length == 0 || name.Length > 90 || kind.Length == 0 ||
                    Value(g, "type") != "LineString") continue;
                var coords = (IList)g["coordinates"];
                var points = new List<int[]>();
                foreach (object coord in coords) {
                    var xy = (IList)coord;
                    int x = (int)Math.Round(Convert.ToDouble(xy[0], CultureInfo.InvariantCulture) * 111320);
                    int y = (int)Math.Round(Convert.ToDouble(xy[1], CultureInfo.InvariantCulture) * 111320);
                    if (Math.Abs(x) > 16384 || Math.Abs(y) > 16384) { points.Clear(); break; }
                    if (points.Count == 0 || points[points.Count-1][0] != x || points[points.Count-1][1] != y)
                        points.Add(new int[] {x,y});
                }
                if (points.Count < 2) continue;
                roads.Add(new { name = name, kind = kind, review = Value(p, "ogm:review"), points = points });
                for (int i=1; i<points.Count; i++)
                    segments.Add(Tuple.Create(points[i-1][0], points[i-1][1], points[i][0], points[i][1], name));
            }
        }
        var utf8 = new UTF8Encoding(false);
        File.WriteAllText(args[1], json.Serialize(new { license = "ODbL-1.0", attribution = "OpenGTAMap contributors",
            source = "https://opengtamap.org/", roads = roads }), utf8);
        using (var w = new StreamWriter(args[2], false, utf8)) {
            w.WriteLine("/* Derived from OpenGTAMap. ODbL-1.0. See docs/OPENGTAMAP.md. */");
            w.WriteLine("typedef struct { short x1,y1,x2,y2; const wchar_t *name; } StreetSegment;");
            w.WriteLine("static const StreetSegment street_segments[] = {");
            foreach (var s in segments) {
                var name = new StringBuilder();
                foreach (char ch in s.Item5) {
                    if (ch >= 32 && ch <= 126 && ch != '"' && ch != '\\') name.Append(ch);
                    else if (ch == '"' || ch == '\\') name.Append('\\').Append(ch);
                    else name.Append("\\u" + ((int)ch).ToString("X4"));
                }
                w.WriteLine("  {{{0},{1},{2},{3},L\"{4}\"}},",
                    s.Item1,s.Item2,s.Item3,s.Item4,name.ToString());
            }
            w.WriteLine("};");
        }
        Console.WriteLine("Road features: " + roads.Count + "; segments: " + segments.Count);
    }
}
