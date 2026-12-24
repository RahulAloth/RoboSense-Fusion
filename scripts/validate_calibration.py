#!/usr/bin/env python3
"""Check nuScenes LiDAR calibration and ego-pose metadata consistency."""
import argparse
import json
from pathlib import Path
import numpy as np


def transform(record):
    t = np.asarray(record['translation'], dtype=float)
    q = np.asarray(record['rotation'], dtype=float)
    if t.shape != (3,) or q.shape != (4,) or not np.isfinite(t).all() or not np.isfinite(q).all():
        raise ValueError('Invalid translation or quaternion')
    if not np.isclose(np.linalg.norm(q), 1, atol=1e-5):
        raise ValueError('Non-unit quaternion')
    w, x, y, z = q
    R = np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)],
                  [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)],
                  [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])
    if not np.allclose(R.T @ R, np.eye(3), atol=1e-5) or not np.isclose(np.linalg.det(R), 1, atol=1e-5):
        raise ValueError('Invalid rotation matrix')
    T = np.eye(4)
    T[:3, :3], T[:3, 3] = R, t
    return T


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--dataset', type=Path, default=Path.home() / 'RoboSense-Fusion/data/nuscenes')
    args = parser.parse_args()
    base = args.dataset / 'v1.0-mini'
    try:
        def load(name):
            with (base / name).open() as f:
                return json.load(f)
        records = load('sample_data.json')
        cal = {r['token']: r for r in load('calibrated_sensor.json')}
        poses = {r['token']: r for r in load('ego_pose.json')}
    except (OSError, ValueError, KeyError) as exc:
        print('Metadata error:', exc)
        return 1
    lidar = [r for r in records if '/LIDAR_TOP/' in r.get('filename', '')]
    failures = 0
    for record in lidar:
        try:
            a = transform(cal[record['calibrated_sensor_token']])
            b = transform(poses[record['ego_pose_token']])
            combined = b @ a
            if not np.allclose(np.linalg.inv(combined) @ combined, np.eye(4), atol=1e-5):
                raise ValueError('Inverse check failed')
        except (KeyError, ValueError, TypeError, np.linalg.LinAlgError) as exc:
            failures += 1
            print('FAILED:', record.get('filename', '<unknown>'), exc)
    print('Total LiDAR records:', len(lidar))
    print('Validated:', len(lidar)-failures)
    print('Errors:', failures)
    return 0 if lidar and failures == 0 else 1


if __name__ == '__main__':
    raise SystemExit(main())
