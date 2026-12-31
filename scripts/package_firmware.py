#!/usr/bin/env python3
"""Write release metadata and a SHA-256 checksum for an existing binary."""

import argparse
import hashlib
import json
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("metadata", type=Path)
    parser.add_argument("binary", type=Path)
    args = parser.parse_args()

    metadata = json.loads(args.metadata.read_text(encoding="utf-8"))
    if not isinstance(metadata, dict):
        parser.error("metadata must be a JSON object")
    data = args.binary.read_bytes()
    if not data:
        parser.error("binary must not be empty")
    checksum = hashlib.sha256(data).hexdigest()
    metadata["binary"] = args.binary.name
    metadata["binarySha256"] = checksum
    args.binary.with_suffix(".json").write_text(
        json.dumps(metadata, indent=2) + "\n", encoding="utf-8"
    )
    args.binary.with_suffix(".bin.sha256").write_text(
        f"{checksum}  {args.binary.name}\n", encoding="utf-8"
    )


if __name__ == "__main__":
    main()
