import sys
D="K:/Duel/Source/Duel/"
def sub(f,prs):
    s=open(D+f,encoding="utf-8").read(); ok=0
    for a,b in prs:
        if s.count(a)<1: print("MISS",f,a[:90]); continue
        s=s.replace(a,b); ok+=1
    open(D+f,"w",encoding="utf-8").write(s); print(f,ok,"/",len(prs))
