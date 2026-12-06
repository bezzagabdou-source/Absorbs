const views = ["home", "lessons", "terms", "people", "faq", "exams", "quiz", "method", "map"];
const labels = {
  home: "البداية", lessons: "الدروس", terms: "المصطلحات", people: "الشخصيات",
  faq: "المتكرر", exams: "النماذج", quiz: "تدريب", method: "منهج 20", map: "الخريطة"
};
const done = () => { try { return JSON.parse(localStorage.getItem("qahwa-done") || "[]"); } catch { return []; } };
const saveDone = (id) => {
  const d = new Set(done()); d.add(id);
  localStorage.setItem("qahwa-done", JSON.stringify([...d]));
};
const esc = (s) => String(s).replace(/[&<>]/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;" }[c]));

function go(v) { location.hash = "#/" + v; }
function hashParts() {
  const raw = (location.hash || "#/home").slice(2);
  return raw.split("/");
}
function route() {
  const [view, id] = hashParts();
  const root = document.getElementById("view");
  document.querySelectorAll(".side [data-go], .tabbar [data-go]").forEach((b) => b.classList.toggle("active", b.dataset.go === view));
  const fn = ({ home, lessons, lesson, terms, people, faq, exams, exam, quiz, method, map, sheets })[view] || home;
  root.innerHTML = fn(id);
  root.querySelectorAll("[data-go]").forEach((b) => b.onclick = () => go(b.dataset.go));
  bindExtra(view, id);
  window.scrollTo(0, 0);
}

function home() {
  const n = done().length;
  const pct = Math.round((n / Q.lessons.length) * 100);
  return `
  <section class="hero">
    <div class="hero-copy">
      <span class="kicker">فصل أول فقط · 2026–2027 · 2 ثانوي آداب وفلسفة</span>
      <h1>قهيوة</h1>
      <p class="lead">مراجعة تاريخ وجغرافيا لاختبار الفصل الأول. تعريفات كما تُنقَّط، تواريخ لا تُخلط، وفقرة جاهزة لكل وضعية. الهدف: 20/20 فيما دُرّس هذا الثلاثي، لا في منهاج السنة كلها.</p>
      <div class="progress" style="margin:14px 0"><span style="width:${pct}%"></span></div>
      <p class="muted">جهزت ${n} من ${Q.lessons.length} دروس</p>
      <div class="row noprint">
        <button class="btn" data-go="lessons">ابدأ الدروس</button>
        <button class="btn green" data-go="quiz">تدريب سريع</button>
        <button class="btn alt" data-go="exams">نماذج الاختبار</button>
      </div>
    </div>
    <img src="img/hero.jpg" alt="قهوة ومراجعة" onerror="this.remove()">
  </section>
  <div class="stats">
    <div class="stat"><b>9</b><span>وضعيات الفصل</span></div>
    <div class="stat"><b>40</b><span>مصطلحاً حرفياً</span></div>
    <div class="stat"><b>15</b><span>شخصية</span></div>
    <div class="stat"><b>2</b><span>نموذجان بالتصحيح</span></div>
  </div>
  <div class="grid g2">
    <article class="card">
      <h3>داخل الاختبار</h3>
      <p>تاريخ: الحركة الاستعمارية، السياسة في إفريقيا وآسيا، الكفاح التحرري، ثم احتلال الجزائر وسياسته إن أنهاهما القسم.</p>
      <p>جغرافيا: المجال، السكان والوسط، الموقع الجيوسياسي. بطاقة التنمية اختيارية.</p>
    </article>
    <article class="card">
      <h3>خارج هذا الثلاثي — لا تضيّع الوقت</h3>
      <p>الحربان العالميتان، تفاصيل الحركة الوطنية بعد 1926 إن لم تُدرَّس، ووحدة التباين الإقليمي كاملة. مكانها الفصلان التاليان.</p>
      <p class="muted">الملخص مطابق لوضعيات الكتاب والتدرج الأدبي، والأسئلة معاد صياغتها على نمط الفروض المتكررة وليست نسخاً من ورقة مؤسسة.</p>
    </article>
  </div>
  <article class="card" style="margin-top:14px">
    <h3>خطة 7 أيام</h3>
    <ol>
      <li>مصطلحات الوحدة 1 + بطاقات.</li>
      <li>فقرة الأسباب والطرق.</li>
      <li>أمثلة الكفاح وتواريخها.</li>
      <li>1830 وقوانين 1863 و1873 و1881.</li>
      <li>الأقاليم الثلاثة + توقيع الخريطة.</li>
      <li>الجيوسياسة وفخاخ الأوبيك والقمة.</li>
      <li>نموذج كامل ساعتين ثم التصحيح.</li>
    </ol>
  </article>`;
}

function lessons() {
  const d = new Set(done());
  return `<h2>دروس الفصل الأول</h2><p class="muted">اضغط الدرس. علّمه «تمت مراجعته» بعد أن تعيد الفقرة من دون نظر.</p>
  <div class="lesson-list">${Q.lessons.map((l, i) => `
    <article class="lesson" data-go="lesson/${l.id}">
      <div class="num">${i + 1}</div>
      <div><span class="tag ${l.sub}">${l.sub === "h" ? "تاريخ" : "جغرافيا"}</span>
      <h3>${esc(l.title)}</h3><p class="muted">${esc(l.unit)}</p></div>
      <span>${d.has(l.id) ? "✓" : "←"}</span>
    </article>`).join("")}</div>`;
}

function lesson(id) {
  const l = Q.lessons.find((x) => x.id === id) || Q.lessons[0];
  const y = (l.yt || []).map((v) => `
    <a class="yt" href="${v.u}" target="_blank" rel="noopener">
      ${v.id ? `<img src="https://i.ytimg.com/vi/${v.id}/hqdefault.jpg" alt="">` : `<img src="img/hero.jpg" alt="">`}
      <div><b>${esc(v.t)}</b><p class="muted">يفتح يوتيوب في لسان جديد</p></div>
    </a>`).join("");
  return `<button class="btn alt noprint" data-go="lessons">رجوع</button>
  <p><span class="tag ${l.sub}">${esc(l.unit)}</span></p>
  <h2>${esc(l.title)}</h2>
  <div class="callout"><b>الإشكالية:</b> ${esc(l.ask)}</div>
  <div class="blocks">${l.html}</div>
  <h3>شرح بالفيديو</h3>${y}
  <div class="row noprint"><button class="btn green" id="mark">تمت مراجعته</button>
  <button class="btn alt" onclick="print()">طباعة الدرس</button></div>`;
}

function cards(list, key) {
  const i = Number(sessionStorage.getItem(key) || 0) % list.length;
  const [t, d] = list[i];
  return `<h2>${key === "ti" ? "مصطلحات تُنقط" : "شخصيات تُنقط"}</h2>
  <p class="muted">${i + 1} / ${list.length} — اضغط البطاقة للجواب</p>
  <article class="card flash" id="flip"><h3>${esc(t)}</h3><p id="back" class="hidden-ans">${esc(d)}</p></article>
  <div class="controls noprint" style="margin-top:12px">
    <button class="btn alt" id="prev">السابق</button>
    <button class="btn" id="show">أظهر</button>
    <button class="btn green" id="next">التالي</button>
  </div>`;
}
function bindCards(list, key) {
  const root = document.getElementById("view");
  const show = () => root.querySelector("#back").classList.add("show");
  root.querySelector("#flip").onclick = show;
  root.querySelector("#show").onclick = show;
  const move = (n) => {
    const i = (Number(sessionStorage.getItem(key) || 0) + n + list.length) % list.length;
    sessionStorage.setItem(key, i);
    route();
  };
  root.querySelector("#next").onclick = () => move(1);
  root.querySelector("#prev").onclick = () => move(-1);
}
function terms() { return cards(Q.terms, "ti"); }
function people() { return cards(Q.people, "pi"); }

function faq() {
  return `<h2>أسئلة تتكرر في الفروض</h2><div class="grid">${Q.faqs.map(([q, a], i) => `
    <article class="faq"><h3>${i + 1}. ${esc(q)}</h3><p>${esc(a)}</p></article>`).join("")}</div>`;
}

function exams() {
  return `<h2>نماذج الفصل الأول</h2>
  <p class="muted">ورقتان بأسلوب الاختبار الرسمي وأسئلة من الأنماط المتكررة، مع سلم تصحيح. أخفِ الجواب وجرّب ساعتين.</p>
  <div class="grid g2">${Q.exams.map((e) => `
    <article class="card"><h3>${esc(e.title)}</h3><p>${esc(e.time)} · 20 نقطة</p>
    <button class="btn" data-go="exam/${e.id}">افتح الورقة</button></article>`).join("")}</div>`;
}
function exam(id) {
  const e = Q.exams.find((x) => x.id === id) || Q.exams[0];
  return `<button class="btn alt noprint" data-go="exams">رجوع</button>
  <article class="sheet">${e.paper}
  <div class="noprint row"><button class="btn green" id="showc">أظهر التصحيح</button><button class="btn alt" onclick="print()">طباعة</button></div>
  <div id="corr" class="hidden-ans"><h3>التصحيح وسلم التنقيط</h3>${e.corr}</div></article>`;
}

let qi = 0, score = 0, locked = false;
function quiz() {
  const item = Q.quiz[qi];
  return `<h2>تدريب الفخاخ</h2><p class="muted">سؤال ${qi + 1} من ${Q.quiz.length} · النتيجة ${score}</p>
  <article class="qcard"><h3>${esc(item.q)}</h3>
  ${item.c.map((c, i) => `<button class="choice" data-i="${i}">${esc(c)}</button>`).join("")}
  <p id="why" class="hidden-ans"></p></article>
  <div class="row noprint"><button class="btn" id="nq">التالي</button><button class="btn alt" id="reset">من الأول</button></div>`;
}
function bindQuiz() {
  const item = Q.quiz[qi];
  document.querySelectorAll(".choice").forEach((b) => b.onclick = () => {
    if (locked) return; locked = true;
    const i = Number(b.dataset.i);
    document.querySelectorAll(".choice").forEach((x, idx) => {
      if (idx === item.a) x.classList.add("good");
      if (idx === i && i !== item.a) x.classList.add("bad");
    });
    if (i === item.a) score++;
    const w = document.getElementById("why");
    w.textContent = item.why;
    w.classList.add("show");
  });
  document.getElementById("nq").onclick = () => {
    qi = (qi + 1) % Q.quiz.length; locked = false; if (qi === 0) score = 0; route();
  };
  document.getElementById("reset").onclick = () => { qi = 0; score = 0; locked = false; route(); };
}

function method() {
  return `<h2>منهج العلامة الكاملة</h2>
  <div class="grid g2">
    <article class="card"><h3>جزء المصطلحات</h3><p>سطران أو ثلاثة: تعريف + تاريخ أو مثال. لا مقالة. إذا نسيت التاريخ فاكتب التعريف الدقيق ولا تخترع سنة.</p></article>
    <article class="card"><h3>الشخصية</h3><p>صفة + ميدان + فعل + تاريخ واحد. «مجاهد كبير» وحدها صفر.</p></article>
    <article class="card"><h3>التحرير</h3><p>مقدمة بسطرين تنتهي بسؤال. عرض بثلاث فقرات قصيرة مربوطة بالسند. خاتمة حكم لا شعار. 10–14 سطراً دقيقة أفضل من صفحتين عامتين.</p></article>
    <article class="card"><h3>الخريطة</h3><p>اكتب الاسم بخط واضح بجانب الرمز، لا فوق البحر إن كان المكان يابسة. راجع الاتجاه: تونس يمين الصفحة في الخريطة الموجهة شمالاً لأننا في العربية نضع الشرق يميناً... انتبه: في الورقة شمال الخريطة للأعلى، فتونس شرق العاصمة، والمغرب غربها.</p></article>
  </div>
  <article class="card" style="margin-top:14px"><h3>قسم الوقت</h3>
  <p>35 د مصطلحات وشخصيات · 20 د خريطة أو جدول · 25 د تحرير التاريخ · 25 د تحرير الجغرافيا · 15 د مراجعة التواريخ التي شككت فيها.</p></article>`;
}

function map() {
  return `<h2>توقيع سريع</h2>
  <p class="muted">خريطة تعليمية مبسطة. اضغط النقطة. في الاختبار الورقة أدق، والمهارة نفسها: الجهة ثم الموضع.</p>
  <div class="map-wrap"><svg viewBox="0 0 360 460">
    <rect width="360" height="460" fill="#f8f1e6"/>
    <path d="M78 78 L250 62 L268 92 L248 130 L270 190 L246 250 L220 340 L150 390 L96 360 L58 280 L70 190 L52 120 Z" fill="#f0d8b8" stroke="#6f4e37" stroke-width="2"/>
    <path d="M70 150 L250 138 L246 168 L72 176 Z" fill="#d7e7c9"/>
    <path d="M74 176 L246 168 L250 210 L78 214 Z" fill="#ead7a2"/>
    <text x="150" y="164" font-size="12">التلي</text>
    <text x="140" y="198" font-size="12">الهضاب</text>
    <text x="150" y="280" font-size="12">الصحراء</text>
    ${dots()}
  </svg></div>
  <p id="mapmsg" class="callout">اختر نقطة.</p>
  <ul>
    <li>شرقاً تونس وليبيا، غرباً المغرب والصحراء الغربية، جنوباً النيجر ومالي وموريتانيا، شمالاً المتوسط.</li>
    <li>جرجرة في التلي الأوسط، الأوراس في الشرق الداخلي، الهقار في الجنوب، العرق الشرقي شرق الوسط الصحراوي، الشلف من الغرب نحو الساحل الأوسط.</li>
  </ul>`;
}
function dots() {
  const p = [
    [168, 118, "الجزائر العاصمة"], [108, 128, "وهران"], [214, 132, "قسنطينة"], [236, 124, "عنابة"],
    [186, 112, "جرجرة"], [210, 168, "الأوراس"], [168, 330, "الهقار"], [214, 250, "العرق الشرقي"],
    [150, 136, "واد الشلف"], [250, 70, "تونس"], [70, 140, "المغرب"]
  ];
  return p.map(([x, y, n]) => `<g class="dot" data-n="${n}"><circle cx="${x}" cy="${y}" r="6" fill="#a33b32"/><text x="${x + 8}" y="${y - 6}" font-size="11">${n}</text></g>`).join("");
}

function sheets() {
  const shots = [
    ["img/sheets/section.png", "مقطع الشمال–الجنوب: التل، الهضاب، الصحراء. الشمال 16% من المساحة والجنوب نحو 84%. المصدر: سند تعليمي متداول."],
    ["img/sheets/population.png", "توزيع السكان: أغلب الناس في شريط ضيق، والجنوب واسع وقليل السكان. في الاختبار انقل أرقام السند المعطى. المصدر: خريطة مدرسية منشورة للطلبة."],
    ["img/sheets/relief.jpg", "تضاريس الجزائر من البحر إلى الهقار. ويكيميديا كومنز، خريطة تضاريس حرة."],
    ["img/sheets/expansion.png", "امتداد النفوذ الفرنسي 1830 ثم الداخل. المدن بالعربية. ويكيميديا."]
  ];
  return `<h2>ملخصات مصورة</h2>
  <p class="muted">تبويب الحفظ البصري. البطاقات تحت فيها كل أساسيات الفصل الأول بصيغة تُراجع في دقائق. الصور المحمّلة من الويب تحتها، اضغط للتكبير.</p>
  <div class="row noprint">
    <button class="btn" id="printsheet" type="button">اطبع ورقة الـ 20</button>
    <button class="btn alt" data-go="quiz">درّب الفخاخ</button>
  </div>
  <h3>ورقة واحدة: كل ما يرفع العلامة</h3>
  <div class="grid g2" id="master">
    <article class="poster">
      <p class="stamp">تاريخ · احفظ الرقم مع الحدث لا مع جاره</p>
      <h3>التواريخ التي تُنقط</h3>
      <div class="chips">
        <span class="pill"><b>16 ماي 1916</b> سايكس-بيكو</span>
        <span class="pill"><b>2 نوفمبر 1917</b> بلفور</span>
        <span class="pill"><b>1884–1885</b> برلين</span>
        <span class="pill"><b>12 ماي 1881</b> باردو</span>
        <span class="pill"><b>30 مارس 1912</b> فاس</span>
        <span class="pill"><b>29 أفريل 1827</b> المروحة</span>
        <span class="pill"><b>14 جوان 1830</b> سيدي فرج</span>
        <span class="pill"><b>19 جوان 1830</b> سطاوالي</span>
        <span class="pill"><b>5 جويلية 1830</b> سقوط العاصمة</span>
        <span class="pill"><b>22 جويلية 1834</b> الإلحاق</span>
        <span class="pill"><b>7 ديسمبر 1830</b> الأوقاف</span>
        <span class="pill"><b>27 نوفمبر 1832</b> بيعة الأمير</span>
        <span class="pill"><b>26 فيفري 1834</b> ديميشال</span>
        <span class="pill"><b>30 ماي 1837</b> التافنة</span>
        <span class="pill"><b>23 ديسمبر 1847</b> الاستسلام</span>
        <span class="pill"><b>22 أفريل 1863</b> تفكيك العرش</span>
        <span class="pill"><b>26 جويلية 1873</b> وارنييه</span>
        <span class="pill"><b>28 جوان 1881</b> الأهالي</span>
        <span class="pill"><b>15 أوت 1947</b> استقلال الهند</span>
        <span class="pill"><b>7 ماي 1954</b> ديان بيان فو</span>
        <span class="pill"><b>16 سبتمبر 1931</b> إعدام عمر المختار</span>
      </div>
    </article>
    <article class="poster">
      <p class="stamp">فخاخ · خلطها يسقط النقطة</p>
      <h3>لا تخلط هذه الأزواج</h3>
      <div class="pair">
        <div><b>الحماية</b><p>حاكم محلي شكلي. تونس 1881، المغرب 1912.</p></div>
        <div><b>الانتداب</b><p>صك عصبة الأمم. سوريا ولبنان / فلسطين والعراق.</p></div>
        <div><b>1863</b><p>فكك أراضي العرش. أرض، لا أشخاص.</p></div>
        <div><b>1873 ثم 1881</b><p>وارنييه فرنس الملكية. الأهالي قمع يومي.</p></div>
        <div><b>فلكي / جغرافي</b><p>خطوط الطول والعرض، ثم الجيران والبحر.</p></div>
        <div><b>استراتيجي / جيوسياسي</b><p>الممر والقواعد، ثم وزن الدولة وعلاقاتها.</p></div>
        <div><b>عرق / حمادة / رق / شط</b><p>رمل، صخر، حصى، منخفض مالح.</p></div>
        <div><b>تاهات / شيليا / لالة خديجة</b><p>أعلى الجزائر، أعلى الأطلس الصحراوي، أعلى جرجرة.</p></div>
      </div>
    </article>
    <article class="poster">
      <p class="stamp">جغرافيا · ثلاثة أقاليم في نظرة</p>
      <h3>من البحر إلى الهقار</h3>
      <div class="bar" aria-hidden="true">
        <i style="width:16%;background:#1b6b56">تل 16%</i>
        <i style="width:84%;background:#c4784a">صحراء نحو 84%</i>
      </div>
      <table>
        <tr><th></th><th>التلي</th><th>الهضاب</th><th>الصحراء</th></tr>
        <tr><td>المطر</td><td>متوسطي، الشرق أغزر</td><td>200–400 ملم</td><td>أقل من 200</td></tr>
        <tr><td>الناس</td><td>أغلب السكان</td><td>أقل</td><td>واحات ومدن المحروقات</td></tr>
        <tr><td>احفظ</td><td>جرجرة، متيجة، الشلف</td><td>الشطوط والحلفاء</td><td>عرق، حمادة، تاهات</td></tr>
      </table>
      <p class="muted">المساحة 2 381 741 كلم². الساحل المدرسي 1200 كلم. 58 ولاية منذ 2019.</p>
    </article>
    <article class="poster">
      <p class="stamp">تحرير · هذا الهيكل يأخذ 4/4</p>
      <h3>كيف تكتب وتنال العلامة</h3>
      <ol>
        <li>المصطلح: تعريف + تاريخ أو مثال. سطران. لا مقالة.</li>
        <li>الشخصية: صفة + فعل + تاريخ واحد + مكان.</li>
        <li>المقدمة: إطار بسطرين ثم سؤال الإشكالية.</li>
        <li>العرض: سببان أو طريقتان، كل واحدة بمثال.</li>
        <li>الخاتمة: حكم قصير، لا شعار عام.</li>
        <li>الخريطة: الاسم بجانب الرمز، تونس شرق وهران غرب.</li>
      </ol>
      <div class="callout ok">الأوبيك: عضو منذ 1969 لا مؤسس 1960. اتحاد المغرب العربي: 17 فيفري 1989، وتعطله الصحراء الغربية. الأمم المتحدة: 8 أكتوبر 1962.</div>
    </article>
  </div>
  <h3>صور محمّلة للمراجعة البصرية</h3>
  <div class="gallery">${shots.map(([src, cap]) => `
    <figure class="shot" data-src="${src}" data-cap="${esc(cap)}">
      <img src="${src}" alt="">
      <figcaption>${esc(cap)}</figcaption>
    </figure>`).join("")}</div>
  <article class="card">
    <h3>طريقة الحفظ من الصورة</h3>
    <p>غطِّ التعريفات، اقرأ التاريخ فقط، ثم اكتب الحدث. بعدها اعكس: اقرأ الحدث واكتب التاريخ. ثلاث دورات في يومين تثبت ورقة الـ 20 أكثر من إعادة قراءة الدرس كاملاً.</p>
  </article>`;
}
function bindSheets() {
  const p = document.getElementById("printsheet");
  if (p) p.onclick = () => window.print();
  document.querySelectorAll(".shot").forEach((f) => f.onclick = () => {
    const box = document.createElement("div");
    box.className = "lb";
    box.innerHTML = `<img src="${f.dataset.src}" alt=""><p>${f.dataset.cap}</p>`;
    box.onclick = () => box.remove();
    document.body.appendChild(box);
  });
}
function bindExtra(view, id) {
  if (view === "lesson") {
    const b = document.getElementById("mark");
    if (b) b.onclick = () => { saveDone(id); b.textContent = "حُفظ"; };
  }
  if (view === "terms") bindCards(Q.terms, "ti");
  if (view === "people") bindCards(Q.people, "pi");
  if (view === "exam") {
    const s = document.getElementById("showc");
    if (s) s.onclick = () => document.getElementById("corr").classList.add("show");
  }
  if (view === "quiz") bindQuiz();
  if (view === "sheets") bindSheets();
  if (view === "map") {
    document.querySelectorAll(".dot").forEach((d) => d.onclick = () => {
      document.getElementById("mapmsg").textContent = d.dataset.n + " — احفظ جهته بالنسبة للعاصمة والساحل.";
    });
  }
}

window.addEventListener("hashchange", route);
document.querySelectorAll(".side button, .tabbar button").forEach((b) => {
  if (b.dataset.go) b.onclick = () => go(b.dataset.go);
});
if (!location.hash) location.hash = "#/home";
else route();
