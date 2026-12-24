#!/usr/bin/env python3
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageEnhance, ImageFilter
root=Path(__file__).resolve().parents[1]
folder=root/"assets"/"tft"
source=Image.open(folder/"riot-tft-brand.jpg").convert("RGB")
def cover(im,size):
    w,h=size
    scale=max(w/im.width,h/im.height)
    im=im.resize((round(im.width*scale),round(im.height*scale)),Image.Resampling.LANCZOS)
    x=(im.width-w)//2; y=(im.height-h)//2
    return im.crop((x,y,x+w,y+h))
cover(source,(960,544)).save(folder/"splash.bmp",format="BMP")
cover(source,(960,544)).save(folder/"pic0.png",format="PNG",optimize=True)
cover(source,(960,544)).save(folder/"startup.png",format="PNG",optimize=True)
icon=ImageEnhance.Brightness(cover(source,(128,128)).filter(ImageFilter.GaussianBlur(1.2))).enhance(.52).convert("RGBA")
mask=Image.new("L",(128,128),0); ImageDraw.Draw(mask).rounded_rectangle((3,3,124,124),radius=23,fill=255); icon.putalpha(mask)
d=ImageDraw.Draw(icon); d.rounded_rectangle((3,3,124,124),radius=23,outline=(238,190,102,255),width=4)
try: font=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",38)
except OSError: font=ImageFont.load_default()
t="TFT"; b=d.textbbox((0,0),t,font=font,stroke_width=1); x=(128-(b[2]-b[0]))//2; y=(128-(b[3]-b[1]))//2-2
d.text((x,y),t,font=font,fill=(255,245,218,255),stroke_width=2,stroke_fill=(37,45,65,255))
icon.save(folder/"icon0.png",optimize=True)
print("Vita TFT icon, LiveArea and splash assets generated")
