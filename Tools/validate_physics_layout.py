#!/usr/bin/env python3
"""Static layout checks. Does not execute Chaos or compile Unreal."""
import math
import re
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
source = Path(sys.argv[1]) if len(sys.argv)>1 else root / "Source/WrestlingPhysics/Private/WPPhysicsFighter.cpp"
header = Path(sys.argv[2]) if len(sys.argv)>2 else root / "Source/WrestlingPhysics/Public/WPPhysicsFighter.h"
cpp = source.read_text()
enum = re.search(r"enum Part : int32\s*\{([^}]+)\}", header.read_text()).group(1)
ids = [x.strip() for x in enum.split(",") if x.strip() != "Count"]
rows = re.findall(r'\{TEXT\("([^"]+)"\),\s*\{([^}]+)\},\s*\{([^}]+)\},\s*([\d.]+),\s*([\d.]+),\s*([\d.]+)f?,\s*(\w+),\s*\{([^}]+)\},', cpp)
assert len(rows) == len(ids), "Part descriptor count differs from enum"
parts = []
for i, row in enumerate(rows):
    name, center, rotation, radius, half_height, mass, parent, _ = row
    center = tuple(map(float, center.split(",")))
    rotation = tuple(map(float, rotation.split(",")))
    radius, half_height, mass = map(float, (radius, half_height, mass))
    axes = {(0.,0.,0.):2, (0.,0.,90.):1, (90.,0.,0.):0}
    assert rotation in axes, f"Non-axis-aligned body needs extended test: {name}"
    assert 0 < radius <= half_height and mass > 0
    assert (i == 0 and parent == "INDEX_NONE") or (i > 0 and parent in ids[:i]), name
    parts.append((ids[i], center, axes[rotation], radius, half_height, mass, parent))

# The cores of axis-aligned capsule segments have exact AABB distance.
# Adjacent body-pair collision is explicitly disabled by each joint.
clearance = []
for i, a in enumerate(parts):
    for b in parts[i+1:]:
        if a[0] == b[6] or b[0] == a[6]:
            continue
        gaps = []
        for axis in range(3):
            ea = a[4]-a[3] if a[2] == axis else 0
            eb = b[4]-b[3] if b[2] == axis else 0
            gaps.append(max(0, abs(a[1][axis]-b[1][axis])-ea-eb))
        separation = math.sqrt(sum(x*x for x in gaps))-a[3]-b[3]
        clearance.append((separation, a[0], b[0]))
minimum = min(clearance)
assert minimum[0] >= 0, f"Non-adjacent overlap: {minimum}"
bindings = re.findall(r'Add\(\w+, TEXT\("([^"]+)"\),', cpp)
assert len(set(bindings)) == len(parts), "Missing or duplicate rig bindings"
print(f"{len(parts)} bodies, {len(parts)-1} joints, {sum(x[5] for x in parts):.1f} kg")
print(f"Non-adjacent start pose: {len(clearance)} pairs checked, minimum {minimum[0]:.1f} cm ({minimum[1]}, {minimum[2]})")
print(f"{len(set(bindings))} unique render-bone bindings")
