import json,re,math
from mics import *
meta=json.load(open("mics/mics.json"))
def mic(id_,x,y,s,op=1):
    inner=re.sub(r'<svg[^>]*>','',open("mics/%s.svg"%id_).read()).replace('</svg>','')
    return '<g transform="translate(%.1f,%.1f) scale(%.3f)" opacity="%.2f">%s</g>'%(x,y,s,op,inner)
W,H=1040,680
d=Drawing(42,"#000")
F1="Permanent Marker"; F2="Patrick Hand"
out=['<rect width="%d" height="%d" fill="#FFFFFF"/>'%(W,H)]
txt=lambda x,y,s,t,f=F2,a="middle",c="#111": out.append('<text x="%s" y="%s" font-family="%s" font-size="%s" text-anchor="%s" fill="%s">%s</text>'%(x,y,f,s,a,c,t))
# titre
txt(34,62,46,"CAPSULE",F1,"start"); txt(244,62,20,"by LE2NY",F2,"start","#555")
# source
txt(700,40,16,"MY MIC",F1,"start","#111")
d.shape(rrect(840,62,280,36,10),"#F4F4F4",4); txt(712,69,21,"Prodipe ST1 MK2","Patrick Hand","start"); d.shape(densify([(954,57),(963,67),(972,57)],False,3),None,3.5,False)
# onglets familles
tabs=[("TUBE","#F7B8C8"),("STUDIO","#B5DDF7"),("DYNAMIC","#CFE3B5"),("RIBBON","#CDBEF2")]
for i,(t,c) in enumerate(tabs):
    x=340+i*120
    if i==0: d.shape(rrect(x,112,100,30,12),c,3.5)
    txt(x,119,20,t,F1 if i==0 else F2)
# carrousel
ids=["vm1","c37a","c800g","c12","u47"]
out_mics=[]
out_mics.append(mic("c37a",160,170,0.62,0.45)); out_mics.append(mic("vm1",275,175,0.72,0.75))
out_mics.append(mic("c800g",420,130,1.0,1)); out_mics.append(mic("c12",652,175,0.72,0.75)); out_mics.append(mic("u47",768,170,0.62,0.45))
# fleches
d.shape(densify([(110,300),(88,320),(110,340)],False),None,6,False)
d.shape(densify([(930,300),(952,320),(930,340)],False),None,6,False)
txt(520,470,30,"Sony C800G",F1)
txt(520,494,16,"TUBE  ·  cardioid  ·  your ST1 MK2 removed first",F2,"middle","#666")
# courbe (difference)
d.shape(rrect(900,480,150,70,10),"#FFFFFF",3)
pts=[(830+k*1.4, 490-6*math.sin(k/20)-10*math.exp(-((k-80)/14)**2)+4*math.exp(-((k-30)/18)**2)) for k in range(100)]
d.shape(pts,None,3.5,False); txt(900,510,13,"tone curve",F2,"middle","#777")
d.shape(densify([(40,548),(1000,552)],False,8),None,3,False)
# rangée de réglages
knobs=[("DISTANCE","8 cm","#FFCFA8",0.35),("DRIVE","3","#F7B8C8",0.3),("LOW CUT","off","#C3E7EC",0.0),("OUTPUT","0 dB","#F9EFA0",0.5)]
def knob(x,y,lab,val,c,v):
    d.shape(ellipse(x,y,30,30),c,5); a=math.radians(-225+270*v)
    d.ln(x,y,x+22*math.cos(a),y+22*math.sin(a),5); txt(x,y+52,17,lab,F1); txt(x,y+72,16,val,F2,"middle","#555")
knob(100,600,*knobs[0])
# pattern
txt(270,585,17,"PATTERN",F1)
for i,t in enumerate(["cardio","omni","fig-8"]):
    x=218+i*52
    d.shape(rrect(x,607,46,26,8),"#CDBEF2" if i==0 else "#FFFFFF",3); txt(x,614,15,t)
# preamp
txt(490,585,17,"PREAMP",F1)
for i,t in enumerate(["clean","tube","brit","US"]):
    x=412+i*52
    d.shape(rrect(x,607,46,26,8),"#B8EBD0" if i==1 else "#FFFFFF",3); txt(x,614,15,t)
knob(665,600,*knobs[1]); knob(760,600,*knobs[2]); knob(855,600,*knobs[3])
# A/B
d.shape(ellipse(962,600,36,36),"#FFB3A7",5); txt(962,611,28,"A/B",F1)
txt(962,652,14,"B = raw mic",F2,"middle","#777"); txt(962,668,14,"same loudness",F2,"middle","#777")
svg='<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d">%s%s%s%s</svg>'%(W,H,out[0],"".join(out_mics),"".join(d.fills)+"".join(d.strokes),"".join(out[1:]))
open("mockup.svg","w").write(svg)
