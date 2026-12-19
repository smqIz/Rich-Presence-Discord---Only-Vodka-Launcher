# OpenGTAMap road data

© OpenGTAMap contributors. The derived road database in
[`data/opengtamap-named-roads.json`](../data/opengtamap-named-roads.json)
and its generated representation in `src/street_segments.h` are available
under the [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/).
The original data is available from [OpenGTAMap](https://opengtamap.org/).
See its [copyright and attribution terms](https://opengtamap.org/copyright).
The application's original code remains under its existing license.

The import uses named LineStrings with a highway property. Coordinates are
converted from OpenGTAMap's fictitious map coordinates to game metres using
111,320 metres per degree on both axes and rounded to the nearest metre.
The imported database retains each source feature's review status. Most
features are marked `model`, and an unmarked feature is not necessarily
human-verified. These roads are estimates, not official game data.

The app shows a nearby road only within 15 metres of its mapped line, after
checking game-provided locations and nearby landmarks. At crossings or near
parallel roads the result may be ambiguous. No road name is invented for
unmapped locations.

## Rebuild

Download the Leonida GeoJSON gzip linked by the
[database index](https://opengtamap.org/db/index.json). Verify its SHA-256
against that index before importing. The snapshot used here has SHA-256
`2c401904ade1d374d3c566b75c74bcd54a8295cfda49444f3d0db4bf67813c58`.
The index may change over time.

Compile `scripts/import-opengtamap.cs` with .NET Framework C# and reference
`System.Web.Extensions.dll`, then run the importer with the gzip path,
output JSON path and output header path in that order. The JSON is the
machine-readable derived database offered under ODbL.
