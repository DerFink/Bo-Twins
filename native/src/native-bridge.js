// Bo Twins Android-Huelle: macht "navigator.bluetooth" (Web Bluetooth) mit dem nativen Bluetooth-Plugin nutzbar,
// haelt die App im Hintergrund am Leben (Vordergrunddienst), faengt die Zurueck-Taste ab und bietet ein sauberes Beenden.
// Autor: Claude im Auftrag von Erich
// Verlauf: 0.1 2026-12-16 10:00 erste Fassung (Bluetooth-Nachbau, Vordergrunddienst, Zurueck-Taste, Beenden) | 0.2 2026-12-16 22:00 Kopfzeile mit Verlauf | 0.3.2 2026-12-17 21:30 Bluetooth-Pruefung mit Einschalte-Dialog | 0.4.13 2026-12-27 22:10 BoNativeHttpGet (Abruf ohne CORS-Sperre) und Fehlermeldung | 0.3.1 2026-12-17 21:10 Geraetesuche nach Namen, dann nach Dienstkennung, dann ohne Filter (mit Firmware v10b fand die Suche nach Dienstkennung nichts)
import { Capacitor, CapacitorHttp } from '@capacitor/core';
import { App } from '@capacitor/app';
import { BleClient } from '@capacitor-community/bluetooth-le';
import { ForegroundService } from '@capawesome-team/capacitor-android-foreground-service';

if (Capacitor.isNativePlatform()) {
  // Abruf ueber die native HTTP-Schicht: umgeht die CORS-Sperre der Webansicht (adsb.lol und adsb.fi erlauben Abrufe aus der App-Webansicht nicht).
  // Von der Feld-App fuer ADS-B und OGN genutzt (window.BoNativeHttpGet(url) -> Text).
  window.BoNativeHttpGet = async (url) => {
    const r = await CapacitorHttp.get({ url, responseType: 'text', connectTimeout: 8000, readTimeout: 8000 });
    if (r.status >= 400) throw new Error('HTTP ' + r.status);
    return typeof r.data === 'string' ? r.data : JSON.stringify(r.data);
  };
  const log = (...a) => { try { console.log('[native]', ...a); } catch (e) {} };
  let bleReady = null;
  const ensureBle = () => bleReady || (bleReady = BleClient.initialize({ androidNeverForLocation: true }));

  // ---- Vordergrunddienst: haelt den Prozess mit Bluetooth und Aufnahme am Leben, solange ein Geraet verbunden ist
  let fgOn = false;
  async function fgStart() {
    if (fgOn) return;
    try {
      try { await ForegroundService.requestPermissions(); } catch (e) {}
      await ForegroundService.startForegroundService({ id: 4711, title: 'Bo Twins', body: 'Verbunden – läuft im Hintergrund', smallIcon: 'ic_stat_botwins' });
      fgOn = true;
    } catch (e) { log('Vordergrunddienst nicht gestartet', e && e.message); }
  }
  async function fgStop() { if (!fgOn) return; fgOn = false; try { await ForegroundService.stopForegroundService(); } catch (e) {} }
  let nConn = 0;
  const connChanged = d => { nConn += d; if (nConn > 0) fgStart(); else { nConn = 0; fgStop(); } };

  // ---- navigator.bluetooth nachbauen (nur das, was die Feld-App braucht)
  const lc = u => String(u).toLowerCase();
  const toDV = v => v instanceof DataView ? v : new DataView(v.buffer ? v.buffer.slice(v.byteOffset, v.byteOffset + v.byteLength) : v);
  class Chr {
    constructor(dev, svc, uuid) { this.dev = dev; this.svc = svc; this.uuid = lc(uuid); this.value = null; this.ls = []; this.on = false; }
    addEventListener(t, f) { if (t === 'characteristicvaluechanged') this.ls.push(f); }
    removeEventListener(t, f) { this.ls = this.ls.filter(x => x !== f); }
    async startNotifications() {
      if (this.on) return this; this.on = true;
      await BleClient.startNotifications(this.dev.id, this.svc, this.uuid, dv => { this.value = dv; for (const f of this.ls) { try { f({ target: this }); } catch (e) { log(e); } } });
      return this;
    }
    async writeValueWithoutResponse(buf) { await BleClient.writeWithoutResponse(this.dev.id, this.svc, this.uuid, toDV(buf)); }
    async writeValue(buf) { await BleClient.write(this.dev.id, this.svc, this.uuid, toDV(buf)); }
  }
  class Svc {
    constructor(dev, uuid) { this.dev = dev; this.uuid = lc(uuid); }
    async getCharacteristic(u) { return new Chr(this.dev, this.uuid, u); }
  }
  class Dev {
    constructor(id, name) {
      this.id = id; this.name = name || null; this.ls = []; this.connected = false;
      const d = this;
      this.gatt = {
        get connected() { return d.connected; },
        device: d,
        async connect() {
          await ensureBle();
          await BleClient.connect(d.id, () => { if (d.connected) { d.connected = false; connChanged(-1); } for (const f of d.ls) { try { f({ target: d }); } catch (e) { log(e); } } }, { timeout: 15000 });
          if (!d.connected) { d.connected = true; connChanged(+1); }
          return d.gatt;
        },
        disconnect() { if (d.connected) { d.connected = false; connChanged(-1); } BleClient.disconnect(d.id).catch(() => {}); },
        async getPrimaryService(u) { return new Svc(d, u); }
      };
    }
    addEventListener(t, f) { if (t === 'gattserverdisconnected') this.ls.push(f); }
    removeEventListener(t, f) { this.ls = this.ls.filter(x => x !== f); }
  }
  const nativeBluetooth = {
    async requestDevice(opts) {
      await ensureBle();
      // Bluetooth aus: Android-Dialog zum Einschalten, sonst klare Fehlermeldung (vorher kam gar keine)
      try { if (!(await BleClient.isEnabled())) { try { await BleClient.requestEnable(); } catch (e) {} if (!(await BleClient.isEnabled())) throw new Error('Bluetooth ist ausgeschaltet. Bitte am Handy einschalten.'); } }
      catch (e) { if (/ausgeschaltet/.test(String(e && e.message))) throw e; log('isEnabled', e && e.message); }
      const f = (opts && opts.filters) || [];
      const opt = [...new Set(((opts && opts.optionalServices) || []).concat(f.flatMap(x => x.services || [])).map(lc))];
      const prefix = (f.find(x => x.namePrefix) || {}).namePrefix;
      // Suchfolge: 1 nach Namen (ab Firmware v10b steht er im Werbepaket; die Dienstkennung steht dort in der Scan-Antwort,
      // und Android filtert nach Dienstkennung nur im Werbepaket), 2 nach Dienstkennung (Firmware v10a und aelter), 3 ohne Filter
      const tries = [];
      if (prefix) tries.push({ namePrefix: prefix, optionalServices: opt });
      if (opt.length) tries.push({ services: opt.slice(0, 1), optionalServices: opt });
      tries.push({ optionalServices: opt });
      let last;
      for (const t of tries) {
        try { const r = await BleClient.requestDevice(t); return new Dev(r.deviceId, r.name); }
        catch (e) { last = e; const m = String((e && e.message) || e); log('Suche fehlgeschlagen', JSON.stringify(t), m); if (/cancel|dismiss|abbr/i.test(m)) throw e; }
      }
      throw last;
    },
    async getAvailability() { return true; }
  };
  try { Object.defineProperty(navigator, 'bluetooth', { value: nativeBluetooth, configurable: true }); } catch (e) { navigator.bluetooth = nativeBluetooth; }

  // ---- Zurueck-Taste: beendet NIE und wechselt nie die Seite, sondern schickt die App in den Hintergrund
  //      (Bluetooth, Aufnahme und Seitenzustand bleiben erhalten). Zum Beenden dient der Knopf "App beenden" auf der Startseite.
  App.addListener('backButton', () => { App.minimizeApp(); });

  // ---- Beenden ohne Datenverlust: Aufnahmen liegen sofort in IndexedDB; hier nur Verbindung und Dienst sauber schliessen
  window.botwinsExit = async () => { try { await fgStop(); } catch (e) {} try { await App.exitApp(); } catch (e) {} };

  // ---- kleine Schaltflaeche "Start" nur auf der Demo-Seite (Ballon)
  window.addEventListener('DOMContentLoaded', () => {
    // seit 0.4.4 nur noch auf der Demo-Seite: in der Feld-App war der Knopf ueberfluessig und verdeckte die Tab-Leiste
    if (!/\/ballon\//.test(location.pathname)) return;
    const b = document.createElement('button');
    b.textContent = '⌂'; b.title = 'Startseite';
    b.style.cssText = 'position:fixed;left:8px;bottom:calc(8px + env(safe-area-inset-bottom));z-index:99999;width:40px;height:40px;border-radius:20px;border:0;background:#1f6feb;color:#fff;font-size:20px;opacity:.85';
    b.onclick = () => { if (nConn > 0 && !confirm('Zur Startseite wechseln? Die Seite wird neu geladen; eine laufende Aufnahme bleibt gesichert, die Bluetooth-Verbindung musst du danach neu aufbauen.')) return; location.href = '../index.html'; };
    document.body.appendChild(b);
  });
  log('native bridge aktiv');
}
