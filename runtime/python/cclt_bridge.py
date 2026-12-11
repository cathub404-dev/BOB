import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "libraries" / "cclt"))

import cclt

OPERATIONS = {
    "add": cclt.add,
    "sub": cclt.sub,
    "mul": cclt.mul,
    "div": cclt.div,
}

def parse_number(value):
    if "." in value:
        return float(value)
    return int(value)

def main():
    if len(sys.argv) != 4:
        raise SystemExit("Invalid CCLT arguments")

    operation = sys.argv[1]

    if operation not in OPERATIONS:
        raise SystemExit("Unknown CCLT operation")

    a = parse_number(sys.argv[2])
    b = parse_number(sys.argv[3])

    print(OPERATIONS[operation](a, b))

if __name__ == "__main__":
    main()
