# Genera Resources/Assets/background.png a partir de la imagen de referencia:
# borra los textos y mandos que el plugin dibuja en vivo.
# Uso: python make_background.py referencia.png salida.png   (requiere Pillow)
import sys
from PIL import Image, ImageDraw, ImageFilter

im = Image.open(sys.argv[1]).convert("RGB")

def patch(dst, src):
    """Cubre el rectangulo dst estirando la franja limpia src."""
    x0, y0, x1, y1 = dst
    size = (x1 - x0, y1 - y0)
    mask = Image.new("L", size, 0)                      # bordes difuminados
    ImageDraw.Draw(mask).rectangle((3, 2, size[0] - 4, size[1] - 3), fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(1.5))
    im.paste(im.crop(src).resize(size, Image.BILINEAR), (x0, y0), mask)

def row(xs, y0, y1, sy0, sy1, half=68):
    for x in xs:
        patch((x - half, y0, x + half, y1), (x - half, sy0, x + half, sy1))

row([161, 313, 461], 385, 410, 414, 430)          # distortion
row([161, 313, 461], 610, 636, 637, 645)          # chorus
row([1115, 1263, 1410], 384, 409, 413, 428)       # delay
row([1114, 1263, 1411], 598, 621, 624, 634)       # reverb fila 1
row([1114, 1263, 1411], 741, 767, 773, 792)       # reverb fila 2
row([672], 740, 763, 764, 769, half=55)           # cutoff
patch((752, 660, 893, 737), (752, 737, 893, 752)) # filter type / voice mode
patch((140, 752, 230, 778), (140, 786, 230, 798)) # left
patch((388, 752, 478, 778), (388, 786, 478, 798)) # right
patch((680, 245, 890, 270), (680, 271, 890, 277)) # factory presets
patch((662, 190, 908, 224), (662, 186, 908, 190)) # nombre de preset

# Faders: quitar los tiradores, repitiendo una franja limpia de la ranura
for cx, hy in [(640, 478), (731, 394), (823, 352), (914, 471)]:
    patch((cx - 18, hy - 27, cx + 18, hy + 28), (cx - 18, hy - 46, cx + 18, hy - 28))

im.save(sys.argv[2], optimize=True)
