# Variation set (one order). Open-top notch + single bottom claw. Variants cover jack height, pin diameter, pin length, switch gap.
import cadquery as cq
P='gns/docs/hardware/3d/controller-fn-spacers/parts/'
B=cq.Solid.makeBox; V=cq.Vector
def exp(s,n,d='var/out'):
    s=s.clean(); assert len(s.Solids())==1,(n,len(s.Solids()))
    cq.exporters.export(s,f'{d}/{n}.step'); cq.exporters.export(s,f'{d}/{n}.stl',tolerance=0.01,angularTolerance=0.15); return s
WALL=1.3; LEDGE=1.6; RNG=1.2; TW=2.4; SL=TW+2*RNG+0.2
CLAW={1:(1.8,1.2),2:(1.9,1.0),3:(2.05,0.9)}   # type: (crest z, slit width)  1=soft 2=std 3=hard
def pin(D,L,C=2):
    cz,gw=CLAW[C]; dz=cz-1.3
    y1=-1.5-0.58*dz; y2=y1-0.12; y3=y2-0.5*dz
    sh=cq.Workplane('XZ',origin=(0,L,0)).circle(D/2).extrude(L).faces('>Y').edges().chamfer(0.5).val()   # y 0..L
    for y in range(3,int(L)):
        sh=sh.cut(cq.Workplane('XZ',origin=(0,y,0)).circle(D/2+1).circle(D/2-0.4).extrude(0.2,both=True).val())
    pr=(cq.Workplane('YZ').polyline([(0.5,gw/2),(0.5,1.3),(-1.5,1.3),(y1,cz),(y2,cz),(y3,1.3),(y3,gw/2)])
        .close().extrude(TW/2,both=True).val()).mirror('XY')               # single bottom claw
    s=sh.fuse(pr)
    s=s.cut(B(TW+2,3.0-y3+0.1,gw,V(-TW/2-1,y3-0.1,-gw/2)))                      # flex gap into shank
    return s
def gns_slider(name,JZ,JX=-5.0,YF=4.4):
    s=cq.importers.importStep(P+name+'_L6.step').val()
    s=s.intersect(B(40,YF+2.0,40,V(-20,-2.0,-20)))
    s=s.fuse(B(8.4,3.0,0.86,V(-4.2,-1.4,3.0)))                              # thin plate 0.85 -> 1.7 (downward)
    x0=JX-SL/2-1.2
    s=s.fuse(B(-x0-4.2+0.01,WALL,5.4-0.25,V(x0,YF-WALL,0.25))).fuse(B(8.4,WALL,5.4-4.7,V(-4.2,YF-WALL,4.7)))
    s=s.cut(B(SL,WALL+0.02,20,V(JX-SL/2,YF-WALL-0.01,JZ-LEDGE)))           # open-top notch, ledge top = JZ-1.6
    s=s.cut(B(SL,1.25,20,V(JX-SL/2,YF-WALL-1.25,-5)))                   # cavity for claw
    return s
def fb_head(JZ,JX=93.0,YF=-85.5):
    h=cq.importers.importStep('win/fbbase/fb-a-star-spacer-head.step').val()
    h=h.cut(B(40,2,20,V(70,YF-2,-5))).fuse(B(95.4-80.6,WALL,6.58-1.68,V(80.6,YF,1.68)))
    h=h.fuse(B(96.2-95.1,3.5,6.58-1.68,V(95.1,YF,1.68)))
    h=h.cut(B(SL,WALL+0.02,20,V(JX-SL/2,YF-0.01,JZ-LEDGE)))
    h=h.cut(B(SL,1.25,20,V(JX-SL/2,YF+WALL,-5)))
    return h
if __name__=='__main__':
    import glob,os
    for f in glob.glob('var/out/PIN_*'): os.remove(f)
    for C in (1,2,3):
        for D in (5.2,5.8,6.4):
            for L in (5,7,10): exp(pin(D,L,C),f'PIN_C{C}_D{D}_L{L}')
    for t in ('G1','G2','G3'):
        for JZ in (2.5,2.85,3.2): exp(gns_slider(t,JZ),f'GNS_slider_{t}_Z{JZ}')
    g=cq.importers.importStep(P+'G_guide.step').val().cut(B(30,10,1.7,V(-15,-5,-1.7)))
    exp(g.cut(cq.Solid.makeCylinder(0.8,4.0,V(-6.5,0,-0.01))).cut(cq.Solid.makeCylinder(0.8,4.0,V(6.5,0,-0.01))),'GNS_guide_M2_old')
    for sx in (-1,1): g=g.fuse(B(3.7,3.8,5.7,V(4.6 if sx>0 else -8.3,-2.2,0)))      # pillars deepened backward only (front face unchanged)
    g=g.fuse(B(16.6,1.0,5.7-4.85,V(-8.3,1.6,4.85)))                                    # bridge widened 2.65 -> 3.65
    for x in (-6.5,6.5): g=g.cut(cq.Solid.makeCylinder(0.8,4.0,V(x,-0.3,-0.01)))   # hole moved 0.3 back (still inside board slot y+-0.64)
    exp(g,'GNS_guide_M2')
    for JZ in (3.5,3.8,4.1): exp(fb_head(JZ),f'FB_head_Z{JZ}')
    print('ok')
