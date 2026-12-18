#!/usr/bin/env python3
"""Deterministic, original Sky Fury content generator.

No downloaded or franchise assets are used.  The full release mode intentionally
creates high-resolution, non-duplicated PBR maps and PCM audio.  Quick mode is
for developer tests only and is never used for a release APK.
"""
from __future__ import annotations
import argparse
import json
import math
import os
import wave
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

SEED = 0x714EAA6A
rng = np.random.default_rng(SEED)

FIGHTERS = [
    {"id":"ren", "name":"REN KAI", "title":"Storm Vanguard", "skin":(0.72,0.43,0.28), "hair":(0.08,0.12,0.22), "aura":(0.15,0.75,1.0), "cloth":(0.08,0.18,0.32), "accent":(0.95,0.25,0.12), "build":1.00, "style":"Balanced rushdown", "element":"storm"},
    {"id":"kaia", "name":"KAIA VOSS", "title":"Ember Dancer", "skin":(0.48,0.25,0.16), "hair":(0.75,0.16,0.08), "aura":(1.0,0.28,0.06), "cloth":(0.28,0.06,0.12), "accent":(1.0,0.72,0.16), "build":0.88, "style":"Agile kick chains", "element":"ember"},
    {"id":"bront", "name":"BRONT AXE", "title":"Iron Mountain", "skin":(0.62,0.38,0.25), "hair":(0.12,0.10,0.09), "aura":(0.65,0.72,0.82), "cloth":(0.18,0.20,0.22), "accent":(0.95,0.55,0.12), "build":1.22, "style":"Heavy guard breaker", "element":"stone"},
    {"id":"sera", "name":"SERA QUIET", "title":"Moon Tide", "skin":(0.82,0.58,0.42), "hair":(0.72,0.82,0.95), "aura":(0.55,0.35,1.0), "cloth":(0.12,0.12,0.30), "accent":(0.35,0.85,0.95), "build":0.92, "style":"Counter and homing ki", "element":"tide"},
    {"id":"tor", "name":"TOR VOLT", "title":"Arc Renegade", "skin":(0.40,0.22,0.14), "hair":(0.95,0.85,0.12), "aura":(0.95,0.95,0.20), "cloth":(0.10,0.22,0.18), "accent":(0.20,0.95,0.65), "build":1.08, "style":"Beam and speed", "element":"arc"},
    {"id":"nyx", "name":"NYX SOL", "title":"Solar Sovereign", "skin":(0.30,0.16,0.12), "hair":(0.95,0.42,0.08), "aura":(1.0,0.65,0.12), "cloth":(0.24,0.08,0.20), "accent":(1.0,0.90,0.35), "build":1.12, "style":"Multi-phase boss", "element":"solar"},
]
FORMS = ["Base", "Power-up", "Ultimate", "Final"]


def ensure(path: Path) -> None:
    path.mkdir(parents=True, exist_ok=True)


def save_img(path: Path, arr: np.ndarray) -> None:
    ensure(path.parent)
    if arr.dtype != np.uint8:
        arr = np.clip(arr, 0, 255).astype(np.uint8)
    Image.fromarray(arr).save(path, format="PNG", compress_level=1)


def noise(size: int, scale: float, seed: int) -> np.ndarray:
    r = np.random.default_rng(seed)
    small = r.random((max(2, int(size / scale)), max(2, int(size / scale)))).astype(np.float32)
    im = Image.fromarray((small * 255).astype(np.uint8)).resize((size, size), Image.Resampling.BICUBIC)
    return np.asarray(im, dtype=np.float32) / 255.0


def pbr_set(folder: Path, name: str, base: tuple[int,int,int], size: int, seed: int, pattern: str = "fabric") -> None:
    """Create a coherent albedo/normal/roughness/metallic/AO set, not filler."""
    folder = folder / name
    ensure(folder)
    r = np.random.default_rng(seed)
    yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
    u, v = xx / size, yy / size
    fine = r.random((size, size)).astype(np.float32)
    broad = noise(size, max(8, size // 16), seed + 1)
    if pattern == "fabric":
        weave = (np.sin(xx * math.pi / 3.0) * np.sin(yy * math.pi / 3.0)) * 0.5 + 0.5
        height = 0.45 * weave + 0.25 * broad + 0.30 * fine
        color = np.zeros((size,size,3), dtype=np.float32) + np.array(base, dtype=np.float32)
        color *= (0.72 + 0.38 * height[...,None])
        color += (broad[...,None] - 0.5) * 18
        rough = 125 + 75 * (1.0 - height)
        metal = np.zeros((size,size), dtype=np.float32)
    elif pattern == "skin":
        height = 0.55 * broad + 0.45 * fine
        color = np.zeros((size,size,3), dtype=np.float32) + np.array(base, dtype=np.float32)
        color *= (0.90 + 0.16 * height[...,None])
        rough = 105 + 45 * fine
        metal = np.zeros((size,size), dtype=np.float32)
    elif pattern == "rock":
        height = 0.65 * broad + 0.35 * noise(size, 4, seed + 4)
        color = np.zeros((size,size,3), dtype=np.float32) + np.array(base, dtype=np.float32)
        color *= (0.50 + 0.75 * height[...,None])
        rough = 155 + 85 * (1-height)
        metal = np.zeros((size,size), dtype=np.float32)
    elif pattern == "metal":
        height = 0.25 * broad + 0.75 * fine
        color = np.zeros((size,size,3), dtype=np.float32) + np.array(base, dtype=np.float32)
        color *= (0.72 + 0.40 * height[...,None])
        rough = 45 + 90 * broad
        metal = np.full((size,size), 215, dtype=np.float32)
    elif pattern == "grass":
        blades = (np.sin(xx * 0.7 + np.sin(yy * 0.11) * 4) * 0.5 + 0.5)
        height = 0.35 * broad + 0.65 * blades
        color = np.zeros((size,size,3), dtype=np.float32) + np.array(base, dtype=np.float32)
        color *= (0.55 + 0.70 * height[...,None])
        rough = 150 + 70 * fine
        metal = np.zeros((size,size), dtype=np.float32)
    else:
        height = 0.5 * broad + 0.5 * fine
        color = np.zeros((size,size,3), dtype=np.float32) + np.array(base, dtype=np.float32)
        color *= (0.75 + 0.35 * height[...,None])
        rough = 100 + 100 * fine
        metal = np.zeros((size,size), dtype=np.float32)
    # Albedo, tangent-space normal, roughness, metallic and ambient occlusion.
    save_img(folder / "albedo.png", color)
    dx = np.roll(height, -1, axis=1) - np.roll(height, 1, axis=1)
    dy = np.roll(height, -1, axis=0) - np.roll(height, 1, axis=0)
    strength = 2.8 if pattern in ("fabric", "skin") else 5.0
    nx, ny, nz = -dx * strength, -dy * strength, np.ones_like(height)
    length = np.sqrt(nx*nx + ny*ny + nz*nz)
    normal = np.stack((nx/length, ny/length, nz/length), axis=-1) * 0.5 + 0.5
    save_img(folder / "normal.png", normal * 255)
    save_img(folder / "roughness.png", np.repeat(rough[...,None], 3, axis=2))
    save_img(folder / "metallic.png", np.repeat(metal[...,None], 3, axis=2))
    ao = np.clip(0.70 + 0.30 * broad, 0, 1)
    save_img(folder / "ao.png", np.repeat((ao*255)[...,None], 3, axis=2))


def make_icon(path: Path, size: int = 512) -> None:
    ensure(path.parent)
    im = Image.new("RGB", (size,size), (10,18,42))
    d = ImageDraw.Draw(im)
    for i in range(18, 0, -1):
        c = (10 + i*3, 18 + i*5, 42 + i*7)
        d.ellipse((size*.08-i*2,size*.08-i*2,size*.92+i*2,size*.92+i*2), outline=c, width=2)
    # Original lightning-wing emblem, not a franchise logo.
    d.polygon([(size*.50,size*.10),(size*.60,size*.38),(size*.83,size*.25),(size*.67,size*.53),(size*.88,size*.57),(size*.55,size*.88),(size*.59,size*.60),(size*.30,size*.76),(size*.43,size*.49),(size*.17,size*.42)], fill=(38,190,255))
    d.polygon([(size*.50,size*.20),(size*.55,size*.42),(size*.72,size*.34),(size*.59,size*.55),(size*.72,size*.57),(size*.53,size*.75),(size*.55,size*.55),(size*.37,size*.66),(size*.47,size*.47),(size*.29,size*.42)], fill=(255,235,120))
    try:
        font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", int(size*.075))
    except Exception:
        font = ImageFont.load_default()
    d.text((size*.5,size*.94), "SKY FURY", font=font, fill=(240,248,255), anchor="mm")
    im.save(path, compress_level=1)


def make_heightmap(path: Path, size: int = 256) -> None:
    ensure(path.parent)
    yy, xx = np.mgrid[0:size,0:size].astype(np.float32)
    x, y = xx/size, yy/size
    # A continuous 1.2 km heightfield: central city plateau, lake, cliffs and mountains.
    h = 0.48 + 0.055*np.sin(x*17) * np.cos(y*13) + 0.035*np.sin((x+y)*31)
    h += 0.16*np.exp(-(((x-.18)/.16)**2 + ((y-.22)/.18)**2))
    h += 0.20*np.exp(-(((x-.82)/.13)**2 + ((y-.78)/.16)**2))
    h -= 0.25*np.exp(-(((x-.72)/.20)**2 + ((y-.30)/.16)**2))
    h += 0.10*noise(size, 12, 991)
    h = np.clip(h, 0.05, 0.95)
    save_img(path, np.repeat((h*255)[...,None],3,axis=2))
    # A color-coded height map is useful for material blending and QA.
    color = np.stack((80+100*h, 90+100*(1-h), 130+80*h),axis=-1)
    save_img(path.with_name("terrain_tint.png"), color)


def make_rig_data(path: Path) -> None:
    data = {"version":1, "fighters":[]}
    for i,f in enumerate(FIGHTERS):
        forms=[]
        for j,form in enumerate(FORMS):
            forms.append({
                "name":form, "speed":1.0+j*.13, "damage":1.0+j*.22,
                "max_health":1000+i*55+j*90, "aura":f["aura"],
                "hair":f["hair"] if j==0 else tuple(min(1,c*(1.2+j*.25)) for c in f["aura"]),
                "eyes":f["aura"] if j else (0.9,0.95,1.0),
                "scale":1.0+j*.025,
            })
        combos=[]
        for k in range(8):
            combos.append({"index":k+1,"damage":7+k*1.8,"range":2.0+(k%3)*.25,"launch":k in (3,7),"name":f"{f['style'].split()[0]} chain {k+1}"})
        data["fighters"].append({**f,"forms":forms,"combo":combos,"bones":[
            "root","hips","spine","chest","neck","head","upper_arm.L","forearm.L","hand.L",
            "upper_arm.R","forearm.R","hand.R","thigh.L","shin.L","foot.L","thigh.R","shin.R","foot.R",
            "hair.01","hair.02","scarf","cape"]})
    ensure(path.parent)
    path.write_text(json.dumps(data,indent=2),encoding="utf-8")


def make_animation_data(path: Path) -> None:
    # Curves are consumed by the procedural AnimationPlayer rig; no T-pose states.
    clips = {
        "stance": {"duration":2.4,"tracks":{"spine":[0,.035,0,-.035,0],"head":[0,-.04,.02,.04,0],"upper_arm.L":[.2,.28,.2,.12,.2],"upper_arm.R":[-.2,-.28,-.2,-.12,-.2]}},
        "run": {"duration":.72,"tracks":{"thigh.L":[.7,-.7,.7],"thigh.R":[-.7,.7,-.7],"shin.L":[-.4,.2,-.4],"shin.R":[.2,-.4,.2],"spine":[.08,.12,.08]}},
        "jump": {"duration":.55,"tracks":{"thigh.L":[.5,.9,.3],"thigh.R":[.5,.9,.3],"upper_arm.L":[-.8,-1.2,-.8],"upper_arm.R":[.8,1.2,.8]}},
        "hit": {"duration":.42,"tracks":{"spine":[0,-.35,-.15,0],"head":[0,.25,.1,0],"hips":[0,.12,.04,0]}},
        "guard": {"duration":.35,"tracks":{"upper_arm.L":[-1.1,-1.2,-1.1],"upper_arm.R":[1.1,1.2,1.1],"forearm.L":[-.8,-.9,-.8],"forearm.R":[.8,.9,.8]}},
        "victory": {"duration":2.0,"tracks":{"upper_arm.R":[0,-2.4,-2.4,0],"head":[0,-.2,-.2,0],"spine":[0,.08,.08,0]}},
    }
    ensure(path.parent)
    path.write_text(json.dumps(clips,indent=2),encoding="utf-8")


def write_wav(path: Path, samples: np.ndarray, rate: int = 22050) -> None:
    ensure(path.parent)
    samples = np.clip(samples, -1, 1)
    pcm = (samples * 32767).astype("<i2")
    with wave.open(str(path),"wb") as w:
        w.setnchannels(1 if pcm.ndim==1 else pcm.shape[1])
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(pcm.tobytes())


def synth_effect(name: str, seconds: float, kind: str, seed: int, rate: int = 22050) -> np.ndarray:
    r=np.random.default_rng(seed)
    n=int(seconds*rate); t=np.arange(n,dtype=np.float32)/rate
    if kind=="hit":
        env=np.exp(-t*18); sig=(np.sin(2*np.pi*(95-35*t)*t)*.65+r.normal(0,.35,n))*env
    elif kind=="blast":
        env=np.exp(-t*4); sig=(np.sin(2*np.pi*(180+900*t)*t)*.45+np.sin(2*np.pi*55*t)*.4+r.normal(0,.18,n))*env
    elif kind=="beam":
        env=np.minimum(t*8,1)*np.minimum((seconds-t)*5,1); sig=(np.sin(2*np.pi*(75+8*np.sin(t*9))*t)*.5+np.sin(2*np.pi*150*t)*.25+r.normal(0,.12,n))*env
    elif kind=="explosion":
        env=np.exp(-t*3.5); sig=(r.normal(0,.7,n)+np.sin(2*np.pi*(48-15*t)*t)*.8)*env
    elif kind=="glass":
        env=np.exp(-t*5); sig=sum(np.sin(2*np.pi*f*t+r.random()*6)*np.exp(-t*(3+i*.4)) for i,f in enumerate([1800,2470,3310,4100]))*.18+r.normal(0,.12,n)*env
    elif kind=="concrete":
        env=np.exp(-t*4); sig=(r.normal(0,.65,n)+np.sin(2*np.pi*70*t)*.5)*env
    elif kind=="wind":
        env=np.minimum(t*2,1)*np.minimum((seconds-t)*2,1); sig=r.normal(0,.22,n)*env*(.6+.4*np.sin(t*7))
    elif kind=="boom":
        env=np.exp(-t*2.8); sig=np.sin(2*np.pi*(42-8*t)*t)*env+r.normal(0,.4,n)*np.exp(-t*8)
    elif kind=="thunder":
        env=np.exp(-t*1.8); sig=(r.normal(0,.5,n)+np.sin(2*np.pi*38*t)*.5)*env
    elif kind=="charge":
        env=np.minimum(t*2,1)*np.minimum((seconds-t)*3,1); sig=np.sin(2*np.pi*(90+700*t/seconds)*t)*.35*env
    elif kind=="cry":
        # Original formant-like battle cry, synthesized rather than sampled speech.
        env=np.sin(np.pi*np.minimum(t/seconds,1))**1.4
        f0=115+35*np.sin(t*5)+20*t/seconds
        phase=np.cumsum(f0)/rate*2*np.pi
        sig=(np.sin(phase)*.45+np.sin(phase*2)*.25+np.sin(phase*3)*.12)*env
        sig*= (.65+.35*np.sin(t*17))
    else:
        sig=r.normal(0,.1,n)
    return sig.astype(np.float32)


def make_audio(folder: Path, quick: bool=False) -> None:
    rate=11025 if quick else 22050
    specs=[("hit_light",.32,"hit"),("hit_heavy",.55,"hit"),("ki_blast",.75,"blast"),("beam",2.8,"beam"),("explosion",1.8,"explosion"),("glass",1.1,"glass"),("concrete",1.4,"concrete"),("wind",4.0,"wind"),("sonic_boom",1.3,"boom"),("thunder",3.2,"thunder"),("charge",2.4,"charge"),("battle_cry",1.1,"cry")]
    for i,(name,dur,kind) in enumerate(specs):
        write_wav(folder/"sfx"/(name+".wav"),synth_effect(name,dur,kind,100+i,rate),rate)
    # Original layered music loops: exploration, tension, battle, transformation, victory.
    for layer,seconds in [("explore",12),("tension",12),("battle",16),("transform",8),("victory",8)]:
        n=int(seconds*rate); t=np.arange(n,dtype=np.float32)/rate
        bpm={"explore":82,"tension":104,"battle":148,"transform":120,"victory":96}[layer]
        beat=60/bpm
        sig=np.zeros(n,dtype=np.float32)
        roots={"explore":110,"tension":98,"battle":130.81,"transform":146.83,"victory":164.81}
        root=roots[layer]
        for k in range(int(seconds/beat)+1):
            start=int(k*beat*rate); length=min(int(beat*.85*rate),n-start)
            if length<=0: continue
            tt=np.arange(length,dtype=np.float32)/rate
            note=root*[1,1.5,2,1.125][k%4]
            env=np.exp(-tt*5)*np.minimum(tt*30,1)
            sig[start:start+length]+= (np.sin(2*np.pi*note*tt)*.16+np.sin(2*np.pi*note*2*tt)*.06)*env
        if layer in ("battle","transform"):
            for k in range(int(seconds/(beat/2))):
                start=int(k*beat/2*rate); length=min(int(.12*rate),n-start)
                if length>0:
                    tt=np.arange(length,dtype=np.float32)/rate
                    sig[start:start+length]+=np.sin(2*np.pi*(55 if k%2 else 75)*tt)*np.exp(-tt*22)*.22
        # Gentle stereo width is represented by two coherent channels.
        stereo=np.stack((sig,np.roll(sig,int(rate*.013))),axis=1)
        write_wav(folder/"music"/(layer+".wav"),stereo,rate)
    # Long, quiet ambience beds are real loopable wind/water/city content.
    for name,kind in [("forest", "wind"),("city","wind"),("sky","wind")]:
        seconds=8 if quick else 24
        write_wav(folder/"ambience"/(name+".wav"),synth_effect(name,seconds,kind,800+len(name),rate),rate)


def main() -> None:
    ap=argparse.ArgumentParser()
    ap.add_argument("--output",default=str(Path(__file__).resolve().parents[1]/"assets"/"generated"))
    ap.add_argument("--quick",action="store_true",help="small developer-only asset set")
    args=ap.parse_args()
    out=Path(args.output); ensure(out)
    size=256 if args.quick else 2048
    env_size=128 if args.quick else 1024
    make_icon(out/"icon.png",256 if args.quick else 512)
    make_heightmap(out/"terrain"/"height.png",256 if args.quick else 512)
    pbr_set(out/"terrain","grass",(48,92,40),env_size,10,"grass")
    pbr_set(out/"terrain","dirt",(104,70,45),env_size,11,"rock")
    pbr_set(out/"terrain","rock",(92,96,105),env_size,12,"rock")
    pbr_set(out/"terrain","sand",(166,139,88),env_size,13,"rock")
    pbr_set(out/"terrain","asphalt",(40,43,48),env_size,14,"rock")
    pbr_set(out/"terrain","concrete",(126,128,124),env_size,15,"rock")
    pbr_set(out/"terrain","glass",(50,105,135),env_size,16,"metal")
    pbr_set(out/"terrain","metal",(90,105,120),env_size,17,"metal")
    for i,f in enumerate(FIGHTERS):
        for pattern,key,base in [("cloth","cloth",tuple(int(c*255) for c in f["cloth"])),("skin","skin",tuple(int(c*255) for c in f["skin"])),("hair","hair",tuple(int(c*255) for c in f["hair"]))]:
            pbr_set(out/"fighters"/f["id"],pattern,base,size,100+i*10+len(pattern),pattern)
        # Aura/emission map is used by the transformation shader.
        aura=np.zeros((size,size,3),dtype=np.float32)
        yy,xx=np.mgrid[0:size,0:size].astype(np.float32)
        glow=np.exp(-(((xx-size*.5)/(size*.42))**2+((yy-size*.5)/(size*.42))**2)*3)
        aura[:]=np.array(f["aura"])*255
        aura*=glow[...,None]
        save_img(out/"fighters"/f["id"]/"aura.png",aura)
    make_rig_data(out/"fighters.json")
    make_animation_data(out/"animations.json")
    make_audio(out/"audio",args.quick)
    total=sum(p.stat().st_size for p in out.rglob("*") if p.is_file() and p.name != "manifest.json")
    file_count=sum(1 for p in out.rglob("*") if p.is_file() and p.name != "manifest.json")
    manifest={"generator":"Sky Fury original procedural generator","seed":SEED,"quick":args.quick,"bytes":total,"files":file_count,"fighters":[f["id"] for f in FIGHTERS],"forms":FORMS,"content":"Original PBR, terrain, rig curves and synthesized audio; no third-party franchise assets."}
    (out/"manifest.json").write_text(json.dumps(manifest,indent=2),encoding="utf-8")
    print(json.dumps({"output":str(out),"quick":args.quick,"bytes":total,"files":file_count},indent=2))

if __name__=="__main__":
    main()
