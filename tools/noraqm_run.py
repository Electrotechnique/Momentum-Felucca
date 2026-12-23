# Runs a Felucca generator with Pillow's basic layout (no libraqm): OpenType features are dropped.
import runpy, sys
from PIL import ImageDraw, ImageFont
_text = ImageDraw.ImageDraw.text
def text(self, *a, **k):
    k.pop('features', None); k.pop('language', None); k.pop('direction', None)
    return _text(self, *a, **k)
ImageDraw.ImageDraw.text = text
_gl = ImageFont.FreeTypeFont.getlength
def getlength(self, t, mode='', direction=None, features=None, language=None):
    return _gl(self, t, mode)
ImageFont.FreeTypeFont.getlength = getlength
_gb = ImageFont.FreeTypeFont.getbbox
def getbbox(self, t, *a, **k):
    k.pop('features', None); k.pop('language', None); k.pop('direction', None)
    return _gb(self, t, *a, **k)
ImageFont.FreeTypeFont.getbbox = getbbox
script = sys.argv[1]; sys.argv = sys.argv[1:]
sys.path.insert(0, __import__('os').path.dirname(script))
runpy.run_path(script, run_name='__main__')
