import { get, post, setUnauthorizedHandler } from './api.js';
import { app, detectLogo } from './state.js';
import { html, raw, mount, $, $$, esc } from './util.js';
import { icon } from './icons.js';
import { toast, formModal } from './ui.js';

import * as dashboard from './pages/dashboard.js';
import * as inventory from './pages/inventory.js';
import * as categories from './pages/categories.js';
import * as suppliers from './pages/suppliers.js';
import * as sales from './pages/sales.js';
import * as salesHistory from './pages/history.js';
import * as receipts from './pages/receipts.js';
import * as reports from './pages/reports.js';
import * as users from './pages/users.js';
import * as settings from './pages/settings.js';

const routes = [
  { id: 'dashboard', label: 'Dashboard', icon: 'dashboard', allowed: () => app.can('dashboard.view'), page: dashboard },
  { id: 'inventory', label: 'Inventory', icon: 'box', allowed: () => app.can('inventory.view'), page: inventory },
  { id: 'categories', label: 'Categories', icon: 'tag', allowed: () => app.can('categories.view'), page: categories },
  { id: 'suppliers', label: 'Suppliers', icon: 'truck', allowed: () => app.can('suppliers.view'), page: suppliers },
  { id: 'sales', label: 'Sales / Transactions', icon: 'cart', allowed: () => app.can('sales.create'), page: sales },
  { id: 'history', label: 'Sales History', icon: 'history', allowed: () => app.canAny('sales.view_all', 'sales.view_own'), page: salesHistory },
  { id: 'receipts', label: 'Receipts', icon: 'receipt', allowed: () => app.can('receipts.print'), page: receipts },
  { id: 'reports', label: 'Reports & Analytics', icon: 'chart', allowed: () => app.can('reports.view'), page: reports },
  { id: 'users', label: 'User Management', icon: 'users', allowed: () => app.can('users.view'), page: users },
  { id: 'settings', label: 'System Settings', icon: 'cog', allowed: () => app.canAny('settings.manage', 'db.manage'), page: settings },
];

const root = document.getElementById('app');
let currentCleanup = null;

// ---------------------------------------------------------------- login
function showLogin(info, message) {
  currentCleanup && currentCleanup();
  currentCleanup = null;
  const accounts = info.demo_accounts || [];
  mount(root, html`
    <div class="login-page">
      <form class="login-box" id="login-form" autocomplete="off">
        <div class="logo">
          <img src="${app.logo}" alt="Company logo">
          <h1>${info.company_name || 'El Paso Firing Range'}</h1>
          <div class="muted">Inventory Management System</div>
        </div>
        ${message ? html`<div class="form-error">${message}</div>` : ''}
        <div class="field"><label for="u">Username</label><input id="u" name="username" type="text" required autofocus></div>
        <div class="field"><label for="p">Password</label><input id="p" name="password" type="password" required></div>
        <button class="btn btn-primary" type="submit">Sign in</button>
        ${info.demo_database || info.demo_data ? html`
          <div class="demo-accounts">
            <strong>Demo version</strong> - sample data only. ${info.demo_database ? 'Running on the local demo database (SQLite), not MySQL.' : ''}
            ${accounts.length ? html`
              <div class="muted" style="margin-top:6px">Click an account to fill in the form:</div>
              <table>${accounts.map((a) => html`<tr data-user="${a.username}" data-pass="${a.password}"><td>${a.role}</td><td class="mono">${a.username}</td><td class="mono">${a.password}</td></tr>`)}</table>` : ''}
          </div>` : ''}
      </form>
    </div>`);

  $$('.demo-accounts tr', root).forEach((tr) =>
    tr.addEventListener('click', () => {
      $('#u', root).value = tr.dataset.user;
      $('#p', root).value = tr.dataset.pass;
    }));

  $('#login-form', root).addEventListener('submit', async (e) => {
    e.preventDefault();
    const form = e.target;
    const btn = $('button[type=submit]', form);
    btn.disabled = true;
    try {
      const me = await post('/api/login', { username: form.username.value, password: form.password.value });
      app.setMe(me);
      startShell();
    } catch (err) {
      showLogin(info, err.message);
    }
  });
}

// ---------------------------------------------------------------- shell
function startShell() {
  const first = routes.find((r) => r.allowed());
  if (!location.hash || location.hash === '#') window.history.replaceState(null, '', `#/${first ? first.id : 'inventory'}`);

  const info = app.info;
  const demoNote = info.demo_database
    ? 'DEMO VERSION - sample data on a local demo database (SQLite). It is not connected to MySQL.'
    : info.demo_data
      ? 'DEMO DATA - the records in this system are fictional and for demonstration only.'
      : '';

  mount(root, html`
    <header id="topbar">
      <div class="brand"><img src="${app.logo}" alt=""><span>${app.company.company_name || 'El Paso Firing Range'}</span></div>
      <div class="spacer"></div>
      <div class="userbox">
        <button class="userbtn" id="userbtn" type="button">${raw(icon('users', 16))}<span>${app.user.full_name} <small>(${app.user.role_name})</small></span>${raw(icon('caret', 14))}</button>
        <div class="usermenu hidden" id="usermenu">
          <button type="button" id="pw-btn">${raw(icon('key', 16))} Change my password</button>
          <button type="button" id="logout-btn">${raw(icon('logout', 16))} Sign out</button>
        </div>
      </div>
    </header>
    ${demoNote ? html`<div id="demo-banner">${raw(icon('alert', 15))}<span>${demoNote}</span></div>` : ''}
    <div id="layout">
      <nav id="sidebar">
        <div class="section">Modules</div>
        ${routes.filter((r) => r.allowed()).map((r) => html`<a class="nav" href="#/${r.id}" data-route="${r.id}">${raw(icon(r.icon))}<span>${r.label}</span></a>`)}
      </nav>
      <main id="content"></main>
    </div>`);

  const menu = $('#usermenu', root);
  $('#userbtn', root).addEventListener('click', (e) => { e.stopPropagation(); menu.classList.toggle('hidden'); });
  document.addEventListener('click', () => menu.classList.add('hidden'));
  $('#logout-btn', root).addEventListener('click', logout);
  $('#pw-btn', root).addEventListener('click', changePassword);

  renderRoute();
}

async function logout() {
  try { await post('/api/logout'); } catch (e) { /* already gone */ }
  app.setMe(null);
  window.history.replaceState(null, '', location.pathname);
  showLogin(await get('/api/app-info'));
}

function changePassword() {
  formModal({
    title: 'Change my password',
    size: 'narrow',
    submitLabel: 'Change password',
    body: html`
      <div class="field"><label>Current password</label><input type="password" name="current_password" required></div>
      <div class="field" style="margin-top:10px"><label>New password</label><input type="password" name="new_password" required minlength="8"><div class="hint">At least 8 characters.</div></div>
      <div class="field" style="margin-top:10px"><label>Repeat new password</label><input type="password" name="repeat" required></div>`,
    onSubmit: async (v) => {
      if (v.new_password !== v.repeat) throw new Error('The two new passwords do not match.');
      await post('/api/me/password', { current_password: v.current_password, new_password: v.new_password });
      toast('Password changed.', 'ok');
    },
  });
}

// ---------------------------------------------------------------- router
function renderRoute() {
  if (!app.me) return;
  const [path, queryString] = location.hash.replace(/^#\/?/, '').split('?');
  const query = Object.fromEntries(new URLSearchParams(queryString || ''));
  const route = routes.find((r) => r.id === (path || '')) || routes.find((r) => r.allowed());

  $$('#sidebar a.nav', root).forEach((a) => a.classList.toggle('active', route && a.dataset.route === route.id));
  const content = $('#content', root);
  if (!content) return;
  currentCleanup && currentCleanup();
  currentCleanup = null;

  if (!route || !route.allowed()) {
    mount(content, html`<div class="card"><div class="card-body"><h2>No access</h2><p class="muted">Your account does not have permission to open this page.</p></div></div>`);
    return;
  }
  content.scrollTop = 0;
  try {
    const result = route.page.render(content, query);
    if (result && result.catch) result.catch((e) => showPageError(content, e));
    if (result && typeof result.then !== 'function' && typeof result === 'function') currentCleanup = result;
  } catch (e) {
    showPageError(content, e);
  }
}

function showPageError(content, e) {
  console.error(e);
  mount(content, html`<div class="notice bad">This page could not be loaded: ${e.message}</div>`);
}

window.addEventListener('hashchange', renderRoute);

setUnauthorizedHandler(async () => {
  if (!app.me) return;
  app.setMe(null);
  toast('Your session has ended. Please sign in again.', 'bad');
  window.history.replaceState(null, '', location.pathname);
  showLogin(await get('/api/app-info'));
});

// ---------------------------------------------------------------- start
(async function boot() {
  app.logo = await detectLogo();
  try {
    const info = await get('/api/app-info');
    try {
      app.setMe(await get('/api/me'));
      startShell();
    } catch (e) {
      showLogin(info);
    }
  } catch (e) {
    mount(root, html`<div class="login-page"><div class="login-box"><h1>Cannot reach the program</h1><p class="muted">${e.message}</p></div></div>`);
  }
})();
