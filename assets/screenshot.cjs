#!/usr/bin/env node
// Makes assets/dashboard.png from one real frame of the dashboard.
//
//   node assets/screenshot.cjs [chapters solved, default 5] [WIDTHxHEIGHT, default 120x42]
//
// Needs Node.js and Playwright with Chromium (npm install playwright). If it is
// installed globally: NODE_PATH=$(npm root -g) node assets/screenshot.cjs
// Your own progress isn't touched: the frame uses a made-up progress file.
const { execFileSync } = require('node:child_process');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { chromium } = require('playwright');

const root = path.dirname(__dirname);
const chapters = Number(process.argv[2] ?? 5);
const size = process.argv[3] ?? '120x42';

function progress() {
  const ids = [];
  const files = fs.readdirSync(path.join(root, 'curriculum')).filter((f) => f.endsWith('.toml')).sort();
  for (const f of files) {
    const blocks = fs.readFileSync(path.join(root, 'curriculum', f), 'utf8').split(/^\[\[exercise\]\]$/m).slice(1);
    ids.push(blocks.map((b) => ({ id: /^id = "(\w+)"/m.exec(b)[1], level: Number(/^level = (\d)/m.exec(b)?.[1] ?? 1) })));
  }
  const day = (ago) => new Date(Date.now() - ago * 864e5).toLocaleDateString('sv');
  const done = ids.slice(0, chapters).flat();
  const next = ids[chapters] ?? [];
  // Halfway into the next chapter, with one exercise skipped.
  const half = Math.min(4, next.length - 1);
  done.push(...next.slice(0, half).filter((_, i) => i !== 2));
  const exercises = Object.fromEntries(done.map((e, i) => [e.id, { solved: day(i % 6), xp: e.level * 10 - (i % 4 === 0 ? 2 : 0) }]));
  if (next[2]) exercises[next[2].id] = { attempts: 3 };
  return { version: 1, current: next[half]?.id ?? ids[0][0].id, exercises, days: [0, 1, 2, 3, 4, 5].map(day).sort() };
}

const escapeHtml = (s) => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');

// Every character sits in its own cell, so wide symbols can't shift a line.
function toHtml(ansi) {
  let html = '', style = {};
  for (const line of ansi.replace(/\n$/, '').split('\n')) {
    html += '<div>';
    for (const m of line.matchAll(/\x1b\[([\d;]*)m|([^\x1b]+)/g)) {
      if (m[2] === undefined) {
        const c = m[1].split(';').map(Number);
        for (let i = 0; i < c.length; i++) {
          if (c[i] === 0) style = {};
          else if (c[i] === 1) style.bold = true;
          else if (c[i] === 7) style.reverse = true;
          else if (c[i] === 38 && c[i + 1] === 2) { style.color = `rgb(${c.slice(i + 2, i + 5)})`; i += 4; }
        }
        continue;
      }
      let css = style.color ? `color:${style.color};` : '';
      if (style.bold) css += 'font-weight:700;';
      if (style.reverse) css += 'background:#e6edf3;color:#0d1117;';
      for (const { segment } of new Intl.Segmenter('en', { granularity: 'grapheme' }).segment(m[2])) {
        const wide = /\p{Emoji_Presentation}/u.test(segment);
        const cell = segment === '█' ? '<b class="full"></b>' : segment === '░' ? '<b class="empty"></b>' : escapeHtml(segment);
        html += `<span class="${wide ? 'w' : 'n'}" style="${css}">${cell}</span>`;
      }
    }
    html += '</div>';
  }
  return html;
}

(async () => {
  const file = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'cppling-shot-')), 'progress.json');
  fs.writeFileSync(file, JSON.stringify(progress()));
  const env = { ...process.env, CPPLING_PROGRESS: file, CLICOLOR_FORCE: '1', COLORTERM: 'truecolor', CPPLING_THEME: 'dark' };
  delete env.NO_COLOR;
  const frame = execFileSync(path.join(root, 'cppling'), ['dev', '--render', size], { env, encoding: 'utf8' });
  fs.rmSync(path.dirname(file), { recursive: true });
  const browser = await chromium.launch();
  const page = await browser.newPage({ deviceScaleFactor: 2, viewport: { width: 1400, height: 1200 } });
  await page.setContent(`<!doctype html><meta charset="utf-8"><style>
    body { margin: 0; background: #0d1117; }
    #t { display: inline-block; padding: 26px 30px; background: #0d1117; color: #e6edf3; font: 15px/20px "JetBrains Mono", "DejaVu Sans Mono", monospace; font-variant-ligatures: none; }
    #t div { height: 20px; white-space: pre; display: flex; }
    #t span { flex: none; width: 9px; height: 20px; text-align: center; overflow: visible; display: flex; justify-content: center; }
    #t span.w { width: 18px; font-size: 13px; }
    b { width: 9px; height: 12px; margin-top: 4px; background: currentColor; }
    b.empty { opacity: .28; }
  </style><div id="t">${toHtml(frame)}</div>`);
  await page.evaluate(() => document.fonts.ready);
  await page.locator('#t').screenshot({ path: path.join(root, 'assets', 'dashboard.png') });
  await browser.close();
  console.log('Wrote assets/dashboard.png');
})();
