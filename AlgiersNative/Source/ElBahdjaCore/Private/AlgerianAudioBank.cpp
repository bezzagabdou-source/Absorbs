#include "AlgerianAudioBank.h"
#include "CoreMath.h"

namespace ElBahdja::Core
{

AlgerianAudioBank::AlgerianAudioBank()
{
    PopulateSFXAndAmbient();
    PopulateClearAlgerianVoices();
    PopulateVerifiedMemeCatalog();
}

std::vector<const AlgerianAudioCue*> AlgerianAudioBank::GetCuesByCategory(AudioCueCategory cat) const
{
    std::vector<const AlgerianAudioCue*> out;
    for (const auto& c : cues_)
    {
        if (c.category == cat) out.push_back(&c);
    }
    return out;
}

const AlgerianAudioCue* AlgerianAudioBank::PickCueForEvent(AudioTriggerEvent ev, uint32_t selectorIndex) const noexcept
{
    uint32_t matchCount = 0;
    for (const auto& c : cues_)
    {
        if (c.trigger == ev) ++matchCount;
    }
    if (matchCount == 0) return nullptr;
    const uint32_t pick = selectorIndex % matchCount;
    uint32_t seen = 0;
    for (const auto& c : cues_)
    {
        if (c.trigger == ev)
        {
            if (seen == pick) return &c;
            ++seen;
        }
    }
    return nullptr;
}

const AlgerianAudioCue* AlgerianAudioBank::FindById(const std::string& id) const noexcept
{
    for (const auto& c : cues_)
    {
        if (c.id == id) return &c;
    }
    return nullptr;
}

EngineAcousticParams AlgerianAudioBank::ComputeTMAXAcoustics(float rpm, float throttle01, float speedKmh, bool decel) noexcept
{
    EngineAcousticParams p;
    p.isTwinCylinder = true;
    // Yamaha TMAX 560 uses a 360-degree parallel-twin firing interval (1 firing stroke per rev -> deep throaty growl!)
    const float r = Clamp(rpm, 1200.0f, 8400.0f);
    p.primaryFreqHz = (r / 60.0f) * 1.0f;
    p.harmonic2Gain = Lerp(0.55f, 0.85f, throttle01);
    p.harmonic3Gain = Lerp(0.20f, 0.52f, throttle01);
    p.exhaustRumble01 = Clamp(0.35f + throttle01 * 0.55f + (r / 8400.0f) * 0.25f, 0.0f, 1.0f);
    p.intakeWhine01   = Clamp((speedKmh / 165.0f) * 0.35f, 0.0f, 0.45f);
    p.masterGain      = Clamp(0.45f + throttle01 * 0.40f + (r / 8400.0f) * 0.15f, 0.3f, 1.0f);
    p.popAndBangCrackle = decel && r > 4200.0f; // Sporty Akrapovic decel burble
    return p;
}

EngineAcousticParams AlgerianAudioBank::ComputeCarAcoustics(float rpm, float throttle01, bool isGTI, bool decel) noexcept
{
    EngineAcousticParams p;
    p.isTwinCylinder = false;
    // Inline-4 four-stroke: 2 firing events per crank revolution
    const float r = Clamp(rpm, 780.0f, 7000.0f);
    p.primaryFreqHz = (r / 60.0f) * 2.0f;
    p.harmonic2Gain = isGTI ? Lerp(0.48f, 0.78f, throttle01) : Lerp(0.28f, 0.48f, throttle01);
    p.harmonic3Gain = isGTI ? 0.42f : 0.18f;
    p.exhaustRumble01 = isGTI ? Clamp(0.45f + throttle01 * 0.50f, 0.0f, 1.0f) : Clamp(0.18f + throttle01 * 0.30f, 0.0f, 0.65f);
    p.intakeWhine01   = isGTI ? Clamp(throttle01 * 0.40f, 0.0f, 0.45f) : 0.08f; // Turbo spool on Golf 7 GTI
    p.masterGain      = Clamp(0.35f + throttle01 * 0.42f, 0.25f, 0.95f);
    p.popAndBangCrackle = isGTI && decel && r > 3800.0f;
    return p;
}

void AlgerianAudioBank::PopulateSFXAndAmbient()
{
    cues_.push_back({"sfx_tmax_idle", AudioCueCategory::Engine, AudioTriggerEvent::MountTMAX,
        "[صوت محرك TMAX 560 هادئ]", "[TMAX 560 twin-cyl idle loop]", "neutral",
        "Audio/sfx_tmax_idle.wav", "", "Procedural DSP CC0", 2.0f, 0.75f, true});
    cues_.push_back({"sfx_tmax_rev", AudioCueCategory::Engine, AudioTriggerEvent::TMAXHighSpeed,
        "[زئير محرك TMAX 560]", "[TMAX 560 Akrapovic high-rev loop]", "intense",
        "Audio/sfx_tmax_rev.wav", "", "Procedural DSP CC0", 2.0f, 0.90f, true});
    cues_.push_back({"sfx_car_sedan", AudioCueCategory::Engine, AudioTriggerEvent::EnterTaxiOrCar,
        "[محرك سيارة 1.6]", "[Inline-4 sedan engine loop]", "neutral",
        "Audio/sfx_car_sedan.wav", "", "Procedural DSP CC0", 2.0f, 0.65f, true});
    cues_.push_back({"sfx_car_gti", AudioCueCategory::Engine, AudioTriggerEvent::EnterTaxiOrCar,
        "[محرك Golf 7 GTI توربو]", "[Golf 7 GTI turbo engine loop]", "intense",
        "Audio/sfx_car_gti.wav", "", "Procedural DSP CC0", 2.0f, 0.85f, true});
    cues_.push_back({"sfx_tire_screech", AudioCueCategory::VehicleSFX, AudioTriggerEvent::NearMissTraffic,
        "[صرير الإطارات]", "[Tire drift screech]", "intense",
        "Audio/sfx_tire_screech.wav", "", "Procedural DSP CC0", 1.2f, 0.78f, true});
    cues_.push_back({"sfx_horn_dz", AudioCueCategory::VehicleSFX, AudioTriggerEvent::TrafficHonkReaction,
        "[منبه سيارة جزائري]", "[Dual-tone Algiers car horn]", "funny",
        "Audio/sfx_horn_dz.wav", "", "Procedural DSP CC0", 0.65f, 0.88f, true});
    cues_.push_back({"sfx_tmax_beep", AudioCueCategory::VehicleSFX, AudioTriggerEvent::MountTMAX,
        "[منبه دراجة TMAX]", "[TMAX sport horn beep]", "neutral",
        "Audio/sfx_tmax_beep.wav", "", "Procedural DSP CC0", 0.35f, 0.80f, true});
    cues_.push_back({"sfx_lighter_flick", AudioCueCategory::SmokingSFX, AudioTriggerEvent::LightCigarette,
        "[شرارة واشتعال الولاعة]", "[Lighter flint spark & flame]", "calm",
        "Audio/sfx_lighter_flick.wav", "", "Procedural DSP CC0", 0.65f, 0.72f, true});
    cues_.push_back({"sfx_smoke_inhale", AudioCueCategory::SmokingSFX, AudioTriggerEvent::LightCigarette,
        "[سحب نفس الدخان]", "[Cigarette paper crackle & inhale]", "calm",
        "Audio/sfx_smoke_inhale.wav", "", "Procedural DSP CC0", 0.95f, 0.55f, true});
    cues_.push_back({"sfx_smoke_exhale", AudioCueCategory::SmokingSFX, AudioTriggerEvent::ExhaleSmokeRelax,
        "[نفث الدخان في الهواء]", "[Soft smoke exhale whoosh]", "calm",
        "Audio/sfx_smoke_exhale.wav", "", "Procedural DSP CC0", 1.35f, 0.55f, true});
    cues_.push_back({"sfx_krondari_ratchet", AudioCueCategory::WeaponSFX, AudioTriggerEvent::DeployKrondari,
        "[طقطقة فتح سكين كرونداري — كلاك كلاك كلاك]", "[Okapi Krondari 3-notch ratchet snap]", "intense",
        "Audio/sfx_krondari_ratchet.wav", "", "Procedural DSP CC0", 0.48f, 0.92f, true});
    cues_.push_back({"sfx_krondari_slash", AudioCueCategory::WeaponSFX, AudioTriggerEvent::KrondariSlash,
        "[صفير نصل كرونداري]", "[Blade slash whoosh]", "intense",
        "Audio/sfx_krondari_slash.wav", "", "Procedural DSP CC0", 0.34f, 0.85f, true});
    cues_.push_back({"sfx_pistol_shot", AudioCueCategory::WeaponSFX, AudioTriggerEvent::DrawPistol,
        "[إطلاق نار 9 ملم]", "[9mm semi-auto gunshot crack]", "intense",
        "Audio/sfx_pistol_shot.wav", "", "Procedural DSP CC0", 0.72f, 1.0f, true});
    cues_.push_back({"sfx_pistol_reload", AudioCueCategory::WeaponSFX, AudioTriggerEvent::PistolReload,
        "[تبديل المخزن وسحب الأقسام]", "[Magazine click & slide rack]", "intense",
        "Audio/sfx_pistol_reload.wav", "", "Procedural DSP CC0", 0.90f, 0.84f, true});
    cues_.push_back({"sfx_casing_clink", AudioCueCategory::WeaponSFX, AudioTriggerEvent::DrawPistol,
        "[ارتداد ظرف رصاصة نحاسي]", "[Brass 9mm casing bounce]", "neutral",
        "Audio/sfx_casing_clink.wav", "", "Procedural DSP CC0", 0.42f, 0.65f, true});
    cues_.push_back({"amb_algiers_city", AudioCueCategory::AmbientAlgiers, AudioTriggerEvent::GameStart_ElMadania,
        "[أجواء الجزائر العاصمة والنسيم المتوسطي]", "[Algiers daytime coastal city ambience]", "calm",
        "Audio/amb_algiers_city.wav", "https://freesound.org/people/acclivity/sounds/16481/",
        "Local DSP CC0 + Optional Freesound CC-BY-NC", 4.0f, 0.42f, false});
    cues_.push_back({"amb_mosque_serenity", AudioCueCategory::AmbientAlgiers, AudioTriggerEvent::EnterMosqueZone,
        "[سكينة المسجد وأصداء الأذان البعيد]", "[Reverberant Maghrebi mosque acoustic chime / external CC0 Adhan]", "respectful",
        "Audio/amb_mosque_serenity.wav", "https://freesound.org/people/Redalemage/sounds/583206/",
        "Local DSP CC0 + Optional Freesound CC0 (Redalemage)", 4.0f, 0.55f, true});
}

void AlgerianAudioBank::PopulateClearAlgerianVoices()
{
    auto addV = [&](const char* id, AudioTriggerEvent ev, const char* ar, const char* lat, const char* emo, float dur)
    {
        cues_.push_back({id, AudioCueCategory::VoiceClearDZ, ev, ar, lat, emo,
                         "Audio/voice_stinger_dz.wav", "",
                         "Scripted Clear Algerian Arabic (ready for TTS/studio WAV replacement)", dur, 0.95f, false});
    };

    addV("dz_start_01", AudioTriggerEvent::GameStart_ElMadania,
         "السلام عليكم! صباح النور من أعالي المدنية ومقام الشهيد، اليوم البهجة راهي شاعلة شمس.",
         "Assalamou alaykoum! Sbah ennour men aali El Madania w Maqam Echahid.", "confident", 3.6f);
    addV("dz_maqam_01", AudioTriggerEvent::PassMaqamEchahid,
         "مقام الشهيد واقف شامخ فوق العاصمة... الله يرحم الشهداء الأبرار.",
         "Maqam Echahid waqef chamekh foq El Assima... Allah yarham echouhada.", "respectful", 3.2f);
    addV("dz_mosque_01", AudioTriggerEvent::EnterMosqueZone,
         "خفض الصوت يا خويا، رانا قدام المسجد، الله يتقبل من الجميع.",
         "Khaffed essawt ya khouya, rana qoddam el mesjed, Allah yetaqabbel.", "respectful", 2.9f);
    addV("dz_casbah_01", AudioTriggerEvent::EnterCasbahAlley,
         "دخلنا لدروج القصبة الأصيلة... كل حيط هنا عندو تاريخ وحكاية.",
         "Dkhalna le-droudj El Casbah el assila... kol hit hna andou tarikh.", "calm", 3.1f);
    addV("dz_cafe_01", AudioTriggerEvent::EnterCafeElBahdja,
         "السلام عليكم عمي، اعطينا قهوة كحلة ثقيلة في مقهى البهجة يعطيك الصحة!",
         "Assalamou alaykoum ammi, atina qahwa kahla thqila f Cafe El Bahdja!", "calm", 3.0f);
    addV("dz_tmax_01", AudioTriggerEvent::MountTMAX,
         "بسم الله! طلعنا فوق الـ TMAX 560، شد روحك رايحين نهبطو لبلكور!",
         "Bismillah! Tlaana foq el TMAX 560, ched rouhek rayhin nhabtou l-Belcourt!", "confident", 3.0f);
    addV("dz_tmax_wheelie", AudioTriggerEvent::TMAXWheelie,
         "يا سلام! الـ TMAX راهو طاير، بصح خلي بالك في المنعرج!",
         "Ya salam! El TMAX rahou tayer, bessah khalli balek fel mounaraj!", "intense", 2.6f);
    addV("dz_tmax_fast", AudioTriggerEvent::TMAXHighSpeed,
         "انقص شوية السرعة، كاين ممهّل قدام ساحة رياض الفتح!",
         "Onqos chwiya essoura, kayen dodane qoddam Riadh El Feth!", "intense", 2.5f);
    addV("dz_car_01", AudioTriggerEvent::EnterTaxiOrCar,
         "ركبنا في الطونوبيل، ربي يسترنا من الزحمة تاع العاصمة.",
         "Rkabna fel tonobil, Rabbi yestorna men ez-zahma taa El Assima.", "calm", 2.8f);
    addV("dz_nearmiss_01", AudioTriggerEvent::NearMissTraffic,
         "واش بيك يا صاحبي؟! شوف قدامك الحمد لله سلكت على شعرة!",
         "Wach bik ya sahbi?! Chouf qoddamek el hamdoulillah selket ala chaara!", "intense", 2.7f);
    addV("dz_crash_01", AudioTriggerEvent::VehicleCollision,
         "أوه لا لا! راحت الواجهة الأمامية... رانا في الدزاير ما تزعفش، كلشي يتصلح.",
         "Oh la la! Rahet el wajiha... ma tezaafch kolchi yetsallah.", "funny", 3.0f);
    addV("dz_smoke_01", AudioTriggerEvent::LightCigarette,
         "نشعلو دخان خفيف ونريحو راسنا قدام منظر خليج الجزائر.",
         "Nchaalou dokhan khfif w nrayhou rasna qoddam khalij El Djazair.", "calm", 2.9f);
    addV("dz_smoke_02", AudioTriggerEvent::ExhaleSmokeRelax,
         "آه... الهواء البارد تاع البحر مع الغروب في البهجة ما يتعوضش.",
         "Ah... el hawa el bared taa el bhar maa el ghoroub ma yetawwadch.", "calm", 2.8f);
    addV("dz_krondari_01", AudioTriggerEvent::DeployKrondari,
         "تسمع هذيك الطقطقة؟ هذا كرونداري أصلي، غير للحماية والهيبة!",
         "Tesmaa hadik et-taqtaqa? Hada Krondari asli!", "intense", 2.6f);
    addV("dz_pistol_01", AudioTriggerEvent::DrawPistol,
         "خليك هادي وما تتحركش، الوضع راهو سخون في الحومة.",
         "Khallik hadi w ma tetharrakch, el wad rahou skhoun fel houma.", "intense", 2.5f);
    addV("dz_reload_01", AudioTriggerEvent::PistolReload,
         "استنى ثانية... راني نبدل في المخزن!",
         "Estenna thaniya... rani nbeddel fel makhzen!", "intense", 1.9f);
    addV("dz_greet_01", AudioTriggerEvent::PlayerGreeting,
         "واش خويا العزيز، لاباس عليك؟ كلشي بخير في الحومة؟",
         "Wach khouya el aziz, labas alik? Kolchi bkhir fel houma?", "confident", 2.6f);
}

void AlgerianAudioBank::PopulateVerifiedMemeCatalog()
{
    // Verified clean/iconic Algerian meme soundboard buttons catalogued from myinstants.com/en/index/dz/
    // Downloaded directly by Tools/fetch_algerian_media.py into Content/External/Memes/ with clean local WAV fallback!
    auto addM = [&](const char* id, AudioTriggerEvent ev, const char* ar, const char* lat, const char* url)
    {
        cues_.push_back({id, AudioCueCategory::MemeSoundboardDZ, ev, ar, lat, "funny",
                         "Audio/meme_stinger_dz.wav", url,
                         "Verified external web reference — user fetched via Tools/fetch_algerian_media.py",
                         2.1f, 0.95f, false});
    };

    addM("meme_salam_loula", AudioTriggerEvent::PlayerGreeting,
         "السلام عليكم بعدا هي لولة!",
         "Assalamou alaykoum baada hiya loula!",
         "https://www.myinstants.com/en/index/dz/");
    addM("meme_chakdir", AudioTriggerEvent::NearMissTraffic,
         "شاكدير شاكدير؟!",
         "Chakdir chakdir?!",
         "https://www.myinstants.com/en/search/?name=algeria");
    addM("meme_ohrob_ataher", AudioTriggerEvent::PoliceOrChaseAlert,
         "أهرب أطاهر!",
         "Ohrob a Taher!",
         "https://www.myinstants.com/en/index/dz/");
    addM("meme_ya_samir", AudioTriggerEvent::TrafficHonkReaction,
         "يا سامير يهديك ربي!",
         "Ya Samir yahdik Rabbi!",
         "https://www.myinstants.com/en/index/dz/");
    addM("meme_marhba_bik", AudioTriggerEvent::EnterCafeElBahdja,
         "مرحبا بيك في الدزاير!",
         "Marhba bik!",
         "https://www.myinstants.com/en/index/dz/");
    addM("meme_stingo_reebok", AudioTriggerEvent::ManualMemeButton,
         "ستينقو الريبوك!",
         "Stingo el Reebok!",
         "https://www.myinstants.com/en/instant/stynqw-lrybwk-21951/");
    addM("meme_arrete_mentir", AudioTriggerEvent::ManualMemeButton,
         "Arrête de mentir! (ميم جزائري مشهور)",
         "Arrete mentir - sauce algerienne!",
         "https://www.myinstants.com/en/instant/arrete-mentir-7474/");
    addM("meme_ibrahim", AudioTriggerEvent::VehicleCollision,
         "ابراهيم ارحمني!",
         "Ibrahim arhamni!",
         "https://www.myinstants.com/en/index/dz/");
    addM("meme_chbik", AudioTriggerEvent::TrafficHonkReaction,
         "شبيك يا خو؟!",
         "Chbik?!",
         "https://www.myinstants.com/en/index/dz/");
    addM("meme_okhroj", AudioTriggerEvent::ManualMemeButton,
         "اخرج اخرج!",
         "Okhroj okhroj!",
         "https://www.myinstants.com/en/index/dz/");
    addM("meme_9iw", AudioTriggerEvent::TMAXWheelie,
         "قيو — 9iw!",
         "9iw!",
         "https://www.myinstants.com/en/index/dz/");
}

} // namespace ElBahdja::Core
