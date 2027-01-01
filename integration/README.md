# Tester Voyage avec fm1-emu (sans appareil)

fm1-emu émule le vrai FM-1 (CPU, écran, panneau, audio) et exécute un package
firmware dans le navigateur : https://joakimeriksson.github.io/fm1-emu/

## Prérequis (machine Windows)

1. Toolchain **JieLi 2.5.3** : https://jl-update.oss-cn-shenzhen.aliyuncs.com/2.5.3.exe
   puis `setx FM1_PI32_TOOLCHAIN "C:\JL\pi32"` (redémarrer le terminal).
2. Sources du SDK : télécharger « Source + SDK » sur https://open.m-vave.com/fm1-workbench
   (ou `git clone https://github.com/m-vave/fm1_open`).

## Build du package Voyage

```powershell
powershell -File integration\install-into-fm1-open.ps1 -Fm1OpenPath C:\fm1_open
cd C:\fm1_open
.\build.bat --package
```

Copier le package produit dans `dist/` de ce repo, commit, push.

## Test dans fm1-emu

Ouvrir :

```
https://joakimeriksson.github.io/fm1-emu/?package=https://raw.githubusercontent.com/arthurabia/voyage/main/dist/<fichier-package>
```

(raw.githubusercontent.com envoie `access-control-allow-origin: *`, requis par l'émulateur.)

Puis dans l'émulateur : `Start`, tourner les encodeurs à la souris, cliquer les
touches (ou clavier : `Z S X D C V G B H N J M`), écouter le son.

## Test sur le vrai FM-1

USB-C → https://open.m-vave.com/fm1-workbench (Chrome/Edge) → Connect → installer
le package (sauvegarder le firmware stock d'abord).
