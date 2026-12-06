"""Verify the Grizzleweald placements against the 7.3.5 terrain and map bounds."""
import argparse
from functools import cache
import math
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/research"))
from audit_spell_visuals import Table


MAP_ID = 1220
ZONE = 7558
AREA = 8278
GRID_SIZE = 533.33331298828125


def map_bounds(dbc):
    table = Table(dbc / "WorldMapArea.db2", 15, 0xC7E90019)
    index = table.ids.index(1018)
    assert (table.value(index, 6), table.value(index, 7)) == (MAP_ID, ZONE)
    return struct.unpack("<4f", struct.pack("<4I", *(table.value(index, column) for column in range(1, 5))))


@cache
def load_tile(maps, gx, gy):
    tile = (maps / f"{MAP_ID}_{gx:02}_{gy:02}.map").read_bytes()
    assert tile[:12] == b"MAPSv1.9" + struct.pack("<I", 26972)
    area, _, height, _, _, _, hole, hole_size = struct.unpack_from("<8I", tile, 12)
    assert tile[area:area + 4] == b"AREA" and tile[height:height + 4] == b"MHGT"
    return tile, area, height, hole, hole_size


def ground(maps, x, y):
    gx, gy = (32 - position / GRID_SIZE for position in (x, y))
    tile, area, height, hole, hole_size = load_tile(maps, int(gx), int(gy))
    ax, ay = (int(coord * 16) & 15 for coord in (gx, gy))
    flags, area_id = struct.unpack_from("<HH", tile, area + 4)
    if not flags & 1:
        area_id = struct.unpack_from("<H", tile, area + 8 + 2 * (16 * ax + ay))[0]

    flags, low, high = struct.unpack_from("<Iff", tile, height + 4)
    grid_x, grid_y = gx * 128, gy * 128
    px, py = int(grid_x) & 127, int(grid_y) & 127
    u, v = grid_x - int(grid_x), grid_y - int(grid_y)
    if hole_size:
        assert hole_size == 2048
        mask = tile[hole + 8 * (16 * ax + ay) + (px & 7)]
        assert not mask & (1 << (py & 7)), "Map point has a terrain hole"
    if flags & 1:
        return area_id, low

    # GridMap stores integer heights relative to its minimum, and float heights directly.
    code, width, scale, base = ("f", 4, 1, 0)
    if flags & 2:
        code, width, scale, base = ("H", 2, (high - low) / 65535, low)
    elif flags & 4:
        code, width, scale, base = ("B", 1, (high - low) / 255, low)

    def value(index):
        return struct.unpack_from("<" + code, tile, height + 16 + width * index)[0] * scale + base

    a, b, c, d = (value(row * 129 + column)
                  for row, column in ((px, py), (px + 1, py), (px, py + 1), (px + 1, py + 1)))
    center = 2 * value(129 * 129 + px * 128 + py)
    if u + v < 1:
        z = (b - a) * u + (center - a - b) * v + a if u > v else (center - a - c) * u + (c - a) * v + a
    else:
        z = ((b + d - center) * u + (d - b) * v + center - d if u > v
             else (d - c) * u + (c + d - center) * v + center - d)
    return area_id, z


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--release", type=Path, default=ROOT / "build-extractors/bin/Release")
    parser.add_argument("--migration", type=Path,
                        default=ROOT / "sql/updates/world/2026_12_06_06_grizzleweald_moist_grizzlecomb.sql")
    args = parser.parse_args()
    left, right, top, bottom = map_bounds(args.release / "dbc/enUS")
    maps = args.release / "maps"
    # Compare the transform with the existing starter and receiver in this terrain.
    assert ground(maps, 2185.43, 5924.22)[0] == AREA
    assert ground(maps, 2126.28, 5932.00)[0] == AREA
    sql = args.migration.read_text(encoding="utf-8-sig")
    patt = r"SELECT\s+(\d{8})(?: AS `guid`)?,\s+(\d+\.\d+)(?: AS `x`)?,\s+(\d+\.\d+)(?: AS `y`)?,\s+(\d+\.\d+)"
    placements = [(int(guid), float(x), float(y), float(z)) for guid, x, y, z in re.findall(patt, sql)]
    assert [row[0] for row in placements] == list(range(25301001, 25301015))
    assert min(math.hypot(x - u, y - v) for i, (_, x, y, _) in enumerate(placements)
               for _, u, v, _ in placements[i + 1:]) > 3
    for guid, x, y, z in placements:
        map_x = 100 * (y - left) / (right - left)
        map_y = 100 * (x - top) / (bottom - top)
        area, floor = ground(maps, x, y)
        assert 66 <= round(map_x, 1) <= 68.5 and 71.2 <= round(map_y, 1) <= 75.1
        assert area == AREA and abs(floor - z) < 0.02, (guid, area, floor, z)
        print(f"{guid} {map_x:.1f} {map_y:.1f} {floor:.3f} area {area}")
    print("PASS 14 distinct Grizzleweald positions on extracted 26972 terrain")


if __name__ == "__main__":
    main()
