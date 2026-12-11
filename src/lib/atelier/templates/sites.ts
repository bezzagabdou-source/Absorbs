/**
 * NEXUS ATELIER · مصنع المواقع والمشاريع (deterministic, no LLM needed)
 * ---------------------------------------------------------------------------
 * يُنتج حزمة ملفات كاملة جاهزة للتنزيل/النشر:
 *   landing  → index.html + styles.css + app.js + README.md
 *   dashboard→ dashboard.html (بطاقات KPI + رسوم Canvas حقيقية)
 *   api      → README + openapi.yaml + server.ts (Hono) + schema.sql
 *   next     → مشروع Next.js مصغّر (layout/page/components/README)
 *   docs     → صفحة وثائق
 */

export type SiteSpec = {
  title: string;
  tagline: string;
  accent: string;
  lang: "ar" | "fr" | "en";
  brand?: string;
  features?: { icon: string; title: string; body: string }[];
  pricing?: { name: string; price: string; period: string; items: string[]; hot?: boolean }[];
  faq?: { q: string; a: string }[];
  cta?: string;
};

export type SiteFile = { path: string; content: string; kind: "html" | "md" | "json" | "txt" | "csv" };

const dirAttr = (lang: SiteSpec["lang"]) => (lang === "ar" ? "rtl" : "ltr");

function baseCss(accent: string): string {
  return `:root{
  --bg:#181816; --panel:#22211f; --panel-2:#2a2926; --line:rgba(243,243,238,.1);
  --ink:#f3f3ee; --muted:#b0ad9e; --accent:${accent}; --accent-2:${accent}22;
  --gold:#fbbf24; --radius:18px;
}
*{box-sizing:border-box}html{scroll-behavior:smooth}
body{margin:0;background:var(--bg);color:var(--ink);font-family:system-ui,"Segoe UI",Tahoma,"Noto Kufi Arabic",sans-serif;line-height:1.7}
img{max-width:100%}
.wrap{max-width:1120px;margin:0 auto;padding:0 22px}
nav{position:sticky;top:0;z-index:40;backdrop-filter:blur(14px);background:#181816cc;border-bottom:1px solid var(--line)}
nav .wrap{display:flex;align-items:center;justify-content:space-between;height:64px}
.brand{font-weight:900;letter-spacing:1px;font-size:19px;display:flex;gap:10px;align-items:center;text-decoration:none;color:var(--ink)}
.brand i{width:30px;height:30px;border-radius:10px;display:grid;place-items:center;background:linear-gradient(135deg,var(--accent),var(--gold));font-style:normal;color:#181816;font-size:15px}
.links{display:flex;gap:22px}.links a{color:var(--muted);text-decoration:none;font-size:14px}.links a:hover{color:var(--ink)}
.btn{display:inline-flex;align-items:center;gap:8px;border-radius:999px;padding:11px 22px;font-weight:800;text-decoration:none;border:0;cursor:pointer;font-size:15px}
.btn.pri{background:var(--accent);color:#181816;box-shadow:0 10px 30px -10px var(--accent)}
.btn.ghost{border:1px solid var(--line);color:var(--ink);background:transparent}
.btn:active{transform:scale(.98)}
.hero{padding:88px 0 56px;position:relative;overflow:hidden}
.hero::before,.hero::after{content:"";position:absolute;width:520px;height:520px;border-radius:50%;filter:blur(90px);opacity:.28;z-index:-1}
.hero::before{background:var(--accent);top:-220px;inset-inline-start:-120px}
.hero::after{background:var(--gold);bottom:-260px;inset-inline-end:-120px;opacity:.18}
h1{font-size:clamp(30px,5vw,54px);line-height:1.25;margin:0 0 18px;letter-spacing:-.5px}
h1 span{background:linear-gradient(120deg,var(--accent),var(--gold));-webkit-background-clip:text;background-clip:text;color:transparent}
.sub{color:var(--muted);font-size:clamp(15px,2vw,19px);max-width:640px;margin:0 0 30px}
.hero .cta{display:flex;gap:12px;flex-wrap:wrap}
section{padding:56px 0}
h2{font-size:clamp(22px,3.4vw,34px);margin:0 0 10px}
.lead{color:var(--muted);margin:0 0 34px;max-width:640px}
.grid{display:grid;gap:16px}
.g3{grid-template-columns:repeat(auto-fit,minmax(240px,1fr))}
.g2{grid-template-columns:repeat(auto-fit,minmax(300px,1fr))}
.card{background:var(--panel);border:1px solid var(--line);border-radius:var(--radius);padding:22px;transition:.2s}
.card:hover{transform:translateY(-3px);border-color:color-mix(in srgb,var(--accent) 50%,transparent)}
.card .ico{width:42px;height:42px;border-radius:12px;display:grid;place-items:center;background:var(--accent-2);font-size:20px;margin-bottom:14px}
.card h3{margin:0 0 8px;font-size:17px}.card p{margin:0;color:var(--muted);font-size:14px}
.price{position:relative;display:flex;flex-direction:column}
.price .amount{font-size:34px;font-weight:900;margin:10px 0 2px}
.price.hot{border-color:var(--gold);box-shadow:0 0 0 1px var(--gold),0 20px 60px -30px var(--gold)}
.price ul{list-style:none;margin:16px 0 22px;padding:0;display:grid;gap:9px;font-size:14px;color:var(--muted)}
.price li::before{content:"✓";color:var(--accent);font-weight:900;margin-inline-end:8px}
.faq{display:grid;gap:10px}
details{background:var(--panel);border:1px solid var(--line);border-radius:14px;padding:16px 18px}
summary{cursor:pointer;font-weight:700}details p{color:var(--muted);margin:10px 0 0;font-size:14px}
footer{border-top:1px solid var(--line);padding:34px 0;color:var(--muted);font-size:13px}
footer .wrap{display:flex;justify-content:space-between;gap:16px;flex-wrap:wrap}
.reveal{opacity:0;transform:translateY(18px);transition:.6s}.reveal.on{opacity:1;transform:none}
@media (max-width:720px){.links{display:none}.hero{padding:60px 0 40px}}
`;
}

function defaultFeatures(spec: SiteSpec): NonNullable<SiteSpec["features"]> {
  return spec.features?.length
    ? spec.features
    : [
        { icon: "⚡", title: "سرعة حقيقية", body: "أول رسم أقل من ثانية على شبكة متوسطة — بلا انتظار." },
        { icon: "🎯", title: "تركيز على النتيجة", body: "كل شاشة تقوم بمهمة واحدة بوضوح، بلا خيارات مربكة." },
        { icon: "🔒", title: "خصوصية أولًا", body: "بياناتك لا تُشارك مع أي طرف ثالث، وتحذفها متى شئت." },
        { icon: "🌍", title: "عربي أصيل", body: "تنسيق RTL سليم وواجهة تفهم الدارجة والعربية والفرنسية." },
        { icon: "📱", title: "جاهز للهاتف", body: "تجربة لمس مصممة أولًا للجوال ثم للحاسوب." },
        { icon: "🧩", title: "قابل للتوسع", body: "بنية نظيفة تسمح بإضافة الميزات دون إعادة كتابة." },
      ];
}

function defaultPricing(): NonNullable<SiteSpec["pricing"]> {
  return [
    { name: "مجاني", price: "0", period: "دائمًا", items: ["الميزات الأساسية", "استخدام شخصي", "دعم عبر الأسئلة الشائعة"] },
    { name: "احترافي", price: "990 دج", period: "/شهر", hot: true, items: ["كل الميزات", "أولوية دعم", "تصدير كامل", "بلا علامتنا"] },
    { name: "فريق", price: "2900 دج", period: "/شهر", items: ["حتى 10 أعضاء", "أدوار وصلاحيات", "فواتير", "دعم مخصص"] },
  ];
}

function defaultFaq(): NonNullable<SiteSpec["faq"]> {
  return [
    { q: "هل يعمل على الهاتف؟", a: "نعم، الواجهة مصممة للجوال أولًا وتعمل على كل المتصفحات الحديثة." },
    { q: "هل أحتاج حسابًا؟", a: "لا لاستخدام الأساسيات. الحساب يفتح المزامنة والميزات الاحترافية." },
    { q: "هل بياناتي آمنة؟", a: "نعم — لا نبيع أي بيانات، ويمكنك حذف حسابك وبياناتك نهائيًا متى شئت." },
  ];
}

export function landingSite(spec: SiteSpec): SiteFile[] {
  const f = defaultFeatures(spec);
  const prices = spec.pricing?.length ? spec.pricing : defaultPricing();
  const faqs = spec.faq?.length ? spec.faq : defaultFaq();
  const cta = spec.cta ?? "ابدأ الآن";
  const html = `<!doctype html>
<html lang="${spec.lang}" dir="${dirAttr(spec.lang)}">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="description" content="${spec.tagline}">
<meta property="og:title" content="${spec.title}"><meta property="og:description" content="${spec.tagline}">
<title>${spec.title}</title>
<link rel="stylesheet" href="styles.css">
</head>
<body>
<nav><div class="wrap">
  <a class="brand" href="#"><i>✦</i>${spec.title}</a>
  <div class="links">
    <a href="#features">الميزات</a><a href="#pricing">الأسعار</a><a href="#faq">أسئلة</a>
  </div>
  <a class="btn pri" href="#start">${cta}</a>
</div></nav>

<header class="hero"><div class="wrap">
  <h1>${spec.title} — <span>${spec.tagline}</span></h1>
  <p class="sub">${spec.brand ?? "أنجز ما يهم، بسرعة وبساطة. بلا تعقيد، بلا تشتيت."}</p>
  <div class="cta">
    <a class="btn pri" href="#start" id="start">${cta}</a>
    <a class="btn ghost" href="#features">تعرّف أكثر</a>
  </div>
</div></header>

<section id="features"><div class="wrap">
  <h2>لماذا ${spec.title}؟</h2>
  <p class="lead">مزايا حقيقية مبنية لتفيدك كل يوم.</p>
  <div class="grid g3">
    ${f.map((x) => `<div class="card reveal"><div class="ico">${x.icon}</div><h3>${x.title}</h3><p>${x.body}</p></div>`).join("\n    ")}
  </div>
</div></section>

<section id="pricing"><div class="wrap">
  <h2>أسعار واضحة</h2>
  <p class="lead">ابدأ مجانًا، وارتقِ حين تحتاج.</p>
  <div class="grid g3">
    ${prices.map((p) => `<div class="card price reveal${p.hot ? " hot" : ""}">
      <h3>${p.name}${p.hot ? " ⭐" : ""}</h3>
      <div class="amount">${p.price}</div><div style="color:var(--muted);font-size:13px">${p.period}</div>
      <ul>${p.items.map((i) => `<li>${i}</li>`).join("")}</ul>
      <a class="btn ${p.hot ? "pri" : "ghost"}" href="#start">اختر ${p.name}</a>
    </div>`).join("\n    ")}
  </div>
</div></section>

<section id="faq"><div class="wrap">
  <h2>أسئلة شائعة</h2>
  <div class="faq">
    ${faqs.map((x) => `<details class="reveal"><summary>${x.q}</summary><p>${x.a}</p></details>`).join("\n    ")}
  </div>
</div></section>

<section><div class="wrap" style="text-align:center">
  <h2>جاهز تبدأ؟</h2>
  <p class="lead" style="margin-inline:auto">لا تحتاج أكثر من دقيقة.</p>
  <a class="btn pri" href="#start">${cta}</a>
</div></section>

<footer><div class="wrap">
  <div>© ${new Date().getFullYear()} ${spec.title} — كل الحقوق محفوظة.</div>
  <div>صُنع بواسطة Nexus Atelier</div>
</div></footer>
<script src="app.js"></script>
</body></html>`;

  const js = `// تفاعل خفيف: ظهور عند التمرير + تَنَبّه للقائمة
const io = new IntersectionObserver((es) => {
  for (const e of es) if (e.isIntersecting) { e.target.classList.add('on'); io.unobserve(e.target); }
}, { threshold: .12 });
document.querySelectorAll('.reveal').forEach((el) => io.observe(el));

document.querySelectorAll('a[href^="#"]').forEach((a) => {
  a.addEventListener('click', (ev) => {
    const id = a.getAttribute('href');
    const el = id && id.length > 1 ? document.querySelector(id) : null;
    if (el) { ev.preventDefault(); el.scrollIntoView({ behavior: 'smooth' }); }
  });
});
`;

  const readme = `# ${spec.title}

> ${spec.tagline}

## تشغيل
افتح \`index.html\` في المتصفح مباشرة — لا بناء ولا تبعيات.

## نشر
- Vercel / Netlify: اسحب المجلد أو اربط المستودع.
- أي استضافة ثابتة: ارفع الملفات كما هي.

## تعديل
- الألوان: أعلى \`styles.css\` في \`:root\`.
- الأقسام: مباشرة في \`index.html\`.
- النصوص العربية/الإنجليزية: ابحث في \`index.html\`.

## هيكل
\`\`\`
index.html   الصفحة
styles.css   التصميم (RTL + داكن)
app.js       تفاعل خفيف
README.md    هذا الملف
\`\`\`
`;

  return [
    { path: "site/index.html", content: html, kind: "html" },
    { path: "site/styles.css", content: baseCss(spec.accent), kind: "txt" },
    { path: "site/app.js", content: js, kind: "txt" },
    { path: "site/README.md", content: readme, kind: "md" },
  ];
}

/* ─────────────────────────── Dashboard ─────────────────────────── */

export function dashboardSite(spec: SiteSpec): SiteFile[] {
  const html = `<!doctype html><html lang="${spec.lang}" dir="${dirAttr(spec.lang)}"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>${spec.title} · لوحة</title>
<style>
 ${baseCss(spec.accent)}
 .kpis{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:14px;margin:26px 0}
 .kpi{background:var(--panel);border:1px solid var(--line);border-radius:16px;padding:18px}
 .kpi b{font-size:26px;display:block}.kpi span{color:var(--muted);font-size:13px}
 .kpi .up{color:#4ade80;font-size:12px}.kpi .down{color:#f87171;font-size:12px}
 .charts{display:grid;grid-template-columns:repeat(auto-fit,minmax(300px,1fr));gap:16px}
 .card canvas{width:100%;height:220px}
 table{width:100%;border-collapse:collapse;font-size:14px;margin-top:14px}
 th,td{padding:10px 12px;text-align:start;border-bottom:1px solid var(--line)}
 th{color:var(--muted);font-weight:600;font-size:12px;text-transform:uppercase;letter-spacing:.5px}
</style></head><body>
<nav><div class="wrap"><a class="brand" href="#"><i>✦</i>${spec.title}</a><div class="links"><a href="#">نظرة عامة</a><a href="#">تقارير</a><a href="#">إعدادات</a></div><a class="btn pri" href="#">تصدير CSV</a></div></nav>
<div class="wrap">
  <h1 style="margin-top:34px">${spec.tagline}</h1>
  <p class="lead">آخر تحديث: الآن · بيانات تجريبية مولّدة محليًا</p>
  <div class="kpis" id="kpis"></div>
  <div class="charts">
    <div class="card"><h3>الإيرادات (14 يومًا)</h3><canvas id="line"></canvas></div>
    <div class="card"><h3>المصادر</h3><canvas id="bars"></canvas></div>
  </div>
  <div class="card" style="margin-top:16px"><h3>آخر الطلبات</h3>
    <table><thead><tr><th>#</th><th>العميل</th><th>المبلغ</th><th>الحالة</th><th>التاريخ</th></tr></thead><tbody id="rows"></tbody></table>
  </div>
</div>
<script>
const seed = (n) => { let s = n; return () => (s = (s * 16807) % 2147483647) / 2147483647; };
const rnd = seed(42);
const days = Array.from({length:14}, (_,i) => 14 - i);
const revenue = days.map(() => Math.round(20000 + rnd() * 60000));
const sources = [['مباشر', 42], ['إعلانات', 27], ['بحث', 18], ['إحالات', 13]];
const kpis = [
  ['إجمالي الإيرادات', revenue.reduce((a,b)=>a+b,0).toLocaleString('ar-DZ') + ' دج', '+12.4%', true],
  ['المستخدمون', '8,214', '+5.1%', true],
  ['التحويل', '3.8%', '+0.6%', true],
  ['الارتداد', '21%', '-2.3%', false],
];
document.getElementById('kpis').innerHTML = kpis.map(([k,v,d,up]) =>
  '<div class="kpi"><span>'+k+'</span><b>'+v+'</b><span class="'+(up?'up':'down')+'">'+d+'</span></div>').join('');

function setup(cv, h) {
  const dpr = Math.min(devicePixelRatio||1, 2);
  cv.width = cv.clientWidth * dpr; cv.height = h * dpr;
  const x = cv.getContext('2d'); x.setTransform(dpr,0,0,dpr,0,0);
  return { x, w: cv.clientWidth, h };
}
function line() {
  const { x, w, h } = setup(document.getElementById('line'), 220);
  const max = Math.max(...revenue), pad = 30;
  x.strokeStyle = 'rgba(243,243,238,.08)'; x.lineWidth = 1;
  for (let i = 0; i <= 4; i++) { const y = pad + (h-2*pad) * i/4; x.beginPath(); x.moveTo(pad, y); x.lineTo(w-pad, y); x.stroke(); }
  x.beginPath(); x.strokeStyle = getComputedStyle(document.body).getPropertyValue('--accent') || '#d97757';
  x.lineWidth = 2.5; x.lineJoin = 'round';
  revenue.forEach((v, i) => {
    const px = pad + (w-2*pad) * i/(revenue.length-1);
    const py = h - pad - (h-2*pad) * v/max;
    i ? x.lineTo(px, py) : x.moveTo(px, py);
  });
  x.stroke();
  x.lineTo(w-pad, h-pad); x.lineTo(pad, h-pad); x.closePath();
  const g = x.createLinearGradient(0, 0, 0, h);
  g.addColorStop(0, 'rgba(217,119,87,.35)'); g.addColorStop(1, 'rgba(217,119,87,0)');
  x.fillStyle = g; x.fill();
}
function bars() {
  const { x, w, h } = setup(document.getElementById('bars'), 220);
  const max = Math.max(...sources.map(s => s[1])), pad = 40, bw = (w - 2*pad) / sources.length * .55;
  sources.forEach(([name, v], i) => {
    const bh = (h - 2*pad) * v/max, bx = pad + (w-2*pad) * (i+.5)/sources.length - bw/2;
    x.fillStyle = i === 0 ? '#fbbf24' : '#d97757';
    x.beginPath(); x.roundRect(bx, h - pad - bh, bw, bh, 6); x.fill();
    x.fillStyle = '#b0ad9e'; x.font = '12px system-ui'; x.textAlign = 'center';
    x.fillText(name, bx + bw/2, h - pad + 18);
    x.fillStyle = '#f3f3ee'; x.fillText(v + '%', bx + bw/2, h - pad - bh - 8);
  });
}
const names = ['أمين', 'سارة', 'يوسف', 'ليلى', 'كريم', 'نور', 'رضا', 'مريم'];
document.getElementById('rows').innerHTML = Array.from({length:6}, (_,i) => {
  const amt = Math.round(1500 + rnd() * 9000);
  const st = ['مكتمل','قيد المعالجة','مكتمل','ملغى'][i % 4];
  return '<tr><td>'+(1001+i)+'</td><td>'+names[i]+'</td><td>'+amt.toLocaleString('ar-DZ')+' دج</td><td>'+st+'</td><td>2026-12-'+String(11-i).padStart(2,'0')+'</td></tr>';
}).join('');
line(); bars(); addEventListener('resize', () => { line(); bars(); });
</script></body></html>`;
  return [
    { path: "dashboard/index.html", content: html, kind: "html" },
    { path: "dashboard/README.md", content: `# ${spec.title} · لوحة\n\nافتح \`index.html\` مباشرة. البيانات تجريبية مولّدة ببذرة ثابتة (نفس النتيجة كل مرة) — استبدل مصفوفة \`revenue\` و\`sources\` بنداء fetch حقيقي.\n`, kind: "md" },
  ];
}

/* ─────────────────────────── API scaffold ─────────────────────────── */

export function apiScaffold(spec: SiteSpec): SiteFile[] {
  const readme = `# ${spec.title} API

> ${spec.tagline}

## تشغيل
\`\`\`bash
npm i
npx tsx server.ts   # http://localhost:8787
\`\`\`

## نقاط النهاية
| Method | Path | الوصف |
|---|---|---|
| GET | /health | فحص حياة |
| GET | /v1/items | قائمة (مصفحة) |
| POST | /v1/items | إنشاء |
| GET | /v1/items/:id | عنصر |
| PATCH | /v1/items/:id | تعديل |
| DELETE | /v1/items/:id | حذف |

## مصادقة
\`Authorization: Bearer <API_KEY>\` — مفتاح واحد للتجربة في \`API_KEY\` env.

## أخطاء
| كود | متى |
|---|---|
| 400 | مدخل غير صالح |
| 401 | مفتاح مفقود/خاطئ |
| 404 | غير موجود |
| 429 | تجاوز حد المعدل |
`;
  const openapi = `openapi: 3.1.0
info:
  title: ${spec.title} API
  version: 1.0.0
  description: ${spec.tagline}
servers:
  - url: https://your-domain.com
paths:
  /health:
    get:
      summary: Health
      responses: { "200": { description: OK } }
  /v1/items:
    get:
      summary: List items
      parameters:
        - { name: limit, in: query, schema: { type: integer, maximum: 100, default: 20 } }
        - { name: cursor, in: query, schema: { type: string } }
      responses: { "200": { description: OK } }
    post:
      summary: Create item
      requestBody:
        required: true
        content:
          application/json:
            schema:
              type: object
              required: [name]
              properties:
                name: { type: string, minLength: 1, maxLength: 120 }
                data: { type: object }
      responses: { "201": { description: Created }, "400": { description: Bad input } }
`;
  const server = `/**
 * ${spec.title} API — Hono on Node
 * - تحقق مدخلات يدوي خفيف (بلا Zod حتى تثبيت العقد)
 * - حدود معدل في الذاكرة (استبدلها بـ Upstash/Redis في الإنتاج)
 */
import { Hono } from "hono";
import { serve } from "@hono/node-server";

type Item = { id: string; name: string; data: Record<string, unknown>; created_at: string };
const items = new Map<string, Item>();
const hits = new Map<string, { n: number; reset: number }>();
const API_KEY = process.env.API_KEY ?? "dev-key";

const app = new Hono();

app.use("*", async (c, next) => {
  const ip = c.req.header("x-forwarded-for") ?? "local";
  const now = Date.now();
  const h = hits.get(ip) ?? { n: 0, reset: now + 60_000 };
  if (now > h.reset) { h.n = 0; h.reset = now + 60_000; }
  h.n++;
  hits.set(ip, h);
  if (h.n > 120) return c.json({ error: "RATE_LIMITED" }, 429);
  return next();
});

const auth = async (c: { req: { header: (k: string) => string | undefined } }, next: () => Promise<void>) => {
  const key = (c.req.header("authorization") ?? "").replace(/^Bearer\\s+/i, "");
  if (key !== API_KEY) return new Response(JSON.stringify({ error: "UNAUTHORIZED" }), { status: 401 });
  await next();
};

const uid = () => Math.random().toString(36).slice(2, 10);

app.get("/health", (c) => c.json({ ok: true, ts: Date.now() }));

app.use("/v1/*", auth as never);
app.get("/v1/items", (c) => {
  const limit = Math.min(100, Number(c.req.query("limit") ?? 20) || 20);
  const all = [...items.values()].sort((a, b) => b.created_at.localeCompare(a.created_at));
  return c.json({ items: all.slice(0, limit), total: all.length });
});
app.post("/v1/items", async (c) => {
  const body = (await c.req.json().catch(() => null)) as { name?: unknown; data?: unknown } | null;
  const name = typeof body?.name === "string" ? body.name.trim() : "";
  if (!name || name.length > 120) return c.json({ error: "INVALID_NAME" }, 400);
  const item: Item = { id: uid(), name, data: (body?.data as Record<string, unknown>) ?? {}, created_at: new Date().toISOString() };
  items.set(item.id, item);
  return c.json(item, 201);
});
app.get("/v1/items/:id", (c) => {
  const item = items.get(c.req.param("id"));
  return item ? c.json(item) : c.json({ error: "NOT_FOUND" }, 404);
});
app.patch("/v1/items/:id", async (c) => {
  const item = items.get(c.req.param("id"));
  if (!item) return c.json({ error: "NOT_FOUND" }, 404);
  const body = (await c.req.json().catch(() => ({}))) as { name?: unknown; data?: unknown };
  if (typeof body.name === "string" && body.name.trim()) item.name = body.name.trim().slice(0, 120);
  if (body.data && typeof body.data === "object") item.data = body.data as Record<string, unknown>;
  return c.json(item);
});
app.delete("/v1/items/:id", (c) => {
  const ok = items.delete(c.req.param("id"));
  return ok ? c.json({ ok: true }) : c.json({ error: "NOT_FOUND" }, 404);
});

serve({ fetch: app.fetch, port: Number(process.env.PORT ?? 8787) }, (i) => console.log("listening", i.port));
`;
  const pkg = JSON.stringify(
    {
      name: spec.title.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "") + "-api",
      private: true,
      type: "module",
      scripts: { dev: "tsx watch server.ts", start: "tsx server.ts" },
      dependencies: { hono: "^4.6.0", "@hono/node-server": "^1.13.0", tsx: "^4.19.0" },
    },
    null,
    2,
  );
  return [
    { path: "api/README.md", content: readme, kind: "md" },
    { path: "api/openapi.yaml", content: openapi, kind: "txt" },
    { path: "api/server.ts", content: server, kind: "txt" },
    { path: "api/package.json", content: pkg, kind: "json" },
  ];
}

/* ─────────────────────────── Next scaffold ─────────────────────────── */

export function nextScaffold(spec: SiteSpec): SiteFile[] {
  const pkg = JSON.stringify(
    {
      name: spec.title.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, ""),
      private: true,
      scripts: { dev: "next dev", build: "next build", start: "next start" },
      dependencies: { next: "^16.0.0", react: "^19.0.0", "react-dom": "^19.0.0" },
      devDependencies: { typescript: "^5.6.0", "@types/react": "^19.0.0", tailwindcss: "^4.0.0" },
    },
    null,
    2,
  );
  return [
    { path: "app-next/package.json", content: pkg, kind: "json" },
    { path: "app-next/README.md", content: `# ${spec.title}\n\n\`\`\`bash\nnpm i && npm run dev\n\`\`\`\n\nصفحة واحدة جاهزة في \`app/page.tsx\` — أضف ميزاتك فوقها.\n`, kind: "md" },
    {
      path: "app-next/app/layout.tsx",
      content: `import type { Metadata } from "next";
import "./globals.css";

export const metadata: Metadata = {
  title: "${spec.title}",
  description: "${spec.tagline}",
};

export default function RootLayout({ children }: Readonly<{ children: React.ReactNode }>) {
  return (
    <html lang="${spec.lang}" dir="${dirAttr(spec.lang)}">
      <body>{children}</body>
    </html>
  );
}
`,
      kind: "txt",
    },
    {
      path: "app-next/app/page.tsx",
      content: `export default function Home() {
  return (
    <main className="mx-auto max-w-5xl px-6 py-24">
      <h1 className="text-4xl font-black md:text-6xl">${spec.title}</h1>
      <p className="mt-4 max-w-2xl text-lg opacity-70">${spec.tagline}</p>
      <a className="mt-8 inline-block rounded-full bg-[${spec.accent}] px-7 py-3 font-bold text-black" href="#">
        ${spec.cta ?? "ابدأ الآن"}
      </a>
    </main>
  );
}
`,
      kind: "txt",
    },
    {
      path: "app-next/app/globals.css",
      content: `@import "tailwindcss";\n\nbody { background: #181816; color: #f3f3ee; font-family: system-ui, Tahoma, sans-serif; }\n`,
      kind: "txt",
    },
  ];
}

/* ─────────────────────────── Docs ─────────────────────────── */

export function docsSite(spec: SiteSpec, sections: { title: string; body: string }[]): SiteFile[] {
  const html = `<!doctype html><html lang="${spec.lang}" dir="${dirAttr(spec.lang)}"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>${spec.title} · وثائق</title>
<style>${baseCss(spec.accent)}
.layout{display:grid;grid-template-columns:240px 1fr;gap:34px;padding:34px 0}
.side{position:sticky;top:90px;align-self:start}.side a{display:block;color:var(--muted);text-decoration:none;padding:7px 0;font-size:14px}
.side a:hover{color:var(--accent)}
main h2{margin-top:46px;border-top:1px solid var(--line);padding-top:28px}
main h2:first-child{border:0;margin-top:0}
code,pre{background:var(--panel-2);border-radius:10px;padding:2px 7px;font-family:ui-monospace,Menlo,monospace;font-size:13px}
pre{padding:16px;overflow:auto;border:1px solid var(--line)}
@media(max-width:820px){.layout{grid-template-columns:1fr}.side{display:none}}
</style></head><body>
<nav><div class="wrap"><a class="brand" href="#"><i>✦</i>${spec.title}</a><a class="btn ghost" href="index.html">← الموقع</a></div></nav>
<div class="wrap layout">
<aside class="side">${sections.map((s, i) => `<a href="#s${i}">${s.title}</a>`).join("")}</aside>
<main>${sections.map((s, i) => `<h2 id="s${i}">${s.title}</h2>${s.body}`).join("\n")}</main>
</div></body></html>`;
  return [
    { path: "site/docs.html", content: html, kind: "html" },
    { path: "site/docs.md", content: `# ${spec.title} — وثائق\n\n` + sections.map((s) => `## ${s.title}\n\n${s.body}\n`).join("\n"), kind: "md" },
  ];
}

/* ─────────────────────────── اختيار حسب البريف ─────────────────────────── */

export function siteFilesForKind(kind: string, spec: SiteSpec, sections: { title: string; body: string }[] = []): SiteFile[] {
  switch (kind) {
    case "dashboard":
      return dashboardSite(spec);
    case "api":
      return apiScaffold(spec);
    case "next":
      return nextScaffold(spec);
    case "docs":
      return docsSite(spec, sections);
    default:
      return landingSite(spec);
  }
}
