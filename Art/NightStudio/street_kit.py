"""Model one two-storey music shop and three original adults for the BASA courtyard."""
from math import cos,sin,pi
def build_street(api):
    cube,rod,ell,wire,group,root,mat,shell=(api[k] for k in ('cube','rod','ell','wire','group','root','mat','shell'))
    ink,wood,metal,graphite,teal,amber,ivory,violet,warm,black=(api[k] for k in ('ink','wood','metal','graphite','teal','amber','ivory','purple','lamp','black'))
    group('07 | Street')
    collection=api['collection']
    brick=mat('Facade | damp red brick','754552',.69,grain=True)
    grout=mat('Facade | mortar','533e4e',.87)
    steel=mat('Shutter ribs','4a5066',.38,.42)
    paint=mat('Storefront jade','357476',.46,.17,grain=True)
    old=mat('Sandstone | purple dusk','ab8896',.74,grain=True)
    def front_box(name,x,z,width,height,finish,face=-.12,depth=.12):
        return cube(name,(x,face,z),(width,depth,height),finish,.018)
    cube('Shop and flat | shell',(0,1.28,2.94),(7.7,2.7,5.88),brick,.075)
    for z in [2.91,3.04,5.75,5.92]:front_box('String course',0,z,7.88,.085,old,-.15,.22)
    cube('Tar roof cap',(0,1.27,5.99),(7.98,2.94,.13),graphite,.04)
    for i in range(24):
        x=-3.65+(i%6)*1.12+(i//6%2)*.24;z=3.12+(i//6)*.62
        front_box('Brick bond',x,z,.37,.036,grout)
    for x in [-2.54,-.84,.84,2.54]:
        front_box('Window surround',x,4.49,1.29,1.71,old)
        front_box('Night window',x,4.49,1.13,1.53,black,-.204)
        front_box('Apartment light',x+.19,4.51,.45,1.36,warm if x<0 else paint,-.276,.025)
        front_box('Crossbar',x,4.44,1.17,.063,graphite,-.30,.04)
        front_box('Sash',x,4.49,.051,1.48,graphite,-.31,.042)
        front_box('Sill',x,3.59,1.42,.105,old,-.20,.36)
    for x in [-2.55,2.58]:
        front_box('Listening room storefront',x,1.36,2.22,2.27,paint)
        front_box('Store glass',x,1.42,1.98,1.75,black,-.224)
        for k in range(5):front_box('Vinyl sleeve',x-.76+k*.375,1.26,.31,.32,[old,teal,amber,brick,ivory][k],-.302,.022)
        front_box('Neon shelf',x,1.04,1.93,.028,violet,-.321,.025)
        awning=cube('Striped awning',(x,-.44,2.54),(2.56,.80,.095),paint,.018)
        awning.rotation_euler.x=.20
        for k in range(6):
            canopy=cube('Canvas stripe',(x-.99+k*.40,-.44,2.595),(.17,.79,.015),ivory,.003);canopy.rotation_euler.x=.20
    front_box('Entrance',0,1.30,1.42,2.6,wood);front_box('Door glass',0,1.59,1.11,1.59,black,-.207)
    rod('Long entry pull',(.47,-.31,.92),(.47,-.31,1.50),.03,metal)
    front_box('Record shop fascia',0,2.75,3.25,.4,ink,-.24)
    for i in range(13):
        h=.07+.17*abs(sin(i*.77))
        front_box('Sound system fascia meter',(i-6)*.17,2.74,.092,h,amber if i>8 else teal,-.313,.025)
    cube('Entry step',(0,-.36,.083),(1.72,.60,.166),old)
    for x in [-3.61,3.64]:rod('Copper downpipe',(x,-.24,.15),(x,-.24,5.64),.055,metal)
    root('StreetFacade',set(),(60,0,0))
    def guest(label,offset,palette,look):
        start=set(collection.objects)
        cloth=mat(label+' | streetwear',palette,.74,grain=True)
        face=mat(label+' | face',['a86847','bc886e','754535'][look],.72)
        jean=mat(label+' | trousers',['344052','5b4546','33394a'][look],.79,grain=True)
        h=[1,.94,1.035][look]
        for s in [-1,1]:
            x=s*.112
            cube('Sole',(x,-.036,.05),(.156,.292,.061),ivory,.025)
            ell('Sneaker',(x,-.027,.1),(.079,.147,.072),cloth)
            rod('Denim',(x,0,.15),(s*.116,.016,.79),.099,jean)
        shell('Outerwear',[(.72,.214,.119),(.83,.223,.139),(1.07,.235,.141),(1.24,.246,.122),(1.30,.159,.092)],cloth)
        rod('Neck',(0,0,1.25),(0,0,1.42),.074,face)
        ell('Face',(0,-.01,1.49),(.157,.141,.201),face);ell('Hair',(0,.016,1.608),(.163,.151,.117),ink)
        for s in [-1,1]:
            ell('Eye',(s*.059,-.142,1.515),(.019,.007,.012),ink)
            ell('Ear',(s*.15,0,1.495),(.027,.024,.044),face)
            elbow=(s*.279,-.013,1.024);hand=(s*.205,-.17,.955+.08*(look==1))
            rod('Sleeve',(s*.201,0,1.226),elbow,.086,cloth)
            rod('Lower sleeve',elbow,hand,.067,cloth);ell('Hand',hand,(.052,.065,.067),face)
        if look==0:
            ell('Beanie',(0,.003,1.65),(.173,.15,.117),amber)
            cube('Messenger pouch',(.123,-.146,.85),(.242,.088,.155),ink,.034)
            wire('Bandolier',[(-.19,-.094,1.27),(-.079,-.162,1.14),(.13,-.163,.89)],.021,ink)
        elif look==1:
            for s in [-1,1]:ell('Studio cans',(s*.158,-.013,1.54),(.046,.070,.075),teal)
            cube('Record sleeve',(0,-.211,1.01),(.274,.027,.265),ivory,.006)
            rod('Printed label',(0,-.229,1.01),(0,-.234,1.01),.086,brick)
        else:
            cube('Sunglasses',(0,-.149,1.53),(.285,.034,.057),ink,.02)
            wire('Chain',[(-.104,-.091,1.292),(-.055,-.15,1.201),(0,-.153,1.17),(.055,-.15,1.201),(.104,-.091,1.292)],.009,metal)
        root(label,start,(offset,0,0),0,h)
    guest('StreetGuestA',71,'25877e',0)
    guest('StreetGuestB',74,'a85375',1)
    guest('StreetGuestC',77,'6261a0',2)
