import cadquery as cq, itertools
V=cq.Vector; B=cq.Solid.makeBox
imp=lambda p: cq.importers.importStep(p).val()
BT=1.5; GAPZ=1.2; SR=0.8
def stub_point(s):
    b=s.BoundingBox(); cx=(b.xmin+b.xmax)/2; cy=(b.ymin+b.ymax)/2
    best=None
    for dx,dy in sorted(itertools.product([i*0.5 for i in range(-12,13)],repeat=2),key=lambda d:d[0]**2+d[1]**2):
        x,y=cx+dx,cy+dy
        if not(b.xmin<x<b.xmax and b.ymin<y<b.ymax): continue
        c=cq.Solid.makeCylinder(SR,0.6,V(x,y,b.zmin-0.01))
        vol=c.intersect(s).Volume()
        if vol>0.8*3.1416*SR*SR*0.45: return x,y
    raise RuntimeError('no stub')
def runner(files,out,pitch_pad=3.0):
    acc=None; x=0; stubs=[]
    for f in files:
        s=imp(f); b=s.BoundingBox()
        sx,sy=stub_point(s)
        s=s.translate(V(x-b.xmin,-sy,BT+GAPZ-b.zmin))
        sx2=sx+x-b.xmin
        st=cq.Solid.makeCylinder(SR,GAPZ+0.4+0.5,V(sx2,0,BT-0.5))
        part=s.fuse(st)
        acc=part if acc is None else acc.fuse(part)
        stubs.append(sx2); x+=b.xlen+pitch_pad
    bar=B(max(stubs)-min(stubs)+4,3,BT,V(min(stubs)-2,-1.5,0))
    acc=acc.fuse(bar).clean()
    assert len(acc.Solids())==1,(out,len(acc.Solids()))
    cq.exporters.export(acc,out+'.step'); cq.exporters.export(acc,out+'.stl',tolerance=0.01,angularTolerance=0.15)
    bb=acc.BoundingBox(); print(out,'%.1f x %.1f x %.1f'%(bb.xlen,bb.ylen,bb.zlen))
O='var/out/'
import glob,os
for f in glob.glob('var/jlc/A_*'): os.remove(f)
for C in (1,2,3): runner([O+f'PIN_C{C}_D{D}_L{L}.step' for D in (5.2,5.8,6.4) for L in (5,7,10)],f'var/jlc/A{C}_pins_claw{C}_9')
runner([O+f'GNS_slider_{t}_Z{z}.step' for t in ('G1','G2','G3') for z in (2.5,2.85,3.2)]+[O+'GNS_guide_M2.step'],'var/jlc/B_GNS_10')
runner([O+f'FB_head_Z{z}.step' for z in (3.5,3.8,4.1)]+['win/fbbase/fb-a-star-spacer-base.step',O+'GNS_guide_M2.step'],'var/jlc/C_FB_5')
