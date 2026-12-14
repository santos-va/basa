"""Model additions in helmet and character local metres. Called by build.py."""
from math import cos, sin, pi
from mathutils import Vector, Quaternion
import bpy


def _lock(a, name, centers, widths, material):
    """Sweep a solid, tapered hair section along an artist-defined gesture."""
    verts = []
    for i, (center, width) in enumerate(zip(centers, widths)):
        c = Vector(center)
        tangent = (Vector(centers[min(i + 1, len(centers) - 1)]) -
                   Vector(centers[max(0, i - 1)])).normalized()
        lateral = tangent.cross(Vector((0, -1, 0))).normalized()
        depth = tangent.cross(lateral)
        for k in range(8):
            angle = 2*pi*k / 8
            verts.append(c + width * (lateral*cos(angle) + depth*.56*sin(angle)))
    faces = [tuple(reversed(range(8))), tuple(range(len(verts)-8, len(verts)))]
    for i in range(len(centers)-1):
        for k in range(8):
            j = 8*i + k
            n = 8*i + (k+1) % 8
            faces.append((j, n, n+8, j+8))
    o = a.poly(name, verts, faces, material)
    mod = o.modifiers.new('Combed contour', 'SUBSURF')
    mod.levels = 2
    for f in o.data.polygons:
        f.use_smooth = True


def detail_migill(a):
    # The reference's high forelock and leftward horizontal sweep read before small details.
    for o in list(a.collection.objects):
        if o.name.startswith(('Sculpted swept lock', 'Copper wave', 'Hairline | silhouette', 'Hair back')):
            bpy.data.objects.remove(o, do_unlink=True)
    under = a.mat('Migill | espresso roots', '302026', .72)
    auburn = a.mat('Migill | chestnut hair', '81412e', .62)
    copper = a.mat('Migill | sunlight on copper', 'ac6440', .61)
    amber_iris = a.mat('Migill | hazel', '73482e', .48)
    lid = a.mat('Migill | warm eyelid', 'b47150', .73)
    a.ell('Back-combed hair volume', (0,.056,2.52), (.412,.33,.32), under)
    lengths = [
        # The silhouette turns sharply upward above the right temple before folding into a curl.
        ([(.35,.04,2.48),(.34,-.03,2.68),(.23,-.06,2.85),(.12,-.07,2.91),(-.04,-.09,2.86),(-.14,-.12,2.81)], [.07,.105,.15,.13,.115,.008]),
        ([(.10,.07,2.74),(.015,.01,2.88),(-.11,-.06,2.88),(-.27,-.11,2.77),(-.43,-.11,2.69),(-.52,-.09,2.76)], [.07,.14,.15,.134,.074,.006]),
        ([(.08,.005,2.70),(-.045,-.106,2.80),(-.18,-.21,2.72),(-.28,-.269,2.60),(-.415,-.25,2.57),(-.53,-.19,2.62)], [.09,.14,.13,.106,.066,.006]),
        ([(-.02,-.06,2.69),(-.14,-.20,2.66),(-.25,-.28,2.54),(-.37,-.29,2.47),(-.49,-.22,2.49)], [.09,.117,.11,.082,.005]),
        ([(.04,-.12,2.70),(.17,-.22,2.77),(.28,-.26,2.73),(.30,-.34,2.64),(.196,-.369,2.596),(.116,-.378,2.51),(.145,-.371,2.44)], [.087,.118,.12,.101,.084,.047,.006]),
        ([(.23,.024,2.76),(.34,-.06,2.72),(.39,-.13,2.62),(.36,-.205,2.49),(.31,-.224,2.38)], [.085,.13,.109,.066,.005]),
        ([(-.26,.07,2.62),(-.355,-.03,2.52),(-.365,-.10,2.39),(-.325,-.143,2.25)], [.08,.092,.064,.006]),
    ]
    for n,(path,widths) in enumerate(lengths):
        _lock(a, 'Hair | silhouette %02d' % n, path, [w*1.12 for w in widths], under)
        # A smaller copper section leaves an ink boundary visible around each sweep.
        top = [(x,y-.025,z+.018) for x,y,z in path]
        _lock(a,'Hair | copper mass %02d' % n, top, [w*.96 for w in widths], auburn)
        if n in (1,2,4):
            high=[(x,y-.045,z+.035) for x,y,z in path]
            _lock(a,'Hair | light plane %02d' % n,high,[w*.22 for w in widths],copper)
    for s in (-1, 1):
        pts = [(s*.055,-.364,2.360),(s*.145,-.366,2.365),(s*.248,-.355,2.390),(s*.286,-.345,2.393)]
        a.wire('Heavy upper lashes', pts, .0105, a.ink)
        a.wire('Lower lid crease',[(s*.147,-.331,2.225),(s*.224,-.337,2.242),(s*.265,-.33,2.26)],.006,lid)
        a.wire('Chiselled cheek',[(s*.324,-.25,2.216),(s*.301,-.265,2.164),(s*.246,-.288,2.136)],.008,lid)
        a.ell('Ear inner shadow',(s*.381,-.054,2.245),(.041,.024,.073),lid)
        a.ell('Nostril',(s*.039,-.365,2.143),(.016,.008,.008),amber_iris)
    a.wire('Lower lip plane',[(-.079,-.311,2.035),(-.011,-.325,2.026),(.067,-.316,2.036)],.008,lid)
    a.wire('Jaw underside ink',[(-.214,-.277,1.936),(-.085,-.232,1.867),(.075,-.232,1.864),(.202,-.275,1.928)],.008,under)


def strand_rest(index):
    """Seven nodes ordered from the anchored scalp socket to the capped end."""
    angle = 2*pi*index/24
    co,si = cos(angle),sin(angle)
    # Front fringe stays above the eyes; the longest strands hang behind the ears.
    fall = .29 + .34*(si+1)*.5 + .13*abs(co) + .075*(index%3)
    path = [(co*.34, si*.205+.035,1.71),
            (co*.405,si*.262+.045,1.79+.02*(index%2)),
            (co*.507,si*.341+.049,1.81+.025*(index%3)),
            (co*.595,si*.394+.049,1.74),
            (co*.64,si*.417+.057,1.67-fall*.24),
            (co*.669,si*.438+.07,1.67-fall*.62),
            (co*(.684+.026*(index%3)),si*.45+.085,1.67-fall)]
    # On the front, part the fringe outward from the middle of the CRT.
    if si < -.2:
        for i in range(3, len(path)):
            x,y,z=path[i]
            path[i]=(x+(1 if co>=0 else -1)*.13*(i-2)/4,y,z+.08*(i-2)/4)
    return list(map(Vector,path))


def _smooth_wire(a,name,coords,width,material):
    obj=a.wire(name,coords,width,material)
    data=obj.data
    data.splines.clear()
    spl=data.splines.new('BEZIER')
    spl.bezier_points.add(len(coords)-1)
    for p,v in zip(spl.bezier_points,coords):
        p.co=v
        p.handle_left_type=p.handle_right_type='AUTO'
    data.resolution_u=4
    return obj


def detail_sproot(a):
    strands = []
    steel = a.mat('Sproot | brushed titanium cable', 'afb7bc', .33, .85)
    gunmetal = a.mat('Sproot | gunmetal braid', '737c85', .36, .88)
    bronze = a.mat('Sproot | copper ferrule', 'cc8246', .32, .76)
    for i in range(24):
        rest = strand_rest(i)
        cable = _smooth_wire(a,'Live cable | braided lead %02d'%i,rest,.033 if i%3 else .039,steel if i%3 else gunmetal)
        a.ell('Scalp socket %02d'%i,rest[0],(.053,.052,.045),a.graphite)
        # Rigid ferrules follow the moving tip during the motion study.
        cuff=a.rod('Live cable | ferrule %02d'%i,rest[-1],rest[-1]+(rest[-2]-rest[-1]).normalized()*.075,.041,bronze)
        strands.append((rest,cable,cuff))
    for o in list(a.collection.objects):
        if o.name.startswith('Vertical eye'):
            bpy.data.objects.remove(o,do_unlink=True)
    mouth = _smooth_wire(a,'Live face | mouth',[(-.150,-.42,1.116),(-.072,-.42,1.09),(0,-.42,1.082),(.084,-.42,1.091),(.15,-.42,1.13)],.013,a.eyeGlow)
    brows=[]
    for s in (-1,1):
        a.cube('Live face | pupil',(s*.15,-.421,1.273),(.085,.028,.112),a.eyeGlow,.020)
        a.cube('Live face | cheek',(s*.243,-.415,1.18),(.065,.022,.021),a.teal,.01)
        brows.append(_smooth_wire(a,'Live face | brow',[(s*.077,-.421,1.362),(s*.151,-.421,1.397),(s*.235,-.421,1.382)],.013,a.eyeGlow))
    # Emotional expression is animated directly on screen primitives, staying readable in silhouette.
    for frame,expr in ((1,0),(15,0),(24,1),(34,1),(48,2),(67,2),(82,0),(96,0)):
        for j,o in enumerate(brows):
            for k,pt in enumerate(o.data.splines[0].bezier_points):
                pt.co.z=([1.362,1.398,1.383] if expr==0 else [1.341,1.392,1.422] if expr==1 else [1.383,1.412,1.391])[k]
                pt.keyframe_insert('co',frame=frame)
        for k,pt in enumerate(mouth.data.splines[0].bezier_points):
            pt.co.z=([1.116,1.09,1.082,1.091,1.13] if expr==0 else [1.075,1.092,1.104,1.096,1.079] if expr==1 else [1.143,1.095,1.074,1.095,1.143])[k]
            pt.keyframe_insert('co',frame=frame)
    return strands


def bake_cables(helmet,strands):
    """96-frame portrait turntable test; constrained particles follow the helmet in world space."""
    scene=bpy.context.scene
    scene.render.fps=24
    scene.frame_end=96
    for frame,turn,tilt in [(1,0,0),(14,0,0),(23,-.29,.08),(34,-.29,.08),(46,.23,-.06),(59,.23,-.06),(76,0,0),(96,0,0)]:
        helmet.rotation_euler=(0,tilt,turn)
        helmet.keyframe_insert('rotation_euler',frame=frame)
    scene.frame_set(1)
    state=[]
    for rest,obj,tip in strands:
        state.append(([p.copy() for p in rest],[p.copy() for p in rest],[(b-a).length for a,b in zip(rest,rest[1:])]))
    prev_rot=Quaternion()
    for frame in range(1,97):
        scene.frame_set(frame)
        rot=helmet.rotation_euler.to_quaternion()
        for (rest,obj,tip),(pos,last,lengths) in zip(strands,state):
            # World positions preserve inertia when the anchor turns. Pin the crown; relax lower links.
            for j in range(len(pos)):
                pos[j]=prev_rot @ pos[j]
                last[j]=prev_rot @ last[j]
            for _ in range(4):
                for j,p in enumerate(pos):
                    target=rot @ rest[j]
                    if j<=2:
                        pos[j]=last[j]=target
                    else:
                        vel=(p-last[j])*.971
                        last[j]=p.copy()
                        pos[j]=p+vel+(target-p)*.052+Vector((0,0,-.00042))
                for _ in range(4):
                    for j in range(3,len(pos)):
                        delta=pos[j]-pos[j-1]
                        error=(delta.length-lengths[j-1])*delta.normalized()
                        if j>3:
                            pos[j-1]+=error*.41
                            pos[j]-=error*.59
                        else:
                            pos[j]-=error
            inv=rot.inverted()
            for j in range(len(pos)):
                pos[j]=inv @ pos[j]
                last[j]=inv @ last[j]
            if frame%3==1 or frame==96:
                for pt,p in zip(obj.data.splines[0].bezier_points,pos):
                    pt.co=p
                    pt.keyframe_insert('co',frame=frame)
                v=(pos[-2]-pos[-1]).normalized()
                tip.location=pos[-1]+v*.0375
                tip.rotation_euler=v.to_track_quat('Z','Y').to_euler()
                tip.keyframe_insert('location',frame=frame)
                tip.keyframe_insert('rotation_euler',frame=frame)
        prev_rot=rot
    scene.frame_set(1)
