import FreeCAD as App, Part, Mesh, MeshPart, os, zipfile
V=App.Vector
LOG=open(r'C:\Users\x\AppData\Local\Temp\claude\b0c143431a9eaf58\0bb1dbaa-3b76-478f-bdd2-9dffebf51cb6\scratchpad\v2.log','w')
def p(*a): LOG.write(' '.join(map(str,a))+'\n'); LOG.flush()
SRC=r'C:\Users\x\Downloads\dmm-order\fullset'; KC=r'C:\Users\x\Downloads\keycap-test'; OUT=r'C:\Users\x\Downloads\jlc-order-v2'
RW=3.0; ST=1.6; GAP=2.5; OV=0.5
def box(x0,x1,y0,y1,z0,z1): return Part.makeBox(x1-x0,y1-y0,z1-z0,V(x0,y0,z0))
def ld(f): return Part.read(os.path.join(SRC,f))
def finish(parts,name):
    s=parts[0].multiFuse(parts[1:]).removeSplitter()
    s.exportStep(os.path.join(OUT,name+'.step'))
    best=None
    for ld_,ad in [(0.03,0.35),(0.02,0.3),(0.05,0.4),(0.04,0.3)]:
        m=MeshPart.meshFromShape(Shape=s,LinearDeflection=ld_,AngularDeflection=ad)
        si=len(m.getSelfIntersections())
        if si==0 and m.isSolid(): best=m;break
    if best is None: best=m
    best.write(os.path.join(OUT,name+'.stl'))
    b=s.BoundBox
    p(name,'solids',len(s.Solids),'shells',len(s.Shells),'vol cm3 %.2f'%(s.Volume/1000),'size %.1fx%.1fx%.1f'%(b.XLength,b.YLength,b.ZLength),'mesh solid',best.isSolid(),'selfint',len(best.getSelfIntersections()))
    return best
# ---------- FB ----------
FB_R=95.40; FB_L=80.60; FB_Y=-84.25; FB_Z=4.0
def fb_file(names,fname):
    parts=[]; n=len(names); rows=(n+1)//2; P=21.0
    for i,f in enumerate(names):
        s=ld(f); left=(i%2==0); row=i//2; Y=row*P
        if left:
            dx=-(RW/2+GAP)-FB_R; s.translate(V(dx,Y-FB_Y,0)); x0=-(RW/2+GAP)-0.1; x1=-(RW/2+GAP)+OV
            parts.append(box(-(RW/2+GAP)-OV,-RW/2+0.1,Y-ST/2,Y+ST/2,FB_Z-ST/2,FB_Z+ST/2))
        else:
            dx=(RW/2+GAP)-FB_L; s.translate(V(dx,Y-FB_Y,0)); x0=(RW/2+GAP)-OV
            parts.append(box(RW/2-0.1,RW/2+GAP+OV,Y-ST/2,Y+ST/2,FB_Z-ST/2,FB_Z+ST/2))
        parts.insert(0,s)
    parts.append(box(-RW/2,RW/2,-4,(rows-1)*P+4,FB_Z-RW/2,FB_Z+RW/2))
    return finish(parts,fname)
fb_file(['FB1_L3.step','FB1_L5.step','FB1_L7.step','FB1_L10.step','FB2_L3.step','FB2_L5.step','FB2_L7.step','FB2_L10.step'],'FB_A_types12_8parts')
fb_file(['FB3_L3.step','FB3_L5.step','FB3_L7.step','FB3_L10.step'],'FB_B_type3_4parts')
# ---------- GNS ----------
GZ=4.77; SL_Y=-2.0; GU_Y=-1.6
def gns_file(sliders,fname):
    parts=[]; RY=SL_Y-GAP-RW/2  # runner center y
    g=ld('G_guide.step'); g.translate(V(0,SL_Y-GU_Y,0)); parts.append(g)
    for gx in (-6.45,6.45):
        parts.append(box(gx-ST/2,gx+ST/2,RY,SL_Y+OV,GZ-ST/2,GZ+ST/2))
    x=8.3+2.5+4.2; xs=[]
    for f in sliders:
        s=ld(f); s.translate(V(x,0,0)); parts.append(s)
        parts.append(box(x-ST/2,x+ST/2,RY,SL_Y+OV,GZ-ST/2,GZ+ST/2)); xs.append(x); x+=8.4+2.2
    parts.append(box(-9.5,xs[-1]+2,RY-RW/2,RY+RW/2,GZ-RW/2,GZ+RW/2))
    return finish(parts,fname)
gns_file(['G1_L6.step','G1_L9.step','G1_L12.step','G1_L15.step','G2_L6.step','G2_L9.step','G2_L12.step','G2_L15.step'],'GNS_A_guide+types12_9parts')
gns_file(['G3_L6.step','G3_L9.step','G3_L12.step','G3_L15.step','G4_L6.step','G4_L9.step','G4_L12.step','G4_L15.step'],'GNS_B_guide+types34_9parts')
# ---------- keycaps ----------
HEX='CBBCA1'
def write3mf(m,path):
    pts=[(q.x,q.y,q.z) for q in m.Points]; tris=[f.PointIndices for f in m.Facets]
    vx=''.join(f'<vertex x="{a:.4f}" y="{b:.4f}" z="{c:.4f}"/>' for a,b,c in pts)
    tx=''.join(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>' for a,b,c in tris)
    model=f'<?xml version="1.0" encoding="UTF-8"?>\n<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02"><resources><basematerials id="1"><base name="#{HEX}" displaycolor="#{HEX}FF"/></basematerials><object id="2" type="model" pid="1" pindex="0"><mesh><vertices>{vx}</vertices><triangles>{tx}</triangles></mesh></object></resources><build><item objectid="2"/></build></model>'
    ct='<?xml version="1.0" encoding="UTF-8"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>'
    rels='<?xml version="1.0" encoding="UTF-8"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>'
    with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED) as z:
        z.writestr('[Content_Types].xml',ct); z.writestr('_rels/.rels',rels); z.writestr('3D/3dmodel.model',model)
caps=[]
for f in sorted(os.listdir(KC)):
    if f.startswith('R3_1u_cross') and f.endswith('.step'):
        s=Part.read(os.path.join(KC,f)); b=s.BoundBox; s.translate(V(-(b.XMin+b.XMax)/2,-(b.YMin+b.YMax)/2,-b.ZMin)); caps.append((f[:-5],s))
for i,(n,s) in enumerate(caps):
    m=MeshPart.meshFromShape(Shape=s,LinearDeflection=0.02,AngularDeflection=0.3)
    m.write(os.path.join(OUT,f'KC_fullcolor_{i+1}_{n}.stl')); write3mf(m,os.path.join(OUT,f'KC_fullcolor_{i+1}_{n}_{HEX}.3mf'))
    p('cap',n,'solid',m.isSolid(),'selfint',len(m.getSelfIntersections()),'vol %.2f'%(s.Volume/1000))
# SLA tray: runner below rims
BW=18.0; WALL=1.3; P=21.0; ry=BW/2-WALL/2; RZ=-2.5-RW/2
parts=[]
for i,(n,s) in enumerate(caps):
    c=s.copy(); c.translate(V(i*P,0,0)); parts.append(c)
    for y in (ry,-ry): parts.append(box(i*P-ST/2,i*P+ST/2,y-ST/2,y+ST/2,RZ,OV))
x0=-BW/2+2; x1=(len(caps)-1)*P+BW/2-2
for y in (ry,-ry): parts.append(box(x0,x1,y-RW/2,y+RW/2,RZ-RW/2,RZ+RW/2))
for x in (x0,x1-RW): parts.append(box(x,x+RW,-ry,ry,RZ-RW/2,RZ+RW/2))
finish(parts,'KC_SLA_tray_4caps')
p('DONE')
