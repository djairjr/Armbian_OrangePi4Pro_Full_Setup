import os,sys
def chain(b,off,maxg=400):
    o=off;n=0
    while n<maxg and o+3<=len(b):
        ln=b[o]&15; ln=ln if ln else 16; sz=ln*2
        if o+sz>len(b): return None
        ext=b[o+1]>>7
        n+=1
        if ext and (b[o+2]>>7): return (n,o+sz-off)
        o+=sz
    return None
d=sys.argv[1]; hits=[]
for f in sorted(os.listdir(d)):
    b=open(d+"/"+f,"rb").read()
    if not any(b): continue
    seen=0
    for off in range(0,len(b)-8,2):
        if b[off:off+8]==b"\0"*8: continue
        r=chain(b,off)
        if r and r[0]>=6 and off>=seen:
            hits.append((f,off,r[0],r[1])); seen=off+r[1]
for h in hits: print(*h)
