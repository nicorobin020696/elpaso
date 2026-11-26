// Receipt template. The same markup is used on screen and for printing.
import { html, raw, money, dateTime } from './util.js';
import { app } from './state.js';
import { get } from './api.js';
import { openModal, printMarkup, toast } from './ui.js';
import { icon } from './icons.js';

export function receiptMarkup(sale, company) {
  const c = company || {};
  const cash = sale.payment_method === 'Cash';
  return html`
    <div class="receipt">
      <div class="logo"><img src="${app.logo}" alt=""></div>
      <h2>${c.company_name || 'El Paso Firing Range'}</h2>
      <div class="center-lines">
        ${c.company_address || ''}<br>
        ${c.company_phone || ''}${c.company_email ? ' | ' + c.company_email : ''}
        ${c.company_website ? html`<br>${c.company_website}` : ''}
        ${c.tax_id ? html`<br>Tax ID: ${c.tax_id}` : ''}
      </div>
      <hr>
      <div class="row"><span>Receipt No.</span><strong>${sale.receipt_no}</strong></div>
      <div class="row"><span>Transaction ID</span><span>${sale.transaction_no}</span></div>
      <div class="row"><span>Date / Time</span><span>${dateTime(sale.created_at)}</span></div>
      <div class="row"><span>Cashier</span><span>${sale.staff}</span></div>
      ${sale.status === 'voided' ? html`<div class="void">*** VOIDED ***</div>` : ''}
      <hr>
      <table>
        <thead><tr><th>Item</th><th class="r">Qty</th><th class="r">Price</th><th class="r">Amount</th></tr></thead>
        <tbody>
          ${sale.items.map((i) => html`<tr>
            <td>${i.name}</td><td class="r">${i.quantity}</td><td class="r">${money(i.unit_price)}</td><td class="r">${money(i.subtotal)}</td>
          </tr>`)}
        </tbody>
      </table>
      <hr>
      <div class="row total"><span>TOTAL</span><span>${money(sale.total)}</span></div>
      <div class="row"><span>Payment Method</span><span>${sale.payment_method}</span></div>
      <div class="row"><span>Amount Received</span><span>${money(sale.amount_received)}</span></div>
      <div class="row"><span>Change</span><span>${money(sale.change)}</span></div>
      ${cash ? '' : html`<div class="center-lines" style="margin-top:4px">(${sale.payment_method} payment - exact amount)</div>`}
      <hr>
      <div class="thanks">${c.receipt_footer || 'Thank you!'}</div>
    </div>`;
}

export function showReceipt(sale, company) {
  openModal({
    title: `Receipt ${sale.receipt_no}`,
    size: '',
    body: html`<div class="receipt-preview">${receiptMarkup(sale, company)}</div>`,
    buttons: [
      { label: 'Close', onClick: (close) => close() },
      { label: 'Print receipt', kind: 'btn-primary', onClick: () => printMarkup(receiptMarkup(sale, company)) },
    ],
  });
}

// Loads a sale by id and shows its receipt.
export async function openReceiptById(saleId) {
  try {
    const data = await get(`/api/receipts/${saleId}`);
    showReceipt(data.sale, data.company);
  } catch (e) {
    toast(e.message, 'bad');
  }
}

export const printIcon = raw(icon('print'));
