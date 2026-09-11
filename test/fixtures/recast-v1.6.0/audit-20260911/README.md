# STREAM-001 — rejeu du 11 septembre 2026

Base `a69ea794`, exécutable Release WSL Ubuntu ARM64 / GCC 13.3 inchangé.
Les six commandes, empreintes, lignes de bilan et résultats sont dans
[audit.json](audit.json) ; les sorties complètes sont conservées à côté.
Rejeu : [commande du corpus](../README.md), avec le build local
`build/Linux/native-performance` à la place de `build/native-dev`.

| Scène / mode | Phase | Succès mono | Perdus | Extras | Différences d'actions | Ratio max |
| --- | --- | --- | --- | --- | --- | --- |
| dungeon / walk | 0 | 98 | 0 | 4 | 0 | 1,02845 |
| dungeon / walk | 1 | 48 | 0 | 2 | 0 | 1,04549 |
| dungeon / links | 0 | 98 | 0 | 0 | 0 | 1,0757 |
| dungeon / links | 1 | 48 | 0 | 2 | 0 | 1,0757 |
| nav_test / walk | 0 | 46 | 0 | 8 | 0 | 1,0922 |
| nav_test / walk | 1 | 46 | 0 | 8 | 0 | 1,12433 |
| nav_test / links | 0 | 47 | 0 | 6 | 7 | 1,02109 |
| nav_test / links | 1 | 47 | 0 | 6 | 7 | 1,02109 |
| undulating / walk | 0 | 128 | 0 | 0 | 0 | 1,05335 |
| undulating / walk | 1 | 128 | 0 | 0 | 0 | 1,05668 |
| undulating / links | 0 | 128 | 0 | 0 | 18 | 1,03508 |
| undulating / links | 1 | 128 | 0 | 0 | 17 | 1,03508 |

Chaque ligne couvre 128 comparaisons : 64 paires seed 42, dans les deux sens,
après raffinement puis après édition locale. **1 536 comparaisons, aucun trajet
perdu, résultat mal formé, statut inattendu ni origine hors support** ; six
sorties zéro. Il reste **36 succès streaming supplémentaires et 49 différences
de nombre d'actions**.

Le [rapport du 8 septembre](../ACTION_VALIDATION.md) comptait 45 différences
d'actions en Debug. Le présent exécutable Release en compte 49, toutes les
différences supplémentaires concernant `undulating`. Aucun bisect ni contrôle
de configuration équivalente n'a encore attribué cet écart à un changement de
code, au mode de compilation ou à l'ordonnancement ; il reste explicitement ouvert.

Les contrôles actuels vérifient la structure, l'identité des actions et le support
de l'origine. Ils ne prouvent pas le dégagement corporel de toute la route ni
l'exécution physique. Deux corridors valides peuvent aussi choisir des actions
différentes. Prochaine étape : conserver un témoin précis et examiner sa géométrie
avant de modifier le kernel ou de qualifier la divergence de bug. Le `.btscase`
historique reste absent ; STREAM-001 n'est pas clos.

## Premier témoin isolé

`nav_test`, mode walk, seed 42, paire 8, sens aller : départ demandé
`(19.4606857, -8.60015106, -2.26951694)`, destination demandée
`(4.86068535, -17.8001499, 1.13048327)`. Le monolithique ne trouve pas de corridor
jusqu'à la destination. Le streaming annonce un succès dont le dernier point est
`(2.28026724, -15.2197332, -2.26951671)`, soit **4,987696 m** de la demande,
sur le niveau inférieur. Le même témoin persiste après l'édition locale.

[witness.json](witness.json) conserve les coordonnées et points natifs des deux
phases. La sélection/projection de destination est la prochaine piste à vérifier
contre son contrat ; ces observations n'établissent pas encore la cause dans le
kernel ni la validité corporelle des routes.

Reproduction : depuis la racine, exécuter
`build/visual-venv/bin/python test/fixtures/recast-v1.6.0/audit-20260911/capture_witness.py`
sous WSL, avec le build Release `build/Linux/native-performance` disponible.
Le script compile une copie diagnostique du test existant, liée à la même
bibliothèque, avec uniquement l'export et la trace du premier succès supplémentaire
activés. Il ne modifie aucune source de production. Les captures détaillées restent
dans `build/stream-001-witness` ; le dépôt conserve le témoin compact et la recette,
sans dupliquer le mesh amont dans les preuves versionnées.
