# Ersetzt die Standard-Symbole der Android-App durch das Bo-Twins-Symbol (aus den PWA-Symbolen)
import os, re
from PIL import Image, ImageDraw
root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
res = os.path.join(os.path.dirname(__file__), 'android/app/src/main/res')
icon = Image.open(os.path.join(root, 'icon-512.png')).convert('RGBA')
mask = Image.open(os.path.join(root, 'icon-maskable-512.png')).convert('RGBA')
legacy = {'mdpi': 48, 'hdpi': 72, 'xhdpi': 96, 'xxhdpi': 144, 'xxxhdpi': 192}
for d, s in legacy.items():
    p = os.path.join(res, 'mipmap-' + d); os.makedirs(p, exist_ok=True)
    im = icon.resize((s, s), Image.LANCZOS); im.save(os.path.join(p, 'ic_launcher.png'))
    big = icon.resize((s * 4, s * 4), Image.LANCZOS)
    m = Image.new('L', (s * 4, s * 4), 0); ImageDraw.Draw(m).ellipse((0, 0, s * 4 - 1, s * 4 - 1), fill=255)
    big.putalpha(m); big.resize((s, s), Image.LANCZOS).save(os.path.join(p, 'ic_launcher_round.png'))
    f = mask.resize((s * 9 // 4, s * 9 // 4), Image.LANCZOS); f.save(os.path.join(p, 'ic_launcher_foreground.png'))
bg = os.path.join(res, 'values', 'ic_launcher_background.xml')
os.makedirs(os.path.dirname(bg), exist_ok=True)
open(bg, 'w').write('<?xml version="1.0" encoding="utf-8"?>\n<resources>\n    <color name="ic_launcher_background">#0A1019</color>\n</resources>\n')
print('Symbole gesetzt')
