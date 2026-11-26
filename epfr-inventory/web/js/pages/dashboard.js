import { get } from '../api.js';
import { app } from '../state.js';
import { html, raw, mount, $, money, num, dateOnly, periodPreset, isoToday } from '../util.js';
import { icon } from '../icons.js';
import { toast } from '../ui.js';
import { moneyBars, barChart, hbars, donut } from '../charts.js';

const PRESETS = [
  ['7d', 'Last 7 days'], ['30d', 'Last 30 days'], ['month', 'This month'],
  ['90d', 'Last 90 days'], ['year', 'This year'], ['today', 'Today'], ['custom', 'Custom range'],
];

const shortDay = (iso) => `${+iso.slice(5, 7)}/${+iso.slice(8, 10)}`;
const MONTHS = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];
const monthLabel = (ym) => `${MONTHS[+ym.slice(5, 7) - 1]} ${ym.slice(2, 4)}`;

function stat(iconName, value, label, tone = '') {
  return html`<div class="stat ${tone}"><div class="ico">${raw(icon(iconName))}</div><div><div class="val">${value}</div><div class="lbl">${label}</div></div></div>`;
}

export async function render(container) {
  let [from, to] = periodPreset('30d');
  let preset = '30d';

  mount(container, html`
    <div class="page-head">
      <h1>${raw(icon('dashboard'))} Dashboard</h1>
      <span class="sub">Welcome, ${app.user.full_name}</span>
    </div>
    <div id="dash-notice"></div>
    <div class="filters" id="dash-filters" style="${app.can('reports.view') ? '' : 'display:none'}">
      <label for="preset"><strong>Period:</strong></label>
      <select id="preset">${PRESETS.map(([v, l]) => html`<option value="${v}" ${v === preset ? 'selected' : ''}>${l}</option>`)}</select>
      <span id="custom" class="hidden"><input type="date" id="from"> to <input type="date" id="to"> <button class="btn btn-primary btn-sm" id="apply" type="button">Apply</button></span>
      <span class="muted" id="range-text"></span>
    </div>
    <div id="dash-body"><div class="empty">Loading...</div></div>`);

  const body = $('#dash-body', container);
  const presetSel = $('#preset', container);
  const custom = $('#custom', container);

  async function load() {
    $('#range-text', container).textContent = `${dateOnly(from)} - ${dateOnly(to)}`;
    $('#from', container).value = from;
    $('#to', container).value = to;
    let d;
    try {
      d = await get('/api/dashboard', { from, to });
    } catch (e) {
      mount(body, html`<div class="notice bad">${e.message}</div>`);
      return;
    }
    draw(d);
  }

  function draw(d) {
    const inv = d.inventory;
    const s = d.sales;
    const c = d.charts;

    if (app.info.demo_data) {
      mount($('#dash-notice', container), html`<div class="notice">All figures below are calculated from the demonstration data stored in the database. The products, users and sales are fictional.</div>`);
    }

    mount(body, html`
      <div class="stats">
        ${stat('box', num(inv.total_products), 'Total Products')}
        ${stat('layers', num(inv.items_in_stock), 'Total Inventory Items (in stock)')}
        ${stat('list', num(inv.total_units), 'Total Stock Quantity')}
        ${stat('alert', num(inv.low_stock), 'Low Stock Products', inv.low_stock ? 'warn' : '')}
        ${stat('alert', num(inv.out_of_stock), 'Out of Stock Products', inv.out_of_stock ? 'bad' : '')}
        ${s ? html`
          ${stat('money', money(s.total), 'Total Sales (selected period)', 'ok')}
          ${stat('money', money(s.today), `Today's Sales (${s.today_transactions} sales)`, 'ok')}
          ${stat('money', money(s.month), `Monthly Sales (${s.month_transactions} sales)`, 'ok')}
          ${stat('receipt', num(s.transactions), `Number of Transactions (avg ${money(s.average)})`)}` : ''}
      </div>
      <div class="charts">
        ${s ? html`
          <div class="card"><div class="card-head">Daily Sales</div><div class="card-body" id="c-daily"></div></div>
          <div class="card"><div class="card-head">Weekly Sales <span class="muted">(weeks start on Monday)</span></div><div class="card-body" id="c-weekly"></div></div>
          <div class="card"><div class="card-head">Monthly Sales <span class="muted">(last 12 months)</span></div><div class="card-body" id="c-monthly"></div></div>
          <div class="card"><div class="card-head">Top-Selling Products <span class="muted">(units sold)</span></div><div class="card-body" id="c-top"></div></div>` : ''}
        <div class="card"><div class="card-head">Inventory Distribution by Category <span class="muted">(units in stock)</span></div><div class="card-body" id="c-cat"></div></div>
        <div class="card"><div class="card-head">Low Stock Products <span class="muted">(bar = on hand, line = minimum)</span></div><div class="card-body" id="c-low"></div></div>
      </div>`);

    if (s) {
      mount($('#c-daily', body), moneyBars(c.daily.map((x) => ({ label: x.label, value: x.total, tip: `${money(x.total)} (${x.count} sales)` })), shortDay));
      mount($('#c-weekly', body), moneyBars(c.weekly.map((x) => ({ label: x.label, value: x.total, tip: `${money(x.total)} (${x.count} sales)` })), (l) => `Wk ${shortDay(l)}`));
      mount($('#c-monthly', body), moneyBars(c.monthly.map((x) => ({ label: x.label, value: x.total, tip: `${money(x.total)} (${x.count} sales)` })), monthLabel));
      mount($('#c-top', body), hbars(c.top_products.map((t) => ({ name: t.name, value: t.quantity, text: `${num(t.quantity)} sold - ${money(t.revenue)}` }))));
    }
    mount($('#c-cat', body), donut(c.categories.map((x) => ({ label: x.label, value: x.units })), 'units'));
    mount($('#c-low', body), hbars(
      c.low_stock.map((l) => ({
        name: l.name,
        value: l.quantity,
        mark: l.min_stock,
        tone: l.quantity <= 0 ? 'bad' : 'warn',
        text: l.quantity <= 0 ? 'Out of stock' : `${l.quantity} / min ${l.min_stock}`,
      })),
    ));
    if (!c.low_stock.length) mount($('#c-low', body), html`<div class="empty">Every product is above its minimum level.</div>`);
  }

  presetSel.addEventListener('change', () => {
    preset = presetSel.value;
    custom.classList.toggle('hidden', preset !== 'custom');
    if (preset !== 'custom') { [from, to] = periodPreset(preset); load(); }
  });
  $('#apply', container).addEventListener('click', () => {
    const f = $('#from', container).value, t = $('#to', container).value;
    if (!f || !t || f > t) { toast('Please choose a valid date range.', 'bad'); return; }
    from = f; to = t; load();
  });

  await load();
}
