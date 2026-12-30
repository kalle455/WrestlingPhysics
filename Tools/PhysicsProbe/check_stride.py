"""Audit a stride_probe.gd run from 120 Hz contact and pose measurements."""
import csv
import json
import math
import sys
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(directory):
    data = json.loads((directory / 'probe_result.json').read_text())
    _, stand, walk = data['summary']
    schedule = data['controller_profile']
    require(schedule in ('stride', 'stop') and data['fps'] == 120, 'Use the stride probe at 120 Hz')
    with (directory / 'stride.csv').open() as f:
        rows = [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f) if r['mode'] == '2']
    require(len(rows) == round(data['seconds'] * 120), 'Incomplete recording')
    require(all(t['tick'] == i and all(map(math.isfinite, t.values()))
                for i, t in enumerate(rows, 1)), 'Discontinuous or invalid telemetry')
    for case in (stand, walk):
        require(case['finite'] and case['max_joint_gap_m'] < .03, 'Invalid body/constraint')
        require(case['min_pelvis_m'] > .70 and case['max_chest_tilt_deg'] < 30, 'Lost balance')
    require(stand['max_displacement_m'] < .15, 'Excessive standing drift')
    layout = json.loads((directory / 'layout.json').read_text())
    head = next(i for i, body in enumerate(layout) if body['id'] == 'Head')
    for mode, name in [(1, 'stand'), (2, 'walk')]:
        tilt = [math.degrees(math.acos(max(-1., min(1., frame[mode][head][1][2]))))
                for frame in data['frames']]
        print(f"{name} mean/peak head tilt {sum(tilt)/len(tilt):.2f}/{max(tilt):.2f} deg")
    require(walk['step_aborts'] == 0, 'Aborted swing')
    landed, closing, slip, heights = [], [], [], []
    expected, start = 0, None
    for i, r in enumerate(rows):
        if r['swing'] >= 0:
            require(r['swing'] == expected, 'Unexpected swing side')
            if start is None:
                start = i
        if r['landed'] < 0:
            continue
        require(r['landed'] == expected and start is not None, 'Non-alternating or unstarted landing')
        f, b = ('l', 'r') if expected == 0 else ('r', 'l')
        fx, bx, by = 'f'+f+'x', 'f'+b+'x', 'f'+b+'y'
        air_start = None
        lifted, peak = False, 0
        for j in range(start, i):
            t = rows[j]
            if t['g'+f] == 0 and t['c'+f] >= .02 and t['g'+b] and t['n'+b] >= 25:
                if air_start is None:
                    air_start = j
                peak = max(peak, t['c'+f])
                if j-air_start+1 >= 3 and t[fx]-rows[air_start][fx] >= .05:
                    lifted = True
            else:
                air_start = None
        require(lifted and r[fx]-rows[start][fx] >= .05, 'No continuous clear advance')
        require(all(t['g'+f] and t['n'+f] >= 25 and abs(t['v'+f]) < .45
                    for t in rows[i-3:i+1]), 'Unloaded or fast touchdown')
        if r['closing']:
            require(abs(r[fx]-r[bx]) <= .09, 'Failed to close stance')
            closing.append(i)
        else:
            require(r[fx]-r[bx] >= .05, 'No forward placement')
            slip.append(max(math.hypot(t[bx]-rows[start][bx], t[by]-rows[start][by])
                            for t in rows[start:i+1]))
            heights.append(peak)
            landed.append(i)
        require(r['steps'] == len(landed) and r['settled'] == len(closing), 'Counter mismatch')
        start, expected = None, 1-expected
    require(len(landed) == walk['step_landings'] and len(landed) >= 10, 'Missing forward steps')
    require(rows[-1]['steps'] == len(landed) and rows[-1]['settled'] == len(closing), 'Invalid totals')
    require(len(rows) >= 3600 or schedule != 'stride' or data['gait_speed_m_s'] != .55,
            'Use 30 seconds for the reference run')
    print(f"{schedule}: {len(landed)} strides, {len(closing)} closing steps, "
          f"peak clearance per stride {100*min(heights):.2f}–{100*max(heights):.2f} cm, "
          f"max stance excursion {100*max(slip):.2f} cm, final X {rows[-1]['px']:.3f} m")
    if schedule == 'stop':
        require(len(closing) == 2, 'Expected two closing steps')
        for stop, end in [(9, 12), (20, 26)]:
            window = rows[(stop*120)-1:end*120-1]
            require(len(window) == (end-stop)*120 and all(t['speed'] == 0 for t in window), 'Bad stop window')
            require(all(t['swing'] < 0 for t in window[180:]), 'Failed to settle after release')
            print(f"  release at {stop}s, displacement {window[-1]['px']-window[0]['px']:.3f} m, "
                  f"after 1.5s {window[-1]['px']-window[180]['px']:.3f} m")
        require(sum(1 for i in landed if i < 1440) >= 10 and sum(1 for i in landed if i >= 1440) >= 10,
                'Failed to restart')
    else:
        speed = (rows[-1]['px']-rows[119]['px']) / ((len(rows)-120)/120)
        print(f"  mean forward velocity during command {speed:.3f} m/s")
        if data['gait_speed_m_s'] == .55:
            require(.5 <= speed <= 1.5, 'Outside the walking speed range')


if __name__ == '__main__':
    verify(Path(sys.argv[1]) if len(sys.argv) > 1 else Path.cwd())
