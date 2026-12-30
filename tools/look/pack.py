"""Makes the files of Resources/Look from what pavilion.py and instruments.py rendered: python3 tools/look/pack.py <folder with play.png and f_*.png>
An instrument becomes a JPEG for its colors and a small PNG for what is not there."""
import sys, pathlib, numpy as np; from PIL import Image
src = pathlib.Path(sys.argv[1]); dst = pathlib.Path(__file__).resolve().parents[2] / 'Resources' / 'Look'
for room in ('play', 'synth', 'fx', 'runs', 'presets'):
    if (src / f'{room}.png').exists(): Image.open(src / f'{room}.png').convert('RGB').resize((2760, 1320), Image.LANCZOS).save(dst / f'{room}.jpg', quality=92, subsampling=0)
for who in ('piano', 'button', 'square', 'harp', 'chromatic', 'melodica', 'electric'):
    f = src / f'f_{who}.png'
    if not f.exists(): continue
    im = Image.open(f).convert('RGBA').resize((1760, 800), Image.LANCZOS); a = np.asarray(im).astype(float); m = a[..., 3:] / 255
    rgb = a[..., :3]; low = np.asarray(Image.fromarray((rgb * m).astype('uint8')).reduce(8).resize(im.size)).astype(float)      # (nothing hard at the edge, for the JPEG)
    Image.fromarray(np.where(m > .02, rgb, low).astype('uint8')).save(dst / f'inst_{who}.jpg', quality=91, subsampling=0); im.getchannel('A').save(dst / f'inst_{who}_mask.png', optimize=True)
