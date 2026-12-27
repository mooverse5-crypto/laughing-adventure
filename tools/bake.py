# usage: python bake.py old_scene.z photo.png new_scene.z   (run once, on the ORIGINAL scene)
import sys,zlib,struct,numpy as np
from PIL import Image
raw=zlib.decompress(open(sys.argv[1],'rb').read()[4:]); p=0
def rd(f):
    global p; v=struct.unpack_from('<'+f,raw,p); p+=struct.calcsize('<'+f); return v
tex=[]
for i in range(rd('i')[0]):
    w,h=rd('ii'); tex.append((w,h,raw[p:p+w*h*4])); p+=w*h*4
meshes=[]; trees=[]
for i in range(rd('i')[0]):
    t,g,n=rd('iii'); par=rd('10f'); v=np.frombuffer(raw,'<f4',n*8,p).reshape(-1,8); p+=n*32
    if g==4: g=14                          # your chimp: mirror, void and camera only
    if g==1 and np.ptp(v[:,0])>200:        # forest: strip old trees, remember where they were
        T=v.reshape(-1,3,8); par_=list(range(len(T))); seen={}
        def f(a):
            while par_[a]!=a: par_[a]=par_[par_[a]]; a=par_[a]
            return a
        for a,tri in enumerate(np.round(T[:,:,:3],3).tolist()):
            for q in map(tuple,tri): par_[f(a)]=f(seen.setdefault(q,a))
        root=np.array([f(a) for a in range(len(T))]); keep=np.ones(len(T),bool)
        for r in np.unique(root):
            ids=root==r; q=T[ids][:,:,:3].reshape(-1,3); lo,hi=q.min(0),q.max(0)
            if hi[1]>1.2 and max(hi[0]-lo[0],hi[2]-lo[2])<12 and T[ids][0,0,5]<.9:
                keep[ids]=False
                c=(lo+hi)/2
                if lo[1]<.5 and all(np.hypot(c[0]-x,c[2]-z)>3 for x,z,_ in trees):
                    trees.append((c[0],c[2],.8+.5*((len(trees)*37)%10)/10))
        v=T[keep].reshape(-1,8)
    meshes.append((t,g,par,v))
def mesh(g,tris,t=0): meshes.append((t,g,(0,)*10,np.array(tris,'<f4')))
def vert(q,c,uv=(0,0)): return [*q,*uv,*c]
def cyl(a,b,r0,r1,c,n=8):
    a,b=np.array(a,float),np.array(b,float); d=(b-a)/np.linalg.norm(b-a)
    x=np.cross(d,[0,0,1] if abs(d[2])<.9 else [1,0,0]); x/=np.linalg.norm(x); y=np.cross(d,x); out=[]
    for i in range(n):
        u,w=[x*np.cos(k*2*np.pi/n)+y*np.sin(k*2*np.pi/n) for k in (i,i+1)]
        q=[a+u*r0,a+w*r0,b+w*r1,a+u*r0,b+w*r1,b+u*r1,b,b+u*r1,b+w*r1,a,a+w*r0,a+u*r0]
        out+=[vert(s,c) for s in q]
    return out
rng=np.random.default_rng(7); G=(1+5**.5)/2
ico=np.array([(-1,G,0),(1,G,0),(-1,-G,0),(1,-G,0),(0,-1,G),(0,1,G),(0,-1,-G),(0,1,-G),(G,0,-1),(G,0,1),(-G,0,-1),(-G,0,1)])/np.hypot(1,G)
faces=[(0,11,5),(0,5,1),(0,1,7),(0,7,10),(0,10,11),(1,5,9),(5,11,4),(11,10,2),(10,7,6),(7,1,8),(3,9,4),(3,4,2),(3,2,6),(3,6,8),(3,8,9),(4,9,5),(2,4,11),(6,2,10),(8,6,7),(9,8,1)]
def blob(c,r,col):
    q=ico*r*rng.uniform(.7,1.3,(12,1))+c; return [vert(q[i],col) for fc in faces for i in fc]
bark=(.05,.018,.028); leaf=[(.10,.02,.10),(.20,.04,.14),(.05,.02,.09)]
tree=cyl((0,0,0),(0,2.6,0),.45,.3,bark)+cyl((0,2.6,0),(.15,5,.1),.3,.12,bark)
for i in range(7):
    a=i*2.4; y=2.2+i*.4; end=(np.cos(a)*(2.1-i*.15),y+1.1,np.sin(a)*(2.1-i*.15))
    tree+=cyl((0,y,0),end,.16,.05,bark,5)+blob(end,.85,leaf[i%3])+blob(np.add(end,(0,.5,0))*(.7,1,.7),.7,leaf[(i+1)%3])
tree+=blob((.15,5.4,.1),1.2,leaf[1])
mesh(8,tree)
photo=Image.open(sys.argv[2]).convert('RGBA'); bg=Image.new('RGBA',photo.size,'white'); bg.alpha_composite(photo)
tex.append((768,1024,bg.resize((768,1024),Image.LANCZOS).tobytes()))
Q=lambda x,y: vert((x,y,0),(1,1,1),(x+.5,1-y))
mesh(9,[Q(-.5,0),Q(.5,0),Q(.5,1),Q(-.5,0),Q(.5,1),Q(-.5,1)],len(tex)-1)
pink=(.33,.13,.22)
mesh(10,cyl((-1.1,-.2,0),(-1.1,3.6,0),.18,.18,pink)+cyl((1.1,-.2,0),(1.1,3.6,0),.18,.18,pink)+cyl((-1.25,3.5,0),(1.25,3.5,0),.18,.18,pink)
     +[vert(q,(.003,0,.006)) for q in [(-1,0,0),(1,0,0),(1,3.4,0),(-1,0,0),(1,3.4,0),(-1,3.4,0)]])
mesh(11,cyl((0,0,0),(0,1,0),1,1,(.9,.09,.5),12))
mesh(12,cyl((0,0,0),(0,1,0),1,1,(.2,.9,1),4))
AX,AZ,DX,DZ=-40,-35,6,17                   # hidden tree, door
far=lambda x,z: np.hypot(x-AX,z-AZ)>5 and np.hypot(x-DX,z-DZ)>5 and np.hypot(x,z-25)>5 and not(abs(x)<9 and abs(z)<11) and not(abs(x-AX)<3 and AZ<z<AZ+26)
trees=[t for t in trees if far(t[0],t[1])]
trees+=[(AX+np.cos(a)*r,AZ+np.sin(a)*r,s) for a,r,s in [(0,8,1),(.6,12,1.2),(2.5,11,1),(3.14,7,.9),(3.8,10,1.2),(4.5,8,1),(5.2,13,1.1),(5.8,7,.9)]]
from PIL import ImageDraw,ImageFont,ImageFilter
# her: your drawing cut out of the paper
d=bg.resize((1536,2048)); dr=ImageDraw.Draw(d)
for box in [(0,0,890,215),(0,0,565,300)]: dr.rectangle(box,fill='white')
ink=d.convert('L').point(lambda v:0 if v<140 else 255).filter(ImageFilter.MinFilter(15))
ImageDraw.floodfill(ink,(2,2),128); d.putalpha(ink.point(lambda v:0 if v==128 else 255))
tex.append((768,1024,d.resize((768,1024),Image.LANCZOS).tobytes()))
font='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
W,R=(235,225,230,255),(225,10,30,255)
panels=[("DON'T STARE AT HER\ntake her 5 bows, then reach the door\nJUMP SCARES + LOUD SOUNDS\nA or X: pink camera. Trigger: begin",W,46)]
panels+=[(f"BOWS {i} / 5",W,120) for i in range(5)]+[("SHE WANTS OUT TOO\nGET TO THE DOOR",R,78),("DON'T STARE",R,130),
 ("SORRY FOR LOOKING\nAT YOUR EYES\n"*2,R,62),("YOU ESCAPED\n...did you look back?",W,80)]
for text,col,size in panels:
    im=Image.new('RGBA',(1024,384)); ImageDraw.Draw(im).multiline_text((512,192),text.strip(),font=ImageFont.truetype(font,size),fill=col,anchor='mm',align='center',stroke_width=4,stroke_fill='black')
    tex.append((1024,384,im.tobytes()))
red=(1,0,.04)
mesh(13,[vert(q,red) for q in [(0,0,0),(-.45,.27,0),(-.45,-.24,0),(0,0,0),(.45,.27,0),(.45,-.24,0),(0,0,0),(-.3,-.55,0),(-.1,-.55,0),(0,0,0),(.1,-.55,0),(.3,-.55,0),(-.1,.1,.01),(.1,.1,.01),(0,-.12,.01)]])
# centre the chimp on the head and make it face forward
A=np.concatenate([v for t,g,q,v in meshes if g==14]); lo,hi=A[:,:3].min(0),A[:,:3].max(0); c=np.array([(lo[0]+hi[0])/2,hi[1],(lo[2]+hi[2])/2])
dk=A[A[:,5:8].sum(1)<.03]; flip=len(dk)>0 and dk[:,2].mean()>c[2]
for i,(t,g,q,v) in enumerate(meshes):
    if g==14:
        v=v.copy(); v[:,:3]-=c
        if flip: v[:,[0,2]]*=-1
        meshes[i]=(t,g,q,v)
print('chimp flip',flip,'size',(hi-lo).round(2),'dark verts',len(dk))
def box(sx,sy,sz,col):
    out=[]
    for ax in range(3):
        for sg in (-1,1):
            u,w=[k for k in range(3) if k!=ax]
            for a,b in [(-1,-1),(1,-1),(1,1),(-1,-1),(1,1),(-1,1)]:
                q=[0,0,0]; q[ax]=sg; q[u]=a; q[w]=b; out.append(vert((q[0]*sx,q[1]*sy,q[2]*sz),col))
    return out
blood=(.22,0,0)
cam=box(.17,.11,.08,(1,.12,.45))+cyl((0,0,.08),(0,0,.15),.07,.062,(.02,.008,.02),12)+cyl((0,0,.15),(0,0,.156),.042,.042,(.08,.18,.45),12)
for i in range(16):
    x,y=rng.uniform(-.15,.15),rng.uniform(-.09,.09); R=rng.uniform(.008,.03,8)
    if np.hypot(x,y)<.09: continue
    for k in range(7): cam+=[vert((x,y,.082),blood)]+[vert((x+np.cos(j*.9)*R[j],y+np.sin(j*.9)*R[j],.082),blood) for j in (k,k+1)]
for x in (-.13,-.06,.08,.14):
    cam+=[vert(q,blood) for q in [(x-.014,-.07,.083),(x+.014,-.07,.083),(x,-.12-rng.uniform(.02,.09),.083)]]
mesh(15,cam)
mesh(16,[vert(q,(.55,.62,.85)) for q in [(0,.18,0),(-.12,-.09,0),(.15,-.07,0)]])
out=struct.pack('<i',len(tex))+b''.join(struct.pack('<ii',w,h)+d for w,h,d in tex)+struct.pack('<i',len(meshes))
for t,g,par,v in meshes: out+=struct.pack('<iii10f',t,g,len(v),*par)+v.astype('<f4').tobytes()
out+=struct.pack('<i',len(trees))+np.array(trees,'<f4').tobytes()
open(sys.argv[3],'wb').write(struct.pack('<I',len(out))+zlib.compress(out,9))
print('trees',len(trees),'meshes',len(meshes))
