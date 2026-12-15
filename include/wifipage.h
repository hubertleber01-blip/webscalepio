#ifndef wifipage_h
#define wifipage_h

#include <Arduino.h>

// WLAN-Setup-Seite, fest in der Firmware. Darf keine externen Dateien laden:
// im AP-Modus gibt es kein Internet (Bootstrap von pv2car.com ist dort nicht erreichbar).
static const char WIFI_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html>
<head>
<title>WLAN Setup</title>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body{font-family:Arial,sans-serif;margin:0;padding:16px;background:#fff;color:#222}
main{max-width:390px;margin:0 auto}
h1{font-size:24px;text-align:center}
label{display:block;margin-top:16px;font-weight:bold}
input[type=text],input[type=password]{width:100%;box-sizing:border-box;padding:10px;font-size:16px;margin-top:4px;border:1px solid #999;border-radius:6px}
.show{margin-top:8px;font-weight:normal}
button{width:100%;margin-top:20px;padding:12px;font-size:16px;color:#fff;background:#0d6efd;border:0;border-radius:6px}
fieldset{margin:16px 0 0;padding:0 12px 12px;border:1px solid #999;border-radius:6px}
legend{font-weight:bold}
.plain{color:#222;background:#fff;border:1px solid #999}
.row-actions{display:grid;grid-template-columns:1fr 1fr 2fr;gap:8px}
[hidden]{display:none!important}
button:disabled{opacity:.4}
#msg{margin-top:16px;text-align:center}
a{display:block;margin-top:20px;text-align:center}
</style>
</head>
<body>
<main>
<h1>Setup WLAN</h1>
<form id="f">
<p>Die Waage probiert die Netze beim Start der Reihe nach, WLAN 1 zuerst.</p>
<div id="networks"></div>
<button type="button" id="add" class="plain">Weiteres WLAN hinzufügen</button>
<label class="show"><input type="checkbox" id="showPwd"> Passwörter anzeigen</label>
<button type="submit" id="save">Speichern und neu starten</button>
</form>
<div id="msg"></div>
<a href="/index.html">Zur Waage</a>
</main>
<template id="rowTemplate">
<fieldset>
<legend></legend>
<label>SSID <input type="text" class="ssid" maxlength="32" autocapitalize="off" autocorrect="off" required></label>
<label>Passwort <input type="password" class="pwd" maxlength="63" autocomplete="off" autocapitalize="off" autocorrect="off"></label>
<div class="row-actions">
<button type="button" class="up plain" aria-label="Nach oben">&uarr;</button>
<button type="button" class="down plain" aria-label="Nach unten">&darr;</button>
<button type="button" class="remove plain">Entfernen</button>
</div>
</fieldset>
</template>
<script>
const $ = id => document.getElementById(id);
let maxNetworks = 5;

const addNetwork = (ssid, old) => {
  const row = $('rowTemplate').content.firstElementChild.cloneNode(true);
  row.dataset.old = old;
  row.querySelector('.ssid').value = ssid;
  row.querySelector('.pwd').placeholder = old === '' ? 'Leer lassen = offenes WLAN' : 'Leer lassen = unverändert';
  row.querySelector('.up').onclick = () => { row.previousElementSibling.before(row); updateRows(); };
  row.querySelector('.down').onclick = () => { row.nextElementSibling.after(row); updateRows(); };
  row.querySelector('.remove').onclick = () => { row.remove(); updateRows(); };
  $('networks').append(row);
  updateRows();
};

const updateRows = () => {
  const rows = [...$('networks').children];
  rows.forEach((row, i) => {
    row.querySelector('legend').textContent = 'WLAN ' + (i + 1);
    row.querySelector('.up').disabled = i === 0;
    row.querySelector('.down').disabled = i === rows.length - 1;
    row.querySelector('.row-actions').hidden = rows.length === 1;
    row.querySelector('.pwd').type = $('showPwd').checked ? 'text' : 'password';
  });
  $('add').hidden = rows.length >= maxNetworks;
};

const networkQuery = () => {
  const rows = [...$('networks').children];
  return 'setconfig?var=WLAN&count=' + rows.length + rows.map((row, i) =>
    '&ssid' + i + '=' + encodeURIComponent(row.querySelector('.ssid').value) +
    '&pwd' + i + '=' + encodeURIComponent(row.querySelector('.pwd').value) +
    '&old' + i + '=' + row.dataset.old).join('');
};

$('add').onclick = () => addNetwork('', '');
$('showPwd').onchange = updateRows;

fetch('/api/wifi').then(r => r.json()).then(d => {
  maxNetworks = d.max;
  d.networks.forEach(addNetwork);
  if (!d.networks.length) addNetwork('', '');
}).catch(() => {
  $('msg').textContent = 'Netzwerkdaten konnten nicht geladen werden. Bitte die Seite neu laden.';
  $('add').disabled = $('save').disabled = true;
});

$('f').onsubmit = e => {
  e.preventDefault();
  $('save').disabled = true;
  $('msg').textContent = 'Speichere...';
  fetch('/api/' + networkQuery())
    .then(r => r.json())
    .then(d => {
      if (d.Result !== 1) throw 0;
      $('msg').textContent = 'Gespeichert. Die Waage startet neu und verbindet sich mit dem WLAN.';
      fetch('/api/reboot').catch(() => {});
    })
    .catch(() => {
      $('msg').textContent = 'Fehler: nicht gespeichert. Jeder Name darf nur einmal vorkommen (SSID max. 32, Passwort max. 63 Zeichen).';
      $('save').disabled = false;
    });
};
</script>
</body>
</html>
)HTML";

#endif
