"""Stationary geometry for the BASA booth, built in the scene's linear metre space."""
from math import cos, sin, pi
from random import Random

def build_room(api):
    cube, rod, ell, wire = (api[k] for k in ('cube','rod','ell','wire'))
    group, mat = api['group'],api['mat']
    graphite,ink,metal,wood,teal,amber,ivory = (api[k] for k in ('graphite','ink','metal','wood','teal','amber','ivory'))
    mint,blue,violet,lamp,glass=(api[k] for k in ('eyeGlow','blue','purple','lamp','black'))
    group('06 | Rap studio | monitor wall and sound')
    brass=mat('Mastering brass','b87938',.28,.72)
    fabric=mat('Absorber | eggplant felt','392e42',.97,grain=True)
    red=mat('Recording tally','ff5546',.4,0,2.4)
    phosphor=mat('Muted phosphor grid','286063',.65,0,.4)
    paper=mat('Screen print cream','edcfa2',.82,grain=True)
    rng=Random(311)
    cube('Mix room | upholstered rear wall',(0,3.15,1.88),(8,.18,3.76),fabric,.055)
    cube('Oak picture rail',(0,2.99,1.03),(7.98,.16,.13),wood,.015)
    for x in [-3.88,-3.75,-3.62,-3.49,-3.36,-3.23,3.23,3.36,3.49,3.62,3.75,3.88]:
        cube('Slatted acoustic diffuser',(x,2.99,2.38),(.062,.12,2.64),wood,.015)
    # Multiview displays. Each picture is modelled on the glass to survive mesh import.
    for row in range(3):
        for col in range(5):
            x=(col-2)*1.225;z=1.48+row*.803;y=2.91
            cube('Broadcast CRT | housing',(x,y,z),(1.19,.33,.764),graphite,.055)
            cube('Recessed smoked glass',(x-.025,y-.174,z+.018),(1.035,.035,.604),glass,.024)
            for k in range(4):cube('Bezel vent',(x+.397+k*.034,y-.193,z-.313),(.017,.015,.029),ink,.002)
            cube('Monitor tally',(x-.477,y-.194,z-.314),(.065,.012,.013),red if row==1 and col==2 else mint,.004)
            front=y-.198
            def trace(points,m,width=.008):
                return wire('CRT picture',[(x+dx,front,z+dz) for dx,dz in points],width,m)
            mode=(col+row*2)%5
            tone=[mint,blue,violet,lamp,mint][mode]
            if mode==0:
                for k in range(3):trace([(-.46,-.17+k*.17),(.43,-.17+k*.17)],phosphor,.003)
                trace([(-.46+k*.013, .025+.196*sin(k*.82+row)*(.45+.53*sin(k*.095)**2)*cos(k*.14)) for k in range(69)],tone,.011)
            elif mode==1:
                for k in range(18):
                    h=.04+.37*abs(sin(k*.23+.5)*cos(k*.81+row))
                    cube('Spectrum column',(x-.448+k*.05,front,z-.21+h/2),(.031,.01,h),tone,.002)
            elif mode==2:
                for j in range(3):
                    trace([(.40*sin(k*2*pi/48+j*.12),.205*sin(k*4*pi/48+.67+j*.25)) for k in range(49)],tone,.006)
            elif mode==3:
                for t in [-.225,.17]:
                    trace([(t+.135*cos(k*pi/16),.045+.135*sin(k*pi/16)) for k in range(33)],tone,.009)
                    for k in range(3):
                        a=k*2*pi/3+.9;trace([(t+.032*cos(a),.045+.032*sin(a)),(t+.109*cos(a),.045+.109*sin(a))],tone,.013)
                trace([(-.38,-.16),(-.28,-.20),(.24,-.20),(.34,-.16)],phosphor)
            else:
                for k in range(7):
                    dz=-.15+k*.053
                    trace([(-.44,dz),(-.33,dz),(-.23,dz+.013),(-.12,dz+.035*sin(k)),(.01,dz+.011),(.19,dz+.053),(.38,dz+.056)],tone,.006)
    # A hand-lettered lit sign made of bent tubes spelling BASA.
    letters={'B':[[(0,0),(0,1),(.59,1),(.78,.82),(.67,.58),(0,.5),(.63,.5),(.81,.27),(.63,0),(0,0)]],
             'A':[[(0,0),(.38,1),(.48,1),(.88,0)],[(.20,.42),(.67,.42)]],
             'S':[[ (.81,.89),(.63,1),(.20,1),(.04,.79),(.16,.59),(.68,.42),(.78,.20),(.60,0),(.18,0),(0,.12)]]}
    cube('Studio marquee',(0,2.95,3.62),(3.75,.16,.51),ink,.05)
    for i,letter in enumerate('BASA'):
        for stroke in letters[letter]:
            wire('Brass neon | '+letter,[(-.83+i*.44+a*.38,2.85,3.45+b*.32) for a,b in stroke],.018,lamp)
    for side in [-1,1]:
        x=side*1.52
        for z in [3.56,3.66]:cube('Marquee speed stripe',(x,2.845,z),(.39,.025,.02),violet,.006)
    def speaker(x,y,z):
        cube('Nearfield | satin cabinet',(x,y,z),(.52,.38,.76),graphite,.05)
        for offset,r,foil in [(-.105,.171,brass),(.181,.079,metal)]:
            center=z+offset
            rod('Speaker | rubber surround',(x,y-.19,center),(x,y-.225,center),r,ink)
            rod('Speaker | woven cone',(x,y-.225,center),(x,y-.24,center),r*.81,foil)
            ell('Speaker | dust dome',(x,y-.25,center),(r*.34,.022,r*.34),graphite)
    speaker(-3.16,2.11,1.73);speaker(-.13,2.11,1.73)
    # Pads, jog wheel and mixing desk controls occupy distinct desk positions.
    cube('Sampler | wedge',(-1.05,1.56,1.155),(.74,.52,.094),graphite,.035)
    for i in range(4):
        for j in range(4):
            cube('Velocity pad',(-1.31+i*.092,1.38+j*.095,1.211),(.079,.078,.025),[amber,paper,teal,ivory][(i+j//2)%4],.01)
    for i in range(3):rod('Encoder',(-.77,1.37+i*.13,1.20),(-.77,1.37+i*.13,1.25),.037,metal)
    # Floor-standing vocal chain, pop filter and looped balanced cable.
    x,y=2.53,.61
    rod('Mic | stand',(x,y,.10),(x,y,1.63),.026,metal)
    for k in range(3):
        a=k*2*pi/3;rod('Mic | tripod',(x,y,.21),(x+.36*cos(a),y+.36*sin(a),.071),.026,graphite)
    rod('Mic | boom',(x,y,1.56),(x-.33,y-.10,2.02),.021,metal)
    rod('Mic | condenser',(x-.33,y-.10,1.81),(x-.33,y-.10,2.10),.063,graphite)
    ell('Mic | woven head',(x-.33,y-.10,2.12),(.085,.081,.12),metal)
    rod('Pop shield',(x-.33,y-.26,2),(x-.33,y-.276,2),.126,ink)
    wire('Gooseneck',[(x-.22,y-.06,1.82),(x-.17,y-.20,1.80),(x-.23,y-.27,1.92)],.013,metal)
    wire('XLR cable',[(x-.33,y-.10,1.83),(x-.4,y-.03,1.57),(x-.17,y+.02,1.38),(x,y,.15),(x+.15,y-.06,.07),(x+.27,y-.18,.07),(x+.44,y-.16,.07),(x+.61,y+.04,.07),(x+.76,y+.64,.07),(x+.42,y+1.4,.07)],.014,ink)
    # Record sleeve on the sideboard.
    cube('Master pressing | sleeve',(3.11,2.43,1.87),(.64,.055,.65),wood,.015)
    rod('Gold master',(3.11,2.39,1.87),(3.11,2.37,1.87),.255,brass)
    rod('Center label',(3.11,2.37,1.87),(3.11,2.36,1.87),.076,teal)
