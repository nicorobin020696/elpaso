import { get, post, put } from '../api.js';
import { app } from '../state.js';
import { html, raw, mount, $, $$, formValues } from '../util.js';
import { icon } from '../icons.js';
import { toast } from '../ui.js';
import { receiptMarkup } from '../receipt.js';

const sampleSale = () => ({
  receipt_no: 'RCP-000123', transaction_no: 'TXN-20260101-0001', created_at: '2026-01-01 10:30:00', staff: app.user.full_name,
  status: 'completed', payment_method: 'Cash', total: 28.98, amount_received: 30, change: 1.02,
  items: [
    { name: '9mm FMJ 115gr (50 rds)', quantity: 1, unit_price: 17.99, subtotal: 17.99 },
    { name: 'Foam Earplugs (10 pairs)', quantity: 1, unit_price: 5.99, subtotal: 5.99 },
    { name: 'Gun Oil 4 oz', quantity: 1, unit_price: 4.99, subtotal: 4.99 },
  ],
});

export async function render(container) {
  const canCompany = app.can('settings.manage');
  const canDb = app.can('db.manage');
  let tab = canCompany ? 'company' : 'database';

  mount(container, html`
    <div class="page-head"><h1>${raw(icon('cog'))} System Settings</h1></div>
    <div class="tabs">
      ${canCompany ? html`<button type="button" data-tab="company" class="${tab === 'company' ? 'active' : ''}">Company &amp; receipt</button>` : ''}
      ${canDb ? html`<button type="button" data-tab="database" class="${tab === 'database' ? 'active' : ''}">Database connection</button>` : ''}
      <button type="button" data-tab="about">About</button>
    </div>
    <div id="panel"></div>`);

  const panel = $('#panel', container);

  // ---------------------------------------------------------------- company
  async function company() {
    const c = await get('/api/settings/company');
    mount(panel, html`
      <div class="notice">These details appear on every receipt and printed report. The address, phone and e-mail start as placeholders, replace them with the real company information.</div>
      <div style="display:grid;grid-template-columns:minmax(0,1.2fr) minmax(0,1fr);gap:16px;align-items:start">
        <form class="card" id="company-form"><div class="card-head">Company details</div><div class="card-body">
          <div class="form-grid">
            <div class="field full"><label>Company name</label><input type="text" name="company_name" value="${c.company_name}" maxlength="100" required></div>
            <div class="field full"><label>Address</label><input type="text" name="company_address" value="${c.company_address}" maxlength="200"></div>
            <div class="field"><label>Phone</label><input type="text" name="company_phone" value="${c.company_phone}" maxlength="40"></div>
            <div class="field"><label>Email</label><input type="text" name="company_email" value="${c.company_email}" maxlength="100"></div>
            <div class="field"><label>Website</label><input type="text" name="company_website" value="${c.company_website}" maxlength="100"></div>
            <div class="field"><label>Tax ID / EIN</label><input type="text" name="tax_id" value="${c.tax_id}" maxlength="40"></div>
            <div class="field"><label>Currency symbol</label><input type="text" name="currency_symbol" value="${c.currency_symbol}" maxlength="4" required></div>
            <div class="field"><label>Receipt number prefix</label><input type="text" name="receipt_prefix" value="${c.receipt_prefix}" maxlength="8" required><div class="hint">Applies to new receipts only.</div></div>
            <div class="field"><label>Transaction ID prefix</label><input type="text" name="transaction_prefix" value="${c.transaction_prefix}" maxlength="8" required></div>
            <div class="field full"><label>Receipt thank-you message</label><input type="text" name="receipt_footer" value="${c.receipt_footer}" maxlength="200"></div>
          </div>
          <div id="company-msg"></div>
          <div style="margin-top:12px;text-align:right"><button class="btn btn-primary" type="submit">${raw(icon('check'))} Save settings</button></div>
        </div></form>
        <div class="card"><div class="card-head">Receipt preview</div><div class="card-body"><div class="receipt-preview" id="preview"></div>
          <p class="muted" style="margin-bottom:0">To use the real logo, copy the company logo to <span class="mono">web/assets/logo.png</span> and reload.</p></div></div>
      </div>`);

    const form = $('#company-form', panel);
    const drawPreview = () => mount($('#preview', panel), receiptMarkup(sampleSale(), formValues(form)));
    drawPreview();
    form.addEventListener('input', drawPreview);
    form.addEventListener('submit', async (e) => {
      e.preventDefault();
      try {
        await put('/api/settings/company', formValues(form));
        app.setMe(await get('/api/me'));
        toast('Settings saved.', 'ok');
        mount($('#company-msg', panel), '');
      } catch (err) {
        mount($('#company-msg', panel), html`<div class="form-error">${err.message}</div>`);
      }
    });
  }

  // ---------------------------------------------------------------- database
  async function database() {
    const d = await get('/api/settings/database');
    const demo = d.active_driver === 'sqlite';
    mount(panel, html`
      <div class="card"><div class="card-head">Current connection</div><div class="card-body">
        <dl class="kv">
          <dt>In use right now</dt><dd><strong>${d.active_description}</strong> ${demo ? html`<span class="badge low">DEMO database</span>` : html`<span class="badge ok">MySQL / MariaDB</span>`}</dd>
          <dt>Config file</dt><dd class="mono">${d.config_file}</dd>
          <dt>MySQL driver in this build</dt><dd>${d.mysql_driver_available ? html`<span class="badge ok">Included</span>` : html`<span class="badge muted">Not included</span> <span class="muted">- rebuild with -DEPFR_WITH_MYSQL=ON (see README)</span>`}</dd>
        </dl>
        ${demo ? html`<div class="notice warn" style="margin:12px 0 0">The system is running on the local SQLite demo file. Nothing is connected to MySQL yet. When the MySQL server is ready, import the SQL files with HeidiSQL, enter the connection below and restart the program.</div>` : ''}
      </div></div>
      <form class="card" id="db-form"><div class="card-head">Connection settings (saved in config/database.ini)</div><div class="card-body">
        <div class="form-grid">
          <div class="field"><label>Database type</label><select name="driver"><option value="sqlite" ${d.driver === 'sqlite' ? 'selected' : ''}>SQLite demo file (no server)</option><option value="mysql" ${d.driver === 'mysql' ? 'selected' : ''}>MySQL / MariaDB</option></select></div>
          <div class="field"><label>Database name</label><input type="text" name="name" value="${d.name}" maxlength="80"></div>
          <div class="field"><label>Host</label><input type="text" name="host" value="${d.host}" maxlength="120"></div>
          <div class="field"><label>Port</label><input type="number" name="port" value="${d.port}" min="1" max="65535"></div>
          <div class="field"><label>User</label><input type="text" name="user" value="${d.user}" maxlength="80" autocomplete="off"></div>
          <div class="field"><label>Password</label><input type="password" name="password" placeholder="${d.password_set ? 'Saved - leave empty to keep it' : 'Not set'}" autocomplete="new-password"></div>
        </div>
        <div id="db-msg" style="margin-top:12px"></div>
        <div style="margin-top:12px;display:flex;gap:8px;justify-content:flex-end">
          <button class="btn" type="button" id="db-test">${raw(icon('db'))} Test connection</button>
          <button class="btn btn-primary" type="submit">${raw(icon('check'))} Save connection</button>
        </div>
      </div></form>`);

    const form = $('#db-form', panel);
    const msg = $('#db-msg', panel);
    $('#db-test', panel).addEventListener('click', async () => {
      mount(msg, html`<div class="notice">Testing...</div>`);
      try {
        const r = await post('/api/settings/database/test', formValues(form));
        mount(msg, html`<div class="${r.ok ? 'notice' : 'form-error'}">${r.message}</div>`);
      } catch (e) { mount(msg, html`<div class="form-error">${e.message}</div>`); }
    });
    form.addEventListener('submit', async (e) => {
      e.preventDefault();
      try {
        const r = await put('/api/settings/database', formValues(form));
        mount(msg, html`<div class="notice">${r.message}</div>`);
      } catch (err) { mount(msg, html`<div class="form-error">${err.message}</div>`); }
    });
  }

  function about() {
    mount(panel, html`
      <div class="card"><div class="card-head">About this system</div><div class="card-body">
        <dl class="kv">
          <dt>Application</dt><dd>El Paso Firing Range - Inventory Management System</dd>
          <dt>Version</dt><dd>1.0 (demo)</dd>
          <dt>Signed in as</dt><dd>${app.user.full_name} (${app.user.role_name})</dd>
          <dt>Database</dt><dd>${app.info.database}</dd>
          <dt>Data</dt><dd>${app.info.demo_data ? 'Demonstration data (fictional)' : 'Live data'}</dd>
        </dl></div></div>`);
  }

  const show = async () => {
    $$('.tabs button', container).forEach((b) => b.classList.toggle('active', b.dataset.tab === tab));
    try {
      if (tab === 'company') await company();
      else if (tab === 'database') await database();
      else about();
    } catch (e) { mount(panel, html`<div class="notice bad">${e.message}</div>`); }
  };
  $$('.tabs button', container).forEach((b) => b.addEventListener('click', () => { tab = b.dataset.tab; show(); }));
  await show();
}
