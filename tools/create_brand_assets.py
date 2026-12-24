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
    with Image.open(path) as check:
        if check.mode!="P" or check.size!=image.size: raise SystemExit(f"Invalid Vita PNG: {path.name} {check.mode} {check.size}")
cover(source,(960,544)).save(folder/"splash.bmp",format="BMP")
vita_png(cover(source,(960,544)),folder/"pic0.png")
vita_png(cover(source,(280,158)),folder/"startup.png")
icon=ImageEnhance.Brightness(cover(source,(128,128)).filter(ImageFilter.GaussianBlur(2.0))).enhance(.28)
d=ImageDraw.Draw(icon)
d.rounded_rectangle((3,3,124,124),radius=23,outline=(238,190,102),width=4)
try: font=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",68)
except OSError: font=ImageFont.load_default()
t="TFT"; b=d.textbbox((0,0),t,font=font,stroke_width=1)
x=(128-(b[2]-b[0]))//2; y=(128-(b[3]-b[1]))//2-2
d.text((x,y),t,font=font,fill=(255,224,151),stroke_width=3,stroke_fill=(37,45,65))
vita_png(icon,folder/"icon0.png")
print("Generated indexed 8-bit Vita LiveArea PNGs.")
