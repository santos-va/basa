import * as T from 'three';
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js';

const PI=Math.PI, blue=0x5ff4ff, gold=0xd2ff54, red=0xff6047, peach=0xff9473;
const dark=0x131e33, steel=0x354861, white=0xadc6d6;
const boxGeo=new T.BoxGeometry(), orb=new T.SphereGeometry(1,16,12);
const body=new T.MeshStandardMaterial({vertexColors:true,roughness:.65});
const light=new T.MeshBasicMaterial({vertexColors:true});
const mat=new Map();
function material(color,lit=false){
    const key=color+(lit?0x1000000:0);
    if(!mat.has(key))mat.set(key,lit?new T.MeshBasicMaterial({color}):new T.MeshStandardMaterial({color}));
    return mat.get(key);
}
function mesh(g,m,parent,x=0,y=0,z=0){
    const o=new T.Mesh(g,m);parent.add(o);o.position.set(x,y,z);return o;
}
function block(p,x,y,z,w,h,d,c,lit=false){
    const o=mesh(boxGeo,material(c,lit),p,x,y,z);o.scale.set(w,h,d);return o;
}
function batch(p){
    // Bake the static vertex colours once per group of visible geometry.
    p.updateMatrixWorld(true);
    for(const lit of [false,true]){
        const chunks=[];
        for(const child of [...p.children]){
            if(!child.isMesh || child.geometry!==boxGeo || !!child.material.isMeshBasicMaterial!==lit)continue;
            const g=boxGeo.clone().applyMatrix4(child.matrix);
            const c=child.material.color,colors=[];
            for(let i=0;i<g.attributes.position.count;i++)colors.push(c.r,c.g,c.b);
            g.setAttribute('color',new T.Float32BufferAttribute(colors,3));chunks.push(g);p.remove(child);
        }
        if(chunks.length)mesh(mergeGeometries(chunks),lit?light:body,p);
    }
}
function sign(p,text,x,y,z,w,h,col='#d2ff54'){
    const c=document.createElement('canvas');c.width=512;c.height=100;
    const ctx=c.getContext('2d');ctx.fillStyle='#111c30';ctx.fillRect(0,0,512,100);
    ctx.font='900 72px Arial';ctx.textBaseline='middle';ctx.textAlign='center';ctx.fillStyle=col;
    ctx.fillText(text,256,54,480);
    const tex=new T.CanvasTexture(c);tex.colorSpace=T.SRGBColorSpace;
    mesh(new T.PlaneGeometry(w,h),new T.MeshBasicMaterial({map:tex}),p,x,y,z);
}
function radial(){
    const c=document.createElement('canvas');c.width=c.height=128;
    const ctx=c.getContext('2d'),g=ctx.createRadialGradient(64,64,0,64,64,64);
    for(const [a,b] of [[0,1],[.12,.6],[.4,.15],[1,0]])g.addColorStop(a,'rgba(255,255,255,'+b+')');
    ctx.fillStyle=g;ctx.fillRect(0,0,128,128);
    return new T.CanvasTexture(c);
}
const haze=radial();
function halo(p,x,y,z,size,c){
    const s=new T.Sprite(new T.SpriteMaterial({map:haze,color:c,depthWrite:false,blending:T.AdditiveBlending}));
    s.position.set(x,y,z);s.scale.setScalar(size);p.add(s);return s;
}
function sky(scene,station,rand){
    mesh(new T.SphereGeometry(155,40,28),new T.ShaderMaterial({
        side:T.BackSide,depthWrite:false,
        vertexShader:'varying vec3 v;void main(){v=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
        fragmentShader:`varying vec3 v;void main(){
            float h=normalize(v).y;
            vec3 c=mix(vec3(.016,.022,.085),vec3(.18,.29,.49),exp(-abs(h)*5.));
            c+=vec3(.21,.08,.19)*exp(-abs(h+.28*normalize(v).x-.21)*9.);
            gl_FragColor=vec4(c,1.);
        }`
    }),scene);
    const stars=[];
    for(let i=0;i<3800;i++){
        const a=rand()*2*PI,u=rand(),r=Math.sqrt(1-u*u)*120;
        const x=r*Math.sin(a),y=120*u,z=r*Math.cos(a);
        stars.push(x,y,z);
        if(station)stars.push(-x,-y,-z);
    }
    const geo=new T.BufferGeometry();geo.setAttribute('position',new T.Float32BufferAttribute(stars,3));
    const starMaterial=new T.PointsMaterial({color:0xc2dcff,size:.23,fog:false});
    scene.add(new T.Points(geo,starMaterial));
    if(!station){const moon=mesh(orb,new T.MeshBasicMaterial({color:0xffecc8,fog:false}),scene,48,35,-86);
        moon.scale.setScalar(5);return starMaterial;}
    const planet=mesh(new T.SphereGeometry(28,80,54),new T.ShaderMaterial({
        vertexShader:'varying vec3 v;void main(){v=normal;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
        fragmentShader:`varying vec3 v;
        float hash(vec2 p){return fract(sin(dot(mod(p,113.),vec2(71.37,83.17)))*13821.91);}
        float noise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
        return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y);}
        void main(){
            vec3 a=normalize(v);vec2 p=vec2(a.x+a.z*.43,a.y+a.x*.24);
            float f=noise(p*4.)*.5+noise(p*10.)*.21+noise(p*31.)*.09;
            float bands=noise(vec2(p.x*3.,p.y*36.+f*5.))*.65+noise(p*vec2(18.,160.)+f*20.)*.23+noise(p*420.)*.12;
            vec3 c=mix(vec3(.64,.22,.21),vec3(1.,.84,.62),bands);
            float l=clamp(dot(a,normalize(vec3(-.75,.65,.34))),0.,1.);
            c=mix(vec3(.086,.082,.19)+bands*.06,c*1.23,smoothstep(-.05,.82,l));
            float rim=pow(1.-abs(dot(a,normalize(cameraPosition-vec3(53.,27.,-70.)))),3.);
            gl_FragColor=vec4(c+rim*vec3(.57,.48,.48),1.);
        }`
    }),scene,53,27,-70);
    const ring=new T.Group();scene.add(ring);ring.position.copy(planet.position);ring.rotation.z=.32;ring.rotation.x=-.14;
    for(const [r,w,o] of [[34,1,.28],[35.5,4,.48],[39.9,.45,.5],[41,2,.22],[44,.2,.6]]){
        const m=mesh(new T.RingGeometry(r,r+w,144),new T.MeshBasicMaterial({color:0xffceb7,side:T.DoubleSide,transparent:true,opacity:o,fog:false}),ring);
        m.rotation.x=PI/2;
    }
    return starMaterial;
}
function hero(i){
    const g=new T.Group(),c=i?peach:blue;
    const b=(...args)=>block(g,...args);
    for(const s of [-1,1]){
        b(s*.16,.33,0,.24,.63,.3,0x11192c);b(s*.16,.095,-.05,.28,.17,.46,0x25364e);
        b(s*.16,.05,-.05,.29,.05,.47,white);b(s*.39,.95,0,.18,.6,.33,0x182338);
        b(s*.39,.87,0,.19,.075,.34,c,true);
    }
    b(0,.94,0,.62,.75,.44,0x111a2b);
    b(0,1.03,.236,.42,.49,.11,steel);b(0,1.13,.3,.28,.05,.03,c,true);
    if(i){
        b(0,1.34,0,.78,.72,.69,0x29304a);
        for(let x=-2;x<=2;x++)for(let y=0;y<3;y++)if((x+y)%2)b(.15*x,1.21+y*.18,.35,.135,.14,.02,steel);
        for(const s of [-1,1])b(s*.16,1.45,-.36,.1,.13,.04,c,true);
        b(0,1.26,-.36,.28,.04,.04,c,true);
    }else{
        mesh(orb,material(dark),g,0,1.53,0).scale.set(.32,.33,.32);
        b(0,1.55,-.24,.46,.13,.15,c,true);b(0,1.3,0,.65,.13,.55,steel);
    }
    b(0,i?1.708:1.85,-.06,.34,.045,.15,c,true);
    batch(g);return g;
}
export function create(station,boxes){
    const scene=new T.Scene(),base=new T.Group(),facade=new T.Group(),cutaway=new T.Group();
    scene.add(base,facade,cutaway);
    let seed=135;
    const rand=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296);
    scene.fog=new T.FogExp2(station?0x364669:0x32294d,station?.012:.024);
    const starMaterial=sky(scene,station,rand);
    scene.add(new T.HemisphereLight(0xc3dbff,0x645782,1.5));
    const key=new T.DirectionalLight(station?0xffd0ac:0xffae80,2.1);
    key.position.set(-7,10,-4);scene.add(key);
    const b=(...args)=>block(base,...args),trim=station?0xff9a47:0xffbf73;
    const ground=station?0x34445e:0x373344;
    b(0,-.17,0,32,.24,36,dark);
    for(let x=-15;x<=15;x+=2)for(let z=-17;z<=17;z+=2){
        b(x,-.067,z,1.975,.13,1.975,ground+Math.floor(rand()*10)*0x010101);
        if(station && (x%4===1||x%4===-1))b(x+.8,.004,z,.04,.012,.82,steel);
    }
    for(const s of [-1,1]){
        b(s*2.7,.015,11,.05,.015,14,trim,true);
        for(let i=-16;i<17;i+=4){
            b(s*14.8,.01,i,.08,.02,2,blue,true);
            b(s*15.78,1.8,i,.45,3.7,.55,dark);b(s*15.52,2.4,i,.05,1.8,.19,blue,true);
        }
        for(let j=0;j<4;j++)b(s*(.29+j*.08),.018,6+j*2,.68,.018,.13,white).rotation.y=-s*.48;
    }
    for(const {x,z,w,d,h,type} of boxes){
        // The tall entrance and south wall face the overhead camera. Reveal the
        // space behind them during play, preserving the footprint of each obstacle.
        const cut=type===3 || (type===0 && x===0 && z>0);
        const solid=(...args)=>block(cut?facade:base,...args);
        if(cut){
            const height=type===3?1.1:.32;
            block(cutaway,x,height/2,z,w,height,d,type===3?steel:dark);
            block(cutaway,x,height+.02,z+d/2-.08,w,.04,.12,type===3?trim:blue,true);
        }
        if(type===0){
            if(station || z<0){
                solid(x,.53,z,w,1.06,d,steel);solid(x,1.16,z,w+.04,.07,d+.04,blue,true);
                for(let j=-15;j<=15;j+=3)solid(x?x:j,1.95,x?j:z,.18,2.4,.18,dark);
                solid(x,3.15,z,w,.16,d,dark);
            }else{
                solid(x,4,z,w,8,d,0x59445a);
                for(let i=-14;i<=14;i+=3)for(let y=2;y<8;y+=3){
                    const xx=x?x-Math.sign(x)*.32:i,zz=x?i:z-.32;
                    solid(xx,y,zz,x?.16:1.55,1.55,x?1.55:.16,dark);
                    solid(xx,y,zz,x?.2:1.32,1.3,x?1.32:.2,rand()>.42?trim:steel,true);
                    solid(xx,y,zz,x?.22:.09,1.5,x?.09:.22,dark);
                }
            }
        }else if(type===3){
            solid(x,h/2,z,w,h,d,station?steel:0x724d56);
            for(const s of [-1,1])for(let i=-4;i<=4;i+=2){
                solid(x+i,3,z+s*1.02,1.9,5.75,.08,station?0x50627b:0x5e3a48);
                solid(x+i,4.52,z+s*1.08,1.4,1.5,.1,dark);
                solid(x+i,4.53,z+s*1.15,1.2,1.27,.1,rand()>.5?trim:0x3e6680,true);
            }
            solid(Math.sign(x)*4,2.5,z,.38,5,d+.5,dark);
            solid(Math.sign(x)*3.78,2.65,z,.055,4.8,d,trim,true);
        }else{
            const locker=type===2,c=locker?blue:trim;
            b(x,h/2,z,w,h,d,dark);
            b(x,h*.49,z,w+.03,h*.8,d+.03,locker?0x205068:station?0x876052:0x704b47);
            b(x,h-.16,z,w+.07,locker?.095:.043,d+.07,c,true);
            for(const s of [-1,1]){
                b(x,.98,z+s*(d/2+.03),w-.3,1.49,.07,locker?dark:steel);
                for(let j=-1;j<2;j++)b(x,.97+j*.4,z+s*(d/2+.08),w-.65,.085,.035,locker?blue:dark,locker);
                for(const t of [-1,1])b(x+s*(w/2-.08),h/2,z+t*(d/2-.08),.22,h+.05,.22,steel);
            }
            if(locker){
                for(const offset of [-.25,.25])b(x,h+.02,z+offset,w*.56,.04,.13,blue,true);
                halo(scene,x,h+.13,z,2,blue);
            }else{
                b(x,h+.025,z,w-.18,.05,d-.18,station?0x665752:0x604751);
                for(const offset of [-.26,.26])b(x+offset*w,h+.07,z,.13,.05,d-.12,steel);
            }
        }
    }
    block(facade,0,5.7,9,8.5,1.3,2,steel);block(facade,0,5,9,8,.08,1.9,trim,true);
    sign(facade,station?'ORBIT   /   07':'BASA   /   07',0,5.73,10.03,5.2,.96);
    b(0,3.3,-17.72,4,.25,.35,gold,true);
    for(const s of [-1,1])b(1.95*s,1.65,-17.72,.13,3.3,.35,gold,true);
    sign(scene,'ВИХІД',0,2.65,-17.45,2.9,.62);
    b(0,.03,-16.83,3,.04,1.3,gold,true);
    if(station){
        for(const s of [-1,1]){
            b(s*17.3,-.8,0,3.2,1.1,37.4,dark);
            b(s*18.6,-.18,0,.3,.28,35.6,steel);
        }
        for(const s of [-1,1])for(let j=-16;j<=16;j+=8){
            b(s*17,4,j,1.5,8,1.2,dark);
            b(s*16.8,7.3,j,1.7,1.2,1.35,white);
            b(s*16,6.1,j,.08,.19,1.42,trim,true);
            b(s*16.6,8.5,j,.18,2,.18,white);halo(scene,s*16.6,9.5,j,2,red);
        }
        for(let i=0;i<24;i++){
            const x=rand()*130-65,z=-36-rand()*34,y=1+rand()*11;
            b(x,y-11,z,4,22,6,dark);b(x,y,z,4.2,.22,6.1,blue,true);
            b(x,y+2,z,.2,4,.2,steel);b(x,y+4,z,.3,.3,.3,red,true);
        }
    }else{
        // Looking down reveals the roofs beyond the courtyard's two-storey facades.
        b(0,-.57,0,104,.4,66,0x211f30);
        for(const s of [-1,1])for(const z of [-12,0,12]){
            const x=s*20.1;
            b(x,3.8,z,7,7.6,11.84,0x493b48);
            b(x,7.65,z,7.2,.22,11.95,0x4d4a57);
            for(const side of [-1,1]){
                b(x+3.47*side,7.86,z,.16,.34,11.8,0x625760);
                b(x,7.86,z+5.86*side,7,.34,.16,0x625760);
            }
            b(x+s,8.15,z-2.6,2.1,.86,2.4,steel);
            for(const offset of [-.6,0,.6])b(x+s+offset,8.6,z-2.6,.24,.05,1.9,dark);
            b(x-s*1.8,8.04,z+3.4,.46,.75,.46,0x71515a);
        }
        for(let j=-15;j<=5;j+=5)for(let i=-15;i<=15;i++){
            const y=4.8+.006*i*i;
            b(i,y,j,1.05,.04,.04,dark).rotation.z=i*.012;
            if(i%2===0){b(i,y-.17,j,.16,.28,.16,trim,true);if(i%6===0)halo(scene,i,y-.25,j,2.3,trim);}
        }
        b(0,-.1,-28,88,.16,20,ground);
        for(let i=-35;i<36;i+=6){
            b(i,4,-33,5.95,9,7,0x30293e);
            for(let j=0;j<6;j++)b(i+(j%3-1)*1.7,2+Math.floor(j/3)*3,-29.4,1,1.6,.1,rand()>.5?trim:steel,true);
            b(i,1.7,-21,.39,3.8,.39,dark);
            mesh(new T.IcosahedronGeometry(2.1,0),material(0x23505b),scene,i,4.2,-21);
        }
    }
    batch(base);batch(facade);batch(cutaway);
    const car=new T.Group();scene.add(car);
    if(!station){
        block(car,0,.53,0,3.8,.79,1.8,0x934352);block(car,0,1.12,0,2,.63,1.6,dark);
        for(let j of [-1,1])block(car,1.93,.62,j*.65,.1,.23,.39,0xffe6aa,true);
    }
    const heroes=[hero(0),hero(1)];scene.add(...heroes);
    const feet=heroes.map((_,i)=>{
        const ring=mesh(new T.RingGeometry(.53,.69,28),material(i?peach:blue,true),scene);
        ring.rotation.x=-PI/2;
        return ring;
    });
    const drones=Array.from({length:4},()=>{
        const g=new T.Group();scene.add(g);
        block(g,0,0,0,.78,.48,.66,dark);block(g,0,.23,0,.83,.15,.65,white);
        for(const s of [-1,1])block(g,s*.58,.07,0,.29,.23,.73,steel);
        const eye=block(g,0,.32,0,.46,.07,.30,red,true),glow=halo(g,0,0,0,2,red);
        const ring=mesh(new T.RingGeometry(4.39,4.5,56),new T.MeshBasicMaterial({color:red,transparent:true,opacity:.72,side:T.DoubleSide}),scene);
        ring.rotation.x=-PI/2;
        return {g,eye,glow,ring};
    });
    const gems=Array.from({length:5},()=>{
        const g=new T.Group();scene.add(g);
        mesh(new T.OctahedronGeometry(.43),material(gold,true),g).scale.y=1.48;
        halo(g,0,0,0,2.5,gold);
        return g;
    });
    const clouds=Array.from({length:2},()=>mesh(new T.IcosahedronGeometry(3.2,2),
        new T.MeshBasicMaterial({color:0x9ca9be,transparent:true,opacity:.88,depthWrite:false,side:T.DoubleSide}),scene));
    function update(world,overview=false){
        const t=world.tick/60;
        facade.visible=!overview;cutaway.visible=overview;
        scene.fog.density=overview ? .009 : (station ? .012 : .024);
        starMaterial.size=overview ? 1 : .23;
        car.position.set((t*6)%86-43,0,-24);
        world.players.forEach((a,i)=>{
            const g=heroes[i];g.position.set(a.x,a.y,a.z);
            g.rotation.y=Math.atan2(-a.facingX,-a.facingZ);
            g.visible=a.hide<0;
            feet[i].visible=overview && g.visible;
            feet[i].position.set(a.x,a.y+.04,a.z);
            const c=world.clouds[i];clouds[i].visible=c.left>0;
            clouds[i].position.set(c.x,1.2,c.z);clouds[i].scale.setScalar(Math.min(1,c.left*3));
        });
        world.drones.forEach(({x,z,off},i)=>{
            const {g,eye,glow,ring}=drones[i];g.position.set(x,off?.45:1.6+.12*Math.sin(t*3+i),z);
            ring.position.set(x,.04,z);eye.visible=glow.visible=ring.visible=!off;
        });
        world.items.forEach(({x,z,taken},i)=>{
            const g=gems[i];g.visible=!taken;g.position.set(x,1.22+.12*Math.sin(t*2+i),z);g.rotation.y=t;
        });
    }
    return {scene,update};
}
