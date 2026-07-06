# OctoPunch

Plugin VST3 tout-en-un pour rendre les instruments acoustiques percutants.
4 modules chaînés, chacun avec son interrupteur ON/OFF.

## Les 4 modules

1. **PUNCH** — Transient shaper. ATTAQUE renforce (ou adoucit) le début de chaque
   note (le "clac"). SUSTAIN allonge ou raccourcit le corps du son.
2. **FRAPPE** — Détecte chaque transitoire et déclenche automatiquement une couche :
   CLIC (petit bruit clair) et SUB (basse courte). SENSIBILITE règle le seuil de
   détection.
3. **CORPS** — GROS ajoute de la compression parallèle (épaissit sans écraser).
   BRILLANCE excite les aigus pour faire ressortir le son dans un mix.
4. **TEXTURE** — CHALEUR sature en réagissant à la force de ton jeu. CRUSH dégrade
   le son façon lo-fi. WOW fait onduler le pitch comme une bande. SOUFFLE ajoute
   bruit vinyle et craquements.

En bas : MIX (dosage global effet/son d'origine) et SORTIE (volume).

## Comment obtenir le plugin (compilation par GitHub)

1. Va sur github.com, connecte-toi, clique sur le **+** en haut à droite,
   puis **New repository**. Nom : `OctoPunch`. Coche **Public**. Clique **Create repository**.
2. Sur la page du nouveau dépôt, clique sur le lien **uploading an existing file**.
3. Glisse-dépose TOUT le contenu du dossier OctoPunch (les dossiers `src` et
   `.github` + le fichier `CMakeLists.txt` + ce README). Important : glisse les
   dossiers entiers pour garder la structure. Clique **Commit changes**.
4. Va dans l'onglet **Actions** du dépôt. Si GitHub demande d'activer les
   workflows, accepte. La compilation "Compiler le VST3" démarre toute seule
   (10 à 20 minutes).
5. Quand le rond devient vert, clique sur la compilation, descend jusqu'à la
   section **Artifacts**, et télécharge **OctoPunch-VST3-Windows**.
6. Dézippe le fichier téléchargé. Copie le dossier `OctoPunch.vst3` dans :
   `C:\Program Files\Common Files\VST3`
7. Dans Bitwig : Paramètres → Locations → Plug-ins → relance un scan.
   Cherche "OctoPunch" dans le navigateur de plugins.

## Conseils d'utilisation

- Guitare sèche qui tape : PUNCH attaque +40, CORPS gros 40, FRAPPE clic 30.
- Piano lo-fi : TEXTURE chaleur 35, crush 25, wow 30, souffle 20.
- Percussions organiques : FRAPPE sensibilité 60, sub 50, PUNCH sustain -30.
- Commence toujours avec un seul module allumé pour entendre ce qu'il fait.
