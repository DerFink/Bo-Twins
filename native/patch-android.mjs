// Autor: Claude im Auftrag von Erich
// Verlauf: 0.1 2026-12-16 10:00 Rechte, Dienst-Typ, feste Signatur | 0.2 2026-12-16 22:00 dunkle Statusleiste und Navigationsleiste | 0.3.2 2026-12-17 21:30 Bluetooth-Rechte mit neverForLocation (ohne das fand die Suche nichts)
// Nach "cap add android": Rechte, Dienst-Typ und feste Signatur eintragen
import fs from 'node:fs';
const mp = 'android/app/src/main/AndroidManifest.xml';
let m = fs.readFileSync(mp, 'utf8');
const perms = ['android.permission.FOREGROUND_SERVICE', 'android.permission.FOREGROUND_SERVICE_CONNECTED_DEVICE', 'android.permission.POST_NOTIFICATIONS', 'android.permission.WAKE_LOCK', 'android.permission.ACCESS_COARSE_LOCATION', 'android.permission.ACCESS_FINE_LOCATION', 'android.permission.ACCESS_FINE_LOCATION'];
for (const p of perms) if (!m.includes(p)) m = m.replace('<application', `<uses-permission android:name="${p}" />\n    <application`);
// Bluetooth-Rechte nach Anleitung des Plugins: Suche ohne Standortbezug (neverForLocation), sonst zeigt Android bei fehlendem Standortrecht keine Geraete
if (!m.includes('neverForLocation')) {
  m = m.replace('<application', `<uses-permission android:name="android.permission.BLUETOOTH" android:maxSdkVersion="30" />
    <uses-permission android:name="android.permission.BLUETOOTH_ADMIN" android:maxSdkVersion="30" />
    <uses-permission android:name="android.permission.BLUETOOTH_CONNECT" />
    <uses-permission android:name="android.permission.BLUETOOTH_SCAN" android:usesPermissionFlags="neverForLocation" tools:targetApi="s" />
    <uses-feature android:name="android.hardware.bluetooth_le" android:required="false" />
    <application`);
}
// Tools-Namespace fuer Ersetzungen
if (!m.includes('xmlns:tools')) m = m.replace('<manifest ', '<manifest xmlns:tools="http://schemas.android.com/tools" ');
// Dienst-Typ "connectedDevice" fuer den Vordergrunddienst (Android 14)
if (!m.includes('foregroundServiceType')) {
  m = m.replace('</application>', '    <service android:name="io.capawesome.capacitorjs.plugins.foregroundservice.AndroidForegroundService" android:foregroundServiceType="connectedDevice" tools:replace="android:foregroundServiceType" android:exported="false" />\n    </application>');
}
fs.writeFileSync(mp, m);
// feste Signatur (damit Updates ueber die alte Installation moeglich sind)
const gp = 'android/app/build.gradle';
let g = fs.readFileSync(gp, 'utf8');
if (!g.includes('botwins.jks')) g += `
android {
    signingConfigs {
        debug {
            storeFile file('../../botwins.jks')
            storePassword 'botwins'
            keyAlias 'botwins'
            keyPassword 'botwins'
        }
    }
}
`;
fs.writeFileSync(gp, g);
// dunkles Design auch fuer Statusleiste und Navigationsleiste (SYS-05)
const sp = 'android/app/src/main/res/values/styles.xml';
let st = fs.readFileSync(sp, 'utf8');
if (!st.includes('statusBarColor')) st = st.replace(/(<style name="AppTheme\.NoActionBar"[^>]*>)/, '$1\n        <item name="android:statusBarColor">#0A1019</item>\n        <item name="android:navigationBarColor">#0A1019</item>\n        <item name="android:windowBackground">#0A1019</item>');
fs.writeFileSync(sp, st);
console.log('Android-Projekt angepasst');
