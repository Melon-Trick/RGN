# Préparation Studio par phases

ARCH-001/KIN-001/LINT-002, 3 novembre 2026 ; parent `3f56b3d90`.

`Runner::prepareMovingFormation` orchestre désormais deux phases privées
`captureFormationMembers` et `saveFormationTracks`, dans le même fichier.
Les vues d'observation sont empruntées et constantes ; les vecteurs de candidat
restent possédés par le Runner. Un refus transporte le statut natif et la raison
existante. Le callback statique `bool(count, elementBytes)` emprunte le bail
d'admission déjà présent, sans wrapper alloué, nouveau quota ou propriétaire.

Le calcul du quota est conservé textuellement, comme la fonction complète de
publication `stepMovingFormation`. Capture des profils/supports, ordre des agents,
réservations, copies des points et raisons de refus sont conservés. Le calcul
natif des trajectoires, ses stratégies et la publication ne sont pas déplacés.
Aucun fichier de production, mode, valeur par défaut ou API/ABI n'est ajouté.

La complexité35 de préparation, authentifiée par le diagnostic et la source du
rapport parent, ne produit plus de signalement au garde25. Le seul CPP modifié
passe le formatter, la revue stricte et la revue cognitive, sans suppression.
Cette extraction ne revendique aucun gain CPU ou asymptotique : les helpers
ajoutent un état de pile constant, les allocations et requêtes conservent leurs coûts.

## Deux consommateurs directs

Par OS, seuls `editor-moving-formations` et `editor-moving-formation-corpus`
sont sélectionnés par `tools/test/development.py` et la politique archivée.
Les deux passent avant/après ; aucune campagne Java, GUI, CBS, benchmark ou
mode de déformation large n'est lancée.

Le premier conserve les quatre parcours historiques, quinze cas de progression/
refus de cinq catégories et quinze balayages d'allocation. Les111 injections
gardent exactement leurs résultats :96 refus avant publication,15 erreurs de
rapport après frame complète, zéro publication partielle et aucune reprise.

Le second rejoue douze parcours dans Recast Dungeon : Ground/Volume, aller/retour,
monde original, monde édité et guide courbe dans le monde édité. Le budget retenu
reste64 MiB. Arrivée au repos, restitution du layout et contrôle corporel indépendant
restent obligatoires. Les lignes natives donnent exactement les mêmes arrivées,
contrôles, jambes, pas et octets retenus avant/après.

Les79 fichiers produits par phase sont comparés : **16 CSV exacts et63 JSON aux
empreintes canoniques identiques**, après retrait des seize seuls chemins CPU
énumérés dans le collecteur. Les autres champs, dont travail, mémoire, profils,
géométrie, trajectoires, refus et workspace de publication, restent dans l'empreinte.
Les bibliothèques Native gardent leurs hashes par OS. Les sources, commandes,
JUnit et empreintes d'entrées lient les résultats à cette compilation ciblée.

![Travail natif inchangé des douze Recast](capture.png)

Chaque groupe couvre quatre parcours. « Max final » est le maximum des quatre
comptes finaux du ledger de routage ; ce n'est ni le RSS ni le pic pendant le calcul.
Les contrôles et pas sont des comptes de travail natif, sans estimation de vitesse CPU.

## Stockage et limites

Les arbres configurés et leurs outils sont réutilisés ; aucun SDK ou binaire de
référence n'est copié. Le corpus utilise le cache existant
`RGN_EDITOR_FRAME_TEST_OUTPUT` : défaut historique Windows conservé, propriétaire
stable `/tmp/rgn-studio-direct-rgn` sous Linux. Aucun script découvert n'impose
le chemin du corpus. Le changement CMake concerne cet argument de fixture.

L'estimation initiale de128 MiB de sorties était trop basse : les références
terminées produisent198,4 Mo par OS. Le premier collecteur refuse donc sa limite,
après les deux CTests passants. Ce refus de protocole est conservé. Les fichiers
fermés sont relevés sans relancer les tests ; la phase finale prévoit256 MiB et
reste sous cette limite. Aucun budget de navigation ni défaut produit n'est relevé.

Les scènes et rapports volumineux ne sont pas copiés à chaque tentative. Leurs
empreintes complètes/canoniques, les assertions, sources et logs sont conservés ;
le mesh reste l'entrée versionnée dont le hash est vérifié. Un éventuel rapport
de refus original est conservé compressé. Les sorties régénérables ne sont retirées
que si leurs octets correspondent au manifeste de ce lot. Les dossiers vides de
ces fixtures sont ensuite retirés, avec le seul scratch possédé après archivage.
Le scratch d'évidence est plafonné à8 MiB ; détails dans `storage.json`.

```powershell
python -B -X utf8 test/benchmarks/reports/studio-formation-preparation-20261103/verify.py
```

La preuve reste celle des deux consommateurs sélectionnés. Le refus stopping
`invalid_command` au pas471, établi avec les sources antérieures dans le
[lot de publication](../studio-formation-publication-20261103/README.md), reste
ouvert sous REG-002/KIN-001 ; il n'est pas rejoué ici. Suite : le diagnostiquer
dans son pipeline natif, sans augmenter les budgets ni masquer un refus.
ARCH-001/KIN-001/LINT-002/PLAN-001 restent ouverts pour leurs autres points.
