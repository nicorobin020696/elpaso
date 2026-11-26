// Modals, toasts, confirmation dialogs and printing.
import { html, mount, esc, Raw, $, $$ } from './util.js';
import { icon } from './icons.js';

export function toast(message, kind = '') {
  const box = document.getElementById('toasts');
  const el = document.createElement('div');
  el.className = `toast ${kind}`;
  el.textContent = message;
  box.appendChild(el);
  setTimeout(() => el.remove(), kind === 'bad' ? 6000 : 3500);
}

/**
 * openModal({ title, body, size, buttons, onOpen })
 *   buttons: [{ label, kind, onClick(close, modalEl) }]  (onClick may return a promise)
 * returns { close, el }
 */
export function openModal({ title, body, size = '', buttons = [], onOpen, onClose }) {
  const overlay = document.createElement('div');
  overlay.className = 'overlay';
  overlay.innerHTML = `
    <div class="modal ${size}" role="dialog" aria-modal="true">
      <div class="modal-head"><h2>${esc(title)}</h2><button type="button" data-close aria-label="Close">&times;</button></div>
      <div class="modal-body"></div>
      <div class="modal-foot"></div>
    </div>`;
  document.body.appendChild(overlay);

  const bodyEl = $('.modal-body', overlay);
  mount(bodyEl, body instanceof Raw ? body : html`${body}`);
  const foot = $('.modal-foot', overlay);

  let closed = false;
  const close = () => {
    if (closed) return;
    closed = true;
    overlay.remove();
    document.removeEventListener('keydown', onKey);
    if (onClose) onClose();
  };
  const onKey = (e) => { if (e.key === 'Escape') close(); };
  document.addEventListener('keydown', onKey);
  $('[data-close]', overlay).addEventListener('click', close);
  overlay.addEventListener('mousedown', (e) => { if (e.target === overlay) overlay.dataset.down = '1'; });
  overlay.addEventListener('mouseup', (e) => { if (e.target === overlay && overlay.dataset.down) close(); delete overlay.dataset.down; });

  if (!buttons.length) foot.remove();
  buttons.forEach((b) => {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.className = `btn ${b.kind || ''}`;
    btn.textContent = b.label;
    btn.addEventListener('click', async () => {
      if (btn.disabled) return;
      btn.disabled = true;
      try { await b.onClick(close, overlay); } finally { if (!closed) btn.disabled = false; }
    });
    foot.appendChild(btn);
  });

  if (onOpen) onOpen(overlay, close);
  const first = $('input:not([type=hidden]):not([disabled]), select, textarea', bodyEl);
  if (first) first.focus();
  return { close, el: overlay };
}

export function showError(modalEl, message) {
  let box = $('.form-error', modalEl);
  if (!box) {
    box = document.createElement('div');
    box.className = 'form-error';
    $('.modal-body', modalEl).prepend(box);
  }
  box.textContent = message;
  box.scrollIntoView({ block: 'nearest' });
}

/**
 * A form in a modal. onSubmit(values, form) runs when the user presses the main button or Enter.
 * If it throws, the message is shown inside the dialog and nothing is closed.
 */
export function formModal({ title, body, submitLabel = 'Save', size = '', onSubmit, onOpen }) {
  let modal;
  const run = async (close, el) => {
    const form = $('form', el);
    if (!form.reportValidity()) return;
    try {
      const values = {};
      new FormData(form).forEach((v, k) => { values[k] = typeof v === 'string' ? v.trim() : v; });
      const result = await onSubmit(values, form, el);
      if (result !== false) close();
    } catch (e) {
      showError(el, e.message || 'Something went wrong.');
    }
  };
  modal = openModal({
    title,
    size,
    body: html`<form autocomplete="off">${body}</form>`,
    buttons: [
      { label: 'Cancel', onClick: (close) => close() },
      { label: submitLabel, kind: 'btn-primary', onClick: run },
    ],
    onOpen: (el, close) => {
      $('form', el).addEventListener('submit', (e) => { e.preventDefault(); run(close, el); });
      if (onOpen) onOpen(el, close);
    },
  });
  return modal;
}

export function confirmDialog({ title = 'Please confirm', message, confirmLabel = 'Confirm', danger = false }) {
  return new Promise((resolve) => {
    let answered = false;
    openModal({
      title,
      size: 'narrow',
      body: message instanceof Raw ? message : html`<p style="margin:0">${message}</p>`,
      buttons: [
        { label: 'Cancel', onClick: (close) => { answered = true; resolve(false); close(); } },
        { label: confirmLabel, kind: danger ? 'btn-danger solid' : 'btn-primary', onClick: (close) => { answered = true; resolve(true); close(); } },
      ],
      onClose: () => { if (!answered) resolve(false); },
    });
  });
}

export function alertDialog(title, message) {
  openModal({ title, size: 'narrow', body: html`<p style="margin:0">${message}</p>`, buttons: [{ label: 'OK', kind: 'btn-primary', onClick: (c) => c() }] });
}

// Prints a piece of markup through the hidden #print-area (see @media print in app.css).
export function printMarkup(content) {
  const area = document.getElementById('print-area');
  mount(area, content);
  const done = () => { area.innerHTML = ''; window.removeEventListener('afterprint', done); };
  window.addEventListener('afterprint', done);
  window.print();
}

export function downloadUrl(url) {
  const a = document.createElement('a');
  a.href = url;
  a.download = '';
  document.body.appendChild(a);
  a.click();
  a.remove();
}
