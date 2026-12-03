from pathlib import Path
import math
import cairosvg
from PIL import Image
out=Path('../Stalker2/Binaries/Win64/ESRIcons');out.mkdir(parents=True,exist_ok=True)
svgdir=Path('Icons');svgdir.mkdir(exist_ok=True)
for i in range(9):
    g=[]
    def path(d,extra=''):g.append(f'<path d="{d}" {extra}/>')
    if i<8:
        for j in range(i%4+1):
            path(f'M22 {78-j*13} L50 {61-j*13} L78 {78-j*13} V{88-j*13} L50 {71-j*13} L22 {88-j*13}Z')
        if i>=4:path('M50 5 L55 15 67 17 58 25 60 37 50 31 40 37 42 25 33 17 45 15Z')
        if i>=6:
            for side in (-1,1):
                g.append(f'<g transform="translate(50 0) scale({side} 1)">')
                path('M32 79 Q49 54 34 25','stroke="#cdc5b5" stroke-width="3" fill="none"')
                for j in range(4):
                    x=36+math.sin(j)*4;y=33+j*12
                    g.append(f'<ellipse cx="{x}" cy="{y}" rx="4" ry="9" transform="rotate({-35+j*6} {x} {y})"/>')
                g.append('</g>')
        if i==7:
            for x in (10,78):path('M6 16 L9 23 17 24 11 29 13 37 6 33 0 37 1 29 -4 24 3 23Z',f'transform="translate({x} 0)"')
    else:
        g.append('<g transform="scale(1.5625)">')
        path('M4 43 H16 V58 H4Z M23 32 H35 V58 H23Z M42 20 H54 V58 H42Z M3 30 L23 12 32 19 50 3 H39 V0 H62 V23 H55 V10 L32 29 23 22 8 37Z')
        g.append('</g>')
    svg='<svg xmlns="http://www.w3.org/2000/svg" width="192" height="128" viewBox="0 0 150 100"><g fill="#cdc5b5" transform="translate(25 0)">'+''.join(g)+'</g></svg>'
    (svgdir/f'{i+1}.svg').write_text(svg)
    # Center artwork by actual alpha extent; keep its original proportions.
    raw=cairosvg.svg2png(bytestring=svg.encode(),output_width=768,output_height=512)
    import io
    im=Image.open(io.BytesIO(raw)).convert('RGBA');im=im.crop(im.getbbox());im.thumbnail((416,416),Image.Resampling.LANCZOS)
    canvas=Image.new('RGBA',(768,512));canvas.alpha_composite(im,((768-im.width)//2,(512-im.height)//2));canvas=canvas.resize((192,128),Image.Resampling.LANCZOS);canvas.save(out/f'{i+1}.png')
    assert canvas.size==(192,128) and canvas.getpixel((0,0))[3]==0
print('PASS nine 192x128 RGBA assets; centered square-safe artwork')
