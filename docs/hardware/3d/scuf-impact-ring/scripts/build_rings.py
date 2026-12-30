# FreeCAD (freecadcmd) script: parametric SCUF IMPACT stick ring with extra cap clearance.
# Geometry re-derived from "scuf impact lock ring" by meloman766 (Cults3D #1281602, CC BY),
# file scuf_v6.stl. Run:  freecadcmd.exe build_rings.py
import FreeCAD as App, Part, MeshPart, os, math
V = App.Vector
OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
LOG = open(os.path.join(OUT, 'build.log'), 'w')
def p(*a): LOG.write(' '.join(map(str, a)) + '\n'); LOG.flush()

# --- original dimensions (mm) ---
Z_BOT = 0.5      # skirt bottom
Z_FL = 3.0       # flange bottom (sits on the shell)
R_SKIRT = 12.0   # skirt outer radius
R_OUT = 15.0     # flange outer radius
R_IN_BOT = 12.0  # inner cone radius at Z_BOT (knife edge, as original)
CONE = 0.4       # inner cone: radius shrinks 0.4 mm per mm of height
def r_cone(z): return R_IN_BOT - CONE * (z - Z_BOT)
TAB_R = 13.0; TAB_Z1 = 1.0; TAB_Z2 = 1.5          # bayonet tabs, 90..180 and 270..360 deg
GROOVE_FLOOR = 3.1                                 # lock-tool grooves
GROOVES = [[(-10.324, 5.066), (-12.114, 5.959), (-13.5, 0.0), (-11.5, 0.0)],
           [(10.299, -5.117), (12.090, -6.006), (13.5, 0.0), (11.5, 0.0)]]

def ring(h_top=5.0, r_top=None, mode='orig'):
    """mode: 'orig' | 'chamfer' (45deg chamfer to r_top at top) | 'bore' (inner = max(cone, r_top))"""
    inner = [(R_IN_BOT, Z_BOT)]
    if mode == 'orig' or r_top is None or r_top <= r_cone(h_top):
        inner.append((r_cone(h_top), h_top))
    elif mode == 'chamfer':
        z = (R_IN_BOT + CONE * Z_BOT - r_top + h_top) / (1 + CONE)
        inner += [(r_cone(z), z), (r_top, h_top)]
    elif mode == 'bore':
        z = Z_BOT + (R_IN_BOT - r_top) / CONE
        inner += [(r_top, z), (r_top, h_top)]
    pts = inner + [(R_OUT, h_top), (R_OUT, Z_FL), (R_SKIRT, Z_FL), (R_SKIRT, Z_BOT)]
    prof = Part.Face(Part.makePolygon([V(r, 0, z) for r, z in pts] + [V(pts[0][0], 0, pts[0][1])]))
    body = prof.revolve(V(0, 0, 0), V(0, 0, 1), 360)
    tp = [(R_SKIRT - 0.2, Z_BOT), (TAB_R, Z_BOT), (TAB_R, TAB_Z1), (R_SKIRT, TAB_Z2), (R_SKIRT - 0.2, TAB_Z2)]
    tf = Part.Face(Part.makePolygon([V(r, 0, z) for r, z in tp] + [V(tp[0][0], 0, tp[0][1])]))
    for a0 in (90, 270):
        t = tf.revolve(V(0, 0, 0), V(0, 0, 1), 90); t.rotate(V(0, 0, 0), V(0, 0, 1), a0)
        body = body.fuse(t)
    for g in GROOVES:
        f = Part.Face(Part.makePolygon([V(x, y, GROOVE_FLOOR) for x, y in g] + [V(g[0][0], g[0][1], GROOVE_FLOOR)]))
        body = body.cut(f.extrude(V(0, 0, h_top - GROOVE_FLOOR + 1)))
    return body.removeSplitter()

def mesh(s, path):
    m = MeshPart.meshFromShape(Shape=s, LinearDeflection=0.01, AngularDeflection=0.1)
    m.write(path); return m

VARIANTS = [  # name, kwargs, dot count (1..4) engraved on the flange underside
    ('IR0_orig',        dict(mode='orig'), 1),
    ('IR1_chamfer22',   dict(mode='chamfer', r_top=11.0), 2),
    ('IR2_bore22',      dict(mode='bore', r_top=11.0), 3),
    ('IR3_bore22_h4.5', dict(mode='bore', r_top=11.0, h_top=4.5), 4),
]

def dots(n):  # small ID dots on the flange underside (z=3), outside the tabs/grooves
    out = []
    for i in range(n):
        a = math.radians(45 + i * 8)
        c = Part.makeCylinder(0.35, 0.3, V(14.0 * math.cos(a), 14.0 * math.sin(a), Z_FL - 0.001))
        out.append(c)
    return out

os.makedirs(os.path.join(OUT, 'parts'), exist_ok=True)
shapes = []
for name, kw, nd in VARIANTS:
    s = ring(**kw)
    for d in dots(nd): s = s.cut(d)
    s = s.removeSplitter()
    s.exportStep(os.path.join(OUT, 'parts', name + '.step'))
    m = mesh(s, os.path.join(OUT, 'parts', name + '.stl'))
    b = s.BoundBox
    p(name, 'solids', len(s.Solids), 'valid', s.isValid(), 'vol %.1f' % s.Volume,
      'size %.2fx%.2fx%.2f' % (b.XLength, b.YLength, b.ZLength), 'mesh solid', m.isSolid())
    shapes.append(s)

# reference check: original (no dots) volume
p('orig_nodots vol %.1f' % ring(mode='orig').Volume)

# --- JLC3DP runner set: rings in a row, 3 mm bar below, 1.6 mm stubs at the flange ---
RW, ST, PITCH, GAP, OV = 3.0, 1.6, 34.0, 2.5, 0.5
ZC = (Z_FL + 4.5) / 2  # stub centre inside the flange for every variant
parts = []
yb = -(R_OUT + GAP + RW / 2)
for i, s in enumerate(shapes):
    c = s.copy(); c.translate(V(i * PITCH, 0, 0)); parts.append(c)
    parts.append(Part.makeBox(ST, GAP + RW / 2 + OV, ST, V(i * PITCH - ST / 2, yb, ZC - ST / 2)))
parts.append(Part.makeBox((len(shapes) - 1) * PITCH + 8, RW, RW, V(-4, yb - RW / 2, ZC - RW / 2)))
set_ = parts[0].multiFuse(parts[1:]).removeSplitter()
set_.exportStep(os.path.join(OUT, 'IR_set_4parts.step'))
m = mesh(set_, os.path.join(OUT, 'IR_set_4parts.stl'))
b = set_.BoundBox
p('IR_set_4parts solids', len(set_.Solids), 'size %.1fx%.1fx%.1f' % (b.XLength, b.YLength, b.ZLength),
  'mesh solid', m.isSolid(), 'selfint', len(m.getSelfIntersections()))
LOG.close()
