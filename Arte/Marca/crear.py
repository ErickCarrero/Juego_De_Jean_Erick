"""Icono del .exe y pantalla de arranque a partir de Content/Slate/Portada.png.
python Arte/Marca/crear.py [carpeta de fuentes de Slate del motor]
Unreal los toma solos: Build/Windows/Application.ico al compilar y Content/Splash/Splash.bmp al empaquetar.
Build/ está en .gitignore: tras regenerar el icono, git add -f Build/Windows/Application.ico"""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageEnhance
R=Path(__file__).resolve().parents[2]
F=Path(sys.argv[1] if len(sys.argv)>1 else Path.home()/'Epic Games/UE_5.9/Engine/Content/Slate/Fonts')
P=Image.open(R/'Content/Slate/Portada.png').convert('RGB')
AMBAR=(255,183,77)

def ficha(caja,lado,borde,radio):
    """Recorte cuadrado con esquinas redondas y marco. Se dibuja a 4x."""
    n=lado*4; im=P.crop(caja).resize((n,n),Image.LANCZOS)
    im=ImageEnhance.Contrast(ImageEnhance.Brightness(im).enhance(1.12)).enhance(1.08)
    m=Image.new('L',(n,n),0); ImageDraw.Draw(m).rounded_rectangle((0,0,n-1,n-1),radio*n,fill=255)
    o=Image.new('RGBA',(n,n)); o.paste(im,(0,0),m)
    ImageDraw.Draw(o).rounded_rectangle((0,0,n-1,n-1),radio*n,outline=AMBAR+(255,),width=max(4,int(borde*n)))
    return o.resize((lado,lado),Image.LANCZOS)
# En grande, sombrero y cara. En pequeño se acerca más al sombrero y la cara.
GRANDE,CHICO=(505,165,920,580),(535,172,885,522)
tam=(256,128,64,48,32,24,16)
capas=[ficha(GRANDE if t>=64 else CHICO,t,.026 if t>=64 else .05,.17) for t in tam]
d=R/'Build/Windows'; d.mkdir(parents=True,exist_ok=True)
capas[0].save(d/'Application.ico',sizes=[(t,t) for t in tam],append_images=capas[1:])

W,H=960,540
s=P.resize((W,round(P.height*W/P.width)),Image.LANCZOS).crop((0,0,W,H))
# Sombra a la izquierda para que el título se lea.
v=Image.new('L',(W,1)); v.putdata([int(215*max(0,1-x/(W*.62))) for x in range(W)])
s=Image.composite(Image.new('RGB',(W,H),(4,8,20)),s,v.resize((W,H)))
g=ImageDraw.Draw(s); fu=lambda n,t:ImageFont.truetype(str(F/n),t)
g.text((44,196),'SUSPICIOUS',font=fu('Roboto-Black.ttf',58),fill=(240,244,250))
g.text((44,252),'GOODS',font=fu('Roboto-Black.ttf',58),fill=AMBAR)
g.rectangle((47,330,167,333),fill=AMBAR)
(R/'Content/Splash').mkdir(exist_ok=True); s.save(R/'Content/Splash/Splash.bmp')
