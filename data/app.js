const PAGES = [
  ['index.html', 'Waage', '<path d="M4 20h16M12 20V8M5 8h14M5 8l-2.5 6a2.5 2.5 0 0 0 5 0zM19 8l-2.5 6a2.5 2.5 0 0 0 5 0zM12 8V4"/>'],
  ['scale.html', 'Einstellungen', '<path d="M4 7h9M17 7h3M4 17h3M11 17h9"/><circle cx="15" cy="7" r="2"/><circle cx="9" cy="17" r="2"/>'],
  ['calibrate.html', 'Kalibrieren', '<circle cx="12" cy="12" r="8"/><circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3"/>'],
  ['network.html', 'Netzwerk', '<path d="M3 9.5a13 13 0 0 1 18 0M6.5 13a8 8 0 0 1 11 0M10 16.5a3 3 0 0 1 4 0"/><circle cx="12" cy="20" r="0.6"/>'],
];
const ACCESS_CODE = 'ZZZ';
const $ = (id) => document.getElementById(id);

function renderNav() {
  const current = location.pathname.split('/').pop() || 'index.html';
  const nav = document.createElement('nav');
  nav.className = 'nav';
  nav.setAttribute('aria-label', 'Hauptmenü');
  for (const [href, label, icon] of PAGES) {
    const link = document.createElement('a');
    link.href = href;
    link.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true">' + icon + '</svg>';
    link.append(label);
    if (href === current) link.setAttribute('aria-current', 'page');
    nav.append(link);
  }
  document.body.prepend(nav);
}

// Der ESP bedient nur einen Client: Anfragen nacheinander stellen, nie parallel
async function api(path, timeoutMs = 6000) {
  const controller = new AbortController();
  const timer = setTimeout(() => controller.abort(), timeoutMs);
  try {
    const response = await fetch('/api/' + path, { signal: controller.signal });
    if (!response.ok) throw new Error('HTTP ' + response.status);
    return await response.json();
  } finally {
    clearTimeout(timer);
  }
}

function formatWeight(grams, unit, decimals) {
  const factor = { mg: 1000, g: 1, kg: 0.001 }[unit] ?? 1;
  return (grams * factor).toLocaleString('de-DE', {
    minimumFractionDigits: decimals,
    maximumFractionDigits: decimals,
  });
}

function showReading(data) {
  const reading = $('reading');
  reading.classList.remove('is-offline');
  reading.classList.toggle('is-stable', data.stable);
  const state = $('stateText');
  const label = data.stable ? 'Ruhig' : 'In Bewegung';
  state.textContent = '';
  state.className = 'state-box ' + (data.stable ? 'is-calm' : 'is-moving');
  state.title = label;
  state.setAttribute('aria-label', label);
}

function showOffline() {
  const reading = $('reading');
  reading.classList.remove('is-stable');
  reading.classList.add('is-offline');
  const state = $('stateText');
  state.className = '';
  state.removeAttribute('title');
  state.removeAttribute('aria-label');
  state.textContent = 'Keine Verbindung zur Waage';
}

// Fragt die Waage ab, solange pause() nicht aktiv ist
function startPolling(onData, intervalMs = 500) {
  let paused = false;
  async function tick() {
    if (!paused) {
      try {
        const data = await api('scale');
        if (!paused) {
          showReading(data);
          onData(data);
        }
      } catch {
        if (!paused) showOffline();
      }
    }
    setTimeout(tick, intervalMs);
  }
  tick();
  return (value) => { paused = value; };
}

function setMessage(text, kind, target = 'message') {
  const message = $(target);
  message.textContent = text;
  message.className = 'message' + (kind ? ' is-' + kind : '');
}

function readAccess() {
  try { return sessionStorage.getItem('access') === '1'; } catch { return false; }
}

function storeAccess() {
  try { sessionStorage.setItem('access', '1'); } catch { /* gilt dann nur fuer diese Seite */ }
}

// Schuetzt nur vor versehentlichem Verstellen, nicht vor Zugriff auf die API
function requireCode(onUnlocked) {
  const unlock = () => {
    $('lock').hidden = true;
    $('content').hidden = false;
    onUnlocked();
  };
  if (readAccess()) {
    unlock();
    return;
  }
  $('lock').hidden = false;
  $('lock').addEventListener('submit', (event) => {
    event.preventDefault();
    if ($('code').value === ACCESS_CODE) {
      storeAccess();
      unlock();
    } else {
      $('lockError').textContent = 'Der Code stimmt nicht.';
      $('code').select();
    }
  });
  $('code').focus();
}

renderNav();
