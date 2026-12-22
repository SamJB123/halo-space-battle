"""Parametric one-colour wartime hull stencils. Masks share the decal atlas."""
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from math import pi,sin,cos,sqrt
class Stamp:
    def __init__(self,width,height):
        self.w=width
        self.mult=5
        self.mask=Image.new('L',(width*self.mult,height*self.mult))
        self.d=ImageDraw.Draw(self.mask)
    def coords(self,xy):
        return [(round((self.w*.5+x)*self.mult),round(y*self.mult)) for x,y in xy]
    def disc(self,x,y,w,h,col=255):
        self.d.ellipse(self.coords([(x-w,y-h),(x+w,y+h)]),col)
    def path(self,points,col=255):
        # Straight segments and cubic Beziers. Local x=0 is the middle of the paint mask.
        pts=[points[0]]
        for p in points[1:]:
            if len(p)==2:pts.append(p)
            else:
                p0=pts[-1]
                pts.extend(tuple((1-k)**3*p0[i]+3*(1-k)**2*k*p[i]+3*k*k*(1-k)*p[2+i]+k**3*p[4+i] for i in (0,1)) for k in np.linspace(0,1,33)[1:])
        self.d.polygon(self.coords(pts),col)
    def result(self,w,h):
        return self.mask.resize((w,h),Image.Resampling.LANCZOS)
    def globe(self,y,r):
        self.disc(0,y,r,r)
        for j,h in enumerate([-.76,-.59,-.39,-.17,.061,.29]):
            # Interleaved latitudes, interrupted by an inclined meridian.
            h1=h+[.095,.129,.169,.181,.158,.104][j]
            half=lambda v:sqrt(1.-v*v)*.923
            curve=lambda u,v:(u*r,y+r*(v-(.074+.14*max(0,v+.21))*u*u))
            xy=[curve(u,h) for u in np.linspace(-half(h),half(h),45)]
            xy.extend(curve(u,h1) for u in np.linspace(half(h1),-half(h1),45))
            self.path(xy,0)
        def m(x,v):return x*r,y+v*r
        x,y0=m(-.53,-.79)
        self.path([(x,y0),(*m(-.43,-.48),*m(.47,-.19),*m(.38,.392)),m(.57,.392),(*m(.65,-.25),*m(-.21,-.5),*m(-.29,-.886))])
def fleet():
    c=Stamp(400,560)
    for k in [-1,1]:
        def wing(pts,col=255):
            c.path([tuple(a*k if i%2==0 else a for i,a in enumerate(v)) for v in pts],col)
        # Three sweeping flights of primary feathers.
        wing([(17,213),(42,209,76,235,81,209),(85,181,61,209,46,210),
              (-6,95,140,10,158,4),(162,5),(162,25),(149,35,35,94,58,181),
              (64,185,63,171,64,155),(66,105,104,74,158,40),(162,41),(162,61),
              (89,105,84,123,87,172),(89,182,96,177,95,164),
              (94,120,107,108,157,74),(163,72),(163,92),(106,138,113,126,116,207),
              (118,229,96,246,62,254),(38,259,51,276,29,280),(12,288),(15,268),(29,259,37,243,24,247)])
        c.disc(144*k,139,17,17)
        c.disc(144*k,139,8.1,8.1,0)
        wing([(123,184),(122,152,141,181,169,148),(166,179,157,186,123,184)])
        wing([(123,207),(120,171,151,205,174,171),(181,201,158,210,123,207)])
        # Fanned secondaries, including the notched feather tips.
        for x,y,v,w,u in [(124,212,169,219,6),(123,219,159,237,7),(117,227,153,254,6),
                            (110,235,141,267,6),(103,240,124,271,7),(92,246,104,273,6),
                            (80,251,84,279,7),(67,256,66,284,6.7),(53,260,47,285,6.2)]:
            dx=v-x;dy=w-y;length=(dx*dx+dy*dy)**.5
            a=-dy/length*u;b=dx/length*u
            wing([(x,y),(x+dx*.39+a,y+dy*.39+b),(v-dx*.17+a,w-dy*.17+b),(v,w),
                  (v-dx*.17-a,w-dy*.17-b),(x+dx*.32-a,y+dy*.32-b)])
        wing([(9,278),(75,317,-4,325,56,389),(13,393),(-3,324,45,322,7,288)])
        wing([(163,326),(168,349,194,348,174,358),(138,328,146,359,109,373),(122,350,148,349,163,326)])
        wing([(107,378),(153,363,142,326,187,376),(216,403,162,408,157,434),(133,401,102,435,103,411),(104,401,160,384,107,378)])
        wing([(105,429),(139,426,138,408,147,426),(141,431),(108,451)])
        wing([(142,351),(139,383,166,372,168,410),(153,389,110,387,107,376)])
        wing([(11,200),(55,189,47,238,66,243),(36,227,34,229,11,236)])
    c.path([(-13,276),(22,300,-16,320,-18,357),(27,357),(7,333,14,299,0,277)])
    c.path([(-29,310),(-18,315),(-29,318)],0)
    # Bird's head, eye and hooked beak.
    c.path([(-35,207),(-34,181,-19,175,1,178),(20,178,21,202,17,223),
            (16,245,35,257,22,281),(7,311,-15,308,-25,282),(-34,264,-28,235,-18,218),
            (-13,204,-28,207,-35,207)])
    c.path([(-13,191),(-11,183,5,181,7,188),(2,193,-7,190,-13,191)],0)
    c.path([(-18,201),(-12,194,6,192,12,199),(8,206,-11,204,-18,201)],0)
    c.path([(-3,215),(8,194,8,218,10,223),(-10,225)],0)
    c.path([(-15,231),(-4,228,9,228,14,235),(5,246,5,253,2,263),(-1,244)],0)
    c.path([(-24,242),(-11,242,-4,267,-1,273),(-23,263,-26,257,-24,242)],0)
    c.globe(450,101)
    # Tapering scroll around the sphere. Punch out lettering on its true arc.
    def band(x,left):return 481+left-(x/157)**2*44
    def arc(a,b):return [(x,band(x,a)) for x in np.linspace(-154,154,95)]+[(x,band(x,b)) for x in np.linspace(166,-166,100)]
    c.path(arc(-6,52),0)
    c.path(arc(0,45))
    font=ImageFont.truetype('/System/Library/Fonts/Supplemental/Arial Black.ttf',252)
    t=Image.new('L',(1600,380))
    d=ImageDraw.Draw(t)
    for j,s in enumerate('UNSC'):d.text((j*344,0),s,font=font,fill=255)
    t=t.crop(t.getbbox()).resize((193*c.mult,29*c.mult),Image.Resampling.LANCZOS)
    for x in range(t.width):
        k=x/c.mult-96.5
        c.mask.paste(0,(x+518,round(c.mult*band(k,7.8)),x+518+1,round(c.mult*band(k,7.8))+t.height),t.crop((x,0,x+1,t.height)))
    return c.result(1000,1400)
def aircraft():
    c=Stamp(600,310)
    for k in (-1,1):
        def wing(pts,col=255):c.path([(k*x,y) for x,y in pts],col)
        wing([(94,94),(147,94),(166,44),(293,44),(283,69),(265,81),(235,164),(183,164),(166,209),(94,209)])
        wing([(92,102),(154,102),(171,60),(266,60),(229,155),(186,155),(192,139),
              (217,119),(225,93),(200,93),(160,200),(92,200)],0)
    c.globe(133,132)
    c.path([(-47,256),(-74,273),(-37,304),(37,304),(74,273),(47,256),(54,266),(28,285),(-28,285),(-54,266)])
    return c.result(1176,608)
def insignia(atlas):
    atlas.paste(fleet(),(12,4112))
    atlas.paste(aircraft(),(8,5584))
