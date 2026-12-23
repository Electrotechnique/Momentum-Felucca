# contact sheet of shots/*.ppm (2 columns, 2x scale): sheet.py OUT.png
import sys, glob
from PIL import Image
fs = sorted(glob.glob('shots/*.ppm'))
ims = [Image.open(f).resize((640, 480), Image.NEAREST) for f in fs]
W = Image.new('RGB', (1290, 490 * ((len(ims) + 1) // 2)), (90, 0, 90))
for i, im in enumerate(ims):
    W.paste(im, ((i % 2) * 650, (i // 2) * 490))
W.save(sys.argv[1] if len(sys.argv) > 1 else 'shots/sheet.png')
print(fs)
