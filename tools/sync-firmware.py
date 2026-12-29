"""Copy only the portable source set, or check for drift without writing."""
from pathlib import Path
import argparse
import shutil
import sys

root = Path(__file__).resolve().parents[1]
out = root / "firmware/main/shared"
parser = argparse.ArgumentParser()
parser.add_argument("--write", action="store_true", help="Refresh the generated firmware copy")
args = parser.parse_args()
bad = []
for pattern in ("ports/*.h", "core/tools/*.h", "core/scoring/*.h", "core/training/*.h", "core/training/*.cpp",
                "ui/model/*.h", "ui/model/*.cpp", "ui/pages/*.cpp", "ui/pages/*.h",
                "ui/widgets/*.h", "ui/fonts/ap*.c", "ui/fonts/OFL.txt"):
    sources = list(root.glob(pattern))
    if not sources:
        sys.exit("Missing " + pattern)
    for src in sources:
        dest = out / src.relative_to(root)
        if args.write:
            dest.parent.mkdir(exist_ok=True, parents=True)
            shutil.copyfile(src, dest)
        if not dest.exists() or dest.read_bytes() != src.read_bytes():
            bad.append(str(dest))
if bad:
    sys.exit("Differences in shared firmware sources: " + ", ".join(bad))
print("Shared training sources: PASS")
