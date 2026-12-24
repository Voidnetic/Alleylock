"""Draws the game's mouse cursor: a dark blade with a neon edge (cyan to violet, like the logo) and a glowing keyhole.

Plain Python, no packages:  <engine>/Engine/Binaries/ThirdParty/Python3/Win64/python.exe Tools/Cursor/make_cursor.py
Writes Content/Slate/Cursors/AlleylockCursor*.png (one per display scale) and Saved/CursorPreview*.png.
Config/DefaultEngine.ini points the game at them; TIP / SIZE is the hot spot there.
"""
import math
import multiprocessing
import os
import struct
import zlib

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SIZE = 48                   # the drawing below is made on a square this big
ZOOM = 1.15                 # how much larger it comes out, at 100% display scale
TIP = (6.0, 6.0)            # the point that clicks, on that square
# Outline in the cursor's own axes: along the blade from the tip, and sideways from it.
BLADE = [(0, 0), (24, 11.5), (22.5, 5.2), (36, 4.2), (39, 0)]
KEYHOLE = (19.5, 2.5)       # distance from the tip, radius of its round head
# File name ending: colour at the tip, colour at the tail, how white the rim is.
CURSORS = {
    "": ((0.1, 0.8, 1.0), (0.7, 0.2, 1.0), 0.55),        # normal: cyan to violet
    "_Attack": ((1.0, 0.16, 0.08), (0.8, 0.0, 0.2), 0.12),  # over an enemy: red
}
AXIS = math.radians(52)     # leans like a normal pointer


def shape():
    points = BLADE + [(a, -s) for a, s in reversed(BLADE[1:-1])]
    c, n = math.cos(AXIS), math.sin(AXIS)
    return [(TIP[0] + a * c - s * n, TIP[1] + a * n + s * c) for a, s in points]


SHAPE = shape()


def distance(x, y, points):
    """Signed distance to a polygon, negative inside."""
    best, inside = 1e9, False
    for i, (ax, ay) in enumerate(points):
        bx, by = points[i - 1]
        ex, ey, wx, wy = bx - ax, by - ay, x - ax, y - ay
        t = max(0.0, min(1.0, (wx * ex + wy * ey) / (ex * ex + ey * ey)))
        best = min(best, math.hypot(wx - ex * t, wy - ey * t))
        if (ay > y) != (by > y) and x < ex * (y - ay) / ey + ax:
            inside = not inside
    return -best if inside else best


def mix(a, b, t):
    t = max(0.0, min(1.0, t))
    return tuple(p + (q - p) * t for p, q in zip(a, b))


def over(under, colour, alpha):
    r, g, b, a = under  # premultiplied
    k = 1 - alpha
    return colour[0] * alpha + r * k, colour[1] * alpha + g * k, colour[2] * alpha + b * k, alpha + a * k


def sample(x, y, colours):
    c, n = math.cos(AXIS), math.sin(AXIS)
    along = (x - TIP[0]) * c + (y - TIP[1]) * n
    side = -(x - TIP[0]) * n + (y - TIP[1]) * c
    neon = mix(colours[0], colours[1], (along - 6) / 28)
    d = distance(x, y, SHAPE)
    out = (0.0, 0.0, 0.0, 0.0)
    if d > 0:
        out = over(out, neon, 0.55 * math.exp(-d / 1.7) * max(0.0, 1 - d / 6))
        if d < 1.1:
            out = over(out, (0.01, 0.01, 0.03), 0.9)  # dark rim, so it shows on bright ground too
        return out
    # Two facets: one side catches the light.
    out = over(out, mix((0.05, 0.06, 0.15), neon, 0.24 if side > 0 else 0.05), 1.0)
    key = KEYHOLE[0]
    hole = math.hypot(along - key, side) - KEYHOLE[1]
    if key < along < key + 7:
        hole = min(hole, abs(side) - (0.8 + 0.2 * (along - key)))
    if hole < 0:
        out = over(out, mix(neon, (1, 1, 1), 0.75), 1.0)
    else:
        out = over(out, neon, 0.6 * math.exp(-hole / 1.2))
    if d > -1.9:
        out = over(out, mix(neon, (1, 1, 1), colours[2] if d > -1.0 else 0.1), 1.0)
    return out


def render(scale, colours, samples=4):
    scale *= ZOOM
    size = round(SIZE * scale)
    rows = []
    for py in range(size):
        row = []
        for px in range(size):
            total = [0.0] * 4
            for i in range(samples * samples):
                s = sample((px + (i % samples + 0.5) / samples) / scale, (py + (i // samples + 0.5) / samples) / scale, colours)
                total = [t + v for t, v in zip(total, s)]
            alpha = total[3] / samples ** 2
            row.append(tuple(v / total[3] for v in total[:3]) + (alpha,) if alpha > 0.004 else (0, 0, 0, 0))
        rows.append(row)
    return rows


def save(path, rows):
    raw = b"".join(b"\0" + bytes(round(255 * max(0, min(1, v))) for pixel in row for v in pixel) for row in rows)
    chunk = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as file:
        file.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", len(rows[0]), len(rows), 8, 6, 0, 0, 0))
                   + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def preview(name, normal, colours):
    """Large, and at real size on night grass, stone and near-black."""
    grounds = [(0.05, 0.12, 0.07), (0.45, 0.47, 0.5), (0.012, 0.012, 0.034)]
    big = render(8 / ZOOM, colours, 1)
    rows = [[grounds[2] + (1,) for _ in range(384 + 160)] for _ in range(384)]

    def paste(image, left, top):
        for y, row in enumerate(image):
            for x, (r, g, b, a) in enumerate(row):
                rows[top + y][left + x] = mix(rows[top + y][left + x][:3], (r, g, b), a) + (1,)
    for y in range(384):
        for x in range(384, 544):
            rows[y][x] = grounds[y // 128] + (1,)
    paste(big, 0, 0)
    for index in range(3):
        paste(normal, 436, 36 + 128 * index)
    save(os.path.join(ROOT, "Saved", "CursorPreview%s.png" % name), rows)


if __name__ == "__main__":
    jobs = [(name, s) for name in CURSORS for s in (1, 1.25, 1.5, 1.75, 2)]
    with multiprocessing.Pool(4) as pool:
        images = pool.starmap(render, [(s, CURSORS[name]) for name, s in jobs])
    for (name, s), image in zip(jobs, images):
        save(os.path.join(ROOT, "Content", "Slate", "Cursors", "AlleylockCursor%s%s.png" % (name, "" if s == 1 else "@%gx" % s)), image)
        if s == 1:
            preview(name, image, CURSORS[name])
