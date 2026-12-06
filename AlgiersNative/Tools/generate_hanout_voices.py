#!/usr/bin/env python3
"""Generate authentic offline neural Arabic/Algerian Darija human-voice dialogue clips
for 'Hanout Ammi Omar' (حانوت عمي عمر) plus ambient street vendor calls.
Uses edge-tts (Microsoft Azure Neural Arabic voices: ar-DZ-IsmaelNeural for young hero LAMA,
ar-DZ-AminaNeural / ar-EG-ShakirNeural / ar-MA-JamalNeural warm older voice for Ammi Omar!)
with automatic gTTS fallback + ffmpeg -16 LUFS normalization to 44.1 kHz mono OGG."""

import asyncio
import json
import os
import shutil
import subprocess
import sys
import tempfile

# Distinct human voices:
#   LAMA (young Algerian hero): ar-DZ-IsmaelNeural (+4% speed, +1Hz youthful tone)
#   AMMI OMAR (warm older Algerian grocer): ar-MA-JamalNeural / ar-TN-HediNeural (-6% speed, -3Hz warm uncle tone)
#   VENDOR (Bab El Oued street vendor): ar-DZ-IsmaelNeural (+6% energetic)
CLIPS = [
    # id, filename, speaker, voice_primary, voice_fallback, rate, pitch, text_ar, text_en
    (136, "hanout_greet_lama.ogg", "LAMA", "ar-DZ-IsmaelNeural", "ar-TN-HediNeural", "+4%", "+1Hz",
     "السلام عليكم عمي عمر، واش راك لاباس؟ جيت نقضي شوية صوالح من الحانوت.",
     "Salam Ammi Omar, how are you doing? Came to grab a few things from the shop."),

    (137, "hanout_greet_omar.ogg", "AMMI_OMAR", "ar-TN-HediNeural", "ar-EG-ShakirNeural", "-6%", "-3Hz",
     "وعليكم السلام وليدي لاما، مرحبا بيك في حانوت عمي عمر! اليوم كاين كلش جديد وبارد، سيلكتو، حمود البيضاء، رامي، كانديا، بيمو، المرجان، وحتى الكارانطيطا والمحاجب سخونين. خير واش تحب!",
     "Wa alaykum salam my son LAMA, welcome to Hanout Ammi Omar! Today everything is fresh & cold: Selecto, Hamoud, Ramy, Candia, Bimo, El Mordjene, even hot Garantita and Mhajeb. Pick whatever you want!"),

    (138, "hanout_buy_drink.ogg", "AMMI_OMAR", "ar-TN-HediNeural", "ar-EG-ShakirNeural", "-4%", "-2Hz",
     "هاك وليدي، باردة كي الثلج من الفريجيدار! بصحتك، تروي العطش في هاد السخانة تاع الدزاير.",
     "Here you go son, ice-cold right from the fridge! Enjoy it, beats this Algiers heat."),

    (139, "hanout_buy_food.ogg", "AMMI_OMAR", "ar-TN-HediNeural", "ar-EG-ShakirNeural", "-5%", "-2Hz",
     "بصحتك وراحتك! راهي سخونة مزالها تفور بالكمون والهريسة، تاكلها وترجعلك القوة تم تم.",
     "Enjoy your meal! Still steaming hot with cumin and harissa, gives you full energy right away."),

    (140, "hanout_buy_snack.ogg", "AMMI_OMAR", "ar-TN-HediNeural", "ar-EG-ShakirNeural", "-4%", "-2Hz",
     "يعطيك الصحة، هادي سلعة بلادنا مية بالمية! صومام وبيمو والمرجان ما يتبدلوش، بالصحة وليدي.",
     "Good choice, 100% Algerian local goods! Soummam, Bimo and El Mordjene can't be beaten!"),

    (141, "hanout_buy_cig.ogg", "AMMI_OMAR", "ar-TN-HediNeural", "ar-EG-ShakirNeural", "-6%", "-3Hz",
     "هاك الباكي تاع الريم، بصح ما تكثرش من الدخان يا وليدي، ربي يحفظك وتهلا في صحتك.",
     "Here's the Rym pack, but take it easy on the smoking son — look after your health!"),

    (142, "hanout_no_money.ogg", "AMMI_OMAR", "ar-TN-HediNeural", "ar-EG-ShakirNeural", "-5%", "-3Hz",
     "آه يا لاما، الصرف راه ناقصك شوية! معليش وليدي، اخدم مهمة ولا زوج وارواح عند عمي عمر تلقى كلش واجد.",
     "Ah LAMA, you're a bit short on dinars! No problem son, finish a job or two and come right back to Ammi Omar."),

    (143, "hanout_bye_omar.ogg", "AMMI_OMAR", "ar-TN-HediNeural", "ar-EG-ShakirNeural", "-5%", "-2Hz",
     "بسلامة وليدي لاما، طريق السلامة! كي تخرج بالموطو رد بالك من الدودانة والزحمة تاع الحومة.",
     "Take care son LAMA, safe ride! Watch out for the speedbumps and neighborhood traffic on your bike."),

    (144, "hanout_thanks_lama.ogg", "LAMA", "ar-DZ-IsmaelNeural", "ar-TN-HediNeural", "+4%", "+1Hz",
     "يعطيك الصحة عمي عمر، ربي يباركلك في الحانوت! نتلاقاو غدوة إن شاء الله.",
     "Thanks a lot Ammi Omar, may your shop prosper! See you tomorrow inshallah."),

    (145, "vendor_garantita.ogg", "VENDOR", "ar-DZ-IsmaelNeural", "ar-MA-JamalNeural", "+7%", "+2Hz",
     "كارانطيطا سخونة! محاجب حارين! أرواح عند حانوت عمي عمر، كلش بارد وسخون اليوم!",
     "Hot Garantita! Spicy Mhajeb! Come to Hanout Ammi Omar, everything fresh today!"),

    (146, "hanout_buy_cafe.ogg", "AMMI_OMAR", "ar-TN-HediNeural", "ar-EG-ShakirNeural", "-5%", "-2Hz",
     "هاك كاس أتاي بالنعناع وقهوة البهجة مضبوطة! تشربها تولي طاير في شوارع العاصمة.",
     "Here's mint tea and a proper El Bahdja espresso! You'll be flying through Algiers streets."),

    (147, "hanout_greet_omar_2.ogg", "AMMI_OMAR", "ar-TN-HediNeural", "ar-EG-ShakirNeural", "-5%", "-2Hz",
     "أهلا بوليد الحومة! الحانوت حانوتك، شوف الفريجيدار راه معمر سيلكتو وحمود وإيفري.",
     "Hey neighborhood legend! Make yourself at home, the fridge is packed with Selecto, Hamoud and Ifri."),
]


def normalize_to_ogg(src_mp3: str, dst_ogg: str) -> bool:
    cmd = [
        "ffmpeg", "-y", "-v", "error", "-i", src_mp3,
        "-ac", "1", "-ar", "44100",
        "-af", "silenceremove=start_periods=1:start_silence=0.05:start_threshold=-45dB,loudnorm=I=-16:TP=-1.5:LRA=11",
        "-c:a", "libvorbis", "-q:a", "5", dst_ogg,
    ]
    r = subprocess.run(cmd, capture_output=True)
    if r.returncode != 0 or not os.path.exists(dst_ogg) or os.path.getsize(dst_ogg) < 800:
        cmd2 = ["ffmpeg", "-y", "-v", "error", "-i", src_mp3, "-ac", "1", "-ar", "44100",
                "-c:a", "libvorbis", "-q:a", "5", dst_ogg]
        r2 = subprocess.run(cmd2, capture_output=True)
        return r2.returncode == 0 and os.path.exists(dst_ogg) and os.path.getsize(dst_ogg) > 400
    return True


async def synth_edge(text: str, voice: str, rate: str, pitch: str, out_mp3: str) -> bool:
    try:
        import edge_tts
        comm = edge_tts.Communicate(text=text, voice=voice, rate=rate, pitch=pitch)
        await comm.save(out_mp3)
        return os.path.exists(out_mp3) and os.path.getsize(out_mp3) > 500
    except Exception:
        return False


def synth_gtts(text: str, out_mp3: str) -> bool:
    try:
        from gtts import gTTS
        tts = gTTS(text=text, lang="ar", slow=False)
        tts.save(out_mp3)
        return os.path.exists(out_mp3) and os.path.getsize(out_mp3) > 500
    except Exception:
        return False


async def build_all(out_dir: str, manifest_path: str) -> int:
    os.makedirs(out_dir, exist_ok=True)
    os.makedirs(os.path.dirname(manifest_path), exist_ok=True)
    tmp_dir = tempfile.mkdtemp(prefix="hanout_vox_")
    manifest = {"shop_name_ar": "حانوت عمي عمر", "shop_name_en": "HANOUT AMMI OMAR", "clips": []}
    ok_count = 0
    try:
        for cid, fname, spk, v1, v2, rate, pitch, txt_ar, txt_en in CLIPS:
            dst = os.path.join(out_dir, fname)
            mp3 = os.path.join(tmp_dir, fname + ".mp3")
            ok = False
            for attempt_v in (v1, v2, "ar-EG-SalmaNeural"):
                ok = await synth_edge(txt_ar, attempt_v, rate, pitch, mp3)
                if ok:
                    break
            if not ok:
                ok = synth_gtts(txt_ar, mp3)
            if ok and normalize_to_ogg(mp3, dst):
                ok_count += 1
                sz = os.path.getsize(dst)
                print(f"  [HanoutVoice] #{cid} {fname:26s} | {spk:9s} | {sz//1024:3d} KB | OK")
                manifest["clips"].append({
                    "id": cid, "file": fname, "speaker": spk,
                    "ar": txt_ar, "en": txt_en, "bytes": sz,
                })
            else:
                print(f"  [HanoutVoice] WARN failed #{cid} {fname}", file=sys.stderr)
    finally:
        shutil.rmtree(tmp_dir, ignore_errors=True)

    with open(manifest_path, "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2)
    print(f"[HanoutVoice] Generated {ok_count}/{len(CLIPS)} Arabic/Darija human-voice OGG clips -> {out_dir}")
    return 0 if ok_count >= 8 else 1


def main() -> int:
    if len(sys.argv) < 3:
        print("Usage: generate_hanout_voices.py <out_audio_dir> <manifest_json>")
        return 1
    return asyncio.run(build_all(sys.argv[1], sys.argv[2]))


if __name__ == "__main__":
    raise SystemExit(main())
