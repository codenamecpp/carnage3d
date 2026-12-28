"""Extracts GTA data from carnage3D.data, usage: extract_gtadata.py <output directory>"""
import re
import sys
from pathlib import Path

GTADATA_PREFIX = "/gamedata/GTADATA/"

web_dir = Path(__file__).parent
script = (web_dir / "carnage3D.js").read_text(encoding="utf-8")
data = (web_dir / "carnage3D.data").read_bytes()

files = re.findall(r'\{filename:"([^"]+)",start:(\d+),end:(\d+)\}', script)
gta_files = [file for file in files if file[0].startswith(GTADATA_PREFIX)]
if not gta_files:
    sys.exit("GTA data is not found in carnage3D.data")

for name, start, end in gta_files:
    path = Path(sys.argv[1]) / name[len(GTADATA_PREFIX):]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data[int(start):int(end)])

print(f"{len(gta_files)} files extracted")
