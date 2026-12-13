"""Inspect the game layer of a Teeworlds 0.7 DATA v4 map (no external packages).

Usage: python tools/read_dm1.py path/to/dm1.map
Coordinates are zero-based, x grows rightward and y grows downward.
"""

import argparse
import struct
import zlib
from pathlib import Path


TILES = {
    0: (".", "air"), 1: ("#", "solid"), 2: ("!", "death"), 3: ("=", "nohook"),
    192: ("S", "spawn"), 197: ("A", "armor"), 198: ("H", "health"),
    199: ("P", "shotgun"), 200: ("G", "grenade"), 201: ("N", "ninja"),
    202: ("L", "laser"),
}


def game_grid(data):
    header = struct.Struct("<4s8i")
    magic, version, size, _, types, items, blocks, item_size, raw_size = header.unpack_from(data)
    if magic != b"DATA" or version != 4 or size + 16 != len(data):
        raise ValueError("Expected a complete DATA v4 map")
    # Item directory, then raw block offsets and their uncompressed lengths.
    directory = header.size + 12 * types
    count = items + 2 * blocks
    start = directory + 4 * count
    raw = start + item_size
    if min(types, items, blocks, item_size, raw_size) < 0 or raw + raw_size != len(data):
        raise ValueError("Invalid directory size")
    offsets = struct.unpack_from(f"<{count}i", data, directory)
    for offset in offsets[:items]:
        if not 0 <= offset <= item_size - 8:
            raise ValueError("Invalid item offset")
        key, length = struct.unpack_from("<Ii", data, start + offset)
        if not 0 <= length <= item_size - offset - 8:
            raise ValueError("Invalid item length")
        if key >> 16 != 5 or length < 15 * 4:  # MAPITEMTYPE_LAYER
            continue
        layer = struct.unpack_from("<15i", data, start + offset + 8)
        if layer[1] != 2 or not layer[6] & 1:  # LAYERTYPE_TILES, TILESLAYERFLAG_GAME
            continue
        tile_version, width, height = layer[3:6]
        index = layer[14]
        if not (0 <= index < blocks and width > 0 and height > 0 and width * height <= 1024 * 1024):
            raise ValueError("Invalid game layer")
        begin = offsets[items + index]
        end = offsets[items + index + 1] if index + 1 < blocks else raw_size
        expected = offsets[items + blocks + index]
        if not (0 <= begin < end <= raw_size and 0 < expected <= width * height * 4):
            raise ValueError("Invalid tile block")
        stream = zlib.decompressobj()
        packed = stream.decompress(data[raw + begin:raw + end], expected + 1)
        if not stream.eof or len(packed) != expected:
            raise ValueError("Tile block length mismatch")
        # Tilemap v4 runs may continue across a row boundary.
        tiles = []
        for tile, _, skip, _ in struct.iter_unpack("4B", packed):
            repeats = 1 + skip if tile_version >= 4 else 1
            if len(tiles) + repeats > width * height:
                raise ValueError("Overfull tile block")
            tiles.extend([tile] * repeats)
        if len(tiles) != width * height:
            raise ValueError("Incomplete tile block")
        return [tiles[n:n + width] for n in range(0, len(tiles), width)]
    raise ValueError("Missing game layer")


def report(grid):
    width = len(grid[0])
    print(f"{width} x {len(grid)}; origin at top left; x right, y down")
    for divisor in (10, 1):
        print("   " + "".join(str(x // divisor % 10) for x in range(width)))
    positions = {}
    for y, row in enumerate(grid):
        print(f"{y:02}", "".join(TILES.get(t, ("?", ""))[0] for t in row))
        for x, tile in enumerate(row):
            positions.setdefault(tile, []).append((x, y))
    print("\nTiles: id glyph name count [(x,y), ...]")
    for tile, coords in sorted(positions.items()):
        print(tile, *TILES.get(tile, ("?", "unknown")), len(coords), coords if tile > 1 else "")
    print("\nWalkable platform tops: y x_start..x_end (inclusive)")
    for y in range(1, len(grid)):
        start = None
        for x in range(width + 1):
            if x < width and grid[y][x] in (1, 3) and grid[y - 1][x] not in (1, 2, 3):
                if start is None:
                    start = x
            elif start is not None:
                print(f"{y:02} {start:02}..{x - 1:02}")
                start = None


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("map", type=Path)
    report(game_grid(parser.parse_args().map.read_bytes()))
