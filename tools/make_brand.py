# Makes the icon and the pictures of the two installers, for Windows and for the Mac, in all their sizes:
#   python3 tools/make_brand.py            (needs numpy and Pillow; writes Resources/Brand/ and installer/pictures/)
# The large ones come from two rendered pictures, a red accordion on the boards of a dance pavilion: icon.png and side-250.png, made by
# tools/look/sign.py. The small ones and those of one color are drawn here, in the shape the sign has in the window
# (drawSign() in Source/Plugin/PelimanniLookAndFeel.h).
import struct, zlib
from pathlib import Path
import numpy as np
from PIL import Image

repo = Path(__file__).resolve().parents[1]
RED, PETROL, PRINT = (0xc4, 0x35, 0x24), (0x0f, 0x3f, 0x48), (0xf8, 0xec, 0xdb)

def sign(x, y, size, folds=5):
    """An accordion drawn open, in a square: its two cases, and the folds between them. drawSign() in the window has the same figures."""
    def at(angle, r, aside=0.0):                                                                                       # (all of it turns about a point far under it)
        a = np.radians(angle); return np.array((x + size * (0.5 + (r * np.sin(a) + aside * np.cos(a)) / 9.5), y + size * (0.5 + (8.35 - r * np.cos(a) + aside * np.sin(a)) / 9.5)))
    cases = [[at(s * 14.5, 5.5, s * 0.1), at(s * 14.5, 11.25, s * 0.1), at(s * 14.5, 11.25, s * 1.95), at(s * 14.5, 5.5, s * 1.95)] for s in (-1, 1)]
    step = 26.0 / folds
    return cases, [[at(-13 + (i + 0.2) * step, 5.8), at(-13 + (i + 0.2) * step, 11.0), at(-13 + (i + 0.8) * step, 11.0), at(-13 + (i + 0.8) * step, 5.8)] for i in range(folds)]

def coverage(shapes, width, height, fine=8):
    """How much of every pixel lies inside one of the convex shapes, 0 to 1."""
    out = np.zeros((height, width), np.float32)
    xs = (np.arange(width * fine, dtype=np.float32) + 0.5) / fine
    for top in range(0, height, 64):                                                                               # (in strips, to stay small)
        rows = min(64, height - top)
        ys = (np.arange(rows * fine, dtype=np.float32)[:, None] + 0.5) / fine + top
        inside = np.zeros((rows * fine, width * fine), bool)
        for shape in shapes:
            one = np.ones_like(inside)
            for (ax, ay), (bx, by) in zip(shape, shape[1:] + shape[:1]): one &= (bx - ax) * (ys - ay) - (by - ay) * (xs - ax) <= 1e-4
            other = np.ones_like(inside)
            for (ax, ay), (bx, by) in zip(shape, shape[1:] + shape[:1]): other &= (bx - ax) * (ys - ay) - (by - ay) * (xs - ax) >= -1e-4
            inside |= one | other
        out[top:top + rows] = inside.reshape(rows, fine, width, fine).mean(axis=(1, 3))
    return out

def rounded(x, y, size, radius, steps=24):
    corners = [(x + size - radius, y + radius, -90), (x + size - radius, y + size - radius, 0), (x + radius, y + size - radius, 90), (x + radius, y + radius, 180)]
    return [np.array((cx + radius * np.cos(np.radians(start + 90 * k / steps)), cy + radius * np.sin(np.radians(start + 90 * k / steps)))) for cx, cy, start in corners for k in range(steps + 1)]

def flat(width, height, colour, alpha=1.0):
    return np.dstack([np.full((height, width), c, np.float32) for c in colour] + [np.full((height, width), alpha, np.float32)])

def lay(picture, mask, colour):
    """The colour over the picture, where the mask is. Alpha is not premultiplied."""
    below = picture[..., 3]; alpha = mask + below * (1 - mask)
    for c in range(3): picture[..., c] = np.where(alpha > 0, (colour[c] * mask + picture[..., c] * below * (1 - mask)) / np.maximum(alpha, 1e-6), colour[c])
    picture[..., 3] = alpha
    return picture

def png(picture, dots=None):
    """dots: how many of its pixels make a centimetre, where that matters."""
    bytes8 = np.dstack([picture[..., :3], picture[..., 3] * 255]).round().astype(np.uint8)
    if (bytes8[..., 3] == 255).all(): bytes8 = bytes8[..., :3]
    height, width, channels = bytes8.shape
    chunk = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    rows = np.hstack([np.zeros((height, 1), np.uint8), bytes8.reshape(height, -1)])
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6 if channels == 4 else 2, 0, 0, 0)) + (chunk(b"pHYs", struct.pack(">IIB", dots * 100, dots * 100, 1)) if dots else b"") + chunk(b"IDAT", zlib.compress(rows.tobytes(), 9)) + chunk(b"IEND", b"")

def rendered(file, width, height):
    """One of the two rendered pictures, in another size."""
    return np.dstack([np.asarray(Image.open(file).convert("RGB").resize((width, height), Image.LANCZOS), np.float32), np.ones((height, width), np.float32)])

def icon(size):
    """The accordion on its boards. Small ones get the flat sign, larger and with fewer folds, on plain petrol: there the render is a smudge."""
    if size > 48: return rendered(brand / "icon.png", size, size)
    side = 0.98 * size; cases, folds = sign((size - side) / 2, (size - side) / 2, side, 3 if size < 40 else 5)
    return lay(lay(flat(size, size, PETROL), coverage(cases, size, size), RED), coverage(folds, size, size), PRINT)

def ico(sizes):
    pictures = [png(icon(s)) for s in sizes]; at = 6 + 16 * len(sizes); entries = b""
    for s, data in zip(sizes, pictures): entries += struct.pack("<BBBBHHII", s % 256, s % 256, 0, 0, 1, 32, len(data), at); at += len(data)
    return struct.pack("<HHH", 0, 1, len(sizes)) + entries + b"".join(pictures)

brand, pictures = repo / "Resources" / "Brand", repo / "installer" / "pictures"
brand.mkdir(parents=True, exist_ok=True); pictures.mkdir(parents=True, exist_ok=True)
(brand / "icon-small.png").write_bytes(png(icon(32)))
# On a Mac an icon is a tile with round corners and air around it.
mac = flat(1024, 1024, PETROL); mac[100:924, 100:924] = rendered(brand / "icon.png", 824, 824)
mac[..., 3] = coverage([rounded(100, 100, 824, 185)], 1024, 1024, 4)
(brand / "icon-mac.png").write_bytes(png(mac))
(brand / "Pelimanni.ico").write_bytes(ico([16, 20, 24, 32, 40, 48, 64, 128, 256]))
# The Windows installer: a tall picture for its first and last page, and the sign in the corner of the others. One for every size of the letters.
for name, width, height in (("100", 202, 386), ("125", 269, 515), ("150", 336, 643), ("175", 403, 772), ("200", 430, 824)):
    (pictures / f"side-{name}.png").write_bytes(png(rendered(pictures / "side-250.png", width, height)))
for name, size in (("100", 58), ("125", 77), ("150", 97), ("175", 116), ("200", 124), ("250", 159)):
    side = 0.8 * size
    (pictures / f"corner-{name}.png").write_bytes(png(lay(flat(size, size, PRINT, 0.0), coverage(sum(sign((size - side) / 2, (size - side) / 2, side), []), size, size), PRINT)))
# The Mac installer: the sign in the lower left corner of its window, under the list of its pages. In petrol, and in cream for a dark window. (144 dots
# to the inch, or a Mac draws it twice as large.)
for name, colour in (("light", PETROL), ("dark", PRINT)):
    (pictures / f"mac-{name}.png").write_bytes(png(lay(flat(340, 260, colour, 0.0), coverage(sum(sign(74, 28, 168), []), 340, 260), colour), 57))
print("\n".join(f"{p.relative_to(repo)}  {p.stat().st_size}" for d in (brand, pictures) for p in sorted(d.iterdir())))
