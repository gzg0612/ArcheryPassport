"""Run the native IDF CLI outside Git Bash's MSYS environment."""
import os
import subprocess
import sys
from pathlib import Path

for key in ("MSYSTEM", "CC", "CXX"):
    os.environ.pop(key, None)
script = Path(os.environ["IDF_PATH"]) / "tools" / "idf.py"
raise SystemExit(subprocess.call([sys.executable, str(script), *sys.argv[1:]]))
