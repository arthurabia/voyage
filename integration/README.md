# Tester Voyage avec fm1-emu (sans appareil)

fm1-emu émule le vrai FM-1 (CPU, écran, panneau, audio) et exécute un package
firmware dans le navigateur : https://joakimeriksson.github.io/fm1-emu/

## Option A — Aperçu rapide dans le navigateur (macOS, sans Docker)

Le build « web » de fm1_open compile les sources C en WASM (WASI SDK 27,
multi-plateforme) et produit une page autonome :

```bash
brew install pwsh
git clone https://github.com/m-vave/fm1_open.git
cd fm1_open
pwsh ./tools/Build-Web.ps1 -LocalPreview   # télécharge WASI SDK 27 au premier run
open build/preview/index.html               # aperçu dans Chrome
```

## Option B — Package firmware réel (macOS ou Windows, via Docker)

La toolchain JieLi officielle est Windows-only, mais sa version **Linux** tourne
dans un container Docker (fonctionne sur Mac avec Docker Desktop) :

1. Installer **Docker Desktop** (Mac Apple Silicon ou Intel).
2. Utiliser le container de build communautaire avec le toolchain JieLi pi32v2 :
   https://github.com/maxfridbe/mvave-fm1 (`docker/Containerfile`, `mvave-build.sh image|build|run|shell`),
   ou celui de https://github.com/zvenson/dinghy (lance le toolchain linux/amd64
   dans Docker automatiquement sur macOS).
3. Monter ce repo dans le container, copier `src/voyage/` dans `app/` de
   fm1_open (voir `integration/install-into-fm1-open.ps1` pour la liste), builder
   le package.

Sur **Windows** sans Docker : toolchain JieLi 2.5.3
(https://jl-update.oss-cn-shenzhen.aliyuncs.com/2.5.3.exe), `setx FM1_PI32_TOOLCHAIN "C:\JL\pi32"`,
puis dans fm1_open : `.\build.bat --package`.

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
