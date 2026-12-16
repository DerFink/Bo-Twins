// Baut den Ordner www: Startseite, Ballon-App (../index.html), Feld-App (../feld), Bruecke fuer Bluetooth/Hintergrund
import fs from 'node:fs'; import path from 'node:path'; import { build } from 'esbuild';
const root = path.resolve('..'), www = path.resolve('www');
fs.rmSync(www, { recursive: true, force: true }); fs.mkdirSync(www, { recursive: true });
const cp = (a, b) => fs.cpSync(a, b, { recursive: true });
fs.copyFileSync('start.html', path.join(www, 'index.html'));
// Ballon-App
const bal = path.join(www, 'ballon'); fs.mkdirSync(bal);
for (const f of ['index.html', 'manifest.json', 'icon-192.png', 'icon-512.png', 'icon-maskable-512.png']) if (fs.existsSync(path.join(root, f))) cp(path.join(root, f), path.join(bal, f));
// Feld-App
cp(path.join(root, 'feld'), path.join(www, 'feld'));
// Bruecke einbinden (nur in der nativen Kopie; die Web-Version bleibt unveraendert)
await build({ entryPoints: ['src/native-bridge.js'], bundle: true, outfile: path.join(www, 'native-bridge.js'), format: 'iife', target: 'es2019', minify: false });
for (const [file, rel] of [[path.join(bal, 'index.html'), '../native-bridge.js'], [path.join(www, 'feld', 'index.html'), '../native-bridge.js']]) {
  let h = fs.readFileSync(file, 'utf8');
  if (!h.includes('native-bridge.js')) h = h.replace('<head>', '<head>\n<script src="' + rel + '"></script>');
  fs.writeFileSync(file, h);
}
console.log('www fertig');
