import { get, post, put, del } from '../api.js';
import { app } from '../state.js';
import { html, raw, mount, $, num, dateOnly } from '../util.js';
import { icon } from '../icons.js';
import { formModal, confirmDialog, toast } from '../ui.js';

export async function render(container) {
  const manage = app.can('categories.manage');
  let list = [];

  mount(container, html`
    <div class="page-head">
      <h1>${raw(icon('tag'))} Categories</h1>
      <span class="sub" id="cat-count"></span>
      <div class="actions">${manage ? html`<button class="btn btn-primary" id="add" type="button">${raw(icon('plus'))} Add category</button>` : ''}</div>
    </div>
    <div class="card flush"><div class="card-body table-wrap" id="cat-table"></div></div>`);

  async function load() {
    list = (await get('/api/categories')).categories;
    $('#cat-count', container).textContent = `${list.length} categories`;
    mount($('#cat-table', container), list.length ? html`
      <table class="list">
        <thead><tr><th>Name</th><th>Description</th><th class="num">Products</th><th>Created</th><th></th></tr></thead>
        <tbody>${list.map((c) => html`
          <tr data-id="${c.id}">
            <td><strong>${c.name}</strong></td>
            <td>${c.description}</td>
            <td class="num">${num(c.product_count)}</td>
            <td>${dateOnly(c.created_at)}</td>
            <td class="actions">
              ${app.can('inventory.view') ? html`<a class="btn btn-sm" href="#/inventory?category=${c.id}">${raw(icon('list'))} View products</a>` : ''}
              ${manage ? html`<button class="btn btn-sm btn-icon" data-act="edit" title="Edit">${raw(icon('edit'))}</button>
                <button class="btn btn-sm btn-icon btn-danger" data-act="delete" title="Delete">${raw(icon('trash'))}</button>` : ''}
            </td>
          </tr>`)}</tbody>
      </table>` : html`<div class="empty">No categories yet.</div>`);
  }

  function form(c) {
    formModal({
      title: c ? 'Edit category' : 'Add category',
      size: 'narrow',
      body: html`
        <div class="field"><label>Name <span class="req">*</span></label><input type="text" name="name" value="${c ? c.name : ''}" maxlength="80" required></div>
        <div class="field" style="margin-top:10px"><label>Description</label><input type="text" name="description" value="${c ? c.description : ''}" maxlength="255"></div>`,
      onSubmit: async (v) => {
        if (c) await put(`/api/categories/${c.id}`, v);
        else await post('/api/categories', v);
        toast('Category saved.', 'ok');
        await load();
      },
    });
  }

  $('#cat-table', container).addEventListener('click', async (e) => {
    const act = e.target.closest('[data-act]');
    if (!act) return;
    const c = list.find((x) => String(x.id) === act.closest('tr').dataset.id);
    if (act.dataset.act === 'edit') return form(c);
    if (c.product_count > 0) {
      toast(`"${c.name}" still has ${c.product_count} active product(s). Only unused categories can be deleted.`, 'bad');
      return;
    }
    const ok = await confirmDialog({ title: 'Delete category', danger: true, confirmLabel: 'Delete', message: html`<p style="margin:0">Delete the category <strong>${c.name}</strong>?</p>` });
    if (!ok) return;
    try { await del(`/api/categories/${c.id}`); toast('Category deleted.', 'ok'); load(); } catch (err) { toast(err.message, 'bad'); }
  });

  const add = $('#add', container);
  if (add) add.addEventListener('click', () => form(null));
  await load();
}
