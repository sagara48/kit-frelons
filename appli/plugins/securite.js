/**
 * Sécurité Android :
 * - pas de sauvegarde Google ni de transfert d'appareil à appareil des données de l'appli (carnet, emplacements) :
 *   la sauvegarde passe par l'appli elle-même (zip ou serveur de l'équipe, sans les jetons de session) ;
 * - aucun trafic réseau en clair (http) : tout passe en https ;
 * - APK de publication signée avec la clé de l'équipe quand la compilation la fournit (variables FRELONS_KEYSTORE,
 *   FRELONS_KEYSTORE_PASSWORD, FRELONS_KEY_ALIAS, FRELONS_KEY_PASSWORD, posées par la compilation GitHub à partir des
 *   « secrets » du dépôt). Sans elles, l'APK reste signée avec la clé de débogage publique (avertissement à la compilation).
 */
const { withAndroidManifest, withAppBuildGradle, withDangerousMod } = require('expo/config-plugins');
const fs = require('fs');
const path = require('path');

const REGLES = `<?xml version="1.0" encoding="utf-8"?>
<!-- Rien n'est copié vers le cloud ni vers un autre téléphone : la sauvegarde passe par l'appli (sans les jetons). -->
<data-extraction-rules>
  <cloud-backup><exclude domain="root" path="." /><exclude domain="file" path="." /><exclude domain="database" path="." /><exclude domain="sharedpref" path="." /><exclude domain="external" path="." /></cloud-backup>
  <device-transfer><exclude domain="root" path="." /><exclude domain="file" path="." /><exclude domain="database" path="." /><exclude domain="sharedpref" path="." /><exclude domain="external" path="." /></device-transfer>
</data-extraction-rules>
`;

module.exports = function securite(config) {
  config = withAndroidManifest(config, (c) => {
    const app = c.modResults.manifest.application[0];
    app.$['android:allowBackup'] = 'false';
    app.$['android:fullBackupContent'] = 'false';
    app.$['android:dataExtractionRules'] = '@xml/regles_extraction';
    app.$['android:usesCleartextTraffic'] = 'false';
    return c;
  });
  config = withDangerousMod(config, ['android', (c) => {
    const dir = path.join(c.modRequest.platformProjectRoot, 'app/src/main/res/xml');
    fs.mkdirSync(dir, { recursive: true });
    fs.writeFileSync(path.join(dir, 'regles_extraction.xml'), REGLES);
    return c;
  }]);
  config = withAppBuildGradle(config, (c) => {
    let g = c.modResults.contents;
    if (!g.includes('FRELONS_KEYSTORE')) {
      g = g.replace(/signingConfigs\s*\{\s*\n(\s*)debug\s*\{/, (m, ind) => `signingConfigs {
${ind}release {
${ind}    if (System.getenv('FRELONS_KEYSTORE')) {
${ind}        storeFile file(System.getenv('FRELONS_KEYSTORE'))
${ind}        storePassword System.getenv('FRELONS_KEYSTORE_PASSWORD')
${ind}        keyAlias System.getenv('FRELONS_KEY_ALIAS')
${ind}        keyPassword System.getenv('FRELONS_KEY_PASSWORD')
${ind}    }
${ind}}
${ind}debug {`);
      // dans le bloc « release » des types de compilation : clé de l'équipe si elle est fournie
      g = g.replace(/(release\s*\{\s*\n(?:\s*\/\/.*\n)*\s*)signingConfig signingConfigs\.debug/, (m, avant) =>
        `${avant}if (!System.getenv('FRELONS_KEYSTORE')) { println('ATTENTION : APK signée avec la clé de débogage publique (secrets de signature absents)') }\n            signingConfig System.getenv('FRELONS_KEYSTORE') ? signingConfigs.release : signingConfigs.debug`);
    }
    c.modResults.contents = g;
    return c;
  });
  return config;
};
