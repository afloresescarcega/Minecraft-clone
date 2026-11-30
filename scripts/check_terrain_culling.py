#!/usr/bin/env python3
"""Validate the game's --benchmark CSV --culling-route recording.

Capture recordings and JPEGs under build/culling-check, then run:
    python3 scripts/check_terrain_culling.py after.csv --baseline before.csv
All input paths, including symlink targets, must stay inside that directory.
"""

import argparse
import csv
from pathlib import Path


ARTIFACT_ROOT = Path(__file__).resolve().parents[1] / 'build' / 'culling-check'


def artifact_path(value, suffix):
    candidate = (ARTIFACT_ROOT / value).resolve(strict=True)
    if not candidate.is_relative_to(ARTIFACT_ROOT) or candidate.suffix != suffix or not candidate.is_file():
        raise ValueError(f'Expected a {suffix} file inside {ARTIFACT_ROOT}')
    return candidate


def read_rows(path):
    with artifact_path(path, '.csv').open() as source:
        rows = list(csv.DictReader(source))
    if len(rows) != 600 or [int(row['frame']) for row in rows] != list(range(600)):
        raise ValueError(f'{path}: expected all 600 rendered frames')
    if any(int(row['gl_errors']) for row in rows):
        raise ValueError(f'{path}: OpenGL errors')
    return rows


def check_submission(rows):
    poses = ('north', 'sky', 'down', 'east', 'south', 'west',
             'corner', 'away from corner', 'shifted terrain', 'shifted sky')
    for pose, name in enumerate(poses):
        counts = {int(row['terrain_triangles']) for row in rows[pose * 60:(pose + 1) * 60]}
        if len(counts) != 1:
            raise ValueError(f'Unstable terrain submission at {name}: {counts}')
        count = counts.pop()
        print(f'{name}: {count} terrain triangles')
        if pose in (1, 9):
            if count != 0:
                raise ValueError(f'{name}: submitted {count} off-screen terrain triangles')
        elif not 0 < count < int(rows[pose * 60].get('terrain_total_triangles', count)):
            raise ValueError(f'{name}: missing terrain or no terrain culled')


def compare_routes(original, rows):
    pose_keys = ('eye_x', 'eye_y', 'eye_z', 'travel_x', 'travel_z')
    for before, after in zip(original, rows):
        if any(before[key] != after[key] for key in pose_keys):
            raise ValueError('Camera routes differ')
        if int(after['terrain_total_triangles']) != int(before.get('terrain_total_triangles', before['terrain_triangles'])):
            raise ValueError('Generated terrain differs')


def compare_images(path, baseline):
    for frame in range(59, 600, 60):
        before = artifact_path(f'{baseline}.{frame}.jpg', '.jpg').read_bytes()
        after = artifact_path(f'{path}.{frame}.jpg', '.jpg').read_bytes()
        if before != after:
            raise ValueError(f'Rendered image differs at frame {frame}')
    print('PASS: all ten rendered images match the baseline exactly')


def check(path, baseline=None):
    rows = read_rows(path)
    check_submission(rows)
    if baseline:
        compare_routes(read_rows(baseline), rows)
        compare_images(path, baseline)
    print('PASS: terrain submission follows the camera across turns and world shifts')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__,
                                     epilog=f'All input files must be inside {ARTIFACT_ROOT}.')
    parser.add_argument('recording', type=Path)
    parser.add_argument('--baseline', type=Path, help='Compare camera poses, full mesh counts, and captured JPEGs')
    args = parser.parse_args()
    check(args.recording, args.baseline)
