# Voyage

Firmware custom pour le **M-VAVE FM-1** façon « simili Blipblox » : un jouet sonore pensé pour un enfant, où l'on tourne juste des potards et où l'écran raconte une histoire — un **train**, un **avion**, une **fusée**, selon la hauteur du son.

Basé sur le firmware open-source officiel [FM1 Open](https://github.com/m-vave/fm1_open) (SDK + workbench : https://open.m-vave.com/fm1-workbench).

## Concept

- Une **boucle lofi tourne en permanence** dès l'allumage : l'enfant a toujours « sa chanson ».
- Les **touches du clavier** jouent des notes par-dessus (gamme pentatonique, aucune fausse note possible).
- Chaque potard a un **effet visible et sonore immédiat** (voir `docs/DESIGN.md`).
- Ambiance **jour ↔ nuit** pilotée par un potard : le jour c'est un arpège classique, la nuit ce sont des notes aléatoires scintillantes.
- Volume master **capé** pour protéger les oreilles.

## Design des contrôles

| Contrôle | Rôle |
|---|---|
| MASTER | Volume (capé ~60-70 %) |
| PROGRAM (PRESETS) | Forme d'onde de l'oscillateur |
| SELECT | Gamme (pentatonique, mineure, dorienne…) |
| ALGORITHM | Drum track : 0 % = muet → 6 patterns montant en puissance jusqu'à 100 % « full jungle » |
| Knob 1 | Hauteur → train (sol) / avion (ciel) / fusée (espace) |
| Knob 2 | Filtre → vitesse du paysage + météo |
| Knob 3 | Tempo (~90 BPM par défaut) |
| Knob 4 | % jour/nuit : jour = arpège up/down, nuit = notes aléatoires |

## Structure

- `src/voyage/` — logique portable (séquenceur, gammes, patterns, jour/nuit) + couche matérielle FM-1
- `docs/DESIGN.md` — design détaillé
- `tests/` — tests host du séquenceur (compilables sans le SDK)

## Build

Le build firmware nécessite le SDK FM1 Open et la toolchain JieLi (Windows). La logique du séquenceur se compile et se teste sur n'importe quel hôte avec `make test`.
