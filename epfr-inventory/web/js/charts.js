// Hand-drawn SVG / CSS charts. No external libraries, so the app works offline.
import { html, raw, esc, money, num } from './util.js';

export const PALETTE = ['#3d7ab5', '#e0a030', '#5aa469', '#c9503f', '#8a6bb8', '#2f9aa8', '#b5788a', '#7d8a99', '#a7b84a'];

function niceMax(v) {
  if (v <= 0) return 10;
  const exp = Math.pow(10, Math.floor(Math.log10(v)));
  for (const m of [1, 2, 2.5, 5, 10]) if (m * exp >= v) return m * exp;
  return 10 * exp;
}

const short = (v) => {
  if (v >= 1e6) return `${+(v / 1e6).toFixed(1)}M`;
  if (v >= 1e3) return `${+(v / 1e3).toFixed(1)}k`;
  return String(+v.toFixed(2));
};

/**
 * Column chart. data: [{ label, value, tip }]
 * opts: { fmtAxis, fmtTip, labelFmt }
 */
export function barChart(data, opts = {}) {
  const W = 620, H = 230, L = 48, R = 8, T = 10, B = 28;
  const fmtAxis = opts.fmtAxis || short;
  const fmtTip = opts.fmtTip || ((v) => num(v));
  const labelFmt = opts.labelFmt || ((l) => l);

  if (!data.length) return html`<div class="empty">No data for this period.</div>`;
  const max = niceMax(Math.max(...data.map((d) => d.value), 0));
  const pw = W - L - R, ph = H - T - B;
  const slot = pw / data.length;
  const bw = Math.max(2, Math.min(34, slot * 0.7));

  let svg = `<svg class="chart-svg" viewBox="0 0 ${W} ${H}" role="img">`;
  for (let i = 0; i <= 4; i++) {
    const y = T + ph - (ph * i) / 4;
    svg += `<line class="grid" x1="${L}" x2="${W - R}" y1="${y}" y2="${y}"/>`;
    svg += `<text x="${L - 6}" y="${y + 3}" text-anchor="end">${esc(fmtAxis((max * i) / 4))}</text>`;
  }
  const every = Math.ceil(data.length / 12);
  data.forEach((d, i) => {
    const h = max ? (d.value / max) * ph : 0;
    const x = L + slot * i + (slot - bw) / 2;
    const y = T + ph - h;
    svg += `<rect class="bar" x="${x.toFixed(1)}" y="${y.toFixed(1)}" width="${bw.toFixed(1)}" height="${Math.max(h, d.value > 0 ? 1 : 0).toFixed(1)}" rx="1.5"><title>${esc(labelFmt(d.label))}: ${esc(d.tip || fmtTip(d.value))}</title></rect>`;
    if (i % every === 0) svg += `<text x="${(x + bw / 2).toFixed(1)}" y="${H - 9}" text-anchor="middle">${esc(labelFmt(d.label))}</text>`;
  });
  svg += '</svg>';
  return raw(svg);
}

export const moneyBars = (data, labelFmt) => barChart(data, {
  fmtAxis: (v) => '$' + short(v),
  fmtTip: (v) => money(v),
  labelFmt,
});

/** Horizontal bars as plain HTML. rows: [{ name, value, text, tone, mark }] */
export function hbars(rows, max) {
  if (!rows.length) return html`<div class="empty">Nothing to show.</div>`;
  const top = max || Math.max(...rows.map((r) => Math.max(r.value, r.mark || 0)), 1);
  return html`${rows.map((r) => html`
    <div class="hbar">
      <div class="name" title="${r.name}">${r.name}</div>
      <div class="track"><div class="fill ${r.tone || ''}" style="width:${Math.max((r.value / top) * 100, r.value > 0 ? 1.5 : 0).toFixed(1)}%"></div>${r.mark ? html`<div class="mark" style="left:${((r.mark / top) * 100).toFixed(1)}%" title="Minimum level"></div>` : ''}</div>
      <div class="nowrap">${r.text}</div>
    </div>`)}`;
}

/** Donut with a legend. data: [{ label, value }] */
export function donut(data, centerLabel = '') {
  const items = data.filter((d) => d.value > 0);
  const total = items.reduce((a, d) => a + d.value, 0);
  if (!total) return html`<div class="empty">No stock to show.</div>`;

  const cx = 95, cy = 95, r = 78, inner = 48;
  let angle = -Math.PI / 2;
  let paths = '';
  items.forEach((d, i) => {
    const frac = d.value / total;
    const a2 = angle + frac * Math.PI * 2 - (items.length > 1 ? 0.012 : 0);
    const large = a2 - angle > Math.PI ? 1 : 0;
    const p = (rad, a) => `${(cx + rad * Math.cos(a)).toFixed(2)} ${(cy + rad * Math.sin(a)).toFixed(2)}`;
    const color = PALETTE[i % PALETTE.length];
    if (items.length === 1) {
      paths += `<circle cx="${cx}" cy="${cy}" r="${(r + inner) / 2}" fill="none" stroke="${color}" stroke-width="${r - inner}"><title>${esc(d.label)}: ${num(d.value)}</title></circle>`;
    } else {
      paths += `<path d="M ${p(r, angle)} A ${r} ${r} 0 ${large} 1 ${p(r, a2)} L ${p(inner, a2)} A ${inner} ${inner} 0 ${large} 0 ${p(inner, angle)} Z" fill="${color}"><title>${esc(d.label)}: ${num(d.value)} (${(frac * 100).toFixed(1)}%)</title></path>`;
    }
    angle += frac * Math.PI * 2;
  });
  const svg = `<svg viewBox="0 0 190 190" role="img">${paths}<text x="95" y="93" text-anchor="middle" style="font-size:18px;font-weight:600;fill:#2b3138">${num(total)}</text><text x="95" y="109" text-anchor="middle" style="font-size:10px">${esc(centerLabel)}</text></svg>`;
  return html`<div class="donut-wrap">${raw(svg)}<div class="legend">${items.map((d, i) => html`<div class="row"><span class="dot" style="background:${PALETTE[i % PALETTE.length]}"></span><span>${d.label}</span><span class="muted">${num(d.value)} (${((d.value / total) * 100).toFixed(0)}%)</span></div>`)}</div></div>`;
}
