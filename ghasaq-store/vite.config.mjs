/** The second edition of the game: ../ghasaq with other names, unbadged cars and a credits page. Nothing in ../ghasaq is changed; every difference is made here, while building. */
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
import { NAMES, FORBIDDEN } from './names.mjs';
const here = path.dirname(fileURLToPath(import.meta.url)), game = path.resolve(here, '../ghasaq'), out = path.join(here, 'dist');
const must = (code, from, to, what) => { if (!code.includes(from)) throw new Error(`ghasaq-store: ${what} not found, the game source has changed`); return code.replace(from, () => to); };
const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/"/g, '&quot;');
/** in the source an id is always a quoted word; 'z' is also an axis, so it only counts in the car list */
function rename(code, file) {
  for (const [id, [to, name]] of Object.entries(NAMES)) {
    if (id === 'z' && !file.endsWith('specs.ts')) continue; code = code.replaceAll(`'${id}'`, `'${to}'`);
    if (file.endsWith('specs.ts') && name) { const at = code.indexOf(`id: '${to}'`); if (at < 0) throw new Error(`ghasaq-store: ${id} is missing in specs.ts`); code = code.slice(0, at) + code.slice(at).replace(/name: '[^']*'/, `name: '${name}'`); }
  }
  return code;
}
/** who made what, from ../ghasaq/CREDITS.md. Car makers' names stay out of it: a car is listed under its name here, with its author and the page of the original */
function credits() {
  const md = fs.readFileSync(path.join(game, 'CREDITS.md'), 'utf8'); let html = '', open = false; const link = s => esc(s).replace(/\[((?:\[[^\]]*\]|[^\]])+)\]\((https?:[^)]+)\)/g, '<a href="$2" rel="noopener">$1</a>').replace(/`/g, '');
  for (const l of md.split('\n')) { if (l.startsWith('## ')) { if (open) html += '</ul>'; open = false; html += `<h2>${esc(l.slice(3))}</h2>`; continue; } if (!l.startsWith('|') || /^\|(---| الملف)/.test(l)) continue; const c = l.split('|').slice(1, -1).map(s => s.trim()); if (c.length === 4) c.splice(3, 0, ''); while (c.length < 6) c.push(''); const id = c[0].replace(/`/g, ''); if (!open) { html += '<ul>'; open = true; }
    const car = NAMES[id]; if (car && id !== 'hatch') { const uid = /([0-9a-f]{32})\)/.exec(c[2])?.[1]; if (!uid) throw new Error('credits: ' + id); const who = /^(.*?) \((https:[^)]+)\)$/.exec(c[3]); html += `<li><b>${car[1] || 'سيارة في المرور'}</b>: <a href="${who[2]}" rel="noopener">${esc(who[1])}</a>، <a href="https://sketchfab.com/models/${uid}" rel="noopener">العمل الأصلي</a>، ${c[4]}. ${c[5]}، حذف الشعارات والكتابات.</li>`; }
    else html += `<li><b>${esc(car?.[1] || c[1])}</b>: ${[link(c[2]), link(c[3]), esc(c[4])].filter(x => x && x !== '—').join('، ')}. ${link(c[5]).replace(/^—$/, '')}</li>`; }
  if (open) html += '</ul>';
  return `<!doctype html><html lang="ar" dir="rtl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>غسق: حقوق الأصول</title><style>body{margin:0 auto;max-width:46rem;padding:1.5rem 1.2rem 4rem;background:#140d16;color:#e9e2ea;font:16px/1.75 system-ui,sans-serif}a{color:#ffb27a}h1{font-size:1.6rem}h2{font-size:1.15rem;margin-top:2rem}ul{padding-inline-start:1.1rem}li{margin:.35rem 0;overflow-wrap:anywhere}</style></head><body><p><a href="./">رجوع إلى اللعبة</a></p><h1>حقوق الأصول</h1><p>أسماء السيارات والعلامات داخل اللعبة خيالية. اللعبة غير تابعة لأي شركة سيارات ولا معتمدة منها.</p><p>النماذج أدناه أعمال أصحابها، مستعملة ومعدّلة حسب رخصها: <a href="https://creativecommons.org/licenses/by/4.0/">CC BY 4.0</a>، <a href="https://creativecommons.org/licenses/by/3.0/">CC BY 3.0</a>، <a href="https://creativecommons.org/publicdomain/zero/1.0/">CC0</a>.</p>${html}<h2>البرمجيات</h2><p>three.js (MIT)، Rapier (Apache-2.0)، Basis Universal transcoder (Apache-2.0).</p><h2>الشخصيات والعلم</h2><p><a href="https://github.com/microsoft/Microsoft-Rocketbox">Microsoft Rocketbox</a>، © Microsoft، MIT، مع تعديل الملابس وتخفيف المجسمات. علم الجزائر: <a href="https://github.com/lipis/flag-icons">flag-icons</a>، Panayiotis Lipiridis، MIT.</p></body></html>`;
}
const walk = d => fs.readdirSync(d, { withFileTypes: true }).flatMap(e => (e.isDirectory() ? walk(path.join(d, e.name)) : [path.join(d, e.name)]));
const store = { name: 'ghasaq-store', enforce: 'pre',
  transform(code, id) { const f = id.split('?')[0]; if (!f.startsWith(path.join(game, 'src')) || !f.endsWith('.ts')) return null; let c = rename(code, f);
    if (f.endsWith('ui/UI.ts')) c = must(c, "يد التحكم مدعومة.'}</p>`", "يد التحكم مدعومة.'}</p><p class=\"note\"><a href=\"./credits.html\" style=\"color:inherit;text-decoration:underline\">حقوق الأصول وأصحاب النماذج</a><br>السيارات والعلامات خيالية، واللعبة غير تابعة لأي شركة سيارات.</p>`", 'the settings note'); return { code: c, map: null }; },
  closeBundle() {
    const cars = path.join(out, 'models/cars'), ui = path.join(out, 'ui');
    for (const [id, [to]] of Object.entries(NAMES)) { if (id === 'hatch') continue; fs.rmSync(path.join(cars, id + '.glb')); fs.copyFileSync(path.join(here, 'models/cars', id + '.glb'), path.join(cars, to + '.glb')); const sh = path.join(cars, 'shade', id + '.glb'); if (fs.existsSync(sh)) fs.renameSync(sh, path.join(cars, 'shade', to + '.glb')); const pic = path.join(ui, `car-${id}.webp`); if (fs.existsSync(pic)) { fs.rmSync(pic); fs.copyFileSync(path.join(here, 'ui', `car-${id}.webp`), path.join(ui, `car-${to}.webp`)); } }
    fs.copyFileSync(path.join(here, 'ui/thief.webp'), path.join(ui, 'thief.webp'));
    const meta = path.join(out, 'models/cars.json'), m = JSON.parse(fs.readFileSync(meta, 'utf8')); fs.writeFileSync(meta, JSON.stringify(Object.fromEntries(Object.entries(m).map(([k, v]) => [NAMES[k]?.[0] ?? k, v])))); fs.writeFileSync(path.join(out, 'credits.html'), credits());
    /* the build fails rather than publish a real name */ const bad = []; for (const f of walk(out)) { const rel = path.relative(out, f); let text = rel; if (/\.(html|json|css|svg)$/.test(f) || /assets\/index-.*\.js$/.test(rel)) text += '\n' + fs.readFileSync(f, 'utf8'); if (f.endsWith('.glb')) { const b = fs.readFileSync(f); text += '\n' + (b.toString('utf8', 20, 20 + b.readUInt32LE(12)).match(/"[^"]*"/g) ?? []).join(' '); } const hit = FORBIDDEN.exec(text); if (hit) bad.push(`${rel}: …${text.slice(Math.max(0, hit.index - 40), hit.index + 40)}…`); } if (bad.length) throw new Error('ghasaq-store: real names are left\n' + bad.join('\n'));
  } };
export default { root: game, base: './', plugins: [store], server: { host: '0.0.0.0', port: 5182, allowedHosts: true }, preview: { host: '0.0.0.0', port: 5183, allowedHosts: true }, build: { outDir: out, emptyOutDir: true, target: 'es2022', chunkSizeWarningLimit: 4000, rollupOptions: { output: { manualChunks: id => (id.includes('rapier') ? 'physics' : id.includes('node_modules/three') ? 'three' : undefined) } } } };
