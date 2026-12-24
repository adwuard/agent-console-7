"""Reduce Meteostat's station directory to an offline index. See docs/weather.md."""
import gzip
import json
import re
import sys
from pathlib import Path

stations = json.load(gzip.open(sys.argv[1]))
lines = []
for s in stations:
    if not re.fullmatch('[A-Z0-9]{5}', s['id']):
        continue
    coords = s['location']
    lines.append(f"{s['id']} {coords['latitude']:.3f} {coords['longitude']:.3f}\n")
target = Path(__file__).resolve().parents[1] / 'source/embedded/src/ces_ui/weather/stations.gz'
target.write_bytes(gzip.compress(''.join(sorted(lines)).encode(), mtime=0))
print(len(lines), 'stations')
