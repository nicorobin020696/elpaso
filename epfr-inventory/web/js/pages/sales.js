import { get, post } from '../api.js';
import { app } from '../state.js';
import { html, raw, mount, $, $$, money, num, debounce, stockBadge } from '../util.js';
import { icon } from '../icons.js';
import { openModal, toast } from '../ui.js';
import { showReceipt } from '../receipt.js';

export async function render(container) {
  let products = [];
  let categories = [];
  const cart = new Map();  // product id -> quantity
  const filters = { search: '', category: '' };
  let method = 'Cash';
  let received = '';
  let notes = '';

  if (app.can('categories.view')) categories = (await get('/api/categories')).categories;

  mount(container, html`
    <div class="page-head">
      <h1>${raw(icon('cart'))} Sales / Transactions</h1>
      <span class="sub">New sale for ${app.user.full_name}</span>
    </div>
    <div class="pos">
      <div class="card">
        <div class="card-head">1. Choose products</div>
        <div class="card-body" style="border-bottom:1px solid var(--line-soft)">
          <div class="filters" style="margin:0">
            <div class="searchbox grow">${raw(icon('search'))}<input type="text" id="p-search" placeholder="Search by product name or code..." autofocus></div>
            <select id="p-cat"><option value="">All categories</option>${categories.map((c) => html`<option value="${c.id}">${c.name}</option>`)}</select>
          </div>
        </div>
        <div class="pos-products" id="p-list"></div>
      </div>
      <div class="card">
        <div class="card-head">2. Review the sale <span class="tools"><button class="btn btn-sm" id="clear" type="button">Clear</button></span></div>
        <div id="cart"></div>
      </div>
    </div>`);

  async function loadProducts() {
    products = (await get('/api/products', { status: 'active' })).products;
    drawProducts();
    drawCart();
  }

  function drawProducts() {
    const q = filters.search.toLowerCase();
    const shown = products.filter((p) =>
      (!filters.category || String(p.category_id) === filters.category) &&
      (!q || p.name.toLowerCase().includes(q) || p.sku.toLowerCase().includes(q)));
    mount($('#p-list', container), shown.length ? html`${shown.map((p) => html`
      <div class="pos-item ${p.quantity <= 0 ? 'disabled' : ''}" data-id="${p.id}">
        <div class="grow"><div class="name">${p.name}</div><div class="muted"><span class="mono">${p.sku}</span> &middot; ${num(p.quantity)} ${p.unit} available</div></div>
        <div>${stockBadge(p.stock_status)}</div>
        <div class="nowrap"><strong>${money(p.selling_price)}</strong></div>
        <div>${raw(icon('plus', 16))}</div>
      </div>`)}` : html`<div class="empty">No products match.</div>`);
  }

  function lineData() {
    const lines = [];
    cart.forEach((qty, id) => {
      const p = products.find((x) => x.id === id);
      if (p) lines.push({ p, qty, sub: Math.round(p.selling_price * 100) * qty });
    });
    return lines;
  }
  const totalCents = () => lineData().reduce((a, l) => a + l.sub, 0);

  function drawCart() {
    // drop lines for products that vanished or ran out
    cart.forEach((qty, id) => {
      const p = products.find((x) => x.id === id);
      if (!p || p.quantity <= 0) cart.delete(id);
      else if (qty > p.quantity) cart.set(id, p.quantity);
    });
    const lines = lineData();
    const total = totalCents();
    const el = $('#cart', container);

    if (!lines.length) {
      mount(el, html`<div class="empty">The cart is empty.<br>Click a product on the left to add it.</div>`);
      return;
    }
    const recv = Math.round(Number(received || 0) * 100);
    const change = method === 'Cash' ? recv - total : 0;

    mount(el, html`
      <div class="table-wrap"><table class="list">
        <thead><tr><th>Product</th><th class="num">Price</th><th class="center">Qty</th><th class="num">Subtotal</th><th></th></tr></thead>
        <tbody>${lines.map((l) => html`<tr data-id="${l.p.id}">
          <td>${l.p.name}<div class="sub muted">${num(l.p.quantity)} available</div></td>
          <td class="num">${money(l.p.selling_price)}</td>
          <td class="center nowrap">
            <button class="btn btn-sm" data-step="-1" type="button">&minus;</button>
            <input type="number" class="qty-input" min="1" max="${l.p.quantity}" step="1" value="${l.qty}">
            <button class="btn btn-sm" data-step="1" type="button">+</button>
          </td>
          <td class="num"><strong>${money(l.sub / 100)}</strong></td>
          <td><button class="btn btn-sm btn-icon btn-danger" data-remove type="button" title="Remove">${raw(icon('trash'))}</button></td>
        </tr>`)}</tbody>
      </table></div>
      <div class="totals">
        <div class="row"><span>Items</span><span>${num(lines.reduce((a, l) => a + l.qty, 0))}</span></div>
        <div class="row"><span>Total amount</span><span class="grand">${money(total / 100)}</span></div>
      </div>
      <div class="card-body">
        <div class="form-grid">
          <div class="field"><label>Payment method</label>
            <select id="method">${['Cash', 'Card', 'Other'].map((m) => html`<option ${m === method ? 'selected' : ''}>${m}</option>`)}</select></div>
          <div class="field ${method === 'Cash' ? '' : 'hidden'}"><label>Amount received</label>
            <input type="number" id="received" min="0" step="0.01" value="${received}" placeholder="0.00"></div>
          <div class="field ${method === 'Cash' ? '' : 'hidden'} full">
            <div class="radio-row" id="quick" style="align-items:center">
              <span class="muted">Quick amounts:</span>
              <button class="btn btn-sm" type="button" data-amt="${(total / 100).toFixed(2)}">Exact</button>
              ${[5, 10, 20, 50, 100].map((step) => { const a = Math.ceil(total / 100 / step) * step; return a * 100 >= total ? html`<button class="btn btn-sm" type="button" data-amt="${a}">${money(a)}</button>` : ''; })}
            </div></div>
          <div class="field full ${method === 'Cash' ? '' : 'hidden'}"><div class="row" style="display:flex;justify-content:space-between"><strong>Change due</strong><strong id="change" style="color:${change < 0 ? 'var(--bad)' : 'var(--ok)'}">${received === '' ? '-' : change < 0 ? `Short by ${money(-change / 100)}` : money(change / 100)}</strong></div></div>
          <div class="field full"><label>Notes (optional)</label><input type="text" id="notes" maxlength="255" value="${notes}"></div>
        </div>
        <div style="margin-top:12px;text-align:right"><button class="btn btn-success" id="review" type="button" style="padding:9px 18px;font-size:14px">${raw(icon('check'))} Review &amp; complete sale</button></div>
      </div>`);
  }

  // ---- events: product list ----
  $('#p-list', container).addEventListener('click', (e) => {
    const item = e.target.closest('.pos-item');
    if (!item) return;
    const p = products.find((x) => String(x.id) === item.dataset.id);
    if (!p || p.quantity <= 0) { toast('That product is out of stock.', 'bad'); return; }
    const have = cart.get(p.id) || 0;
    if (have >= p.quantity) { toast(`Only ${p.quantity} ${p.unit} of ${p.name} in stock.`, 'bad'); return; }
    cart.set(p.id, have + 1);
    drawCart();
  });
  $('#p-search', container).addEventListener('input', debounce((e) => { filters.search = e.target.value.trim(); drawProducts(); }, 120));
  $('#p-search', container).addEventListener('keydown', (e) => {
    if (e.key !== 'Enter') return;
    const q = filters.search.toLowerCase();
    const hits = products.filter((p) => p.quantity > 0 && (p.sku.toLowerCase() === q || p.name.toLowerCase() === q));
    const only = hits.length === 1 ? hits[0] : products.filter((p) => p.quantity > 0 && (p.name.toLowerCase().includes(q) || p.sku.toLowerCase().includes(q)));
    const target = Array.isArray(only) ? (only.length === 1 ? only[0] : null) : only;
    if (target) { cart.set(target.id, Math.min((cart.get(target.id) || 0) + 1, target.quantity)); drawCart(); e.target.select(); }
  });
  $('#p-cat', container).addEventListener('change', (e) => { filters.category = e.target.value; drawProducts(); });
  $('#clear', container).addEventListener('click', () => { cart.clear(); received = ''; notes = ''; drawCart(); });

  // ---- events: cart ----
  const cartEl = $('#cart', container);
  cartEl.addEventListener('click', (e) => {
    const row = e.target.closest('tr[data-id]');
    const quick = e.target.closest('[data-amt]');
    if (quick) { received = quick.dataset.amt; drawCart(); return; }
    if (e.target.closest('#review')) { review(); return; }
    if (!row) return;
    const id = Number(row.dataset.id);
    const p = products.find((x) => x.id === id);
    if (e.target.closest('[data-remove]')) { cart.delete(id); drawCart(); return; }
    const step = e.target.closest('[data-step]');
    if (step) {
      const next = (cart.get(id) || 1) + Number(step.dataset.step);
      if (next < 1) cart.delete(id);
      else if (next > p.quantity) toast(`Only ${p.quantity} ${p.unit} in stock.`, 'bad');
      else cart.set(id, next);
      drawCart();
    }
  });
  cartEl.addEventListener('change', (e) => {
    if (e.target.classList.contains('qty-input')) {
      const id = Number(e.target.closest('tr').dataset.id);
      const p = products.find((x) => x.id === id);
      let q = Math.floor(Number(e.target.value));
      if (!(q >= 1)) q = 1;
      if (q > p.quantity) { toast(`Only ${p.quantity} ${p.unit} in stock.`, 'bad'); q = p.quantity; }
      cart.set(id, q);
      drawCart();
    } else if (e.target.id === 'method') {
      method = e.target.value;
      drawCart();
    } else if (e.target.id === 'received') {
      received = e.target.value;  // no redraw here, it would swallow the click on "Review"
    }
  });
  cartEl.addEventListener('input', (e) => {
    if (e.target.id === 'notes') notes = e.target.value;
    if (e.target.id === 'received') {
      received = e.target.value;
      const total = totalCents();
      const change = Math.round(Number(received || 0) * 100) - total;
      const out = $('#change', container);
      out.textContent = received === '' ? '-' : change < 0 ? `Short by ${money(-change / 100)}` : money(change / 100);
      out.style.color = change < 0 ? 'var(--bad)' : 'var(--ok)';
    }
  });

  // ---- review and save ----
  function review() {
    const lines = lineData();
    const total = totalCents();
    if (!lines.length) { toast('Add at least one product first.', 'bad'); return; }
    const recv = Math.round(Number(received || 0) * 100);
    if (method === 'Cash' && (received === '' || recv < total)) {
      toast(`Enter the cash received (at least ${money(total / 100)}).`, 'bad');
      const r = $('#received', container);
      if (r) r.focus();
      return;
    }
    notes = notes.trim();

    openModal({
      title: 'Confirm transaction',
      body: html`
        <table class="list">
          <thead><tr><th>Product</th><th class="num">Qty</th><th class="num">Unit price</th><th class="num">Subtotal</th></tr></thead>
          <tbody>${lines.map((l) => html`<tr><td>${l.p.name}</td><td class="num">${l.qty}</td><td class="num">${money(l.p.selling_price)}</td><td class="num">${money(l.sub / 100)}</td></tr>`)}</tbody>
          <tfoot><tr><td colspan="3">Total amount</td><td class="num">${money(total / 100)}</td></tr></tfoot>
        </table>
        <dl class="kv" style="margin-top:12px">
          <dt>Payment method</dt><dd>${method}</dd>
          ${method === 'Cash' ? html`<dt>Amount received</dt><dd>${money(recv / 100)}</dd><dt>Change</dt><dd><strong>${money((recv - total) / 100)}</strong></dd>` : ''}
          <dt>Cashier</dt><dd>${app.user.full_name}</dd>
        </dl>
        <p class="muted" style="margin-bottom:0">Completing the sale saves it, deducts the stock and creates the receipt. Prices are checked again by the system when the sale is saved.</p>`,
      buttons: [
        { label: 'Back', onClick: (close) => close() },
        {
          label: 'Complete sale', kind: 'btn-success',
          onClick: async (close, el) => {
            try {
              const res = await post('/api/sales', {
                items: lines.map((l) => ({ product_id: l.p.id, quantity: l.qty })),
                payment_method: method,
                amount_received: method === 'Cash' ? recv / 100 : null,
                notes,
              });
              close();
              cart.clear();
              received = '';
              notes = '';
              toast(`Sale ${res.sale.transaction_no} completed.`, 'ok');
              await loadProducts();
              showReceipt(res.sale, res.company);
            } catch (e) {
              close();
              toast(e.message, 'bad');
              await loadProducts();  // stock may have changed
            }
          },
        },
      ],
    });
  }

  await loadProducts();
}
