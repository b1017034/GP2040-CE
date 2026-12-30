import cadquery as cq
V=cq.Vector; imp=lambda n: cq.importers.importStep(f'var/out/{n}.step').val()
g=imp('GNS_guide_M2'); base=cq.importers.importStep('win/fbbase/fb-a-star-spacer-base.step').val()
bad=0
for C,D in [(c,d) for c in (1,2,3) for d in (5.2,5.8,6.4)]:
    pin=imp(f'PIN_C{C}_D{D}_L5')
    for t,JZ in (('G1',2.5),('G2',2.85),('G3',3.2)):
        s=imp(f'GNS_slider_{t}_Z{JZ}')
        for dx in (-1.2,0,1.2):
            for dz in (-0.3,0,0.25):
                p=pin.translate(V(-5+dx,4.4,JZ+dz))
                ov=p.intersect(s).Volume(); og=p.translate(V(0,-0.3,0)).intersect(g).Volume()
                lift=p.intersect(s.translate(V(0,0,-8))).Volume()
                if ov>1e-3 or og>1e-3 or lift>1e-3: bad+=1; print('NG',D,t,JZ,dx,dz,ov,og,lift)
    for JZ in (3.5,3.8,4.1):
        h=imp(f'FB_head_Z{JZ}')
        if h.intersect(base).Volume()>1e-3: print('NG head-base',JZ); bad+=1
        for dx in (-1.2,0,1.2):
            for dz in (-0.3,0,0.25):
                p=pin.mirror('XZ').translate(V(93+dx,-85.5,JZ+dz))
                if p.intersect(h).Volume()>1e-3 or p.intersect(h.translate(V(0,0,-8))).Volume()>1e-3: print('NG FB',D,JZ,dx,dz); bad+=1
print('slider-guide %.4f'%imp('GNS_slider_G1_Z3.2').intersect(g).Volume(),'bad',bad)
