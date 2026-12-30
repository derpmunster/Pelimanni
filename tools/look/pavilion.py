"""Renders the Scene of the Play page (Resources/Look/play.jpg) with Blender as a Python module (pip install bpy): a dance pavilion by a
lake on a summer night. python3 tools/look/pavilion.py play.png 2 64. Then saved as a JPEG of quality 92. What stands at y = 0 lies on the
design's grid of 1840 x 880, a hundredth of it here; the six knobs stand where PlayPage has them."""
import bpy, sys, math, os, pathlib, numpy as np; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import kit; from kit import *
out, scale, samples = sys.argv[1], float(sys.argv[2]), int(sys.argv[3])
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; r = kit.R
oak = material('oak', '#2b1710', '#43251a', '#5e3825', (.35, .6), 0, (.22, 4, 4), 2.6, .3, '#9a6a45', .3); oakv = material('oakv', '#24130d', '#381e15', '#4c2b1d', (.4, .7), 0, (4, 4, .22), 2.6, .3, '#8a5b3a', .3)
floor = material('floor', '#3a1d10', '#5a3120', '#7a472d', (.14, .3), 0, (4, .22, 4), 2.6, .12, None); dark = material('slate', '#0b0a10', '#100e16', '#16131d', (.5, .8), 0, (1, 1, 1), 1.2, .1, seedy=False)
def lacquer(name, a, b, c):
    m = bpy.data.materials.new(name); m.use_nodes = True; t = m.node_tree; N, L = t.nodes, t.links; q = N['Principled BSDF']; co = N.new('ShaderNodeTexCoord'); n = N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = 1.1; n.inputs['Distortion'].default_value = 2.4
    k = N.new('ShaderNodeValToRGB'); e = k.color_ramp.elements; e[0].position = .35; e[0].color = rgb(a); e[1].position = .7; e[1].color = rgb(c); z = e.new(.5); z.color = rgb(b); L.new(co.outputs['Object'], n.inputs['Vector']); L.new(n.outputs[0], k.inputs[0]); L.new(k.outputs[0], q.inputs['Base Color'])
    q.inputs['Roughness'].default_value = .42; q.inputs['Coat Weight'].default_value = .7; q.inputs['Coat Roughness'].default_value = .12; return m
red = lacquer('red', '#2a0409', '#43070f', '#5c0c16'); black = lacquer('black', '#070608', '#0e0c10', '#1a171d'); white = lacquer('white', '#c9bba9', '#e9dfcf', '#fbf5ea')
chrome = bpy.data.materials.new('chrome'); chrome.use_nodes = True; q = chrome.node_tree.nodes['Principled BSDF']; q.inputs['Metallic'].default_value = 1; q.inputs['Roughness'].default_value = .2; q.inputs['Base Color'].default_value = rgb('#d9cdb8')

# the night outside: painted on a plane far behind
W, H = 1200, 700; Y, X = np.mgrid[0:H, 0:W]; v = Y / H; hor = .47; g = np.random.default_rng(5)
def c(h): return np.array(rgb(h)[:3])
def grad(t, stops):
    o = np.zeros(t.shape + (3,)); 
    for i in range(3): o[..., i] = np.interp(t, [q[0] for q in stops], [c(q[1])[i] for q in stops])
    return o
img = grad(v, [(0, '#0d1433'), (.22, '#1d2a55'), (.36, '#5b4a72'), (.43, '#b4685f'), (.47, '#f0a45c')])
water = grad((v - hor) / (1 - hor), [(0, '#d98f58'), (.12, '#7d566e'), (.4, '#27305a'), (1, '#0c1430')]); rip = np.repeat(np.cumsum(g.normal(size=(H, W // 60 + 1)), 1)[:, :], 60, 1)[:, :W]; water *= (1 + .10 * np.sin(rip * .6 + v[:, :1] * 900))[..., None]
img = np.where((v > hor)[..., None], water, img)
x = np.arange(W); ridge = lambda a, h, s: hor - h * (1 + sum(np.sin(x * f / W * 6.28 + s * f) / (1 + i) for i, f in enumerate((1.3, 2.9, 7.1)))/ 2.4 * a) - .012 * np.abs(np.interp(x, np.arange(0, W + 9, 7), g.random(W // 7 + 2)))
for h, col, s in ((.035, '#4a3550', 1), (.055, '#1b1830', 4)):
    top = ridge(.6, h, s); m = (v > top[None, :]) & (v <= hor + .002); img[m] = c(col); mir = (v > hor) & (v < hor + (hor - top)[None, :] * .9); img[mir] = .45 * img[mir] + .55 * c(col)
sun = np.exp(-((X / W - .52) ** 2 / .03 + (v - hor) ** 2 / .004)); img += sun[..., None] * c('#ffb870') * .5
for _ in range(90): a, b = g.integers(0, W), g.integers(0, int(H * .28)); img[b:b + 1, a:a + 1] += .5
im = bpy.data.images.new('night', W, H, float_buffer=True); a = np.ones((H, W, 4), np.float32); a[..., :3] = img[::-1]; im.pixels.foreach_set(a.ravel())
m = bpy.data.materials.new('night'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; N.clear(); t = N.new('ShaderNodeTexImage'); t.image = im; e = N.new('ShaderNodeEmission'); e.inputs[1].default_value = .9; o = N.new('ShaderNodeOutputMaterial'); L.new(t.outputs[0], e.inputs[0]); L.new(e.outputs[0], o.inputs[0])
pl = mesh('night', [(-24, 40, -19.4), (42.4, 40, -19.4), (42.4, 40, 19.3), (-24, 40, 19.3)], [(0, 1, 2, 3)], m); uv = pl.data.uv_layers.new(); [setattr(uv.data[i], 'uv', q) for i, q in enumerate(((0, 0), (1, 0), (1, 1), (0, 1)))]

# the pavilion: floor, rail, posts, beams, lamps
for i in range(-10, 60): slab(-20 + i * .9, -19.1 + i * .9 - .015, -6.9, -6.8, .6, 16, floor, .01, .004, 3)
for xx in (-8, -2.2, 3.4, 15, 20.6, 26.4): slab(xx - .22, xx + .22, -7, 9, 15.6, 16, oakv, .04, .02, .8)
slab(-20, 40, -4.2, -3.95, 15.7, 15.95, oak, .03, .01, 2); slab(-20, 40, -5.6, -5.45, 15.75, 15.9, oak, .03, .01, 2)
for i in range(120): slab(-20 + i * .5, -19.93 + i * .5, -6.9, -4.1, 15.8, 15.87, oakv, .01, .004, 3)
for y in (3, 9.5, 16): slab(-20, 40, .9 + y * .1, 1.5 + y * .1, y, y + .5, oak, .04, .02, 1.2)
bulbs = [glow('b', q, 26) for q in ('#ffd08a', '#ffb35c', '#ff8d6a')]
for y, z0, sag, n in ((6, -1.25, .55, 17), (11, -.75, .6, 21)):
    a, b = -3 - y * .4, 21.4 + y * .4; P = lambda u: (a + (b - a) * u, y, z0 - sag * (1 - (2 * ((u * 3) % 1) - 1) ** 2) * .9)
    tube([P(i / 60) for i in range(60)], .012, black)
    for i in range(n):
        p = P((i + .5) / n); turned([(.0001, -.16), (.09, -.13), (.13, 0), (.09, .1), (.04, .14)], bulbs[i % 3], (p[0], p[1], p[2] - .16), 'z', seg=16)

# in front: a beam for the words, two boards for the lists, and the counter with its knobs
slab(-1.5, 20, -1.34, -.6, -.1, .25, oak, .04, .012, .6); slab(-1.5, 20, -1.40, -1.34, -.16, .2, chrome, .02, .004, 2)
for x0, x1 in ((.2, 4.2), (14.2, 18.2)):
    n = 5; w = (x1 - x0) / n
    for i in range(n): slab(x0 + i * w + .006, x0 + (i + 1) * w - .006, -8.8, -1.36, .02 + r.uniform(-.01, .01), .2, oakv, .02, .01, .5)
    slab(x0 + .14, x1 - .14, -8.62, -1.62, .0, .1, dark, .02, .004, 1)
slab(4.24, 14.16, -8.8, -6.36, -.06, .4, red, .06, .003, 2); slab(4.24, 14.16, -6.38, -6.3, -.16, .3, white, .03, .003, 2)
slab(4.24, 14.16, -9.4, -8.74, -.12, .4, black, .05, .003, 2)
for i in range(6):
    x = 5.55 + 1.46 * i; z = -7.2
    turned([(1.13, .06), (1.13, -.05), (1.03, -.08)], chrome, (x, -.06, z), scale=.41); turned([(1, 0), (1, -.34), (.95, -.46), (.86, -.5), (.4, -.52), (.0001, -.52)], black, (x, -.08, z), scale=.41); turned([(.985, -.40), (.95, -.475), (.9, -.485)], chrome, (x, -.08, z), scale=.41)

light('AREA', (9.2, -6, 5.0), '#ffcf95', 620, 9, (9.2, 0, -4), 2); light('AREA', (1, -7, 0), '#ffb469', 300, 3, (3, 0, -5)); light('AREA', (17.4, -7, 0), '#ffb469', 300, 3, (15, 0, -5)); light('AREA', (9.2, -12, -6), '#ffe0c0', 200, 8, (9.2, 0, -7), 1.4)
light('AREA', (9.2, 9, 3), '#ffb060', 900, 12, (9.2, 9, -6), 6); light('AREA', (9.2, 17, 1), '#ff9f6a', 1400, 20, (9.2, 6, -7), 4)
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = rgb('#26305c'); w.node_tree.nodes['Background'].inputs[1].default_value = .5
D = 24; cam = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', cam); S.collection.objects.link(co); S.camera = co; CZ = -2.4
co.location = (9.2, -D, CZ); co.rotation_euler = (math.pi / 2, 0, 0); cam.lens = 36 * D / 18.4; cam.shift_y = (-4.4 - CZ) / 18.4; cam.clip_end = 300; cam.dof.use_dof = True; cam.dof.focus_distance = D; cam.dof.aperture_fstop = cam.lens / 1000 / .34
S.render.engine = 'CYCLES'; S.cycles.device = 'CPU'; S.cycles.samples = samples; S.cycles.use_denoising = True; S.cycles.max_bounces = 5; S.cycles.use_adaptive_sampling = True; S.cycles.sample_clamp_indirect = 4
S.render.resolution_x = int(1840 * scale); S.render.resolution_y = int(880 * scale); S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - Medium High Contrast'; S.view_settings.exposure = 0
S.render.image_settings.file_format = 'PNG'; S.render.filepath = os.path.abspath(out); bpy.ops.render.render(write_still=True)
