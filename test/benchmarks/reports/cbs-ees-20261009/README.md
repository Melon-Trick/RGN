# Guidage EES natif sous le moteur CBS partagé

Lot du 9 octobre 2026, PLAN-001 / ARCH-001. Base `141d7fe6`, retrait indépendant
`1797c5a6`. Implémentation indépendante inspirée du [papier EECBS AAAI2021](https://doi.org/10.1609/aaai.v35i14.17466),
§3.2–3.4 ; aucun code ni bibliothèque EECBS incorporé. Le bas niveau reste
celui du catalogue physique RGN, exact sur ses départs quantifiés et son horizon.
Ce lot n'implémente pas le solver grille EECBS complet, ses MDD, SIPPS ou ses
raisonnements de symétrie.

## Décision et limites mesurées

`estimatedArrival` est une famille optionnelle, distincte d'exact et de
boundedArrival ; ABI1.123, taille de structure/préfixes inchangés. Le réglage
exact/un reste le défaut. Le catalogue natif commun fournit également les
options Studio ; Java ne transporte que l'identité et la configuration.

**EES n'est pas un remplacement démontré meilleur du mode borné courant.**
La [matrice historique](large-summary.json) conserve 7/10 arrivées : les deux
catalogues12 et cinq des huit catalogues24. Les trois retours standard/ordre/
transformation atteignent 1000000 contrôles avec `budgetExceeded`, zéro arrivée
et aucune route partielle. Tous les cas satisfont l'oracle de sécurité.
Plafonds originaux inchangés : 4096 nœuds / 1000000 contrôles / 64Mio. Pic de
recherche mesuré : 5597488 octets, pas une mesure RSS ou de mémoire totale.
La qualification datée du mode borné1,25 reste huit grands catalogues arrivés ;
les huit grands refus exacts ne sont pas clos par ces résultats.

La matrice utilise le binaire public avant le dernier resserrement des concepts
et l'extension des fixtures (hash dans [receipt](large-receipt.json)). Le corps
d'algorithme est conservé ensuite ; les scopes finaux qualifient leurs propres
binaires et scénarios. Aucun timing comparatif CPU, gain universel ou scan
global ne découle de ce lot. L'essai initial sans runtime MinGW dans PATH n'a
produit aucun rapport natif ; il est distinct des trois refus physiques.

## Contrats et architecture

Une seule implémentation `cbs/search/ees_search.h`, enregistrée dans la table
immuable `search/algorithms.h`, réutilise le moteur CBS commun. Un seul owner
Open PMR porte les trois ordres CLEANUP/plancher, OPEN/estimation, FOCAL/conflits
sous plafond estimé ; pas de pools d'index ni de champs supplémentaires dans
les nœuds exacts. Sélection O(frontière), stockage O(frontière).

Le port d'insertions observées est séparé de l'insert historique. Le lifecycle
partagé contrôle enqueue/sélection/feedback ; le port de modèle exige une
estimation et une observation sans exception. Les paires sont intégralement
évaluées sous le même oracle, quota et annulation, avant insertion. Le résultat
est conservé par valeur avec le nœud immuable ; aucun calcul physique gratuit,
ni remise à zéro des charges lors d'une reprise de domaine.

L'apprentissage combine les erreurs coût/distance parent/meilleur enfant
**effectivement inséré**, après une expansion terminée et avant rétention.
Les scores d'entrées existantes sont figés. Les données non informatives
reprennent le plancher ; les estimations débordantes saturent. Les estimations
ne certifient jamais la sécurité ou l'objectif : FOCAL puis OPEN sont admis
par leur coût réel face au facteur multiplié par le plancher global ; à défaut,
CLEANUP est choisi. Un sélecteur privé sans évaluation complète refuse EES
explicitement. La garantie porte sur le catalogue fini fourni, pas tous les
chemins du monde ni la latence des mouvements exécutés.

## Validation retenue

- Contrats EES : trois chemins de sélection, apprentissage, saturation, owner,
  allocation refusée, observations incohérentes, feedback unique et terminé,
  première sélection historique et évaluation complète chargée. Sanitizers
  Clang22 Linux ASan/UBSan : [log](sanitizers.log).
- Oracle exhaustif commun : 3456 paires minimal/relatif pour EES aux facteurs
  1/1,25/2, ordre/repère/échelle/gabarit/horloge ; 24 refus et leases libérées.
  Le même corpus historique exact/borné reste identique sur **51840 valeurs**
  vérifiées via le framework de régression existant : [preuve](default-regression.json).
- CBS/Recast : scope final `cbs-scale` **25/25**, Dungeon/Undulating, deux sens,
  avant/après édition et catalogues2/4/8/16. Ces Recast historiques utilisent
  le mode historique, ils ne sont pas annoncés comme un nouveau corpus EES.
  [Workflow](cbs-scale-regression.json), [CTest](cbs-scale-tests.log).
- Revue stricte Clang22 au seuil cognitif17 : [final](review-qualified.log),
  sept injections de frontières : [garde](guard-final.log). Les refus initiaux
  de revue (imports directs et sélection non initialisée signalée par l'analyseur)
  et l'import manquant de la fixture feedback restent conservés ; pas de suppression
  ni de seuil relevé.
- Consommateurs/parité : `coordination --publication` **41/41**, C/Java/layouts,
  toute la suite Java FFM, Spotless/Javadoc et publication Maven locale vérifiée.
  [Workflow](coordination-regression.json), [CTest](coordination-tests.log),
  [Gradle](coordination-java.log). Java teste preview et publication atomique
  pour les deux modes bornés et cinq facteurs (1, nextUp1, 1,01, 1,25, 2).

## Studio : contrôles terminés et timeout conservé

Le premier workflow Studio termine quatre contrats : persistance/snapshot/rapport
Ground/Volume aller/retour, puis les trois grands retours. Ces derniers valident
un refus sûr au million et **ne sont pas trois arrivées**. Les anciens tests
boundedArrival continuent d’exiger toutes leurs arrivées. Le nouveau mode ne
bénéficie d’aucun seuil fonctionnel relâché dans ces anciens tests.

Le contrat regroupant douze cartes atteint 240,01 secondes après onze replays
arrivés et sûrs : [workflow négatif](studio-combined-regression.json),
[CTest](studio-combined-tests.log). Le ciblage reprend les deux groupes
Ground/Volume déjà définis par la campagne historique, avec 240 secondes par
contrat, 120 par replay et RUN_SERIAL ; même géométrie et même configuration.
Le timeout agrégé reste conservé. Le rejeu séparé passe **2/2 contrats**,
**12/12 scènes / 36 arrivées** sous EES1,25, corps balayés, places, configuration
consommée et caps vérifiés : [workflow](studio-maps-regression.json),
[CTest](studio-maps-tests.log), [scènes et mesures](studio-maps-summary.json).
Avec les quatre contrats précédents inchangés, six contrats Studio sont validés
en deux sélections ; aucun nouveau 6/6 monolithique n’est annoncé.

## Mesures de composition, sans durée CPU

| Corpus3456 | Composition | Contrôles cumulés | Admissions cumulées | Pic maximal, octets |
| --- | --- | ---: | ---: | ---: |
| Exact/borné historique | Minimal | 552921 | 13332 | 400777 |
| Exact/borné historique | Relatif | 1160426 | 16169 | 649672 |
| EES | Minimal | 526777 | 11038 | 401225 |
| EES | Relatif | 1175776 | 15416 | 653874 |

[CSV configuré](configured.csv), [CSV EES](ees.csv), [comparaison](default-regression.json).
EES réduit ici les admissions mais peut augmenter travail/mémoire avec la
composition relative. Ce diagnostic ne satisfait pas un garde de gain global.

![Composition EES](ees-composition.png)

Gris : options seules ; bleu : domaine relatif et ses bornes. Facteurs réels
inscrits sur chaque ligne, mêmes plafonds, axes communs aux deux compositions.
Image inspectée ; aucune mesure CPU/RSS.

## Nettoyage et suite

Le wrapper triangulaire sans consommateur confirmé est retiré dans son commit
séparé. L'adaptateur test EES provisoire est supprimé : les deux compositions
passent désormais par le catalogue public. [État des dossiers vides](cleanup.json).
Les anciennes régressions, preuves négatives et outils optionnels restent utiles.

Prochaine action PLAN-001 : ablation mesurée des préparations/caches de la
composition relative, avec catalogue minimal comme contrôle sous le même port.
Son coût reste dominant ; ajouter du guidage ne le supprime pas. Conserver les
dix scènes et les trois refus EES comme références, sans exception de fixture,
ni hausse de quotas. ARCH-001 reste ouvert pour la consolidation des helpers
cohérents et la revue transversale. Aucun ticket clos, GUI desktop/GPU/autres
plateformes et mémoire totale non qualifiés par ces scopes.

## Reproduction

```sh
python tools/test/development.py --scope cbs-scale --build build/Windows/editor --jobs 2
python tools/test/development.py --scope coordination --publication --build build/Windows/editor --jobs 2
python tools/test/development.py --scope cbs-ees-studio --build build/Windows/editor --jobs 2
build/Windows/editor/native/tests/rgn.cbs-minimal-composition.exe configured.csv
build/Windows/editor/native/tests/rgn.cbs-minimal-composition.exe ees.csv --ees
python test/benchmarks/reports/cbs-ees-20261009/compare_default.py test/benchmarks/reports/cbs-minimal-composition-20261009/comparison.csv configured.csv ees.csv comparison.json
python tools/visualization/render_cbs_composition.py ees.csv ees.png --guidance ees
```

Arbre GCC13 Release strict, Ground/Avoidance activés, Vulkan désactivé. Windows
requiert le runtime MinGW dans PATH et TEMP/TMP dans un répertoire writable.
Java utilise JDK25 et Gradle nativeTest, sans recompilation standalone. Les
scènes historiques originales et leurs SHA sont conservés ; le producteur
local `replay_large_runtime.py` décrit leur rejeu, son verdict rouge est conservé.
