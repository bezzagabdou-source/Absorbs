# CAMERA STRIKE — Design System

Art direction: **dark cyberpunk-neon × glassmorphism** — a near-black void,
cyan/magenta energy accents, frosted panels, light bloom on anything that
"fires". The UI feels like a holographic HUD projected over the real world.

## 1. Color tokens

| Token | Value | Role |
|-------|-------|------|
| `ink_black` | `#05060F` | App background, deepest surface |
| `panel_glass` | `#B30B1026` | 70%-opacity frosted panel fill |
| `neon_cyan` | `#00E5FF` | Primary action, crosshair, focus |
| `neon_magenta` | `#FF2D95` | Danger/energy accents, center dot |
| `neon_gold` | `#FFC61A` | Headshots, legendary tier, MVP |
| `text_primary` | `#EAF2FF` | Main text |
| `text_secondary` | `#8A93B2` | Secondary/HUD text |
| `health_green` | `#2BFF88` | Health bar, shields |
| `damage_red` | `#FF3B4E` | Damage vignette, low health |

Rules: max **two** accents per screen; cyan = "you can act here"; magenta =
"energy/danger"; gold is reserved for achievement moments so it keeps its
impact. Never place `text_primary` on `neon_cyan`.

## 2. Typography

| Style | Size / weight | Use |
|-------|---------------|-----|
| Display | 28sp / bold | Screen titles, MVP name |
| Title | 18sp / bold | Panel headers, dialogs |
| Body | 14sp / regular | Descriptions, messages |
| Caption | 12sp / regular | Secondary info |
| Mono HUD | 10–12sp / monospace | FPS, engine state, scores |

- Letter-spacing `0.05` on buttons/labels for the "console" feel.
- Arabic: use a font with excellent shaping (Noto Kufi Arabic / Cairo, OFL);
  never apply faux-bold or letter-spacing to Arabic text.
- Numbers in HUDs always render with `Locale.US` (technical readouts).

## 3. Spacing & layout

- Base unit **4 dp**; steps: 4 / 8 / 12 / 16 / 20 / 24 / 32.
- Panel radius **20 dp**, button radius **14 dp**, chips **999 dp**.
- Screen padding 24 dp; minimum touch target **48 dp** (fire button: 72 dp).
- All layouts are RTL-safe: `start/end`, never `left/right`.

## 4. Motion

| Token | Duration | Easing | Use |
|-------|----------|--------|-----|
| `fast` | 100 ms | linear | press feedback |
| `base` | 180 ms | cubic-out | buttons, toggles |
| `slow` | 300 ms | cubic-out | screen transitions |
| `breathe` | 2.9 s loop | sine | crosshair idle |

- Every interactive element has three states: **idle → pressed (scale 0.96,
  glow dim) → released (glow pop)** with a haptic tick on press.
- Screen transitions crossfade with a 4 dp upward drift; no hard cuts.
- Bloom/overshoot only on reward moments (level up, MVP, legendary unlock).

## 5. Components

- **Neon button** (`btn_neon.xml`): gradient `#00A8FF → #00E5FF`, 2 dp cyan
  stroke, pressed state darkens to `#0091A6`.
- **Glass panel** (`bg_panel.xml`): `panel_glass` fill, 1 dp `#4D00E5FF`
  stroke, 20 dp radius.
- **Crosshair** (drawn in `HudView`): 4 arms + magenta dot, glow pass =
  6 dp stroke at 27% alpha under a 2 dp crisp stroke; gap breathes ±5%.
- **Health bar**: segmented, `health_green → neon_gold → damage_red` under
  40% (M3).
- **Kill feed**: glass rows, right-aligned in LTR / left-aligned in RTL (M5).

## 6. Accessibility

- Text contrast ≥ 4.5:1 against `ink_black` (checked for the tokens above).
- Colorblind modes (M5): team colors switchable to shapes + `deuteranopia`
  palette; never encode meaning in color alone (hit markers also change shape
  for headshots).
- Haptics always have a visual counterpart; sound can be muted independently
  (mixer in Settings).
- Onboarding tutorial runs in the training range with tappable hints.

## 7. Screen inventory (M5)

Splash (studio logo + rotating weapon) → Loading (tips + progress) →
Main menu (3D pedestal lobby, swipe tabs: Play / Armory / Missions / Battle
Pass / Shop / Friends / Clan / Settings) → Lobby & room code → Match HUD →
Post-match (MVP animation, stats, streaks) → Settings.

## 8. ملخّص بالعربية

هوية بصرية سوداء نيونية: خلفية شبه سوداء، لون سماوي للأزرار والتصويب،
أرجواني للطاقة، ذهبي للإنجازات. الأزرار زجاجية بحواف دائرية، كل ضغطة
تهتز وتأتي مع وهج ضوئي، والواجهة تدعم العربية وال RTL بالكامل مع مساحات
لمس لا تقل عن 48 نقطة.
