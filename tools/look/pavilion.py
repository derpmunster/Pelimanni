"""Renders the Scene of the Play page (Resources/Look/play.jpg) with Blender as a Python module (pip install bpy): a tanssilava, a Finnish
dance pavilion, by a lake in the white night before Midsummer. python3 tools/look/pavilion.py play.png 1.5 48, and
ROOM=synth (fx, runs, presets) ... for the walls of the other pages. Then saved as a JPEG of quality 92. What stands at y = 0 lies on the
design's grid of 1840 x 880, a hundredth of it here; the knobs are drawn by the window."""
import bpy, sys, math, os, pathlib, numpy as np; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import kit; from kit import *
out, scale, samples = sys.argv[1], float(sys.argv[2]), int(sys.argv[3])
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; r = kit.R
# a tanssilava: honey-colored planks, dark trusses, boards in red ochre and white
timber = material('timber', '#3a2012', '#5e3820', '#86552f', (.45, .7), 0, (.22, 4, 4), 2.6, .22, None); timberv = material('timberv', '#3a2012', '#5e3820', '#86552f', (.45, .7), 0, (4, 4, .22), 2.6, .22, None)
floor = material('floor', '#8e5526', '#b9783a', '#dca25c', (.16, .32), 0, (4, .22, 4), 2.6, .08, None, dirt=.4)
ochre = material('ochre', '#5c1a11', '#76241a', '#8c3022', (.6, .8), 0, (4, 4, .22), 2.6, .16, None, dirt=.8); ochreh = material('ochreh', '#5c1a11', '#76241a', '#8c3022', (.55, .75), 0, (.22, 4, 4), 2.6, .16, None, dirt=.8)
paint = material('paint', '#cfc8b8', '#e6e0d2', '#f3eee2', (.4, .6), 0, (1, 1, .3), 2.2, .08, None, dirt=.7, seedy=False); dark = material('slate', '#0c2026', '#0f272e', '#122d35', (.6, .85), 0, (1, 1, 1), 1.2, .05, seedy=False)
petrol = material('petrol', '#0d3a42', '#12474f', '#17545d', (.45, .65), 0, (4, 4, .22), 2.4, .12, None, dirt=.8)
def lacquer(name, a, b, c):
    m = bpy.data.materials.new(name); m.use_nodes = True; t = m.node_tree; N, L = t.nodes, t.links; q = N['Principled BSDF']; co = N.new('ShaderNodeTexCoord'); n = N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = 1.1; n.inputs['Distortion'].default_value = 2.4
    k = N.new('ShaderNodeValToRGB'); e = k.color_ramp.elements; e[0].position = .35; e[0].color = rgb(a); e[1].position = .7; e[1].color = rgb(c); z = e.new(.5); z.color = rgb(b); L.new(co.outputs['Object'], n.inputs['Vector']); L.new(n.outputs[0], k.inputs[0]); L.new(k.outputs[0], q.inputs['Base Color'])
    q.inputs['Roughness'].default_value = .42; q.inputs['Coat Weight'].default_value = .7; q.inputs['Coat Roughness'].default_value = .12; return m
black = lacquer('black', '#070608', '#0e0c10', '#1a171d')
chrome = bpy.data.materials.new('chrome'); chrome.use_nodes = True; q = chrome.node_tree.nodes['Principled BSDF']; q.inputs['Metallic'].default_value = 1; q.inputs['Roughness'].default_value = .2; q.inputs['Base Color'].default_value = rgb('#d9cdb8')

ROOM = os.environ.get('ROOM', 'play')
def frame(x0, x1, z0, z1, w=.045):                      # a notice board: dark, with a thin white frame
    slab(x0, x1, z0, z1, .0, .1, dark, .01, .002, 1)
    for q in ((x0, x1, z1 - w, z1), (x0, x1, z0, z0 + w), (x0, x0 + w, z0 + w, z1 - w), (x1 - w, x1, z0 + w, z1 - w)): slab(*q, -.07, .1, paint, .008, .002, 1.2)
def wall():                                              # the other pages: painted boards, and a notice board for each part of the page
    for z in (-.315, .02): slab(-1.5, 20, z - .33 if z < 0 else z - .305, z if z < 0 else z + .4, -.12, .25, ochreh, .015, .003, .8)
    slab(-1.5, 20, -.735, -.66, -.18, .2, paint, .015, .003, 2)
    for i in range(48): slab(-1 + i * .451, -1 + (i + 1) * .451 - .006, -9.4, -.7, .12 + r.uniform(-.004, .004), .4, petrol, .02, .002, 1.2)
    for x0, y0, x1, y1 in PANELS[ROOM]: frame(x0 / 100 - .035, x1 / 100 + .035, -y1 / 100 - .035, -y0 / 100 + .035, .022)       # (the frames stand between the parts, clear of their words)
PANELS = dict(synth=[(24, 84, 826, 484), (840, 84, 1816, 264), (840, 274, 1816, 484), (24, 494, 543, 638), (553, 494, 1062, 638), (1072, 494, 1341, 638), (1351, 494, 1540, 638), (1550, 494, 1816, 638),
                     (24, 648, 217, 868), (227, 648, 418, 868), (428, 648, 860, 868), (870, 648, 1140, 868), (1150, 648, 1540, 868), (1550, 648, 1816, 868)],
              fx=[(24, 84, 1816, 134), (24, 144, 376, 418), (386, 144, 656, 418), (666, 144, 936, 418), (946, 144, 1456, 418), (1466, 144, 1816, 418), (24, 428, 936, 868), (946, 428, 1816, 868)],
              runs=[(24, 84, 696, 868), (706, 84, 1816, 438), (706, 448, 1816, 566), (706, 576, 1136, 868), (1146, 576, 1816, 868)],
              presets=[(24, 84, 452, 868), (462, 84, 1336, 868), (1346, 84, 1816, 246), (1346, 256, 1816, 606), (1346, 616, 1816, 868)])

def hall():
    # the night outside: painted on a plane far behind
    W, H = 1200, 700; Y, X = np.mgrid[0:H, 0:W]; v = Y / H; hor = .626; g = np.random.default_rng(5)
    def c(h): return np.array(rgb(h)[:3])
    def grad(t, stops):
        o = np.zeros(t.shape + (3,)); 
        for i in range(3): o[..., i] = np.interp(t, [q[0] for q in stops], [c(q[1])[i] for q in stops])
        return o
    img = grad(v, [(0, '#5f8fb0'), (.36, '#7fb0c6'), (.50, '#c9cfc4'), (.57, '#f3b684'), (.626, '#f8c990')])                       # the night before Midsummer: it does not get dark
    water = grad((v - hor) / (1 - hor), [(0, '#f3c79c'), (.12, '#d6b7a6'), (.4, '#86a9b6'), (1, '#4c7689')]); rip = np.repeat(np.cumsum(g.normal(size=(H, W // 60 + 1)), 1)[:, :], 60, 1)[:, :W]; water *= (1 + .07 * np.sin(rip * .6 + v[:, :1] * 900))[..., None]
    img = np.where((v > hor)[..., None], water, img)
    x = np.arange(W); ridge = lambda a, h, s: hor - h * (1 + sum(np.sin(x * f / W * 6.28 + s * f) / (1 + i) for i, f in enumerate((1.3, 2.9, 7.1)))/ 2.4 * a) - .012 * np.abs(np.interp(x, np.arange(0, W + 9, 7), g.random(W // 7 + 2)))
    for h, col, s in ((.024, '#8a9fa6', 1), (.026, '#3b5f55', 4)):
        top = ridge(.6, h, s); m = (v > top[None, :]) & (v <= hor + .002); img[m] = c(col); mir = (v > hor) & (v < hor + (hor - top)[None, :] * .9); img[mir] = .55 * img[mir] + .45 * c(col)
    sun = np.exp(-((X / W - .40) ** 2 / .02 + (v - hor + .02) ** 2 / .003)); img += sun[..., None] * c('#ffd9a0') * .5
    # birches on the shore: white trunks and small leaves
    for bx, wd, seed in ((.312, 8, 1), (.342, 5, 2), (.655, 6, 3), (.688, 9, 4), (.42, 4, 5), (.60, 4, 6)):
        q = np.random.default_rng(seed); cx = bx * W + 14 * np.sin(np.linspace(0, 2.2, H) + seed); foot = int((.67 + .006 * wd) * H)
        for yy in range(0, foot): img[yy, int(cx[yy]):int(cx[yy]) + wd] = c('#efe9dc') * (.62 + .3 * np.linspace(1, .4, wd))[:, None] * (.35 if q.random() < .10 else 1)
        for _ in range(int(170 * wd)):
            t = q.random() ** .9 * .60 * H; ox = q.normal(0, 8 * wd * (1 - .3 * t / H)); px, py = int(cx[int(t)] + ox), int(t + abs(ox) * .35); rr = q.integers(2, 5)
            if 0 < px < W - 6 and 0 < py < H - 6: img[py:py + rr, px:px + rr] = c(('#3f6b45', '#57834a', '#7a9d55', '#a7b765')[q.integers(0, 4)]) * q.uniform(.7, 1.1)
    im = bpy.data.images.new('night', W, H, float_buffer=True); a = np.ones((H, W, 4), np.float32); a[..., :3] = img[::-1]; im.pixels.foreach_set(a.ravel())
    m = bpy.data.materials.new('night'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; N.clear(); t = N.new('ShaderNodeTexImage'); t.image = im; e = N.new('ShaderNodeEmission'); e.inputs[1].default_value = .8; o = N.new('ShaderNodeOutputMaterial'); L.new(t.outputs[0], e.inputs[0]); L.new(e.outputs[0], o.inputs[0])
    pl = mesh('night', [(-24, 40, -19.4), (42.4, 40, -19.4), (42.4, 40, 19.3), (-24, 40, 19.3)], [(0, 1, 2, 3)], m); uv = pl.data.uv_layers.new(); [setattr(uv.data[i], 'uv', q) for i, q in enumerate(((0, 0), (1, 0), (1, 1), (0, 1)))]

    # the pavilion: floor, a low wall of boards with a white rail, white posts, trusses, bulbs
    for i in range(-10, 60): slab(-20 + i * .9, -19.1 + i * .9 - .015, -6.9, -6.8, .6, 16, floor, .008, .002, 3)
    for xx in (-8.4, -2.6, 3.2, 15.2, 21.0, 26.8): slab(xx - .2, xx + .2, -7, 9, 15.6, 16, paint, .03, .008, .8)
    for i in range(108): slab(-20 + i * .56, -19.46 + i * .56, -6.9, -4.75, 15.75, 15.87, ochre, .012, .004, 3)
    slab(-20, 40, -4.75, -4.5, 15.5, 15.95, paint, .03, .006, 2); slab(-20, 40, -6.9, -6.6, 15.6, 15.95, paint, .02, .006, 2)
    def bar(a, b, y, w, mat, d=.14):                       # a timber from one point to another
        dx, dz = b[0] - a[0], b[1] - a[1]; n = math.hypot(dx, dz); o = slab(-n / 2, n / 2, -w / 2, w / 2, -d, d, mat, .02, .01, .9); o.location = ((a[0] + b[0]) / 2, y, (a[1] + b[1]) / 2); o.rotation_euler = (0, -math.atan2(dz, dx), 0)
    for y in (3.2, 7.6, 12.0, 15.8):                         # trusses: a tie, two rafters, a web between them
        tie, cx = -2.02 + .012 * y, 9.2; bar((-12, tie), (30.4, tie), y, .42, timber)
        P = lambda u: (cx + u * 16, tie + 3.6 * (1 - abs(u)) + .3)
        bar(P(-1), P(0), y, .36, timber); bar(P(1), P(0), y, .36, timber)
        us = [-.86, -.62, -.38, -.16, .16, .38, .62, .86]
        for a, b in zip(us, us[1:]): bar((P(a)[0], tie), P((a + b) / 2), y, .2, timberv, .09); bar(P((a + b) / 2), (P(b)[0], tie), y, .2, timberv, .09)
    slab(-22, 40, 3.6, 3.8, .5, 16, timber, 0, 0, 3)
    bulbs = [glow('b%d' % i, q, k) for i, (q, k) in enumerate((('#ffdca0', 30), ('#ff5340', 16), ('#ffdca0', 30), ('#ffc23a', 24), ('#ffdca0', 30), ('#3fb7a4', 12)))]
    for y, z0, sag, n in ((5.4, -2.35, .34, 31), (10, -2.3, .4, 37), (14.2, -2.15, .4, 43)):
        a, b = -4 - y * .5, 22.4 + y * .5; P = lambda u: (a + (b - a) * u, y, z0 - sag * (1 - (2 * ((u * 5) % 1) - 1) ** 2))
        tube([P(i / 100) for i in range(101)], .012, black)
        for i in range(n):
            p = P((i + .5) / n); turned([(.0001, -.15), (.08, -.12), (.115, 0), (.08, .09), (.035, .13)], bulbs[i % 6], (p[0], p[1], p[2] - .15), 'z', seg=16)

    # in front: a board for the words, two notice boards for the lists, and the front of the stage with its knobs
    for z in (-1.32, -.985, -.65, -.315, .02): slab(-1.5, 20, z, z + .33, -.12, .25, ochreh, .015, .003, .8)
    slab(-1.5, 20, -.735, -.705, -.15, .2, paint, .01, .002, 2); slab(-1.5, 20, -1.42, -1.33, -.18, .2, paint, .02, .003, 2)
    for x0, x1 in ((.2, 4.2), (14.2, 18.2)):
        slab(x0 + .1, x1 - .1, -8.72, -1.46, .0, .1, dark, .01, .002, 1)
        for q in ((x0, x1, -1.5, -1.42), (x0, x1, -8.8, -8.66), (x0, x0 + .14, -8.66, -1.5), (x1 - .14, x1, -8.66, -1.5)): slab(*q, -.08, .1, paint, .015, .003, 1.2)
    for i in range(22): slab(4.24 + i * .451, 4.24 + (i + 1) * .451 - .006, -8.8, -6.42, -.06 + r.uniform(-.004, .004), .4, petrol, .02, .002, 1.2)
    slab(4.24, 14.16, -6.44, -6.3, -.16, .3, paint, .02, .003, 2); slab(4.24, 14.16, -9.4, -8.72, -.12, .4, paint, .02, .003, 2)

(hall if ROOM == 'play' else wall)()
light('AREA', (9.2, -7, 5.0), '#ffe6c6', 700, 10, (9.2, 0, -4.4), 2.4); light('AREA', (2, -8, -2), '#ffe0bd', 160, 4, (2.2, 0, -5)); light('AREA', (16.4, -8, -2), '#ffe0bd', 160, 4, (16.2, 0, -5)); light('AREA', (9.2, -12, -6), '#fff0dc', 240, 9, (9.2, 0, -7), 1.4)
light('AREA', (9.2, 8, 1.5), '#ffc785', 1500, 14, (9.2, 9, -6), 8); light('AREA', (9.2, 24, 2), '#ffd8b0', 5200, 26, (9.2, 6, -6.6), 6); light('AREA', (9.2, 6, -6), '#ffcf98', 420, 16, (9.2, 8, 2), 6)
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = rgb('#a9c3cc'); w.node_tree.nodes['Background'].inputs[1].default_value = .35
D = 24; cam = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', cam); S.collection.objects.link(co); S.camera = co; CZ = -2.4
co.location = (9.2, -D, CZ); co.rotation_euler = (math.pi / 2, 0, 0); cam.lens = 36 * D / 18.4; cam.shift_y = (-4.4 - CZ) / 18.4; cam.clip_end = 300; cam.dof.use_dof = True; cam.dof.focus_distance = D; cam.dof.aperture_fstop = cam.lens / 1000 / .13
S.render.engine = 'CYCLES'; S.cycles.device = 'CPU'; S.cycles.samples = samples; S.cycles.use_denoising = True; S.cycles.max_bounces = 5; S.cycles.use_adaptive_sampling = True; S.cycles.sample_clamp_indirect = 4
S.render.resolution_x = int(1840 * scale); S.render.resolution_y = int(880 * scale); S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - Medium High Contrast'; S.view_settings.exposure = 0
S.render.image_settings.file_format = 'PNG'; S.render.filepath = os.path.abspath(out); bpy.ops.render.render(write_still=True)
