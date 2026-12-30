import cadquery as cq, sys
V=cq.Vector; B=cq.Solid.makeBox
Z_FL=float(sys.argv[1]); R_OUT=15.0
RW,ST,PITCH,GAP,OV=3.0,1.6,34.0,2.5,0.5
ZC=(Z_FL+4.5)/2
ring=cq.importers.importStep('ring/scuf-impact-ring/parts/IR0_orig.step').val()
yb=R_OUT+GAP+RW/2          # bar at y=0, ring centres at y=+-yb
acc=B(2*PITCH+8,RW,RW,V(-4,-RW/2,ZC-RW/2))
for row,sy in ((0,1),(1,-1)):
    for i in range(3):
        r=ring.translate(V(i*PITCH,sy*yb,0))
        st=B(ST,GAP+RW/2+OV,ST,V(i*PITCH-ST/2, (sy*yb - sy*(R_OUT-OV)) if sy<0 else 0, ZC-ST/2))
        # stub from bar centre to ring flange (overlap OV into ring)
        y0=0 if sy>0 else -(GAP+RW/2+OV)
        st=B(ST,GAP+RW/2+OV,ST,V(i*PITCH-ST/2,y0,ZC-ST/2))
        acc=acc.fuse(r).fuse(st)
acc=acc.clean()
print('solids',len(acc.Solids())); b=acc.BoundingBox(); print('%.1f x %.1f x %.1f'%(b.xlen,b.ylen,b.zlen))
cq.exporters.export(acc,'ring/out/IR0_set_6parts.step'); cq.exporters.export(acc,'ring/out/IR0_set_6parts.stl',tolerance=0.01,angularTolerance=0.1)
