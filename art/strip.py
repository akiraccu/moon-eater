import sys
from PIL import Image,ImageDraw
v,out,n,names=sys.argv[1],sys.argv[2],int(sys.argv[3]),sys.argv[4:]
W=Image.new("RGB",(n*230,len(names)*276))
for r,m in enumerate(names):
    for k in range(n):
        try: W.paste(Image.open(f"K:/art/data/pv/{m}_{v}_{k:02d}.png").convert("RGB").resize((230,276)),(k*230,r*276))
        except Exception as e: pass
    ImageDraw.Draw(W).text((6,r*276+4),m,fill=(255,230,90))
W.save(out,quality=86)
