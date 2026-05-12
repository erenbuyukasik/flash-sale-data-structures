/* ─────────────────────────────────────────
   FLASH SALE — app.js
   Frontend logic: navigation, API calls, DOM updates
───────────────────────────────────────── */

// ─── NAVIGATION ───────────────────────────
const sections = ['products', 'campaigns', 'orders', 'relations', 'performance'];
const sectionTitles = {
  products:    { title: 'Ürün Yönetimi',       sub: 'Ürün ekle, ara ve yönet' },
  campaigns:   { title: 'Kampanya Yönetimi',   sub: 'Kampanya ekle ve takip et' },
  orders:      { title: 'Sipariş Yönetimi',    sub: 'VIP ve normal sipariş kuyruğu' },
  relations:   { title: 'Ürün İlişkileri',     sub: 'Graf tabanlı öneri sistemi' },
  performance: { title: 'Performans Testi',    sub: 'Veri yapısı karşılaştırmalı analiz' },
};

document.querySelectorAll('.nav-btn').forEach(btn => {
  btn.addEventListener('click', () => {
    const target = btn.dataset.section;
    switchSection(target);
  });
});

function switchSection(name) {
  sections.forEach(s => {
    document.getElementById(`section-${s}`).classList.remove('active');
    document.getElementById(`nav-${s}`).classList.remove('active');
  });
  document.getElementById(`section-${name}`).classList.add('active');
  document.getElementById(`nav-${name}`).classList.add('active');

  const meta = sectionTitles[name];
  document.getElementById('page-title').textContent   = meta.title;
  document.getElementById('page-subtitle').textContent = meta.sub;

  // Auto-load on enter
  if (name === 'products')  loadProducts();
  if (name === 'campaigns') { showUrgentCampaign(); campaignHistory(); }
}

// ─── TOAST ────────────────────────────────
function toast(message, type = 'info') {
  const container = document.getElementById('toast-container');
  const el = document.createElement('div');
  el.className = `toast ${type}`;
  const icons = { success: '✅', error: '❌', info: 'ℹ️' };
  el.innerHTML = `<span>${icons[type] || 'ℹ️'}</span><span>${message}</span>`;
  container.appendChild(el);
  setTimeout(() => { el.style.opacity = '0'; el.style.transform = 'translateX(20px)'; el.style.transition = '.3s'; setTimeout(() => el.remove(), 300); }, 3500);
}

// ─── API HELPER ───────────────────────────
async function api(url, method = 'GET', body = null) {
  const opts = { method, headers: { 'Content-Type': 'application/json' } };
  if (body) opts.body = JSON.stringify(body);
  try {
    const res = await fetch(url, opts);
    return await res.json();
  } catch (e) {
    return { success: false, message: 'Sunucuya bağlanılamadı. Flask çalışıyor mu?' };
  }
}

// ─── PRODUCTS ─────────────────────────────
async function loadProducts() {
  const data = await api('/api/products');
  const tbody = document.getElementById('product-tbody');
  const products = data.products || [];
  document.getElementById('product-count').textContent = products.length;

  if (!products.length) {
    tbody.innerHTML = '<tr><td colspan="5" class="empty-row">Henüz ürün yok.</td></tr>';
    return;
  }

  tbody.innerHTML = products.map(p => `
    <tr>
      <td>#${p.id}</td>
      <td>${p.name}</td>
      <td><span style="background:var(--accent-dim);color:var(--accent-light);padding:2px 8px;border-radius:99px;font-size:.75rem;">${p.category}</span></td>
      <td style="color:var(--gold);font-weight:600;">₺${Number(p.price).toLocaleString('tr-TR', {minimumFractionDigits:2})}</td>
      <td><span style="color:${p.stock > 10 ? 'var(--success)' : 'var(--danger)'};">${p.stock}</span></td>
    </tr>
  `).join('');
}

async function addProduct(e) {
  e.preventDefault();
  const btn = e.submitter || e.target.querySelector('button[type=submit]');
  setLoading(btn, true);

  const data = await api('/api/products/add', 'POST', {
    id:       +document.getElementById('ap-id').value,
    name:     document.getElementById('ap-name').value,
    category: document.getElementById('ap-category').value,
    price:    +document.getElementById('ap-price').value,
    stock:    +document.getElementById('ap-stock').value,
  });

  setLoading(btn, false);
  toast(data.message || (data.success ? 'Ürün eklendi!' : 'Hata!'), data.success ? 'success' : 'error');
  if (data.success) { e.target.reset(); loadProducts(); }
}

async function findProduct(e) {
  e.preventDefault();
  const btn = e.submitter || e.target.querySelector('button[type=submit]');
  setLoading(btn, true);
  const data = await api('/api/products/find', 'POST', { id: +document.getElementById('fp-id').value });
  setLoading(btn, false);

  const box = document.getElementById('find-result');
  box.style.display = 'block';
  box.className = `result-box ${data.success ? 'success' : 'error'}`;
  box.textContent = data.message || 'Sonuç alınamadı.';
}

async function priceRange(e) {
  e.preventDefault();
  const btn = e.submitter || e.target.querySelector('button[type=submit]');
  setLoading(btn, true);
  const data = await api('/api/products/price-range', 'POST', {
    minPrice: +document.getElementById('pr-min').value,
    maxPrice: +document.getElementById('pr-max').value,
  });
  setLoading(btn, false);

  const box = document.getElementById('price-range-result');
  box.style.display = 'block';
  box.className = 'result-box';
  box.textContent = data.message || 'Sonuç bulunamadı.';
}

async function updatePrice(e) {
  e.preventDefault();
  const btn = e.submitter || e.target.querySelector('button[type=submit]');
  setLoading(btn, true);
  const data = await api('/api/products/update-price', 'POST', {
    id:       +document.getElementById('up-id').value,
    newPrice: +document.getElementById('up-price').value,
  });
  setLoading(btn, false);
  toast(data.message || (data.success ? 'Fiyat güncellendi!' : 'Hata!'), data.success ? 'success' : 'error');
  if (data.success) { e.target.reset(); loadProducts(); }
}

async function deleteProduct(e) {
  e.preventDefault();
  const btn = e.submitter || e.target.querySelector('button[type=submit]');
  setLoading(btn, true);
  const data = await api('/api/products/delete', 'POST', {
    id: +document.getElementById('dp-id').value,
  });
  setLoading(btn, false);
  toast(data.message || (data.success ? 'Ürün silindi!' : 'Hata!'), data.success ? 'success' : 'error');
  if (data.success) { e.target.reset(); loadProducts(); }
}

// ─── CAMPAIGNS ────────────────────────────
async function addCampaign(e) {
  e.preventDefault();
  const btn = e.submitter || e.target.querySelector('button[type=submit]');
  setLoading(btn, true);
  const data = await api('/api/campaigns/add', 'POST', {
    id:           +document.getElementById('c-id').value,
    productId:    +document.getElementById('c-pid').value,
    discountRate: +document.getElementById('c-discount').value,
    remainingTime:+document.getElementById('c-time').value,
  });
  setLoading(btn, false);
  toast(data.message || (data.success ? 'Kampanya eklendi!' : 'Hata!'), data.success ? 'success' : 'error');
  if (data.success) { e.target.reset(); showUrgentCampaign(); }
}

async function showUrgentCampaign() {
  const data = await api('/api/campaigns/urgent');
  const el = document.getElementById('urgent-campaign-display');

  if (!data.success || !data.message) {
    el.innerHTML = '<span class="muted">Aktif kampanya yok.</span>';
    return;
  }

  // Parse lines like "Kampanya ID: 1", "Urun ID: 101" etc.
  const lines = data.message.split('\n').filter(l => l.trim());
  const parsed = {};
  lines.forEach(l => {
    const m = l.match(/^(.+?):\s*(.+)$/);
    if (m) parsed[m[1].trim()] = m[2].trim();
  });

  const stats = [
    { label: 'Kampanya ID',  val: parsed['Kampanya ID'] || '—',                     cls: '' },
    { label: 'Ürün ID',      val: parsed['Urun ID'] || '—',                          cls: '' },
    { label: 'İndirim',      val: (parsed['Indirim'] || '—') + (parsed['Indirim'] ? '' : ''), cls: '' },
    { label: 'Kalan Süre',   val: parsed['Kalan sure'] || '—',                       cls: 'countdown' },
  ];

  if (Object.keys(parsed).length < 2) {
    el.innerHTML = `<span class="muted">${data.message}</span>`;
    return;
  }

  el.innerHTML = stats.map(s => `
    <div class="urgent-stat">
      <span class="urgent-stat-label">${s.label}</span>
      <span class="urgent-stat-val ${s.cls}">${s.val}</span>
    </div>
  `).join('<div style="width:1px;background:var(--border);height:40px;"></div>');
}

async function finishCampaign() {
  const data = await api('/api/campaigns/finish', 'POST');
  toast(data.message || (data.success ? 'Kampanya tamamlandı!' : 'Hata!'), data.success ? 'success' : 'error');
  if (data.success) { showUrgentCampaign(); campaignHistory(); }
}

async function campaignHistory() {
  const data = await api('/api/campaigns/history');
  const el = document.getElementById('campaign-history-display');

  if (!data.message || data.message.toLowerCase().includes('bos') || data.message.toLowerCase().includes('boş')) {
    el.innerHTML = '<span class="muted">Geçmiş kampanya yok.</span>';
    return;
  }

  const lines = data.message.split('\n').filter(l => l.includes('Kampanya ID'));
  if (!lines.length) {
    el.innerHTML = `<pre style="color:var(--text-secondary);font-size:.82rem;">${data.message}</pre>`;
    return;
  }

  el.innerHTML = lines.map(l => {
    const parts = l.split('|').map(p => p.trim());
    return `
      <div class="history-item">
        <span>${parts.join(' — ')}</span>
        <span class="history-badge">Tamamlandı</span>
      </div>`;
  }).join('');
}

// ─── ORDERS ───────────────────────────────
function toggleVipPriority() {
  const isVip = document.getElementById('o-vip').checked;
  document.getElementById('priority-group').style.display = isVip ? 'flex' : 'none';
}

async function addOrder(e) {
  e.preventDefault();
  const btn = e.submitter || e.target.querySelector('button[type=submit]');
  setLoading(btn, true);
  const isVip = document.getElementById('o-vip').checked;

  const data = await api('/api/orders/add', 'POST', {
    id:         +document.getElementById('o-id').value,
    customerId: +document.getElementById('o-cid').value,
    productId:  +document.getElementById('o-pid').value,
    isVip:      isVip,
    priority:   isVip ? (+document.getElementById('o-priority').value || 1) : 0,
  });
  setLoading(btn, false);
  toast(data.message || (data.success ? 'Sipariş eklendi!' : 'Hata!'), data.success ? 'success' : 'error');
  if (data.success) e.target.reset();
}

async function processOrder() {
  const data = await api('/api/orders/process', 'POST');
  const box = document.getElementById('order-result');
  box.style.display = 'block';
  box.className = `result-box ${data.success ? 'success' : 'error'}`;
  box.textContent = data.message || 'Sonuç alınamadı.';
  toast(data.message || (data.success ? 'Sipariş işlendi!' : 'Bekleyen sipariş yok.'), data.success ? 'success' : 'info');
  if (data.success) loadProducts();
}

// ─── RELATIONS ────────────────────────────
async function addRelation(e) {
  e.preventDefault();
  const btn = e.submitter || e.target.querySelector('button[type=submit]');
  setLoading(btn, true);
  const data = await api('/api/relations/add', 'POST', {
    mainProductId:    +document.getElementById('r-main').value,
    relatedProductId: +document.getElementById('r-related').value,
  });
  setLoading(btn, false);
  toast(data.message || (data.success ? 'İlişki eklendi!' : 'Hata!'), data.success ? 'success' : 'error');
  if (data.success) e.target.reset();
}

async function showRelations(e) {
  e.preventDefault();
  const btn = e.submitter || e.target.querySelector('button[type=submit]');
  setLoading(btn, true);
  const data = await api('/api/relations/show', 'POST', { productId: +document.getElementById('sr-id').value });
  setLoading(btn, false);

  const box = document.getElementById('relation-result');
  box.style.display = 'block';
  box.className = 'result-box';
  box.textContent = data.message || 'Sonuç alınamadı.';
}

// ─── UNDO ─────────────────────────────────
async function undoAction() {
  const data = await api('/api/undo', 'POST');
  toast(data.message || (data.success ? 'İşlem geri alındı!' : 'Geri alınacak işlem yok.'), data.success ? 'success' : 'info');
  if (data.success) loadProducts();
}

// ─── PERFORMANCE ──────────────────────────
async function runPerformance() {
  const sizeChoice = +document.querySelector('input[name="perf-size"]:checked').value;
  const btn = document.getElementById('run-perf-btn');
  setLoading(btn, true);
  document.getElementById('perf-btn-text').textContent = 'Çalışıyor...';

  const data = await api('/api/performance', 'POST', { sizeChoice });
  setLoading(btn, false);
  document.getElementById('perf-btn-text').textContent = 'Testi Çalıştır';

  if (!data.success) {
    toast('Performans testi başarısız: ' + (data.message || ''), 'error');
    return;
  }

  document.getElementById('perf-results').style.display = 'grid';
  document.getElementById('perf-raw-card').style.display = 'block';
  document.getElementById('perf-raw').textContent = data.message;

  const r = data.results || {};
  renderBars(
    r.vectorSearch, r.hashMapSearch,
    'bar-vector-search', 'bar-hash-search',
    'val-vector-search', 'val-hash-search',
    'verdict-search', 'HashMap', 'Vector'
  );
  renderBars(
    r.vectorHeap, r.heapSearch,
    'bar-vector-heap', 'bar-heap',
    'val-vector-heap', 'val-heap',
    'verdict-heap', 'Heap', 'Vector'
  );
  renderBars(
    r.vectorPrice, r.mapPrice,
    'bar-vector-price', 'bar-map-price',
    'val-vector-price', 'val-map-price',
    'verdict-price', 'Map/BST', 'Vector'
  );
}

function renderBars(a, b, barAId, barBId, valAId, valBId, verdictId, nameFast, nameSlow) {
  if (a == null || b == null) return;
  const max = Math.max(a, b) || 1;
  setTimeout(() => {
    document.getElementById(barAId).style.width = `${(a / max) * 100}%`;
    document.getElementById(barBId).style.width = `${(b / max) * 100}%`;
  }, 50);
  document.getElementById(valAId).textContent = `${a} µs`;
  document.getElementById(valBId).textContent = `${b} µs`;

  // Verdict
  const winner = b < a ? nameFast : nameSlow;
  const ratio  = b < a ? (a / Math.max(b, 1)).toFixed(1) : (b / Math.max(a, 1)).toFixed(1);
  document.getElementById(verdictId).textContent =
    `✓ ${winner} ${ratio}x daha hızlı`;
}

// ─── UTILITY ──────────────────────────────
function setLoading(btn, state) {
  if (!btn) return;
  btn.classList.toggle('loading', state);
}

// ─── INIT ─────────────────────────────────
document.addEventListener('DOMContentLoaded', () => {
  loadProducts();
  showUrgentCampaign();
});
