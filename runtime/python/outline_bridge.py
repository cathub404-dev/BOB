import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "libraries" / "outline"))

from outline import outline

if len(sys.argv) > 1:
    outline(sys.argv[1])
