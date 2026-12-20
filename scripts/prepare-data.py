"""Convert the four original MNIST IDX files to the ASMNIST byte layout."""
from pathlib import Path
import gzip
import hashlib
import struct
import sys

EXPECTED = {'t10k-images': '6d87418db22cc8025d05968bec9bd5c3932904b23485740db143a061a2c9d161',
 't10k-labels': 'ddeff807876a9661a1110d45c266c86239a3a1b7d37da0c3716a7a683c852ff5',
 'train-images': '741c988805d008ac6e4c904b69001ba184c24b2c540a4ef403f4c71b676cf757',
 'train-labels': '1feba77c54802fa5339a11837ea4b2866434b83314ec45192930f1df69120c13'}
def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python3 scripts/prepare-data.py /path/to/idx")
    source = Path(sys.argv[1])
    target = Path(__file__).resolve().parents[1] / "data"
    payloads = {}
    for name, digest in EXPECTED.items():
        count = 60000 if name.startswith("train") else 10000
        images = name.endswith("images")
        suffix = "-idx3-ubyte" if images else "-idx1-ubyte"
        path = source / (name + suffix)
        if path.is_file():
            raw = path.read_bytes()
        else:
            with gzip.open(str(path) + ".gz", "rb") as f:
                raw = f.read()
        header = struct.pack(">IIII", 2051, count, 28, 28) if images else struct.pack(">II", 2049, count)
        data = raw[len(header):]
        if not raw.startswith(header) or hashlib.sha256(data).hexdigest() != digest:
            raise SystemExit(f"Unexpected IDX header or payload for {path}")
        payloads[name] = data
    target.mkdir(exist_ok=True)
    for name, data in payloads.items():
        (target / name).write_bytes(data)
        print(name, len(data), "bytes verified")

if __name__ == "__main__":
    main()
