"""Renders the sign, an accordion drawn open against the painted boards of a dance pavilion, for the icon and the installers' pictures.

    python3 tools/look/sign.py icon Resources/Brand/icon.png 1 128                square, 1024 pixels
    python3 tools/look/sign.py side installer/pictures/side-250.png 1 128         tall, 534 x 1022
    python3 tools/make_brand.py                                                   all the other sizes, from these two

The last two arguments are the scale and the samples. Half a minute each."""
import bpy, sys, math, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from kit import *
from mathutils import Matrix
what, out, scale, samples = sys.argv[1], sys.argv[2], float(sys.argv[3]), int(sys.argv[4])
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene
W, H = (1024, 1024) if what == 'icon' else (534, 1022); w, h = 10.0, 10.0 * H / W                                       # the picture is ten units wide; its middle is at 0, 0
size, mid = (.93, -.1) if what == 'icon' else (.92, -1.3)

petrol = material('petrol', '#0d3a42', '#14505a', '#1b626c', (.45, .65), 0, (4, 4, .22), 2.0, .12, None, dirt=.5)
def plain(name, color, rough, metal=0, coat=0):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = rgb(color); b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal; b.inputs['Coat Weight'].default_value = coat; b.inputs['Coat Roughness'].default_value = .06; return m
red, cream, wine, dark, gold = plain('red', '#8c1510', .38, 0, .35), plain('cream', '#f3e7cf', .35, 0, .5), plain('wine', '#5a0d10', .7), plain('dark', '#140808', .6), plain('gold', '#e2b052', .25, 1)
x = -w / 2 - .6
for ww in (2.3, 2.5, 2.2, 2.4, 2.6): slab(x + .02, x + ww - .02, -h / 2 - 1, h / 2 + 1, .9, 1.4, petrol, .05, .01, .5); x += ww

# the accordion: everything turns about a point under it
PIVOT = (0, -8.6); R0, R1, OPEN, FOLDS = 5.75, 11.0, 14.5, 9
def turn(o, deg, dx=0.0):
    a = math.radians(deg); o.rotation_euler = (0, a, 0); o.scale = (size,) * 3
    X, Z = dx * math.cos(a) + PIVOT[0], -dx * math.sin(a) + PIVOT[1]; o.location = (X * size, 0, Z * size + mid); return o
def box(x0, x1, z0, z1, y0, y1, mat, soft):
    v = [(x, y, z) for y in (y0, y1) for x, z in ((x0, z0), (x1, z0), (x1, z1), (x0, z1))]
    o = mesh('box', v, [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)], mat, True); bevel(o, soft, 6); return o
def fold(a0, a1, r0, r1, front, back, mat):              # a wedge between two angles
    v = []
    for y in (front, back):
        for r, a in ((r0, a0), (r1, a0), (r1, a1), (r0, a1)): t = math.radians(a); v.append(((PIVOT[0] + r * math.sin(t)) * size, y, (PIVOT[1] + r * math.cos(t)) * size + mid))
    o = mesh('fold', v, [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)], mat); bevel(o, .02, 2); return o
step = 2 * OPEN / FOLDS
for i in range(FOLDS):
    a = -OPEN + i * step; fold(a + step * .10, a + step * .90, R0 + .12, R1 - .12, -.55, .5, wine)                          # the cloth, and a cream edge on every fold
    fold(a + step * .28, a + step * .72, R0, R1, -.85, .5, cream)
for side in (-1, 1):
    a = side * OPEN; wide = 1.95
    x0, x1 = (0, wide) if side > 0 else (-wide, 0)
    turn(box(x0, x1, R0 - .22, R1 + .22, -1.0, .6, red, .22), a); inner = .12 * side
    turn(box(*sorted((inner - .1, inner + .1)), R0 - .26, R1 + .26, -1.06, .64, gold, .05), a)
    if side > 0:
        for col in range(3):
            for row in range(6 if col != 1 else 5):
                z = R0 + .62 + row * .82 + (.41 if col == 1 else 0); o = turned([(.0001, -.16), (.13, -.155), (.19, -.10), (.2, .05)], cream, (0, 0, 0), 'y', seg=32)
                r_, t = z, math.radians(a); dx = .56 + col * .5; o.scale = (size,) * 3; o.location = ((PIVOT[0] + dx * math.cos(t) + r_ * math.sin(t)) * size, -1.05, (PIVOT[1] - dx * math.sin(t) + r_ * math.cos(t)) * size + mid)
    else:
        for row in range(6): z = R0 + .75 + row * .76; turn(box(-1.62, -.46, z - .13, z + .13, -1.03, -.7, dark, .1), a)
if what == 'side':                                       # a string of bulbs over it
    colors = [glow('b%d' % i, c, k) for i, (c, k) in enumerate((('#ffc56a', 3.2), ('#ff3a24', 2.6), ('#ffb020', 3), ('#1fae98', 2.2)))]
    for z, sag, n in ((h / 2 - 1.6, 1.0, 5), (h / 2 - 3.6, 1.3, 6)):
        P = lambda u: (-6 + 12 * u, -.6, z - sag * (1 - (2 * u - 1) ** 2)); tube([P(i / 40) for i in range(41)], .035, dark)
        for i in range(n): p = P((i + .5) / n); turned([(.0001, -.42), (.2, -.36), (.3, -.05), (.22, .2), (.1, .3)], colors[(i + n) % 4], (p[0], p[1], p[2] - .36), 'z', seg=24)

# light: the lamps of the evening from above, the white night from the side
light('AREA', (-5, -10, 9), '#ffe2b8', 2600, 6, (0, 0, 0)); light('AREA', (9, -8, 3), '#bcd3e0', 900, 7, (1, 0, 0)); light('AREA', (0, -18, -3), '#ffe8cc', 700, 14, (0, 0, 0))
world = bpy.data.worlds.new('w'); S.world = world; world.use_nodes = True; world.node_tree.nodes['Background'].inputs[0].default_value = rgb('#6b7f84'); world.node_tree.nodes['Background'].inputs[1].default_value = .10
cam = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', cam); S.collection.objects.link(co); S.camera = co; D = 34
co.location = (0, -D, 0); co.rotation_euler = (math.pi / 2, 0, 0); cam.sensor_fit = 'HORIZONTAL'; cam.lens = 36 * D / w; cam.clip_end = 200
S.render.engine = 'CYCLES'; S.cycles.samples = samples; S.cycles.use_denoising = True; S.cycles.use_adaptive_sampling = True; S.cycles.device = 'CPU'; S.cycles.max_bounces = 6; S.cycles.sample_clamp_indirect = 4
S.render.resolution_x, S.render.resolution_y = int(W * scale), int(H * scale); S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - High Contrast'; S.view_settings.exposure = .1
S.render.image_settings.file_format = 'PNG'; S.render.image_settings.color_mode = 'RGB'; S.render.filepath = str(pathlib.Path(out).resolve()); bpy.ops.render.render(write_still=True)
