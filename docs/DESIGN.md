# Voyage — design

Firmware « jouet » pour M-VAVE FM-1 (base FM1 Open). Objectif : un enfant tourne des potards, l'écran raconte une histoire (train / avion / fusée), une boucle lofi tourne en permanence.

## Mapping des contrôles

| Contrôle | Rôle | Plage |
|---|---|---|
| MASTER | Volume master, capé | 0..70 % |
| PROGRAM (PRESETS) | Forme d'onde oscillateur | 5 ondes (sinus, triangle, carré, dent de scie, S&H) |
| SELECT | Gamme | 8 gammes |
| ALGORITHM | Drum track | 0 = muet, puis 6 patterns jusqu'à 100 % « full jungle » (hi-hats doublés) |
| Knob 1 | Hauteur → zone de scène | <34 train, <67 avion, sinon fusée |
| Knob 2 | Filtre (cutoff) | vitesse du paysage + météo |
| Knob 3 | Tempo | 30..300 BPM, défaut 90 |
| Knob 4 | Jour ↔ nuit | 100 = jour (arpège up/down classique), 0 = nuit (notes aléatoires scintillantes) |

## Règles

- Boucle lofi active par défaut, bouton ARP pour on/off (à confirmer).
- Touches du clavier = notes dans la gamme, jouées par-dessus la boucle.
- Aucune fausse note possible : toutes les notes générées viennent de la gamme de SELECT.
- Volume capé à 70 % pour protéger les oreilles.
- Séquenceur 16 pas, patterns lofi prédéfinis (8), gammes prédéfinies (8).
