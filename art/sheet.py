import sys,glob
from PIL import Image,ImageDraw
# sheet.py tag cols width [start step max]
t,c,w=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); a=[int(x) for x in sys.argv[4:]]+[0,1,999][len(sys.argv)-4:]
f=sorted(glob.glob(f"K:/shots/{t}/f*.png"))[a[0]::a[1]][:a[2]]
im=[Image.open(x).convert("RGB") for x in f]; h=int(w*im[0].height/im[0].width); r=(len(im)+c-1)//c
S=Image.new("RGB",(c*w,r*h))
for i,(n,m) in enumerate(zip(f,im)):
    m=m.resize((w,h),Image.LANCZOS); ImageDraw.Draw(m).text((4,3),str(int(n[-9:-4])),fill=(255,255,0)); S.paste(m,((i%c)*w,(i//c)*h))
S.save(f"K:/shots/{t}.jpg",quality=88); print(len(im),S.size)
