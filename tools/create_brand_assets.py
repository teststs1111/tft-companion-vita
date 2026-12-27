#!/usr/bin/env python3
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageEnhance, ImageFilter
import subprocess
root=Path(__file__).resolve().parents[1]
folder=root/"assets"/"tft"
source=Image.open(folder/"uploaded-background.webp").convert("RGB")
icon_source=Image.open(folder/"uploaded-icon.webp").convert("RGBA")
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
# Use the exact user-supplied TFT mascot image for the LiveArea icon.
icon=cover(icon_source,(128,128))
vita_png(icon,folder/"icon0.png")
print("Generated indexed 8-bit Vita LiveArea PNGs.")
