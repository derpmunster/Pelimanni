"""Renders the instruments of the Play page (Resources/Look/inst_*.png) with Blender as a Python module (pip install bpy).

    WHO=piano python3 tools/look/instruments.py inst_piano.png 2 64       who: piano, button, square, harp, chromatic, melodica, electric

880 x 400 units of the design, a hundredth of them here, seen from the front, on nothing. The page moves the bellows by drawing the
picture in three parts: what lies between CUT[who] is pulled wider."""
import bpy, sys, os, math, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from kit import rgb, light, turned, mesh, link, material
who = os.environ.get('WHO', 'piano'); out, scale, samples = sys.argv[1], float(sys.argv[2]), int(sys.argv[3]); samples = max(8, samples)
CUT = dict(piano=(340, 600), button=(340, 600), square=(300, 580), electric=(340, 600))
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; W, H = 8.8, 4.0

def plain(name, color, rough=.4, metal=0, coat=0, sheen=0):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = rgb(color); b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal; b.inputs['Coat Weight'].default_value = coat; b.inputs['Coat Roughness'].default_value = .04; b.inputs['Sheen Weight'].default_value = sheen; return m
def pearl(name, a, b_, c, coat=1.0, size=1.6):
    """Celluloid: clouds of three tones under a clear coat."""
    m = plain(name, b_, .32, .15, coat); t = m.node_tree; N, L = t.nodes, t.links; co = N.new('ShaderNodeTexCoord'); n = N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = size; n.inputs['Detail'].default_value = 3; n.inputs['Distortion'].default_value = 2.6
    r = N.new('ShaderNodeValToRGB'); e = r.color_ramp.elements; e[0].position = .36; e[0].color = rgb(a); e[1].position = .66; e[1].color = rgb(c); k = e.new(.5); k.color = rgb(b_)
    L.new(co.outputs['Object'], n.inputs['Vector']); L.new(n.outputs['Fac'], r.inputs['Fac']); L.new(r.outputs['Color'], N['Principled BSDF'].inputs['Base Color']); return m
M = dict(red=pearl('red', '#3d0208', '#7a0612', '#b81a26'), white=pearl('white', '#cdbfae', '#efe6d8', '#fffaf0'), black=pearl('blackp', '#050507', '#0d0c10', '#1e1b22'), blue=pearl('blue', '#06203a', '#0d3c62', '#2b6c94'),
         green=pearl('green', '#052a22', '#0b4a3a', '#2b7a60'), wood=material('wood', '#2a0f07', '#4a1c0d', '#6d3018', (.25, .4), 0, (1, 1, 6), 1.5, .06, seedy=False, dirt=.4),
         chrome=plain('chrome', '#d8d4cc', .16, 1), gold=plain('gold', '#d9a951', .2, 1), dark=plain('dark', '#070606', .75), cloth=plain('cloth', dict(piano='#3a060d', electric='#071c30').get(who, '#1c0a08'), .8, 0, 0, .05), tape=plain('tape', '#8d1420', .55, 0, 0, .5),
         tapeb=plain('tapeb', '#c39a4a', .4, .5), ivory=plain('ivory', '#f4ecdc', .22, 0, .8), ebony=plain('ebony', '#0a090a', .2, 0, .8), steel=plain('steel', '#aeb4ba', .24, 1), leather=plain('leather', '#1a0b07', .6))
M['wood'].node_tree.nodes['Principled BSDF'].inputs['Coat Weight'].default_value = .9

def box(x0, x1, z0, z1, y0, y1, mat, round_=.1, seg=5):
    """A box with round edges; places in hundredths of the design, z downwards from the top."""
    a, b, c, d = x0, x1, -z1, -z0; v = [(x, y, z) for x in (a, b) for y in (y0, y1) for z in (c, d)]
    o = mesh('box', v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], mat, True)
    m = o.modifiers.new('b', 'BEVEL'); m.width = min(round_, .49 * min(b - a, d - c, y1 - y0)); m.segments = seg; m.limit_method = 'NONE'; m.harden_normals = False
    n = o.modifiers.new('w', 'WEIGHTED_NORMAL'); return o
def button(x, z, y, r, mat, high=.09):
    return turned([(r, .02), (r, -high * .6), (r * .92, -high * .85), (r * .7, -high), (.0001, -high * .96)], mat, (x, y, -z), seg=24)
def bellows(x0, x1, z0, z1, folds, ridge, y=0.0, corner='chrome'):
    w = (x1 - x0) / folds
    for i in range(folds):
        a = x0 + i * w; v = []
        for x, g in ((a, .2), (a + w * .5, 0), (a + w, .2)):                     # valley, ridge, valley: all around
            for px, pz in ((y + g, -z0 - g), (y + g, -z1 + g)): v.append((x, px, pz))
        for x, g in ((a, .2), (a + w * .5, 0), (a + w, .2)): v += [(x, y + 1.6, -z0 - g), (x, y + 1.6, -z1 + g)]
        mesh('fold', v, [(0, 2, 3, 1), (2, 4, 5, 3), (0, 6, 8, 2), (2, 8, 10, 4), (1, 3, 9, 7), (3, 5, 11, 9)], M['cloth'])
        m = a + w * .5; box(m - w * .13, m + w * .13, z0 + .0, z1 - .0, y - .025, y + .05, M[ridge], .02, 2)
        for z in (z0, z1): box(m - w * .2, m + w * .2, z - .03 if z == z0 else z - .17, z + .17 if z == z0 else z + .03, y - .045, y + .1, M[corner], .025, 3)
def grille(x0, x1, z0, z1, y, rows, mat='chrome'):
    box(x0, x1, z0, z1, y - .03, y + .06, M[mat], .05, 4); h = (z1 - z0 - .2) / rows
    for i in range(rows):
        z = z0 + .1 + h * (i + .5); k = 1 - .45 * abs(2 * (i + .5) / rows - 1) ** 2; c = (x0 + x1) / 2; hw = (x1 - x0) / 2 * .8 * k
        box(c - hw, c + hw, z - h * .2, z + h * .2, y - .042, y + .02, M['dark'], .03, 3)
def studs(x0, x1, z0, z1, y, n, mat='gold'):
    for i in range(n):
        u = i / (n - 1); button(x0 + (x1 - x0) * u, z0 + (z1 - z0) * u, y, .028, M[mat], .03)
def basses(x0, x1, z0, z1, cols, rows, y, mat):
    for i in range(rows):
        for j in range(cols): button(x0 + (x1 - x0) * (j + .5) / cols, z0 + (z1 - z0) * (i + .5 + (.22 * j - .3)) / (rows + .5), y, .055, M[mat], .08)
def strap(x0, x1, z0, z1, y):
    box(x0, x1, z0, z1, y - .12, y - .02, M['leather'], .05, 4)
    for z in (z0 + .1, z1 - .1): button((x0 + x1) / 2, z, y - .12, .05, M['gold'], .04)

if who in ('piano', 'electric'):
    body, trim, ridge = ('red', 'white', 'tape') if who == 'piano' else ('blue', 'chrome', 'tapeb')
    box(1.42, 3.46, .1, 3.9, -.15, 1.6, M[body], .22, 8); box(1.2, 1.5, .1, 3.9, -.02, 1.2, M[trim], .08)
    n = 22; z = .22; h = (3.78 - .22) / n; box(.22, 1.4, .16, 3.84, .16, .6, M['dark'], .03)
    for i in range(n): box(.2, 1.36, z + i * h + .006, z + (i + 1) * h - .006, .0, .3, M['ivory'], .022, 3)
    for i in range(n):
        if (i % 7) in (0, 1, 3, 4, 5) and i < n - 1: box(.62, 1.36, z + (i + 1) * h - .048, z + (i + 1) * h + .048, -.13, .2, M['ebony'], .03, 3)
    if who == 'piano': grille(1.72, 3.22, .5, 3.5, -.16, 11)
    else:
        box(1.72, 3.22, .5, 3.5, -.2, 0, M['chrome'], .08); box(1.8, 3.14, .58, 1.9, -.23, 0, M['black'], .05)
        for i in range(9): box(1.9, 3.04, .7 + .125 * i, .75 + .125 * i, -.25, -.1, M['steel'], .02, 2)
        for i in range(6): box(1.88 + .21 * i, 2.03 + .21 * i, 2.1, 2.62, -.3, -.1, M[('white', 'white', 'red', 'white', 'white', 'red')[i]], .03, 3)
        for i in range(4): button(2.02 + .3 * i, 3.06, -.2, .11, M['black'], .13); button(2.02 + .3 * i, 3.06, -.33, .05, M['chrome'], .02)
    studs(1.56, 1.56, .5, 3.5, -.16, 26); studs(3.33, 3.33, .5, 3.5, -.16, 26)
    bellows(3.46, 5.94, .22, 3.78, 13, ridge)
    box(5.94, 7.9, .1, 3.9, -.15, 1.6, M[body], .22, 8); box(6.2, 7.6, .42, 3.58, -.17, 0, M[trim], .1); box(6.27, 7.53, .49, 3.51, -.185, 0, M[body], .08)
    basses(6.5, 7.3, .75, 3.25, 5, 15, -.19, 'white'); strap(7.72, 8.02, .3, 3.7, -.12); studs(6.07, 6.07, .5, 3.5, -.16, 26)
elif who == 'button':
    box(.9, 3.46, .1, 3.9, -.15, 1.6, M['black'], .22, 8); box(.3, 1.72, .24, 3.76, -.1, 1.0, M['red'], .1, 5)
    for j in range(5):
        for i in range(17): button(.5 + .25 * j, .43 + .188 * i + (.094 if j % 2 else 0), -.1, .085, M['white' if (i * 3 + j) % 4 else 'ebony'], .1)
    grille(1.98, 3.24, .45, 3.55, -.16, 12, 'gold'); studs(1.84, 1.84, .4, 3.6, -.16, 28, 'chrome'); studs(3.35, 3.35, .4, 3.6, -.16, 28, 'chrome')
    bellows(3.46, 5.94, .22, 3.78, 13, 'tapeb', corner='gold')
    box(5.94, 8.1, .1, 3.9, -.15, 1.6, M['black'], .22, 8); box(6.2, 7.8, .42, 3.58, -.17, 0, M['gold'], .1); box(6.25, 7.75, .47, 3.53, -.185, 0, M['black'], .08)
    basses(6.42, 7.56, .7, 3.3, 6, 15, -.19, 'white'); strap(7.92, 8.22, .3, 3.7, -.12)
elif who == 'square':
    for side in (0, 1):
        f = (lambda a, b: (a, b)) if side == 0 else (lambda a, b: (8.8 - b, 8.8 - a)); X = lambda q: q if side == 0 else 8.8 - q
        box(*f(.95, 3.02), .3, 3.7, -.15, 1.8, M['wood'], .16, 7); box(*f(2.78, 3.1), .24, 3.76, -.2, 1.6, M['ebony'], .06)
        for q in ((1.18, 2.62, .5, .54), (1.18, 2.62, 3.46, 3.5)): box(*f(q[0], q[1]), q[2], q[3], -.165, 0, M['white'], .012, 2)
        for q in ((1.18, 1.22), (2.58, 2.62)): box(*f(*q), .5, 3.5, -.165, 0, M['white'], .012, 2)
        for a in range(8):                                                           # an inlaid star and scrolls of mother-of-pearl
            t = a * math.pi / 4; o = box(-.05, .05, -.3, .3, -.17, -.1, M['white'], .04, 3); o.location = (X(1.9) + .36 * math.sin(t), 0, -2.0 + .36 * math.cos(t)); o.rotation_euler = (0, t, 0)
        button(X(1.9), 2.0, -.15, .12, M['gold'], .06)
        for zc in (1.02, 2.98):
            for k in (-1, 0, 1): button(X(1.9 + .42 * k), zc, -.15, .1 if k == 0 else .07, M['white'], .03)
        r_ = [(j, i) for j in range(4) for i in range(9)]
        for j, i in r_: o = turned([(.07, 0), (.07, -.16), (.05, -.2), (.0001, -.21)], M['white'], (X(.95 - .02), .2 + .3 * j, -(.62 + .34 * i + .1 * (j % 2))), 'y', seg=20); o.rotation_euler = (0, 0, -math.pi / 2 if side == 0 else math.pi / 2)
        strap(*f(.62, .74), 1.0, 3.0, .1)
    for a, b in ((3.1, 4.28), (4.52, 5.7)): bellows(a, b, .34, 3.66, 7, 'tapeb', corner='steel')
    box(4.26, 4.54, .28, 3.72, -.12, 1.5, M['wood'], .05)
elif who in ('harp', 'chromatic'):
    x0, x1, z0, z1 = (1.1, 7.7, 1.02, 2.98) if who == 'harp' else (.7, 7.8, 1.0, 3.0); n = 10 if who == 'harp' else 12
    box(x0 + .1, x1 - .1, 1.72, 2.52, -.12, 1.2, M['wood' if who == 'harp' else 'black'], .06)
    w = (x1 - x0 - 1.0) / n
    for i in range(n): box(x0 + .5 + i * w + w * .16, x0 + .5 + (i + 1) * w - w * .16, 1.88, 2.36, -.135, .3, M['dark'], .03, 3)
    for q in ((1.67, 1.73), (2.51, 2.57)): box(x0 + .06, x1 - .06, *q, -.1, 1.2, M['gold'], .015, 2)
    for top in (True, False):                                                       # the covers: sheets of steel, rounded, open at the back
        prof = [(.0, 0), (.02, .24), (.12, .48), (.34, .64), (.8, .7), (1.2, .7)]; v = []
        for x in (x0, x0 + .16, x1 - .16, x1):
            k = .55 if x in (x0, x1) else 1
            for y, h in prof: v.append((x, -.06 + y + (0 if k == 1 else .1), (-1.68 + h * k * .95) if top else (-2.56 - h * k * .95)))
        m = len(prof); f = [(i * m + j, (i + 1) * m + j, (i + 1) * m + j + 1, i * m + j + 1) for i in range(3) for j in range(m - 1)]; o = mesh('cover', v, f if top else [q[::-1] for q in f], M['steel'], True)
        s = o.modifiers.new('s', 'SUBSURF'); s.levels = s.render_levels = 3; d = o.modifiers.new('d', 'SOLIDIFY'); d.thickness = .03
        for x in (x0 + .22, x1 - .22): button(x, 1.6 if top else 2.64, -.05, .055, M['gold'], .05)
    if who == 'chromatic': box(x1 - .05, x1 + .5, 1.95, 2.3, .0, .4, M['steel'], .05); button(x1 + .55, 2.12, .1, .19, M['gold'], .2); box(x0 + .3, x1 - .3, 1.8, 2.44, -.2, -.1, M['chrome'], .05); [button(x0 + .5 + (i + .5) * w, 2.12, -.2, .16, M['dark'], .004) for i in range(n)]
elif who == 'melodica':
    box(.7, 8.1, .75, 3.3, -.1, 1.2, M['green'], .3, 9); n = 21; w = 6.7 / n
    box(1.0, 7.8, 1.42, 3.12, -.13, .4, M['dark'], .05)
    for i in range(n): box(1.05 + i * w + .008, 1.05 + (i + 1) * w - .008, 1.48, 3.05, -.24, .2, M['ivory'], .03, 3)
    for i in range(n - 1):
        if (i % 7) in (0, 1, 3, 4, 5): box(1.05 + (i + 1) * w - .09, 1.05 + (i + 1) * w + .09, 1.46, 2.45, -.36, .0, M['ebony'], .035, 3)
    box(1.1, 7.7, .92, 1.24, -.125, .1, M['chrome'], .05)
    for i in range(24): box(1.3 + .26 * i, 1.44 + .26 * i, 1.02, 1.14, -.14, 0, M['dark'], .02, 2)
    box(.25, .8, 1.05, 1.5, .2, .7, M['white'], .12)

# a hall's light: a long window above, a warm lantern to the left, the night to the right
light('AREA', (4.4, -5, 4.6), '#fff2dc', 520, 7, (4.4, 0, -2), 1.2); light('AREA', (-3.5, -5, -.2), '#ffb768', 330, 2.4, (3, 0, -2)); light('AREA', (13, -4, -1.6), '#8db4ff', 260, 3, (6, 0, -2)); light('AREA', (4.4, -9, -5.6), '#ffd9b0', 130, 6, (4.4, 0, -2), 1.0)
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = rgb('#8a8086'); w.node_tree.nodes['Background'].inputs[1].default_value = .55
cam = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', cam); S.collection.objects.link(co); S.camera = co; D = 26; co.location = (W / 2, -D, -H / 2); co.rotation_euler = (math.pi / 2, 0, 0); cam.lens = 36 * D / W; cam.clip_end = 100
S.render.engine = 'CYCLES'; S.cycles.device = 'CPU'; S.cycles.samples = samples; S.cycles.use_denoising = True; S.cycles.max_bounces = 5; S.cycles.use_adaptive_sampling = True; S.cycles.sample_clamp_indirect = 4
S.render.film_transparent = True; S.render.resolution_x = int(W * 100 * scale); S.render.resolution_y = int(H * 100 * scale); S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - Medium High Contrast'; S.view_settings.exposure = .1
S.render.image_settings.file_format = 'PNG'; S.render.image_settings.color_mode = 'RGBA'; S.render.filepath = os.path.abspath(out); bpy.ops.render.render(write_still=True)
