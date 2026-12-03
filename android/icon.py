#!/usr/bin/env python3
"""The launcher icon from the GOG copy's goggame-*.ico (its 256x256 picture).
usage: icon.py <ico>. Writes android/icon-res/, the publisher's art: never in the repository."""
import math, shutil, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter

ico = Image.open(sys.argv[1])
if (256, 256) not in ico.info["sizes"]:
    sys.exit("no 256x256 picture in this .ico")
ico.size = (256, 256)
art = ico.convert("RGBA")
res = Path(__file__).parent / "icon-res"
shutil.rmtree(res, ignore_errors=True)

def save(img, folder, name):
    (res / folder).mkdir(parents=True, exist_ok=True)
    img.save(res / folder / name)

# Android 5-7: the icon as it is, round with its ring
for density, px in (("mdpi", 48), ("hdpi", 72), ("xhdpi", 96), ("xxhdpi", 144), ("xxxhdpi", 192)):
    save(art.resize((px, px), Image.LANCZOS), "mipmap-" + density, "ic_launcher.png")

# Android 8+: the picture inside the ring, filling what any launcher's mask shows (72 of 108 dp)
box = art.getbbox() if art.getchannel("A").getextrema()[0] else (0, 0, 256, 256)
solid = art.getchannel("A").point(lambda a: 255 if a > 200 else 0).getbbox() or box
cx, cy = (solid[0] + solid[2]) / 2, (solid[1] + solid[3]) / 2
r = (solid[2] - solid[0]) / 2 * 0.89                      # inside the white ring
inner = art.crop((round(cx - r), round(cy - r), round(cx + r), round(cy + r)))
side, seen = 432, 296                                     # 108 and 74 dp at xxxhdpi
pic = inner.resize((seen, seen), Image.LANCZOS).filter(ImageFilter.UnsharpMask(1.2, 60, 2))
# the corners a squarer mask shows: each ray's last colours carried outwards
big = Image.new("RGB", (side, side))
src, dst = pic.convert("RGB").load(), big.load()
mid, edge = (side - 1) / 2, seen / 2 - 2
for y in range(side):
    for x in range(side):
        dx, dy = x - mid, y - mid
        k = min(1.0, edge / (math.hypot(dx, dy) or 1))
        dst[x, y] = src[round(seen / 2 - .5 + dx * k), round(seen / 2 - .5 + dy * k)]
soft = big.filter(ImageFilter.GaussianBlur(7))
mask = Image.new("L", (side, side))
ImageDraw.Draw(mask).ellipse((mid - edge + 6, mid - edge + 6, mid + edge - 6, mid + edge - 6), fill=255)
back = Image.composite(big, soft, mask.filter(ImageFilter.GaussianBlur(5)))
save(back, "drawable-xxxhdpi", "ic_launcher_art.png")

(res / "mipmap-anydpi-v26").mkdir(parents=True)
(res / "mipmap-anydpi-v26" / "ic_launcher.xml").write_text(
    """<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@drawable/ic_launcher_art" />
    <foreground android:drawable="@android:color/transparent" />
    <monochrome android:drawable="@drawable/ic_launcher_mono" />
</adaptive-icon>
""")
print("written", res)
