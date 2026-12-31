#!/usr/bin/env python3
"""Audit nuScenes LIDAR_TOP .pcd.bin values for lossless smaller field types.

Reads every matching file in chunks. Does not modify source data.
Writes machine-readable JSON evidence and returns nonzero on invalid input.
"""
import argparse
import json
from pathlib import Path
import numpy as np

FIELDS = ("x", "y", "z", "intensity", "ring")
RECORD_BYTES = 20  # five little-endian float32 values


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dataset", type=Path,
                        default=Path.home() / "RoboSense-Fusion/data/nuscenes")
    parser.add_argument("--output", type=Path, default=Path("lidar_datatype_evidence.json"))
    parser.add_argument("--chunk-points", type=int, default=250_000)
    args = parser.parse_args()
    if args.chunk_points < 1:
        parser.error("--chunk-points must be positive")

    # Use the metadata manifest rather than blindly scanning unrelated files.
    metadata = args.dataset / "v1.0-mini" / "sample_data.json"
    try:
        with metadata.open(encoding="utf-8") as stream:
            records = json.load(stream)
        if not isinstance(records, list):
            raise ValueError("sample_data.json must be a list")
    except (OSError, ValueError, TypeError) as exc:
        print("Metadata error:", exc)
        return 1

    paths = []
    for record in records:
        name = record.get("filename", "") if isinstance(record, dict) else ""
        rel = Path(name)
        if rel.parent.name == "LIDAR_TOP" and rel.suffix == ".bin":
            if rel.is_absolute() or ".." in rel.parts:
                print("Unsafe metadata path:", name)
                return 1
            paths.append((name, args.dataset / rel))
    if not paths:
        print("No LIDAR_TOP binary records found")
        return 1

    stats = {name: {"min": None, "max": None, "nonfinite": 0,
                    "noninteger": 0, "outside_uint8": 0,
                    "outside_uint16": 0} for name in FIELDS}
    failures = []
    points_total = 0
    validated = 0
    for name, path in paths:
        try:
            size = path.stat().st_size
            if size == 0 or size % RECORD_BYTES:
                raise ValueError(f"invalid byte count: {size}")
            with path.open("rb") as stream:
                seen = 0
                while True:
                    data = np.fromfile(stream, dtype="<f4", count=args.chunk_points * 5)
                    if not data.size:
                        break
                    if data.size % 5:
                        raise ValueError("partial point record")
                    pts = data.reshape(-1, 5)
                    seen += len(pts)
                    for col, field in enumerate(FIELDS):
                        values = pts[:, col]
                        finite = np.isfinite(values)
                        s = stats[field]
                        s["nonfinite"] += int((~finite).sum())
                        good = values[finite]
                        if not good.size:
                            continue
                        low, high = float(good.min()), float(good.max())
                        s["min"] = low if s["min"] is None else min(s["min"], low)
                        s["max"] = high if s["max"] is None else max(s["max"], high)
                        integer = good == np.trunc(good)
                        s["noninteger"] += int((~integer).sum())
                        s["outside_uint8"] += int(((good < 0) | (good > 255)).sum())
                        s["outside_uint16"] += int(((good < 0) | (good > 65535)).sum())
            if seen != size // RECORD_BYTES:
                raise ValueError("point count mismatch")
            points_total += seen
            validated += 1
        except (OSError, ValueError) as exc:
            failures.append({"file": name, "error": str(exc)})
            print("FAILED:", name, exc)

    for field in FIELDS:
        s = stats[field]
        s["lossless_uint8"] = (s["nonfinite"] == 0 and s["noninteger"] == 0
                               and s["outside_uint8"] == 0 and s["min"] is not None)
        s["lossless_uint16"] = (s["nonfinite"] == 0 and s["noninteger"] == 0
                                and s["outside_uint16"] == 0 and s["min"] is not None)

    result = {"dataset": str(args.dataset), "metadata": str(metadata),
              "source_format": "5 little-endian float32 values per point",
              "record_bytes": RECORD_BYTES, "total_records": len(paths),
              "validated_records": validated, "total_points": points_total,
              "errors": len(failures), "fields": stats, "failures": failures,
              "note": "Lossless integer flags test numeric values, not original float32 bit patterns. "
                      "Changing PointCloud2 types requires conversion and consumer compatibility checks."}
    try:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    except OSError as exc:
        print("Output error:", exc)
        return 1
    print("Total LiDAR records:", len(paths))
    print("Validated:", validated)
    print("Total points:", points_total)
    print("Errors:", len(failures))
    for field, s in stats.items():
        print(f"{field}: min={s['min']} max={s['max']} nonfinite={s['nonfinite']} "
              f"noninteger={s['noninteger']} uint8={s['lossless_uint8']} "
              f"uint16={s['lossless_uint16']}")
    print("Evidence:", args.output)
    return 0 if validated == len(paths) and points_total > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
