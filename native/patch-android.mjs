// Nach "cap add android": Rechte, Dienst-Typ und feste Signatur eintragen
import fs from 'node:fs';
const mp = 'android/app/src/main/AndroidManifest.xml';
let m = fs.readFileSync(mp, 'utf8');
const perms = ['android.permission.FOREGROUND_SERVICE', 'android.permission.FOREGROUND_SERVICE_CONNECTED_DEVICE', 'android.permission.POST_NOTIFICATIONS', 'android.permission.WAKE_LOCK', 'android.permission.BLUETOOTH_SCAN', 'android.permission.BLUETOOTH_CONNECT', 'android.permission.ACCESS_FINE_LOCATION'];
for (const p of perms) if (!m.includes(p)) m = m.replace('<application', `<uses-permission android:name="${p}" />\n    <application`);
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
console.log('Android-Projekt angepasst');
