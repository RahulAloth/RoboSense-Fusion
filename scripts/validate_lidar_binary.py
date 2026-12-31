#!/usr/bin/env python3
"""Validate nuScenes LIDAR_TOP .pcd.bin files listed in sample_data.json.

Checks structural integrity and numerical plausibility, not original-file checksums.
Requires: numpy. Exit status 0=pass, 1=validation failures, 2=setup error.
"""
import argparse
import json
from pathlib import Path
import sys
import numpy as np

BYTES_PER_POINT = 20  # x, y, z, intensity, ring: five float32 values


def validate_file(path, max_range):
    errors, warnings = [], []
    try:
        size = path.stat().st_size
        if size == 0:
            return 0, ['empty file'], warnings
        if size % BYTES_PER_POINT:
            return 0, [f'file size {size} not divisible by {BYTES_PER_POINT}'], warnings
        with path.open('rb') as handle:
            raw = np.fromfile(handle, dtype='<f4')
    except OSError as exc:
        return 0, [f'cannot read file: {exc}'], warnings
    if raw.size * 4 != size:
        return 0, ['short read'], warnings
    points = raw.reshape(-1, 5)
    count = len(points)
    if not count:
        errors.append('zero points')
        return count, errors, warnings
    finite = np.isfinite(points)
    if not finite.all():
        errors.append(f'{np.count_nonzero(~finite)} non-finite field values')
    rings = points[:, 4]
    valid_ring = np.isfinite(rings) & (rings >= 0) & (rings <= 31) & (rings == np.floor(rings))
    if not valid_ring.all():
        errors.append(f'{np.count_nonzero(~valid_ring)} invalid ring indices (expected integers 0..31)')
    xyz = points[:, :3]
    if max_range is not None:
        valid_xyz = np.isfinite(xyz).all(axis=1)
        suspicious = np.count_nonzero(valid_xyz & (np.linalg.norm(xyz, axis=1) > max_range))
        if suspicious:
            warnings.append(f'{suspicious} points beyond {max_range:g} m from sensor')
    if count < 100:
        warnings.append(f'low point count: {count}')
    return count, errors, warnings


def main():
    parser = argparse.ArgumentParser(description='Validate nuScenes LIDAR_TOP binary files')
    parser.add_argument('--dataset', type=Path, default=Path.home() / 'RoboSense-Fusion/data/nuscenes',
                        help='Dataset root containing v1.0-mini, samples, sweeps')
    parser.add_argument('--metadata-version', default='v1.0-mini')
    parser.add_argument('--warn-range', type=float, default=200.0,
                        help='Warn if a point exceeds this distance in meters (0 disables)')
    parser.add_argument('--max-details', type=int, default=30)
    args = parser.parse_args()
    if args.warn_range < 0 or not np.isfinite(args.warn_range) or args.max_details < 0:
        parser.error('warn-range and max-details must be nonnegative and finite')
    root = args.dataset.expanduser()
    metadata = root / args.metadata_version / 'sample_data.json'
    try:
        with metadata.open(encoding='utf-8') as f:
            records = json.load(f)
        if not isinstance(records, list):
            raise ValueError('sample_data.json must be a list')
    except (OSError, ValueError) as exc:
        print(f'ERROR: Could not load {metadata}: {exc}', file=sys.stderr)
        return 2
    lidar = [r for r in records if isinstance(r, dict) and
             Path(r.get('filename', '')).parent.name == 'LIDAR_TOP' and
             r.get('filename', '').endswith('.pcd.bin')]
    if not lidar:
        print('ERROR: No LIDAR_TOP .pcd.bin records found', file=sys.stderr)
        return 2
    passed = failed = total_points = warnings_count = 0
    for record in lidar:
        relative = Path(record['filename'])
        if relative.is_absolute() or '..' in relative.parts:
            count, errors, warnings = 0, ['unsafe metadata path'], []
        else:
            count, errors, warnings = validate_file(root / relative, args.warn_range or None)
        total_points += count
        if errors:
            failed += 1
        else:
            passed += 1
        warnings_count += len(warnings)
        if (errors or warnings) and failed + warnings_count <= args.max_details:
            print(f'{relative}:')
            for item in errors:
                print(f'  ERROR: {item}')
            for item in warnings:
                print(f'  WARNING: {item}')
    print('\n=== nuScenes LiDAR Binary Validation ===')
    print(f'Total files       : {len(lidar)}')
    print(f'Validated files   : {passed}')
    print(f'Failed files      : {failed}')
    print(f'Total points      : {total_points}')
    print(f'Warnings          : {warnings_count}')
    print(f'Result            : {"PASS" if failed == 0 else "FAIL"}')
    print('Note: PASS means structural/numeric checks passed, not checksum authenticity.')
    return 1 if failed else 0


if __name__ == '__main__':
    raise SystemExit(main())
