/**
 * Kit DJI Mobile SDK v4 (module modules/frelons-dji) :
 * - clé de l'appli DJI dans le manifeste, lue dans la variable DJI_APP_KEY à la compilation (secret GitHub du dépôt
 *   Appli-frelon) ; sans elle, l'appli se compile mais le drone ne se connecte pas (message dans l'écran de guidage) ;
 * - ouverture de l'appli au branchement de la radiocommande (accessoire USB DJI) ;
 * - chargement du kit DJI au démarrage (Helper.install, exigé par DJI avant tout appel) ;
 * - bibliothèques natives DJI gardées telles quelles (non compressées, non épurées), comme le demande DJI.
 */
const { withAndroidManifest, withDangerousMod, withGradleProperties, withMainApplication } = require('expo/config-plugins');
const fs = require('fs');
const path = require('path');

const FILTRE = `<?xml version="1.0" encoding="utf-8"?>
<!-- Radiocommandes et drones DJI branchés en USB (accessoire) : ouvrent l'appli Frelons -->
<resources>
  <usb-accessory model="T600" manufacturer="DJI" />
  <usb-accessory model="AG410" manufacturer="DJI" />
  <usb-accessory model="com.dji.logiclink" manufacturer="DJI" />
  <usb-accessory model="WM160" manufacturer="DJI" />
</resources>
`;
const SANS_EPURER = ['libdjivideo', 'libSDKRelativeJNI', 'libFlyForbid', 'libduml_vision_bokeh', 'libyuv2', 'libGroudStation',
  'libFRCorkscrew', 'libUpgradeVerify', 'libFR', 'libDJIFlySafeCore', 'libdjifs_jni', 'libsfjni', 'libDJICommonJNI',
  'libDJICSDKCommon', 'libDJIUpgradeCore', 'libDJIUpgradeJNI', 'libDJIWaypointV2Core', 'libAMapSDK_MAP_v6_9_2', 'libDJIMOP',
  'libDJISDKLOGJNI'].map((l) => `*/*/${l}.so`).join(',');

module.exports = function djiPlugin(config) {
  config = withGradleProperties(config, (c) => {
    const fixer = (cle, valeur) => {
      c.modResults = c.modResults.filter((p) => !(p.type === 'property' && p.key === cle));
      c.modResults.push({ type: 'property', key: cle, value: valeur });
    };
    fixer('expo.useLegacyPackaging', 'true');
    fixer('android.packagingOptions.doNotStrip', SANS_EPURER);
    fixer('android.packagingOptions.pickFirsts', 'lib/*/libc++_shared.so');
    fixer('android.packagingOptions.excludes', 'META-INF/rxjava.properties');
    return c;
  });
  config = withMainApplication(config, (c) => {
    let s = c.modResults.contents;
    if (!s.includes("Demarrage.installer")) {
      if (!s.includes('import android.content.Context')) s = s.replace('import android.app.Application', 'import android.app.Application\nimport android.content.Context');
      s = s.replace(/class MainApplication\s*:\s*Application\(\),\s*ReactApplication\s*\{/, (m) => `${m}

  // Kit DJI : à charger avant tout appel (exigence de DJI)
  override fun attachBaseContext(base: Context) {
    super.attachBaseContext(base)
    fr.frelons.dji.Demarrage.installer(this)
  }
`);
      if (!s.includes("Demarrage.installer")) throw new Error('plugins/dji.js : MainApplication non reconnue, Helper.install non ajouté');
    }
    c.modResults.contents = s;
    return c;
  });
  config = withAndroidManifest(config, (c) => {
    const m = c.modResults.manifest;
    const cle = process.env.DJI_APP_KEY ?? '';
    if (!cle) console.warn('plugins/dji.js : DJI_APP_KEY absente, le drone ne pourra pas se connecter');
    m['uses-feature'] = [...(m['uses-feature'] ?? []).filter((f) => f.$['android:name'] !== 'android.hardware.usb.accessory'),
      { $: { 'android:name': 'android.hardware.usb.accessory', 'android:required': 'false' } }];
    const app = m.application[0];
    app['uses-library'] = [...(app['uses-library'] ?? []).filter((u) => u.$['android:name'] !== 'com.android.future.usb.accessory'),
      { $: { 'android:name': 'com.android.future.usb.accessory', 'android:required': 'false' } }];
    app['meta-data'] = [...(app['meta-data'] ?? []).filter((d) => d.$['android:name'] !== 'com.dji.sdk.API_KEY'),
      { $: { 'android:name': 'com.dji.sdk.API_KEY', 'android:value': cle } }];
    const act = app.activity.find((a) => a.$['android:name'] === '.MainActivity');
    if (act) {
      act['intent-filter'] = [...(act['intent-filter'] ?? []).filter((f) => !(f.action ?? []).some((a) => a.$['android:name'] === 'android.hardware.usb.action.USB_ACCESSORY_ATTACHED')),
        { action: [{ $: { 'android:name': 'android.hardware.usb.action.USB_ACCESSORY_ATTACHED' } }] }];
      act['meta-data'] = [...(act['meta-data'] ?? []).filter((d) => d.$['android:name'] !== 'android.hardware.usb.action.USB_ACCESSORY_ATTACHED'),
        { $: { 'android:name': 'android.hardware.usb.action.USB_ACCESSORY_ATTACHED', 'android:resource': '@xml/dji_accessoires' } }];
    }
    return c;
  });
  config = withDangerousMod(config, ['android', (c) => {
    const dir = path.join(c.modRequest.platformProjectRoot, 'app/src/main/res/xml');
    fs.mkdirSync(dir, { recursive: true });
    fs.writeFileSync(path.join(dir, 'dji_accessoires.xml'), FILTRE);
    return c;
  }]);
  return config;
};
