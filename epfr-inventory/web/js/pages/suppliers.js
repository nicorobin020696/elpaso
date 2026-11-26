import { get, post, put, del } from '../api.js';
import { app } from '../state.js';
import { html, raw, mount, $, num, money, dateOnly, debounce, stockBadge } from '../util.js';
import { icon } from '../icons.js';
import { openModal, formModal, confirmDialog, toast } from '../ui.js';

export async function render(container) {
  const manage = app.can('suppliers.manage');
  const filters = { search: '', status: '' };
  let list = [];

  mount(container, html`
    <div class="page-head">
      <h1>${raw(icon('truck'))} Suppliers</h1>
      <span class="sub" id="sup-count"></span>
      <div class="actions">${manage ? html`<button class="btn btn-primary" id="add" type="button">${raw(icon('plus'))} Add supplier</button>` : ''}</div>
    </div>
    <div class="filters">
      <div class="searchbox grow">${raw(icon('search'))}<input type="text" id="s-search" placeholder="Search by supplier, contact person or email..."></div>
      <select id="s-status"><option value="">All statuses</option><option value="active">Active</option><option value="inactive">Inactive</option></select>
    </div>
    <div class="card flush"><div class="card-body table-wrap" id="sup-table"></div></div>`);

  async function load() {
    list = (await get('/api/suppliers', filters)).suppliers;
    $('#sup-count', container).textContent = `${list.length} suppliers`;
    mount($('#sup-table', container), list.length ? html`
      <table class="list">
        <thead><tr><th>ID</th><th>Supplier</th><th>Contact person</th><th>Contact number</th><th>Email</th><th class="num">Products</th><th>Registered</th><th>Status</th><th></th></tr></thead>
        <tbody>${list.map((s) => html`
          <tr class="clickable ${s.status === 'inactive' ? 'dim' : ''}" data-id="${s.id}">
            <td>${s.id}</td>
            <td><strong>${s.name}</strong><div class="sub muted">${s.address}</div></td>
            <td>${s.contact_person}</td><td class="nowrap">${s.phone}</td><td>${s.email}</td>
            <td class="num">${num(s.product_count)}</td>
            <td>${dateOnly(s.registered_at)}</td>
            <td>${s.status === 'active' ? html`<span class="badge ok">Active</span>` : html`<span class="badge muted">Inactive</span>`}</td>
            <td class="actions">
              <button class="btn btn-sm btn-icon" data-act="view" title="View">${raw(icon('eye'))}</button>
              ${manage ? html`<button class="btn btn-sm btn-icon" data-act="edit" title="Edit">${raw(icon('edit'))}</button>
                <button class="btn btn-sm btn-icon btn-danger" data-act="delete" title="Delete">${raw(icon('trash'))}</button>` : ''}
            </td>
          </tr>`)}</tbody>
      </table>` : html`<div class="empty">No suppliers found.</div>`);
  }

  async function view(id) {
    let s;
    try { s = await get(`/api/suppliers/${id}`); } catch (e) { toast(e.message, 'bad'); return; }
    openModal({
      title: s.name,
      size: 'wide',
      body: html`
        <dl class="kv">
          <dt>Supplier ID</dt><dd>${s.id}</dd>
          <dt>Contact person</dt><dd>${s.contact_person || '-'}</dd>
          <dt>Contact number</dt><dd>${s.phone || '-'}</dd>
          <dt>Email address</dt><dd>${s.email || '-'}</dd>
          <dt>Business address</dt><dd>${s.address || '-'}</dd>
          <dt>Date registered</dt><dd>${dateOnly(s.registered_at)}</dd>
          <dt>Status</dt><dd>${s.status === 'active' ? 'Active' : 'Inactive'}</dd>
        </dl>
        <h3 style="margin:16px 0 6px">Products supplied (${s.products.length})</h3>
        ${s.products.length ? html`<div class="table-wrap" style="max-height:260px;overflow:auto"><table class="list">
          <thead><tr><th>Product</th><th>Code</th><th class="num">In stock</th><th class="num">Price</th><th>Status</th></tr></thead>
          <tbody>${s.products.map((p) => html`<tr><td>${p.name}</td><td class="mono">${p.sku}</td><td class="num">${num(p.quantity)} ${p.unit}</td><td class="num">${money(p.selling_price)}</td><td>${stockBadge(p.stock_status)}</td></tr>`)}</tbody></table></div>` : html`<p class="muted">No products are linked to this supplier.</p>`}`,
      buttons: [{ label: 'Close', onClick: (c) => c() }],
    });
  }

  function form(s) {
    s = s || { name: '', contact_person: '', phone: '', email: '', address: '', status: 'active' };
    formModal({
      title: s.id ? 'Edit supplier' : 'Add supplier',
      size: 'wide',
      body: html`
        <div class="form-grid">
          <div class="field full"><label>Supplier name <span class="req">*</span></label><input type="text" name="name" value="${s.name}" maxlength="120" required></div>
          <div class="field"><label>Contact person</label><input type="text" name="contact_person" value="${s.contact_person}" maxlength="100"></div>
          <div class="field"><label>Contact number</label><input type="text" name="phone" value="${s.phone}" maxlength="40"></div>
          <div class="field"><label>Email address</label><input type="email" name="email" value="${s.email}" maxlength="120"></div>
          <div class="field"><label>Status</label><select name="status"><option value="active" ${s.status === 'active' ? 'selected' : ''}>Active</option><option value="inactive" ${s.status === 'inactive' ? 'selected' : ''}>Inactive</option></select></div>
          <div class="field full"><label>Business address</label><input type="text" name="address" value="${s.address}" maxlength="255"></div>
        </div>`,
      onSubmit: async (v) => {
        if (s.id) await put(`/api/suppliers/${s.id}`, v);
        else await post('/api/suppliers', v);
        toast('Supplier saved.', 'ok');
        await load();
      },
    });
  }

  $('#sup-table', container).addEventListener('click', async (e) => {
    const row = e.target.closest('tr[data-id]');
    if (!row) return;
    const s = list.find((x) => String(x.id) === row.dataset.id);
    const act = e.target.closest('[data-act]');
    const action = act ? act.dataset.act : 'view';
    if (action === 'view') return view(s.id);
    if (action === 'edit') return form(s);
    const ok = await confirmDialog({
      title: 'Delete supplier', danger: true, confirmLabel: 'Delete',
      message: html`<p style="margin:0">Delete <strong>${s.name}</strong>?</p><p class="muted">Suppliers that still have products cannot be deleted. Mark them as inactive instead.</p>`,
    });
    if (!ok) return;
    try { await del(`/api/suppliers/${s.id}`); toast('Supplier deleted.', 'ok'); load(); } catch (err) { toast(err.message, 'bad'); }
  });

  $('#s-search', container).addEventListener('input', debounce((e) => { filters.search = e.target.value.trim(); load(); }));
  $('#s-status', container).addEventListener('change', (e) => { filters.status = e.target.value; load(); });
  const add = $('#add', container);
  if (add) add.addEventListener('click', () => form(null));
  await load();
}
