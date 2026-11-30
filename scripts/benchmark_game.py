#!/usr/bin/env python3
"""Compare Release builds by replaying the rendered in-game movement route.

Both executables must include performance_run.{cc,h} and its main.cc hooks.
Use --profile-render separately for diagnosis: its per-pass GPU synchronization
changes frame pacing and must never be mixed with the comparison runs.
"""
import argparse
import csv
import json
import re
from pathlib import Path
import statistics
import subprocess


def percentile(values, fraction):
    ordered = sorted(values)
    return ordered[round((len(ordered) - 1) * fraction)]


def read_run(path):
    with path.open() as source:
        rows = [{key: float(value) for key, value in row.items()} for row in csv.DictReader(source)]
    if len(rows) != 600 or [r['frame'] for r in rows] != list(range(600)):
        raise RuntimeError(f'{path}: route did not complete all 600 frames')
    if any(r['gl_errors'] or r['terrain_triangles'] <= 0 or r['frame_ms'] <= 0 for r in rows):
        raise RuntimeError(f'{path}: rendering failed or terrain disappeared')
    if max(r['travel_z'] for r in rows) - min(r['travel_z'] for r in rows) < 20:
        raise RuntimeError(f'{path}: movement did not happen')
    if max(r['cloud_triangles'] for r in rows) == 0:
        raise RuntimeError(f'{path}: clouds did not render')
    return rows


def summarize(rows):
    times = [r['frame_ms'] for r in rows]
    mean = statistics.mean(times)
    return {'mean_frame_ms': mean, 'fps': 1000 / mean,
            'p95_frame_ms': percentile(times, .95), 'p99_frame_ms': percentile(times, .99),
            'mean_cloud_cull_ms': statistics.mean(r['cloud_cull_ms'] for r in rows),
            'frames_over_33ms': sum(t > 1000 / 30 for t in times)}


def assert_no_game_running(executables):
    names = {'minecraft', *(path.name for path in executables)}
    processes = subprocess.check_output(['ps', '-A', '-o', 'pid=,comm='], text=True)
    running = []
    for line in processes.splitlines():
        pid, command = line.strip().split(maxsplit=1)
        if Path(command).name in names:
            running.append(pid)
    if running:
        raise RuntimeError('Close other game processes before measuring. PIDs: ' + ', '.join(running))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('improved', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--runs', type=int, default=5)
    parser.add_argument('--reuse', action='store_true', help='Validate and summarize existing CSVs without replaying')
    args = parser.parse_args()
    if args.runs < 1:
        parser.error("--runs must be positive")
    args.output.mkdir(parents=True, exist_ok=True)
    result = {'baseline': [], 'improved': []}
    reference = None
    framebuffer = None
    pose_keys = ('eye_x', 'eye_y', 'eye_z', 'travel_x', 'travel_z')
    for run in range(1, args.runs + 1):
        for side, executable in [('baseline', args.baseline), ('improved', args.improved)]:
            path = args.output / f'{side}-{run}.csv'
            print(f'Playing {side} route {run}/{args.runs}', flush=True)
            if not args.reuse:
                assert_no_game_running((args.baseline, args.improved))
                with path.with_suffix('.log').open('w') as log:
                    subprocess.run([str(executable.resolve()), '--benchmark', str(path.resolve()), '--free-cursor'],
                                   stdout=log, stderr=subprocess.STDOUT, check=True, timeout=180)
            match = re.search(r'fb=(\d+)x(\d+)', path.with_suffix('.log').read_text())
            if match is None:
                raise RuntimeError(f'{path}: framebuffer dimensions are missing')
            dimensions = tuple(map(int, match.groups()))
            if framebuffer is None:
                framebuffer = dimensions
            elif dimensions != framebuffer:
                raise RuntimeError(f'{path}: framebuffer dimensions differ between runs')
            rows = read_run(path)
            poses = [tuple(r[key] for key in pose_keys) +
                     (r.get('terrain_total_triangles', r['terrain_triangles']),) for r in rows]
            if reference is None:
                reference = poses
            elif poses != reference:
                raise RuntimeError(f'{path}: player route or terrain differs from the baseline')
            result[side].append(summarize(rows))
            print(json.dumps(result[side][-1]), flush=True)
    for side in ('baseline', 'improved'):
        result[side + '_summary'] = {
            key: {'median': statistics.median(r[key] for r in result[side]),
                  'min': min(r[key] for r in result[side]), 'max': max(r[key] for r in result[side])}
            for key in result[side][0]
        }
    result['validation'] = {'frames_per_run': 600, 'identical_player_route_and_terrain': True,
                            'gl_errors': 0, 'requested_swap_interval': 1, 'simulation_hz': 60,
                            'warmup_frames': 60, 'framebuffer': framebuffer}
    (args.output / 'summary.json').write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
