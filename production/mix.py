"""Original stereo edit plus an independently switchable foley and battle stem.
All effects are synthesized here. Render positions refer to the original master in seconds.
"""
import numpy as np
import soundfile as sf
import subprocess as sp
from scipy.signal import butter,sosfilt,fftconvolve
from scipy.ndimage import maximum_filter1d, uniform_filter1d
from pathlib import Path
fs=48000
fps=30000/1001
offset=3480/fps
coast=(3480+5010)/fps
end=coast+(274.72-240.12)
def stamp(frame):return (3480+frame)/fps
N=6868*1920
rng=np.random.default_rng(20041020)
from audio_sources import prepare
prepare()
if not Path('build/original.wav').is_file():
    sp.run(['ffmpeg','-v','error','-y','-i','Halo Space Battle.mp4','-ar','48000','-c:a','pcm_s24le','build/original.wav'],check=True)
music,_=sf.read('build/original.wav',dtype='float32')
music=music[:N].copy()
fx=np.zeros((N,2),np.float32)
vol=np.ones(N,dtype='f')
def clock(d):return np.arange(round(d*fs))/fs
def ease(x):return (lambda y:y*y*(3-2*y))(np.clip(x,0,1))
def norm(x):return x/(np.std(x)+1.e-8)
def noise(t,l,h):
    return norm(sosfilt(butter(3,[l,h],fs=fs,btype='bandpass',output='sos'),rng.normal(size=len(t))))
def sine(t,hz):return np.sin(np.cumsum(np.broadcast_to(hz,t.shape))*(2*np.pi/fs))
def wave(t,hz):return np.sin(2*np.pi*hz*t)
def lay(start,x,gain=1,pan=0):
    i=round(fs*start)
    if i>=N:return
    if i<0:x=x[-i:];pan=pan[-i:] if np.ndim(pan) else pan;i=0
    n=min(len(x),N-i);a=np.asarray(pan)[:n] if np.ndim(pan) else pan
    for c in range(2):
        fx[i:i+n,c]+=x[:n]*gain*np.sqrt(np.clip(.5+(.5 if c else -.5)*a,0,1))
def duck(center,depth,lead,tail):
    a=max(0,round((center-lead)*fs));b=min(N,round((center+tail)*fs))
    u=np.arange(a,b)/fs-center
    vol[a:b]*=1-depth*np.where(u<0,ease((u+lead)/lead),1-ease(u/tail))
def hit(start,gain=1,pan=0,pitch=1,weight=1):
    t=clock(3.8/pitch);x=t*pitch
    pop=(.066*noise(t,850,5100)+.16*noise(t,256,1600))*np.exp(-x*28)
    near=sine(t,pitch*(31+102*np.exp(-x*11)+26*np.exp(-x*47)))*np.exp(-x*3)*.39
    sub=.145*sine(t,pitch*(30+11*np.exp(-x*3)))*np.exp(-x*1.61)
    roll=.092*noise(t,29,74)*np.exp(-x*1.45)+.067*noise(t,71,215)*np.exp(-x*2.7)
    grit=.061*noise(t,112,1100)*np.exp(-x*5.3)*(1+.22*noise(t,15,62))
    lay(start,(near*weight+sub*weight+roll+pop+grit)*ease(x/.002)*ease((3.8-x)/.45),gain,pan)
    for sign in (-1,1):
        tail=.035*noise(t,100,550)*np.exp(-x*2)+.027*noise(t,41,110)*np.exp(-x*1.35)
        lay(start+.047+.021*sign,tail*ease(x/.03)*ease((3.8-x)/.23),gain,sign*.83)
def whizz(at,gain=.5,pan=1,rate=1,pitch=1):
    t=clock(1.7/rate);x=(t*rate-.68)
    hz=100+460/(1+np.exp(15*x))
    sig=noise(t,115,1060)*.034+noise(t,565,2500)*.015+noise(t,31,122)*.075
    sig+=.049*sine(t,hz*pitch)+.021*sine(t,hz*pitch*2.13)
    lay(at-.68/rate,sig*np.exp(-np.abs(x)*6.3)*ease(t/.08),gain,np.tanh(x*7.7)*pan)
def plasma(at,gain=.64,pan=1):
    t=clock(1.84);x=t-.87
    f=175+127/(1+np.exp(x*9))+.9*noise(t,21,82)
    sig=sine(t,f)*.047+sine(t,f*.49)*.07+sine(t,f*1.32)*.027
    sig+=sine(t,f*3+50*np.sin(t*72))*.016+noise(t,710,2320)*.011
    lay(at-.87,sig*np.exp(-4.35*abs(x))*(1+.13*wave(t,34)),gain,np.tanh(x*6)*pan)
def steel(at,gain,pan=0,pitch=1):
    t=clock(1.8);x=t*pitch
    ring=sum(wave(t,f*pitch)*np.exp(-x*dec)*vol for f,dec,vol in [(143,8,.047),(231,9,.061),(389,7,.047),(947,9,.021),(1210,5,.016),(1982,3,.009)])
    attack=noise(t,960,3882)*.056*np.exp(-x*86)+noise(t,251,681)*.074*np.exp(-x*24)
    lay(at,(ring+attack)*ease(x/.0009)*ease((1.8-t)/.2),gain,pan)
def fly(at,gain,pan=1,d=2.8):
    t=clock(d*2);x=t/d-1
    f=48+51/(1+np.exp(14*x))
    ship=sine(t,f)*.09+noise(t,37,87)*.074+noise(t,152,388)*.03+noise(t,1160,3800)*.007
    ship+=.02*sine(t,f*4)+.013*sine(t,f*6.03)
    lay(at-d,ship*np.exp(-abs(x)*4.3)*ease((1-abs(x))/.25),gain,np.tanh(x*3)*pan)
def charge(at,d,gain):
    t=clock(d);x=t/d
    sine1=sine(t,42+281*x**3.22)
    sub=sine(t,34+24*x**1.82)
    osc=.06*sine1+.022*sine(t,83+567*x**3.22)+.077*sub
    shiver=noise(t,283,1199)*.021+noise(t,49,116)*.033
    lay(at-d-.072,(osc+shiver)*ease(x/.43)*ease((1-x)/.14)*(1+.2*sine(t,6+22*x**2)),gain,0)
    for i in range(16):
        u=i/16;steel(at-d*(1-u)**1.44-.25,.26+u*.09,-.6+1.1*u,.64+u*.97)
def cannon(at,gain,pan=0):
    duck(at-.04,.55,.43,.91)
    t=clock(1.8)
    body=.16*noise(t,123,832)*np.exp(-t*12)+.091*noise(t,37,154)*np.exp(-t*6)
    snap=.11*noise(t,1950,6110)*np.exp(-t*41)
    crack=.15*sine(t,115+1040*np.exp(-t*56))*np.exp(-t*24)
    lay(at-.014,(snap+crack+body)*ease(t/.001),gain,pan)
    hit(at+.014,gain*1.38,pan,.93,1.24)
    steel(at+.007,gain*1.22,pan,.54)
    steel(at+.128,gain*.58,-pan,.41)
    whizz(at+.097,gain*.77,1,2.1,1.85)
    for i in range(7):
        steel(at+.34+i*.036,gain*rng.uniform(.11,.28),rng.uniform(-.91,.91),rng.uniform(.62,1.64))
def fusillade(at,num,gain,pan=0,spacing=.096):
    for i in range(num):
        t=clock(.42)
        sig=noise(t,324,1463)*.043+noise(t,117,490)*.077+.14*sine(t,106+357*np.exp(-t*39))
        lay(at+i*spacing,sig*np.exp(-t*17)*ease(t/.001),gain,pan)
def shearing(at, gain, pan, pitch=1):
    # The ping of the core and then the slower shudder as the ship comes apart.
    t=clock(2.38)
    r=noise(t,369,2350)
    jagged=1+.46*wave(t,14)+.28*noise(t,29,90)
    cut=.082*sine(t,pitch*(242+1090*np.exp(-t*8)+12*wave(t,126)))*np.exp(-t*3.34)
    cut+=.081*r*np.exp(-t*4.6)*jagged
    cut+=.061*noise(t,84,351)*np.exp(-t*1.72)*jagged
    cut+=.033*noise(t,3178,6894)*np.exp(-t*8.7)
    lay(at,cut*ease(t/.003)*ease((2.38-t)/.17),gain,pan*np.tanh(t*8-.54))
def engine(at,gain,pan,rate=1):
    t=clock(2.5/rate);u=t*rate-1
    fall=1/(1+np.exp(u*18))
    rotor=sine(t,rate*(143+121*fall))
    air=noise(t,174,710)*.053+noise(t,720,2400)*.041+noise(t,2700,6300)*.012
    complex=rotor*.061+sine(t,rate*(1220+382*fall))*.009+air
    lay(at-1/rate,complex*np.exp(-4.16*abs(u))*ease(t/.07),gain,pan*np.tanh(u*6.6))
def first_mac():
    fly(90.32,.78,1,2.93)
    steel(93.695,.86,-.4,.75)
    fly(94.69,.38,-1,1.93)
    charge(98.975,4.94,1.08)
    t=clock(2.95)
    surge=.043*sine(t,102+190*t/2.95)+.024*noise(t,713,5406)
    lay(93.67,surge*ease(t/.61)*ease((2.95-t)/.7),.8,-.75+.54*t)
    hit(97.543,.65,.36,1.21,.82)
    steel(97.557,.66,.37,.84)
    whizz(97.64,.61,.91,2.1,1.53)
    cannon(98.975,1.24,-.26)
    shearing(98.974,1.36,.86,1.1)
    steel(99.038,1.4,.37,.94)
    hit(98.333,.79,.69,1.09,.97)
    steel(98.343,.83,.67,.79)
    whizz(98.453,.67,1,1.92,1.33)
    # Airless, subjective burst of magnetic noise around the tracking lens.
    whizz(99.139,.88,-.71,1.79,.92)
    t=clock(.53)
    v=.079*noise(t,184,1732)+.026*noise(t,3051,9389)+.063*noise(t,28,106)
    lay(98.989,v*ease(t/.12)*ease((.53-t)/.325),.79,.41-.98*ease(t/.47))
    whizz(100.48,1.03,1,.81,.82)
    # One evolving tone follows the projectile throughout the speed ramp.
    t=clock(7.69)
    around=ease((t-.43)/1.1)
    hurry=ease((t-6.21)/.94)
    signal=sine(t,103-39*around+68*hurry+.8*wave(t,5))*.041
    signal+=sine(t,330-169*around+260*hurry)*.016
    signal+=noise(t,131,790)*.022+noise(t,46,93)*.032+noise(t,3891,6394)*.004
    lay(99.56,signal*ease(t/.47)*ease((7.69-t)/.22),1,.38-.86*around)
    for when,side in [(101.42,-.7),(102.41,.7),(103.12,-.69)]:
        hit(when,.54,side,1.46,.84)
        steel(when+.012,.42,side,.91)
        fly(when+.173,.63,side,.96)
    duck(102.11,.19,1.28,1.41)
    plasma(103.24,1.03,.75)
    hit(103.36,.42,.76,1.56)
    fusillade(104.33,5,.48,.43)
    plasma(105.09,.71,-1)
    whizz(105.49,.87,-1,1.14,1.34)
    fly(105.74,1.11,1,.96)
    engine(105.64,1.26,-1,.94)
    engine(106.32,.67,.83,1.63)
    duck(105.58,.24,1.44,1.34)
    fusillade(105.47,3,.46,-.4)
    whizz(106.29,.66,-1,1.3,1.74)
    plasma(106.51,.62,1)
    # The string pickup and first attack of the chord are kept clear.
    duck(107.43,.21,.23,.16)
    hit(107.615,1.27,-.14,.86,1.06)
    steel(107.673,1.12,.33,.68)
    shearing(107.697,1.34,1,.94)
    shearing(108.455,.61,-1,.52)
    whizz(107.78,1.29,1,1.26,1.49)
    hit(108.406,.68,.04,1.32)
    hit(109.566,.41,.54,.92)
    whizz(110.58,.46,-1,1.64,2.32)
    for j in range(11):
        steel(110.81+rng.uniform(0,2.5),.34,rng.uniform(-.89,.89),rng.uniform(.33,1.73))
    hit(110.65,.57,-.23,1.21)
    for i in range(3):fly(115.02+i*.147,.61,.85,.97)
    hit(115.29,.89,.22,.85)
    hit(115.8,.46,-.17,1.2)
def coil(at,duration,gain,pan=0,turns=4):
    t=clock(duration);x=t/duration
    ramp=np.clip(x*1.08,0,1)**2
    sweep=.5+.5*np.cos(2*np.pi*turns*(x*.3+x**2*.7))
    tone=.042*sine(t,109+101*ramp+3.3*sweep)+.019*sine(t,311+86*ramp+8*sweep)
    signal=(tone+.018*noise(t,168,824))*(.16+.9*sweep**3)+.021*wave(t,46)
    lay(at,signal*ease(x/.108)*ease((1-x)/.056),gain,pan)
def welding(at,duration,gain,pan):
    t=clock(duration)
    ring=noise(t,750,3900)*.041+noise(t,4239,8114)*.021
    hum=.041*sine(t,119+1.76*noise(t,1.6,54))
    breaking=np.clip(.68+noise(t,6,63)*.42,0,1.55)
    lay(at,(hum+ring)*breaking*ease(t/.044)*ease((duration-t)/.26),gain,pan)
def shock(at,gain,pan=0):
    t=clock(3.8)
    pitch=24+56*np.exp(-3.7*t)
    wavefront=.19*sine(t,pitch)*np.exp(-t*1.34)
    shock=.061*noise(t,28,289)*np.exp(-t*.98)+.04*noise(t,280,1400)*np.exp(-t*1.97)
    tear=.076*sine(t,357+1109*np.exp(-t*12))*np.exp(-t*9)+.088*noise(t,1270,6140)*np.exp(-t*27)
    lay(at,(wavefront+shock+tear)*ease(t/.002)*ease((3.8-t)/.39),gain,pan)
    hit(at+.013,gain*.69,pan,.87)
    hit(at+.192,gain*.41,-pan,.75)
    shearing(at+.148,gain*.81,pan or 1,.69)
    for i in range(7):
        steel(at+rng.uniform(.23,1.7),gain*rng.uniform(.1,.33),rng.uniform(-.9,.9),rng.uniform(.54,1.42))
def boarding():
    engine(118.88,.74,.89,.71)
    plasma(118.62,.83,-.78)
    whizz(119.14,.71,-1,1.57,1.89)
    for i in range(3):fusillade(119.06+i*1.287,10,.31,-.58,.061)
    plasma(121.88,.36,.56)
    hit(122.34,.78,.42,1.79)
    steel(122.424,.61,.47,1.54)
    engine(122.95,.59,-.78,.91)
    fly(123.54,.83,1,2.03)
    fly(50.3,.51,1,2.03)
    coil(51.13,3.69,.42,.34,1.15)
    # The clamps walk open in opposed pairs. The drive only catches in free space.
    coil(54.38,.844,.86,-.17,1.91)
    for j in range(3):
        steel(54.94+.098*j,.54,(-1)**j*.41,.71+.12*j)
    hit(55.174,.32,-.23,1.12)
    # One second of coasting. An ignition transient under the violet core, then exhaust.
    t=clock(1.29)
    fire=.096*noise(t,71,338)+.049*noise(t,500,2501)+.082*sine(t,96+234*np.exp(-8*t))
    lay(56.103,fire*ease(t/.106)*np.exp(-2.45*t)*ease((1.29-t)/.3),1.05,.49-1.26*ease(t/1.24))
    hit(56.177,.56,.31,1.37,.92)
    plasma(56.238,.93,-.84)
    whizz(56.786,.91,-1,.96,1.16)
    for j in range(4):
        plasma(57.81+.49*j,.38,(-1)**j*.84)
    fly(58.01,.46,-.75,2.16)
    coil(59.92,3.84,.74,.2,1.4)
    for i in range(3):engine(61.73+i*.114,.58,.94,1.37)
    whizz(63.98,.54,-1,1.03,1.17)
    fusillade(65.66,11,.36,-.67,.077)
    hit(66.847,.79,-.11,1.23)
    # Time of each burst at the trunnions, including pauses to let the guns settle.
    for j in range(36):
        at=134.66+.34+j*.102+.349*(j//9)-70.56
        if at<65.47:continue
        loud=.71 if at>67.27 else .19
        fusillade(at,1,loud,.43 if j%2 else .18,.102)
        steel(at+.041,loud*.31,-.13,1.03+.18*(j%2))
    for at in (140.47,141.277,142.627,143.814,145.08,145.961,147.246,148.24):
        fusillade(at-70.56,6,.24 if at<143 else .15,.76,.103)
    steel(70.14,.27,-.64,1.28)
    plasma(70.93,.72,-.71)
    steel(71.424,1.01,-.21,.63)
    hit(71.45,.88,-.11,1.11)
    steel(71.613,.73,-.35,.98)
    welding(71.48,3.16,.79,-.43)
    steel(73.91,.34,-.3,.63)
    steel(75.14,.47,-.37,.76)
    steel(75.35,.76,-.31,.62)
    welding(75.4,.47,.54,-.39)
    plasma(75.89,.37,.53)
    fly(77.52,.47,.71,1.56)
    coil(78.32,4.23,1.06,.07,8.5)
    steel(80.991,.29,.07,1.77)
    duck(82.51,.32,.61,.48)
    steel(82.349,.39,.06,.72)
    t=clock(.33)
    surge=noise(t,731,6640)*.037+sine(t,140+1140*(t/.33)**3)*.047
    lay(82.339,surge*ease(t/.223)*ease((.33-t)/.031),.96,-.09)
    shock(82.648,1.26,-.32)
    whizz(83.61,.64,-1,.81,.83)
    hit(84.57,.47,-.57,1.12)
    engine(85.53,.46,1,1.46)
    engine(85.81,.39,1,1.57)
    # The drives recede. Leave the strings alone in the gap before Athens.
    duck(86.76,.19,.61,.22)
    shock(86.963,1.29,-.24)
    steel(87.496,.49,-.46,.59)
    hit(88.416,.49,.16,.94)
    steel(89.14,.36,.47,.41)
    steel(90.91,.26,-.32,.47)
    t=clock(4.68)
    lay(89.4,(.03*noise(t,82,291)+.026*wave(t,48))*ease(t/.19)*np.exp(-t*.85),.52,0)

def lance(at, strength, side, ratio=1):
    # An electrical buzz at the emitter, a pulse pitched down in flight.
    t=clock(1.64)
    x=ratio*t
    carrier=414+654*np.exp(-x*11)+31*wave(t,28)+19*noise(t,45,291)
    arc=.079*sine(t,.238*carrier)+.042*sine(t,carrier)+.014*sine(t,2.04*carrier)
    arc+=.023*noise(t,1900,6100)+.066*noise(t,275,1580)
    arc*=.81+.19*wave(t,46)
    lay(at,arc*ease(x/.008)*np.exp(-x*5.4),strength,side)
    body=.059*noise(t,51,178)+.147*sine(t,ratio*(47+86*np.exp(-t*9)))
    lay(at,body*ease(x/.016)*np.exp(-x*4.6),strength,side)
def cold_launch(at,n,step,loud,direction=1):
    # Cap, ram, motor ignition. A short ignition beat follows each moving lid.
    for i in range(n):
        amp=loud*(.52+.48*np.exp(-i*.34))
        at_i=at+step*i
        side=direction*(.25 if i%2 else -.29)
        if i<n/2:steel(at_i-.198,amp*.47,side,rng.uniform(.81,1.19))
        t=clock(.57)
        crack=noise(t,173,982)*.077+sine(t,118+194*np.exp(-t*37))*.102
        lay(at_i-.114,crack*np.exp(-t*17)*ease(t/.002),amp,side)
        jet=.039*noise(t,771,3612)+.067*noise(t,241,799)+.072*noise(t,61,166)
        jet+=.061*sine(t,110+408*ease(t/.178))
        lay(at_i+.022,jet*ease(t/.019)*np.exp(-t*6.31)*ease((.57-t)/.13),amp,side+direction*.64*ease(t/.43))
def field(at,strength,side):
    t=clock(1.46)
    # Thin glass resonance over the underlying low-frequency impact.
    f=372+421*np.exp(-t*8)
    ring=.043*sine(t,f)+.025*sine(t,f*1.662)+.013*sine(t,f*2.634)
    ring+=.029*noise(t,760,3112)+.066*sine(t,f*.1943)
    lay(at,ring*np.exp(-t*5)*ease(t/.003)*ease((1.46-t)/.21),strength,side)
def counterattack():
    # The same flight crosses the magazine and catches the pair. The
    # three pulls of the trigger, including their final hit, are phase
    # locked to the port/starboard cannon keys in Pursuit::fighters.
    engine(117.68,.68,.71,1.26)
    whizz(118.654,.49,-.9,1.52,1.57)
    whizz(119.008,.62,-.86,1.79,1.33)
    for k in range(3):
        at=119.06+1.287*k
        fusillade(at,10,.69-k*.08,-.06-.109*k,.061)
        if k<2:field(at+.33,.28,.19)
    hit(122.346,.47,.08,1.76,.67)
    whizz(122.728,.41,-.81,1.62,.86)
    engine(123.195,.43,-.914,1.41)
    # The carrier and missile exhaust pass the left channel in succession.
    for n in range(3):whizz(142.627+.391*n,.31+.032*n,.87,1.37,1.5+n*.17)
    fly(126.91,.53,-.36,2.0)
    coil(126.88,2.28,.8,.31,3.7)
    for i in range(3):
        lance(129.04+.201*i,.94-.081*i,.48-i*.32,1+.085*i)
        plasma(130.93+.22*i,.79,-.95)
    engine(131.58,.86,1,.87)
    fly(133.42,.51,-.73,2.1)
    for i in range(3):
        at=135.474+.119*i
        whizz(at-.063,.68,-1,2.44,1.72)
        shearing(at,.73,.72+i*.06,.87+i*.21)
        hit(at,.81 if i==0 else .48,.28-i*.19,1.05+.08*i)
    duck(135.52,.2,.27,.94)
    hit(136.26,.53,-.47,1.04)
    steel(136.74,.67,-.42,.43)
    steel(137.78,.49,.49,.62)
    cold_launch(138.906,24,.112,.89)
    cold_launch(139.92,8,.112,.36,-1)
    fly(141.07,.45,.72,1.43)
    whizz(141.54,.41,.81,1.49,.91)
    t=clock(3.4)
    hum=sine(t,54+41*(t/3.4)**2)*.073+.026*sine(t,191+87*(t/3.4)**3.9)
    hum+=.047*noise(t,47,213)*(.25+.73*wave(t,9)**2)
    lay(142.121,hum*ease(t/1.41)*ease((3.4-t)/.128),1.05,.17)
    for i in range(9):
        field(144.39+i*.143,.44+.11*(i%3),-.81+i*.093)
        if i%2:hit(144.392+i*.143,.31,-.41+i*.068,2.23,.72)
    lance(145.47,1.12,.25,.57)
    plasma(145.748,.81,-.58)
    whizz(146.433,.88,-.88,.94,.41)
    duck(147.12,.33,.57,1.44)
    shock(147.26,1.06,-.12)
    hit(147.986,.41,.24,1.44)
    steel(148.56,.53,-.32,.46)
    fly(149.973,.53,-1,.73)
    steel(149.969,.34,-.72,.35)
    # The ship's own two MACs hit the downbeat following the snare.
    fly(158.31,.61,.93,1.96)
    coil(159.509,1.854,.54,.11,2.78)
    for i in range(2):
        at=161.379+.2735*i
        hit(at,.82,-.14+i*.21,1.1,1.02)
        steel(at+.02,.67,.079,.64)
        whizz(at+.11,.59,1,1.96,1.48)
    cold_launch(163.503,32,.068303,.76)
    for i in range(4):whizz(164.512+.317*i,.44,.94,1.61,1.17-.12*i)
    fly(165.364,.59,1,1.77)
    t=clock(3.82)
    lay(166.3,(.031*noise(t,40,165)+.029*wave(t,41))*ease(t/.71)*ease((3.82-t)/.53),.91,-.45+.19*t)
    cold_launch(169.80,10,.065,1.03)
    engine(170.263,.68,.84,1.43)
    t=clock(2.79)
    fuel=.054*noise(t,115,520)+.031*noise(t,646,3800)+.023*wave(t,154)
    lay(169.89,fuel*ease(t/.084)*ease((2.79-t)/1.23),.82,.12-.66*ease(t/2.29))
    whizz(172.01,.57,1,1.41,1.72)
    # The engine heard from behind the lead missile becomes the low
    # roar of the whole engagement. A thin layer of ionised gas tears
    # across the field where the rails and the Archers catch up to it.
    t=clock(8.1)
    for i,side in enumerate([-.75,.79]):
        fold=ease(t/3.81)*ease((8.1-t)/1.72)
        rumble=noise(t,28,88)*.068+noise(t,103,427)*.022+noise(t,520,1044)*.009
        u=ease((t-1.93)/6.91)
        f=51.7+17.41*u+.67*wave(t,1.41+i*.17)
        hum=.025*sine(t,f)+.019*sine(t,f*1.487+3.4*wave(t,.42))+noise(t,1810,2857)*.004
        lay(169.69,(rumble+hum)*fold*(1+.19*noise(t,1.6,3.9)),1.04,side)
    for i,at in enumerate([172.442,172.64,172.92,173.045,173.405,173.871,174.312,174.631,174.76,175.075,175.382,175.622,176.104]):
        pan=rng.uniform(-.76,.76)
        strength=rng.uniform(.36,.87)
        t=clock(1.61)
        pitch=rng.uniform(.68,1.54)
        burst=.071*noise(t,135,831)+.074*noise(t,33,152)+.038*noise(t,1162,3431)
        burst*=np.exp(-t*8.78*pitch)*(1+.72*noise(t,3,23))
        shiver=sine(t,pitch*(281+43*wave(t,2.73)))+sine(t,pitch*(862-192*ease(t/.33)))
        burst+=.018*shiver*np.exp(-t*6.13*pitch)
        lay(at,burst*ease(t/.007)*ease((1.61-t)/.22),strength,pan)
        if i in (0,4,5,9,12):hit(at+.027,.4*strength,pan,pitch,.38)
    t=clock(3.29)
    hull=.046*sine(t,90+283*(t/3.29)**3)+noise(t,211,1693)*.037+noise(t,78,156)*.053
    lay(173.112,hull*ease(t/3.14)*ease((3.29-t)/.11),.94,.17-.37*ease(t/3.18))
    # As the field parts, the crack passes into a low-frequency report.
    field(176.313,1.13,-.12)
    shearing(176.404,.76,.71,1.47)
    hit(176.437,.71,-.04,.98)
    t=clock(.72)
    lay(176.015,.052*noise(t,2098,6700)*ease(t/.26)*ease((.72-t)/.294),.78,.99-2*ease(t/.72))

def conform():
    # Music stays on the exact samples of the montage. Dialogue takes the place
    # of its old opening and the repeated, low-fidelity Harper radio call.
    n=round((end+.10)*fs)
    bed=np.zeros((n,2),dtype='f')
    sounds=np.zeros_like(bed)
    def put(out,a,start,at,d,level=1,fadein=.025,fadeout=.025):
        i=round(start*fs);j=round(at*fs);L=min(round(d*fs),len(a)-i,n-j)
        x=a[i:i+L]*level
        for edge,l in [(x,fadein),(x[::-1],fadeout)]:
            if l:
                m=min(L,round(l*fs))
                edge[:m]*=ease(np.arange(m)/m)[:,None]
        out[j:j+L]+=x
    def dialogue(reel,start,when,d,gain,fin,fout):
        x,s=sf.read(f'build/{reel}-stereo.wav',dtype='float32')
        m,_=sf.read(f'build/{reel}-dialogue.wav',dtype='float32')
        assert s==fs
        L=min(len(m),len(x))
        x=x[:L]+.337*m[:L,None]
        # Gentle ride under the existing crescendo.
        if reel=='02':
            u=np.arange(L)/fs
            x*=np.array(1-.52*ease((u-206.2)/3.3),dtype='f')[:,None]
        put(bed,x,start,when,d,gain,fin,fout)
    dialogue('02',4913*1001/30000,0,58.28,2.12,.33,.38)
    # Keep the entire first cue sample-contiguous at its original speed.
    # Its last orchestral accent tears the carrier's shield off.
    # Keep the small-scale airlock sounds and voices in the ensuing quiet.
    full=music*vol[:,None]*.77
    put(bed,full,49.28,57.68,178.636-49.28,1,.06,.41)
    put(sounds,fx,49.28,57.68,131.12,1,.22,.53)
    # The second reel begins on Cortana's intake of breath. Its entire
    # dialogue, ambience and score have a common source position from
    # here until the engines die away over the coast. No time warp.
    x,rate=sf.read('build/03-stereo.wav',dtype='float32')
    centre,_=sf.read('build/03-dialogue.wav',dtype='float32')
    assert rate==fs and round(offset*fs)==5573568
    L=min(len(x),len(centre))
    r=np.arange(L,dtype='f')/fs
    voice=ease((r-71.35)/.23)*ease((77.83-r)/.78)
    bridge=ease((r-156.71)/.83)*ease((164.72-r)/.57)
    level=np.interp(r,[71.08,76.85,78.25,82.32,89.8,99.4,101.11,116.8,121.74,126.5,
        134,144,147,155,156.42,158,164.02,165.52,168.88],
        [1.62,1.62,.995,1.17,1.27,1.22,.931,.92,.92,1.19,1.43,1.22,.947,.927,.963,1.28,1.22,.977,.739]).astype('f')
    # Preserve time and stereo placement when lifting the centre.
    x=x[:L]*level[:,None]+centre[:L,None]*(voice*.533+bridge*.371)[:,None]
    put(bed,x,71.43,71.43+offset,170.42-71.43,1,.144,3.09)
    # Enter the original piano coda in the resonance after its last
    # orchestral chord. The first independent key strike is in the clear.
    put(bed,full,240.19,coast+.07,274.72-240.19,1,.961,.67)
    return bed,sounds
def extended():
    # Absolute film clock. Keep additions separate from the archived guide.
    fly(159.602,.71,-.79,.91)
    for i in range(6):
        steel(159.38+i*.058,.33-i*.03,-.67+i*.047,.61-i*.06)
    for j,at in enumerate([160.64,161.98,162.54]):
        field(at,.56+.11*j,-.43+j*.18)
        hit(at+.01,.29+.06*j,-.48+.141*j,2.29-.36*j)
        for i in range(7):
            steel(at+.021+i*.031,.24-.019*i,rng.uniform(-.63,.43),rng.uniform(.51,1.61))
    fly(162.886,.86,-.57,2.57)
    t=clock(6.42)
    f=38+53/(1+np.exp((t-3.751)*3.7))
    swash=sine(t,f)*.057+sine(t,f*3.008)*.011+noise(t,67,384)*.041
    swash+=sine(t,411+91*np.sin(t*.81))*.0094+noise(t,960,3342)*.012
    lay(159.43,swash*ease(t/3.84)*ease((6.42-t)/3.41),1.11,.56*np.tanh(t-3.77))
    whizz(163.49,.52,.92,.83,.59)
    plasma(163.86,.56,.71)
    # Bridge the release of the chord with the engines already in shot.
    t=clock(4.68)
    for side in (-.82,.82):
        lay(184.193,noise(t,33,166)*ease(t/1.42)*ease((4.68-t)/1.61),.038,side)
    # The guncrews keep firing through the collapse. Hand off to the pilot's
    # cannons, then let the pulses recede on the way in under the station.
    for i in range(3):
        for j in range(4):
            p=185.200+i*.614+j*.147
            pan=.19-.23*i+.036*j
            t=clock(.87)
            f=102+176*np.exp(-t*11)
            note=sine(t,f)*.086+sine(t,2.68*f)*.042+noise(t,131,850)*.029
            lay(p,note*np.exp(-5.2*t)*ease(t/.017)*ease((.87-t)/.18),.53+.092*i,pan)
    plasma(186.250,.43,-.74)
    plasma(186.922,.41,-.83)
    plasma(187.424,.18,.87)
    fly(187.393,.139,.68,1.23)

def flank():
    # Positions are on the master clock. Give distant secondary hits a
    # distinct bearing. Leave a wide dynamic gap below the featured kills.
    for at,pan,strength,pitch in [
        (129.967,.24,.13,1.54),(132.354,-.44,.35,1.21),
        (134.276,-.66,.19,1.01),(142.920,.71,.085,.87),
        (143.533,.29,.15,1.48),(146.767,-.18,.13,1.61),
        (149.632,.51,.16,.89),(154.903,-.31,.147,1.43),
        (162.785,-.71,.187,1.23)]:
        hit(at,strength,pan,pitch,.73)
        steel(at+.032,strength*.67,pan,pitch*.49)
    for at,side,weight in [(134.227,-.66,.289),(142.874,.71,.114),(149.57,.51,.18)]:
        field(at,weight,side)
    # Rattle and a delayed secondary as the aft section of the frigate comes free.
    shearing(132.517,.12,-.45,.83)
    hit(132.779,.151,-.64,1.361,.56)
    # The pressure wave dies out as Regret's engines clear the edge of the shot.
    for at,pan,amp in [(159.04,.41,.21),(162.44,-.86,.19),(164.11,.763,.21),
                       (170.873,-.894,.22),(174.38,.527,.18),(177.86,-.67,.21)]:
        whizz(at,amp,pan,1.713,.83)

def outside():
    # A few asymmetric passes from this side of the battle. The detailed
    # mechanical operation and the quiet of the core stay on reel time.
    engine(stamp(2676),.128,-.57,1.21)
    fly(stamp(2721),.17,-.71,1.37)
    whizz(stamp(2796),.164,.771,1.07,.76)
    plasma(stamp(2853),.137,.58)
    field(stamp(2895),.069,-.384)
    for j in range(4):
        steel(stamp(2917+j*3),.052,.45,.86+.06*j)
    # Plating and compartments failing along the actual path of the beam.
    for frame,pan in ((3053,-.34),(3064,.23),(3083,.09),(3156,.25),(3212,.51)):
        steel(stamp(frame),.094,pan,1.09)
    t=clock(4.59)
    off=ease((4.54-t)/.611)
    pitch=62.13+5.28*off-4.91*ease((t-3.25)/.433)
    thrust=noise(t,48,139)*.037+sine(t,pitch)*.032
    env=off*ease(t/.87)*(.73+.27*np.sin(t*12.42))
    lay(stamp(3302),env*thrust,.861,-.41+.361*ease(t/4.54))
    for j in range(2):
        engine(stamp(3440+j*4),.171,-.439+.92*j,1.16)
    for f in (3467,3471,3473,3477):
        steel(stamp(f),.072,.291,.937)
    # Very low weight through the landing. The exact attack on reel
    # three is already audible from the bridge.
    hit(stamp(4703),.127,.027,1.17,.612)

def write():
    global fx,N
    # Low, diffuse reflections derived from the combined effects. Same timing on both channels.
    t=clock(1.58)
    for c in range(2):
        ir=noise(t,149,4360)*np.exp(-t*4.6)*ease((t-.027)/.041)*ease((1.58-t)/.2)
        ir=ir/np.linalg.norm(ir)*.135
        fx[:,c]+=fftconvolve(fx[:,c],ir.astype('f'))[:N]
    bed,sounds=conform()
    fx=np.zeros_like(sounds)
    N=len(fx)
    extended()
    for c in range(2):
        ir=noise(t,136,4231)*np.exp(-t*4.8)*ease((t-.025)/.046)*ease((1.58-t)/.2)
        ir=ir/np.linalg.norm(ir)*.12
        fx[:,c]+=fftconvolve(fx[:,c],ir.astype('f'))[:N]
    flank()
    outside()
    sounds+=fx
    mix=sounds+bed
    # Stereo-linked look-ahead limiter, retaining a little over one dB for AAC overshoot.
    pk=maximum_filter1d(np.abs(mix).max(axis=1),size=3840)
    amp=uniform_filter1d(.864/np.maximum(pk,.864),size=3200)
    mix*=amp[:,None]
    print('peak',abs(mix).max(),'effect peak',abs(fx).max(),'max cut',round(20*np.log10(amp.min()),2))
    # Keep filter padding in the working buffers. The deliverable ends at
    # the nearest audio sample on the last native exposure boundary.
    native_end=round(round(end*fps)*fs/fps)
    sf.write('build/mix.wav',mix[:native_end],fs,subtype='PCM_24')
    sf.write('build/score-dialogue.wav',bed[:native_end],fs,subtype='FLOAT')
    sf.write('build/foley.wav',sounds[:native_end],fs,subtype='FLOAT')
if __name__=='__main__':
    first_mac()
    # Keep the room impulse of the approved sequence independent of new scenes.
    import copy
    room=copy.deepcopy(rng.bit_generator.state)
    boarding()
    counterattack()
    rng.bit_generator.state=room
    write()

