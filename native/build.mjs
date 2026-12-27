// Autor: Claude im Auftrag von Erich | Android-App
// Verlauf: 0.1 2026-12-16 10:00 erste Fassung | 0.2 2026-12-16 22:00 Bibliotheken und Schriften lokal (App startet ohne Empfang, DAT-03), Dienst-Skript sw.js fuer Kartenzwischenspeicher, Versionsnummer
// Baut den Ordner www: Startseite, Ballon-App (../index.html), Feld-App (../feld), Bruecke fuer Bluetooth/Hintergrund
import fs from 'node:fs'; import path from 'node:path'; import { build } from 'esbuild';
const root = path.resolve('..'), www = path.resolve('www');
fs.rmSync(www, { recursive: true, force: true }); fs.mkdirSync(www, { recursive: true });
const cp = (a, b) => fs.cpSync(a, b, { recursive: true });
fs.writeFileSync(path.join(www, 'index.html'), fs.readFileSync('start.html', 'utf8').replace('@VERSION@', JSON.parse(fs.readFileSync('package.json', 'utf8')).version));
// Eingebaute Firmware (falls der Bau-Lauf sie kompiliert hat): www/firmware/<datei>.bin und firmware.json {file, version}
const fwDir = path.resolve('fw');
if (fs.existsSync(fwDir)) {
  const bin = fs.readdirSync(fwDir).find(f => f.endsWith('.ino.bin'));
  if (bin) {
    const out = path.join(www, 'firmware'); fs.mkdirSync(out, { recursive: true });
    cp(path.join(fwDir, bin), path.join(out, bin));
    const v = (/_(v\d+[a-z]?)\.ino\.bin$/i.exec(bin) || [])[1] || '';
    fs.writeFileSync(path.join(out, 'firmware.json'), JSON.stringify({ file: bin, version: v, size: fs.statSync(path.join(fwDir, bin)).size }));
    console.log('Firmware eingebaut:', bin, v);
  }
}
// Ballon-App
const bal = path.join(www, 'ballon'); fs.mkdirSync(bal);
for (const f of ['index.html', 'manifest.json', 'icon-192.png', 'icon-512.png', 'icon-maskable-512.png']) if (fs.existsSync(path.join(root, f))) cp(path.join(root, f), path.join(bal, f));
// Dienst-Skript der Ballon-App (Kartenkacheln im Zwischenspeicher sparen Mobilfunkdaten, DAT-01); Bibliotheken kommen lokal
let sw = fs.readFileSync(path.join(root, 'sw.js'), 'utf8');
sw = sw.replace(/const LIB_URLS = \[[\s\S]*?\];/, 'const LIB_URLS = [];');
fs.writeFileSync(path.join(bal, 'sw.js'), sw);
// Bibliotheken und Schriften lokal ablegen (Leaflet, Chart.js, Barlow)
const lib = path.join(bal, 'lib'); fs.mkdirSync(lib, { recursive: true });
const nm = p => path.resolve('node_modules', p);
cp(nm('leaflet/dist/leaflet.js'), path.join(lib, 'leaflet.js'));
cp(nm('leaflet/dist/leaflet.css'), path.join(lib, 'leaflet.css'));
cp(nm('leaflet/dist/images'), path.join(lib, 'images'));
cp(nm('chart.js/dist/chart.umd.js'), path.join(lib, 'chart.umd.js'));
const RANGE = { latin: 'U+0000-00FF,U+0131,U+0152-0153,U+02BB-02BC,U+02C6,U+02DA,U+02DC,U+2000-206F,U+2074,U+20AC,U+2122,U+2191,U+2193,U+2212,U+2215,U+FEFF,U+FFFD', 'latin-ext': 'U+0100-02AF,U+0304,U+0308,U+0329,U+1E00-1EFF,U+2020,U+20A0-20AB,U+20AD-20CF,U+2113,U+2C60-2C7F,U+A720-A7FF' };
let css = ''; fs.mkdirSync(path.join(lib, 'fonts'), { recursive: true });
for (const [pkg, fam, ws] of [['@fontsource/barlow', 'Barlow', [400, 500, 600]], ['@fontsource/barlow-condensed', 'Barlow Condensed', [500, 600, 700]]]) {
  const slug = pkg.split('/')[1];
  for (const w of ws) for (const sub of ['latin-ext', 'latin']) {
    const f = `${slug}-${sub}-${w}-normal.woff2`, src = nm(`${pkg}/files/${f}`);
    if (!fs.existsSync(src)) { console.log('Schrift fehlt:', f); continue; }
    cp(src, path.join(lib, 'fonts', f));
    css += `@font-face{font-family:'${fam}';font-style:normal;font-weight:${w};font-display:swap;src:url(fonts/${f}) format('woff2');unicode-range:${RANGE[sub]}}\n`;
  }
}
fs.writeFileSync(path.join(lib, 'fonts.css'), css);
let bh = fs.readFileSync(path.join(bal, 'index.html'), 'utf8');
const before = bh.length;
bh = bh.replace(/<link[^>]*cdnjs\.cloudflare\.com\/ajax\/libs\/leaflet[^>]*>/, '<link rel="stylesheet" href="lib/leaflet.css">')
  .replace(/<script[^>]*cdnjs\.cloudflare\.com\/ajax\/libs\/leaflet[^>]*><\/script>/, '<script src="lib/leaflet.js"></script>')
  .replace(/<script[^>]*cdnjs\.cloudflare\.com\/ajax\/libs\/Chart\.js[^>]*><\/script>/, '<script src="lib/chart.umd.js"></script>')
  .replace(/<link[^>]*rel="preconnect"[^>]*fonts\.g[^>]*>\s*/g, '')
  .replace(/<link[^>]*fonts\.googleapis\.com\/css2[^>]*>/, '<link rel="stylesheet" href="lib/fonts.css">');
if (/cdnjs\.cloudflare|fonts\.googleapis|fonts\.gstatic/.test(bh)) { console.error('FEHLER: es verweisen noch Bibliotheken ins Netz'); process.exit(1); }
fs.writeFileSync(path.join(bal, 'index.html'), bh);
// Feld-App
cp(path.join(root, 'feld'), path.join(www, 'feld'));
// Feld-App: Kartenbibliothek aus der lokalen Kopie der Ballon-App (../ballon/lib) statt aus dem Netz
{ const fp = path.join(www, 'feld', 'index.html'); let fh = fs.readFileSync(fp, 'utf8');
  fh = fh.replace(/<link[^>]*cdnjs\.cloudflare\.com\/ajax\/libs\/leaflet[^>]*>/, '<link rel="stylesheet" href="../ballon/lib/leaflet.css">')
    .replace(/<script[^>]*cdnjs\.cloudflare\.com\/ajax\/libs\/leaflet[^>]*><\/script>/, '<script src="../ballon/lib/leaflet.js"></script>');
  // Versionsnummer der Android-App in die Einstellungen (Anzeige "App-Version") einsetzen
  fh = fh.replace('__ANDROID_VERSION__', JSON.parse(fs.readFileSync('package.json', 'utf8')).version);
  if (/cdnjs\.cloudflare/.test(fh)) { console.error('FEHLER: Feld-App verweist noch ins Netz'); process.exit(1); }
  fs.writeFileSync(fp, fh); }
// Bruecke einbinden (nur in der nativen Kopie; die Web-Version bleibt unveraendert)
await build({ entryPoints: ['src/native-bridge.js'], bundle: true, outfile: path.join(www, 'native-bridge.js'), format: 'iife', target: 'es2019', minify: false });
for (const [file, rel] of [[path.join(bal, 'index.html'), '../native-bridge.js'], [path.join(www, 'feld', 'index.html'), '../native-bridge.js']]) {
  let h = fs.readFileSync(file, 'utf8');
  if (!h.includes('native-bridge.js')) h = h.replace('<head>', '<head>\n<script src="' + rel + '"></script>');
  fs.writeFileSync(file, h);
}
console.log('www fertig');
