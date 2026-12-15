# Generateur de dessins "feutre" pour CAPSULE : SVG a contours trembles + aplats pastel qui debordent
import math, random, json, sys

PASTELS = ["#F7B8C8","#B8EBD0","#CDBEF2","#FFCFA8","#B5DDF7","#F9EFA0",
           "#FFB3A7","#CFE3B5","#E9C2EC","#C3E7EC"]

def tint(hexc, k):  # vers le blanc
    r,g,b = [int(hexc[i:i+2],16) for i in (1,3,5)]
    r,g,b = [int(c+(255-c)*k) for c in (r,g,b)]
    return "#%02X%02X%02X"%(r,g,b)

class Pen:
    def __init__(s, seed): s.rng = random.Random(seed)
    def noise(s):
        ph=[s.rng.uniform(0,6.28) for _ in range(3)]; fr=[s.rng.uniform(1.2,2.2),s.rng.uniform(3,5),s.rng.uniform(7,11)]
        am=[1.3,0.7,0.35]
        return lambda t: sum(a*math.sin(f*t*6.283+p) for a,f,p in zip(am,fr,ph))
    def wobble(s, pts, closed, amp=1.0):
        n=s.noise(); out=[]
        N=len(pts)
        for i,(x,y) in enumerate(pts):
            a=pts[(i-1)%N] if (closed or i>0) else pts[i]; b=pts[(i+1)%N] if (closed or i<N-1) else pts[i]
            dx,dy=b[0]-a[0],b[1]-a[1]; L=math.hypot(dx,dy) or 1
            nx,ny=-dy/L,dx/L; d=n(i/N)*amp
            out.append((x+nx*d,y+ny*d))
        return out

def path_d(pts, closed):
    d="M%.1f %.1f"%pts[0]+"".join(" L%.1f %.1f"%p for p in pts[1:])
    return d+(" Z" if closed else "")

# ---------- primitives (retournent liste de points) ----------
def rrect(cx,cy,w,h,r,n=90):
    r=min(r,w/2,h/2); pts=[]
    corners=[(cx+w/2-r,cy-h/2+r,-90),(cx+w/2-r,cy+h/2-r,0),(cx-w/2+r,cy+h/2-r,90),(cx-w/2+r,cy-h/2+r,180)]
    for (x,y,a0) in corners:
        for k in range(n//4+1):
            a=math.radians(a0+90*k/(n//4)); pts.append((x+r*math.cos(a),y+r*math.sin(a)))
    return pts
def ellipse(cx,cy,rx,ry,n=80):
    return [(cx+rx*math.cos(6.2832*k/n),cy+ry*math.sin(6.2832*k/n)) for k in range(n)]
def dome(cx,cy,w,h,n=80):  # rect avec dessus en demi-cercle (cy = bas du dome)
    r=w/2; pts=[]
    for k in range(n//2+1):
        a=math.pi+math.pi*k/(n//2); pts.append((cx+r*math.cos(a),cy-h+r+r*math.sin(a)))
    pts+= [(cx+r,cy),(cx-r,cy)]
    return densify(pts,True)
def cone(cx,top,wt,wb,h):
    return densify([(cx-wt/2,top),(cx+wt/2,top),(cx+wb/2,top+h),(cx-wb/2,top+h)],True)
def densify(pts,closed,step=6):
    out=[]; N=len(pts); rng=N if closed else N-1
    for i in range(rng):
        a=pts[i]; b=pts[(i+1)%N]; L=math.hypot(b[0]-a[0],b[1]-a[1]); k=max(1,int(L/step))
        for j in range(k): out.append((a[0]+(b[0]-a[0])*j/k,a[1]+(b[1]-a[1])*j/k))
    if not closed: out.append(pts[-1])
    return out
def line(x1,y1,x2,y2,ext=3):
    L=math.hypot(x2-x1,y2-y1) or 1; ux,uy=(x2-x1)/L,(y2-y1)/L
    return densify([(x1-ux*ext,y1-uy*ext),(x2+ux*ext,y2+uy*ext)],False)

class Drawing:
    def __init__(s, seed, color):
        s.pen=Pen(seed); s.color=color; s.fills=[]; s.strokes=[]
    def shape(s, pts, fill=None, sw=6, closed=True, over=(4,3)):
        if fill:
            fp=s.pen.wobble([(x+over[0],y+over[1]) for x,y in pts],closed,1.8)
            s.fills.append('<path d="%s" fill="%s"/>'%(path_d(fp,True),fill))
        sp=s.pen.wobble(pts,closed,1.1)
        s.strokes.append('<path d="%s" fill="none" stroke="#111" stroke-width="%.1f" stroke-linecap="round" stroke-linejoin="round"/>'%(path_d(sp,closed),sw))
    def ln(s,x1,y1,x2,y2,sw=3): s.shape(line(x1,y1,x2,y2),None,sw,False)
    def svg(s, vb="0 0 200 320"):
        return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="%s">%s%s</svg>'%(vb,"".join(s.fills),"".join(s.strokes))

# hachures de grille
def mesh_h(d,cx,y0,y1,halfw_fn,step=9,sw=2.4):
    y=y0+step/2
    while y<y1-2:
        hw=halfw_fn(y)
        if hw>4: d.ln(cx-hw+3,y,cx+hw-3,y,sw)
        y+=step
def mesh_v(d,cx,y0,y1,w,step=9,sw=2.4):
    x=cx-w/2+step/2
    while x<cx+w/2-2: d.ln(x,y0+3,x,y1-3,sw); x+=step
def zigzag(d,cx,y0,y1,w,rows=6,sw=2.6):  # ressort facon Aston
    for r in range(rows):
        y=y0+(r+0.5)*(y1-y0)/rows; pts=[]
        for k in range(9): pts.append((cx-w/2+4+k*(w-8)/8, y+(4 if k%2 else -4)))
        d.shape(densify(pts,False,4),None,sw,False)

def stand(d,cx,y):
    d.shape(rrect(cx,y+12,16,24,4),"#E4E4E4",5)
    d.ln(cx,y+24,cx,y+44,6)
    d.shape(ellipse(cx,y+50,34,7),"#E4E4E4",5)

# ---------- familles ----------
def m_bottle(d,c,body_w=62,body_h=120,head_w=74,head_h=92,head="dome",top=34,cx=100):
    hb=top+head_h
    if head=="dome":
        d.shape(dome(cx,hb,head_w,head_h),tint(c,.55),6)
        mesh_h(d,cx,top+8,hb,lambda y: head_w/2 if y>top+head_w/2 else math.sqrt(max(0,(head_w/2)**2-(top+head_w/2-y)**2)))
    elif head=="pill":
        d.shape(rrect(cx,top+head_h/2,head_w,head_h,head_w/2),tint(c,.55),6)
        mesh_h(d,cx,top+6,hb-6,lambda y: math.sqrt(max(0,(head_w/2)**2-max(0,abs(y-(top+head_h/2))-(head_h/2-head_w/2))**2)))
    elif head=="box":
        d.shape(rrect(cx,top+head_h/2,head_w,head_h,14),tint(c,.55),6)
        mesh_v(d,cx,top,hb,head_w)
    elif head=="ball":
        d.shape(ellipse(cx,top+head_h/2,head_w/2,head_h/2),tint(c,.55),6)
        mesh_h(d,cx,top+6,hb-6,lambda y: (head_w/2)*math.sqrt(max(0,1-((y-top-head_h/2)/(head_h/2))**2)))
    elif head=="spring":
        d.shape(rrect(cx,top+head_h/2,head_w,head_h,18),tint(c,.55),6)
        zigzag(d,cx,top+4,hb-4,head_w)
    d.shape(rrect(cx,hb+4,head_w*0.95,10,4),"#FFFFFF",5)  # bague
    d.shape(rrect(cx,hb+9+body_h/2,body_w,body_h,12),c,6)
    d.shape(ellipse(cx,hb+30,5,5),"#FFFFFF",3)  # petit logo rond neutre
    stand(d,cx,hb+9+body_h)

def m_box(d,c,w=78,head_h=88,body_h=110,cx=100,top=36,taper=0):
    hb=top+head_h
    d.shape(rrect(cx,top+head_h/2,w,head_h,10),tint(c,.55),6)
    mesh_v(d,cx,top,hb,w); 
    y=top+12
    while y<hb-6: d.ln(cx-w/2+4,y,cx+w/2-4,y,1.8); y+=14
    d.shape(cone(cx,hb+4,w,w-taper,body_h),c,6)
    stand(d,cx,hb+4+body_h)

def m_broadcast(d,c,w=58,h=170,cx=100,top=40,front="round",yoke=True):
    d.shape(rrect(cx,top+h/2,w,h,w/2 if front=="round" else 12),c,6)
    d.shape(rrect(cx,top+w*0.8,w-10,w*1.2,(w-10)/2),tint(c,.6),5)
    mesh_h(d,cx,top+w*0.25,top+w*1.35,lambda y:(w-10)/2,8,2.2)
    for k in range(3): d.ln(cx-w/2+8,top+h-60+k*12,cx+w/2-8,top+h-60+k*12,2.2)
    if yoke:
        d.shape(densify([(cx-w/2-6,top+h*0.45),(cx-w/2-16,top+h*0.55),(cx-w/2-16,top+h+18),(cx+w/2+16,top+h+18),(cx+w/2+16,top+h*0.55),(cx+w/2+6,top+h*0.45)],False),None,6,False)
        d.shape(ellipse(cx-w/2-6,top+h*0.45,6,6),"#FFF",4); d.shape(ellipse(cx+w/2+6,top+h*0.45,6,6),"#FFF",4)
        stand(d,cx,top+h+18)
    else: stand(d,cx,top+h)

def m_handheld(d,c,cx=100,top=50,ball=46,length=170,side=False):
    if side:
        d.shape(rrect(cx,top+60,64,120,10),tint(c,.55),6)
        for k in range(9): d.ln(cx-24,top+12+k*12,cx+24,top+12+k*12,3)
        d.shape(cone(cx,top+124,54,34,length-80),c,6)
        stand(d,cx,top+44+length)
        return
    d.shape(ellipse(cx,top+ball/2,ball/2+6,ball/2+4),tint(c,.55),6)
    mesh_h(d,cx,top+2,top+ball+6,lambda y:(ball/2+6)*math.sqrt(max(0,1-((y-top-ball/2)/(ball/2+4))**2)),7,2.2)
    mesh_v(d,cx,top+8,top+ball,ball*0.9,9,1.8)
    d.shape(rrect(cx,top+ball+10,ball*0.8,10,4),"#FFF",5)
    d.shape(cone(cx,top+ball+15,ball*0.75,ball*0.42,length-ball),c,6)
    stand(d,cx,top+ball+15+length-ball)

def m_ribbon(d,c,w=60,h=150,cx=100,top=40,shape="slim",bands=4):
    if shape=="slim":
        d.shape(rrect(cx,top+h/2,w,h,w/2),c,6)
        for k in range(bands): d.shape(rrect(cx,top+28+k*(h-56)/(bands-1),w-18,10,5),"#FFF",3.5)
        stand(d,cx,top+h)
    elif shape=="square":
        d.shape(rrect(cx,top+55,110,110,26),tint(c,.5),6)
        mesh_v(d,cx,top,top+110,110,10,2.2); mesh_h(d,cx,top,top+110,lambda y:55,10,2.2)
        d.shape(rrect(cx,top+110+36,26,64,8),c,6)
        stand(d,cx,top+110+68)
    elif shape=="pill":  # gelule a bandes
        d.shape(rrect(cx,top+h/2,w,h,w/2),c,6)
        for k in range(bands):
            y=top+18+k*(h-36)/(bands-1); d.ln(cx-w/2+6,y,cx+w/2-6,y,4)
        d.shape(rrect(cx,top+h/2,w*0.55,h*0.78,w*0.27),tint(c,.65),4)
        mesh_h(d,cx,top+h*0.14,top+h*0.86,lambda y:w*0.25,9,2)
        stand(d,cx,top+h)

MICS = [  # (id, nom, famille, dessinateur, params)
 ("c800g","Sony C800G","TUBE",m_bottle,dict(head="box",head_w=84,head_h=96,body_w=70,body_h=110)),
 ("c12","AKG C12","TUBE",m_bottle,dict(head="pill",head_w=58,head_h=100,body_w=46,body_h=128)),
 ("u47","Neumann U47","TUBE",m_bottle,dict(head="dome",head_w=76,head_h=96,body_w=62,body_h=126)),
 ("tu47","Telefunken U47 (vintage)","TUBE",m_bottle,dict(head="dome",head_w=72,head_h=92,body_w=60,body_h=132)),
 ("u67","Neumann U67","TUBE",m_bottle,dict(head="dome",head_w=66,head_h=84,body_w=56,body_h=138)),
 ("m49","Neumann M49","TUBE",m_bottle,dict(head="ball",head_w=90,head_h=96,body_w=50,body_h=120)),
 ("m149","Neumann M 149 Tube","TUBE",m_bottle,dict(head="dome",head_w=64,head_h=80,body_w=62,body_h=118)),
 ("ela251","Telefunken ELA M 251","TUBE",m_bottle,dict(head="pill",head_w=74,head_h=88,body_w=66,body_h=118)),
 ("bock251","Bock 251","TUBE",m_bottle,dict(head="pill",head_w=70,head_h=84,body_w=62,body_h=124)),
 ("vm1","Brauner VM1","TUBE",m_bottle,dict(head="pill",head_w=56,head_h=112,body_w=56,body_h=120)),
 ("c37a","Sony C-37A","TUBE",m_bottle,dict(head="ball",head_w=96,head_h=118,body_w=44,body_h=96)),
 ("manley","Manley Reference Cardioid","TUBE",m_bottle,dict(head="dome",head_w=84,head_h=100,body_w=84,body_h=112)),
 ("u87ai","Neumann U87 Ai","STUDIO",m_bottle,dict(head="dome",head_w=62,head_h=78,body_w=58,body_h=120)),
 ("u87i","Neumann U87 i (vintage)","STUDIO",m_bottle,dict(head="dome",head_w=60,head_h=78,body_w=56,body_h=126)),
 ("u47fet","Neumann U47 fet","STUDIO",m_bottle,dict(head="dome",head_w=74,head_h=74,body_w=70,body_h=124)),
 ("tlm103","Neumann TLM 103","STUDIO",m_bottle,dict(head="ball",head_w=68,head_h=70,body_w=58,body_h=96)),
 ("c414xl","AKG C414 XLII","STUDIO",m_box,dict(w=74,head_h=84,body_h=112,taper=10)),
 ("c414eb","AKG C414 EB (vintage)","STUDIO",m_box,dict(w=78,head_h=80,body_h=118,taper=6)),
 ("origin","Aston Origin","STUDIO",m_bottle,dict(head="spring",head_w=70,head_h=96,body_w=56,body_h=118)),
 ("spirit","Aston Spirit","STUDIO",m_bottle,dict(head="spring",head_w=74,head_h=104,body_w=60,body_h=114)),
 ("nt1","Rode NT1","STUDIO",m_bottle,dict(head="dome",head_w=54,head_h=100,body_w=54,body_h=122)),
 ("lct640","Lewitt LCT 640 TS","STUDIO",m_box,dict(w=72,head_h=96,body_h=104,taper=0)),
 ("wa87","Warm Audio WA-87","STUDIO",m_bottle,dict(head="dome",head_w=62,head_h=80,body_w=58,body_h=122)),
 ("sm7b","Shure SM7B","DYNAMIC",m_broadcast,dict(w=62,h=168,front="round")),
 ("sm58","Shure SM58","DYNAMIC",m_handheld,dict(ball=50,length=180)),
 ("re20","Electro-Voice RE20","DYNAMIC",m_broadcast,dict(w=54,h=190,front="flat",yoke=False)),
 ("md421","Sennheiser MD 421","DYNAMIC",m_handheld,dict(side=True,length=170)),
 ("stealth","Aston Stealth","DYNAMIC",m_broadcast,dict(w=56,h=182,front="flat",yoke=True)),
 ("element","Aston Element","DYNAMIC",m_bottle,dict(head="spring",head_w=66,head_h=88,body_w=66,body_h=104)),
 ("r121","Royer R-121","RIBBON",m_ribbon,dict(shape="slim",w=50,h=170,bands=5)),
 ("c4038","Coles 4038","RIBBON",m_ribbon,dict(shape="square")),
 ("rca44","RCA 44","RIBBON",m_ribbon,dict(shape="pill",w=96,h=170,bands=5)),
 ("r84","AEA R84","RIBBON",m_ribbon,dict(shape="pill",w=84,h=176,bands=4)),
]

def build(i, m):
    mid,name,fam,fn,kw=m; c=PASTELS[i%len(PASTELS)]
    d=Drawing(hash(mid)%10000+7,c); fn(d,c,**kw); return d.svg()

if __name__=="__main__":
    import os; os.makedirs("mics",exist_ok=True)
    meta=[]
    for i,m in enumerate(MICS):
        open("mics/%s.svg"%m[0],"w").write(build(i,m)); meta.append(dict(id=m[0],name=m[1],family=m[2],color=PASTELS[i%len(PASTELS)]))
    json.dump(meta,open("mics/mics.json","w"),indent=1)
    print(len(MICS),"micros")
