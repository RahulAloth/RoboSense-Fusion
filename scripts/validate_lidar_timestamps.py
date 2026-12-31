#!/usr/bin/env python3

import json
import argparse
from pathlib import Path


def validate_timestamps(dataset_root):
    metadata_file = dataset_root / "v1.0-mini" / "sample_data.json"

    if not metadata_file.is_file():
        print(f"ERROR: Metadata not found: {metadata_file}")
        return 1

    with open(metadata_file, "r") as f:
        records = json.load(f)

    lidar_records = [
        r for r in records
        if "LIDAR_TOP" in r["filename"]
    ]

    validated = 0
    errors = 0

    for record in lidar_records:
        filepath = dataset_root / record["filename"]

        if not filepath.is_file():
            print(f"MISSING FILE: {filepath}")
            errors += 1
            continue

        try:
            filename_timestamp = int(
                filepath.name.split("__")[-1].split(".")[0]
            )
        except (ValueError, IndexError):
            print(f"INVALID FILENAME: {filepath.name}")
            errors += 1
            continue

        metadata_timestamp = record["timestamp"]

        if filename_timestamp != metadata_timestamp:
            print(f"TIMESTAMP MISMATCH: {filepath.name}")
            errors += 1
        else:
            validated += 1

    print("\n=== LiDAR Timestamp Validation ===")
    print(f"Total LiDAR records : {len(lidar_records)}")
    print(f"Validated           : {validated}")
    print(f"Errors              : {errors}")

    return 0 if errors == 0 else 1


def main():
    parser = argparse.ArgumentParser(
        description="Validate nuScenes LiDAR timestamps"
    )

    parser.add_argument(
        "--dataset",
        type=Path,
        default=Path.home() / "RoboSense-Fusion/data/nuscenes",
        help="Path to nuScenes dataset root"
    )

    args = parser.parse_args()

    return validate_timestamps(args.dataset)


if __name__ == "__main__":
    raise SystemExit(main())
