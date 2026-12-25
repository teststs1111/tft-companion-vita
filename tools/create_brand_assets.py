#!/usr/bin/env python3
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageEnhance, ImageFilter
import subprocess
root=Path(__file__).resolve().parents[1]
folder=root/"assets"/"tft"
source=Image.open(folder/"riot-tft-brand.jpg").convert("RGB")
def cover(im,size):
    w,h=size; scale=max(w/im.width,h/im.height)
    im=im.resize((round(im.width*scale),round(im.height*scale)),Image.Resampling.LANCZOS)
    x=(im.width-w)//2; y=(im.height-h)//2
    return im.crop((x,y,x+w,y+h))
def vita_png(image,path):
    image.convert("P",palette=Image.Palette.ADAPTIVE,colors=256).save(path,optimize=True)
    tmp=path.with_suffix(".quant.png")
    subprocess.run(["pngquant","--force","--speed","1","--quality","45-90","--output",str(tmp),"--",str(path)],check=True)
    tmp.replace(path)
    # pngquant may choose a 4-bit palette for simple artwork. Vita LiveArea
    # assets in this project are deliberately normalized to indexed 8-bit.
    with Image.open(path) as quantized:
        normalized = quantized.convert("P")
        normalized.save(tmp, format="PNG", optimize=True, bits=8)
    tmp.replace(path)
    with Image.open(path) as check:
        with path.open("rb") as stream:
            header = stream.read(26)
        bit_depth, color_type = header[24], header[25]
        if check.mode!="P" or check.size!=image.size or bit_depth!=8 or color_type!=3:
            raise SystemExit(f"Invalid Vita PNG: {path.name} {check.mode} {check.size} depth={bit_depth} type={color_type}")
cover(source,(960,544)).save(folder/"splash.bmp",format="BMP")
vita_png(cover(source,(960,544)),folder/"pic0.png")
vita_png(cover(source,(280,158)),folder/"startup.png")
# A distinct speech-bubble badge: unlike the old cropped splash icon,
# this is immediately recognizable as the app bubble on the Vita LiveArea.
icon=Image.new("RGB",(128,128),(12,19,32))
d=ImageDraw.Draw(icon)
d.rounded_rectangle((5,5,122,116),radius=28,fill=(29,43,63),outline=(246,190,91),width=5)
d.polygon([(35,108),(28,126),(58,109)],fill=(246,190,91))
d.ellipse((17,17,111,111),fill=(39,58,81),outline=(255,220,145),width=2)
d.ellipse((27,27,101,101),outline=(111,173,219),width=2)
try: font=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",43)
except OSError: font=ImageFont.load_default()
t="TFT"; b=d.textbbox((0,0),t,font=font,stroke_width=1)
tx=(128-(b[2]-b[0]))//2; ty=(128-(b[3]-b[1]))//2-4
d.text((tx,ty),t,font=font,fill=(255,229,173),stroke_width=2,stroke_fill=(13,24,39))
for sx,sy in [(20,64),(105,60),(64,18)]:
    d.ellipse((sx-2,sy-2,sx+2,sy+2),fill=(255,231,171))
vita_png(icon,folder/"icon0.png")
print("Generated indexed 8-bit Vita LiveArea PNGs.")
