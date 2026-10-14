# Routage partagé — réparations de priorité sans effet — 14 octobre 2026

**Préparation native complète : 17263.731 →
16783.539 ms, −2.78 %.** Huit triplets,
chauffe et contrôle stable 17401.711 ms, caps historiques conservés. Le noyau
LPA*/D* évite une réparation du tas lorsque le nœud est déjà présent et que sa
clé complète recalculée est égale à la clé stockée. Aucun stockage, mode, réglage
ou changement ABI ajouté. Les huit grands CBS exacts restent refusés.

## Cause et contrat

Chaque visite d’arête appelait `queue`, puis `fix`, même sans changement de clé.
L’ordre du tas indexé dépend de l’estimation, du coût exact, du nombre de sauts,
puis de l’ID immuable. Une égalité complète conserve cet ordre ; `fix` ne peut
alors effectuer aucune permutation. Les mises à jour et le calcul de clé restent
exécutés, notamment après déplacement du focus D* et de son offset. Une égalité
du seul premier champ serait insuffisante quand les coûts ou sauts départagent
une estimation identique. Les contrôles d’ordre couvrent précisément ces cas.

Le [contrat de valeur](../../../../native/internal/rgn/planning/incremental/frontier_key.h)
appartient à `planning/incremental` ; l’ancien `Key` privé est remplacé par cet
unique type partagé avec ses tests. `Score` reste le modèle commun existant.
Le helper pur est permis par CODE_REVIEW §1 : pas de hiérarchie virtuelle ni de
nouvelle stratégie à enregistrer. Le moteur commun, les trois politiques
séparées, le dispatch, les snapshots, l’annulation/publication et les budgets
restent conservés. Les identités publiques C++/C/Java/Studio sont inchangées.
La file de tâches `PriorityWorkQueue` possède une autre sémantique (priorité
entière/ordre de soumission) ; elle ne remplace pas un tas indexé à clés mutables.
NaN ne certifie jamais l’égalité ; l’omission exige l’invariant du tas valide.
ARCH-001 reste ouvert pour les autres périmètres ; aucune qualification globale.

La [description originale D* Lite](https://www.cs.cmu.edu/afs/cs/Web/People/motionplanning/papers/sbp_papers/integrated3/koenig_dstarlite_aaai02b.pdf)
relie clés, incohérence locale et file. La décision de supprimer ce travail sans
effet repose ici sur les invariants et mesures de notre implémentation ; aucun
remplacement par une bibliothèque, quantification ou changement d’objectif.

## Cinq catégories de validation

1. **Cause mesurée rouge/verte** : trois catalogues originaux, 12/24, aller/retour,
   mixte/permutation, exact/borné. Gardes rouges sur la référence et verts sur le
   prédicat ; mêmes 74,66 M mises à jour sur le mixte, tous les champs hors temps
   et ressources comparés. Les compteurs appartiennent à l’essai pré-extraction
   au prédicat équivalent ; ils sont séparés de tout chronométrage.
2. **Clé et cycle de vie** : estimations égales avec ordre coût/sauts inversé,
   focus déplacé, insertion et égalité complète. Quatre variantes par LPA*/D*,
   trois phases (initialisation, coût modifié, déconnexion), échelle/rotation/
   translation/ordre/poids nuls ; une expansion par appel, refus sans résultat
   partiel, passages recherche/champ, convergence et ledger saturé/libéré.
   522 observations publiques avant/après exactement identiques par compilateur,
   GCC13/Clang22 UBSan sur le TU modifié et le harness ; autres objets Release.
   Deux mutations fautives compilent puis échouent. La mutation initialement
   survivante est conservée et exclue du verdict ; elle a motivé le garde de clé.
3. **Rejeux physiques** : huit grands exacts gardent leurs refus, travail,
   admissions, routes et pics PMR au quota 1M/4096/64 Mio. Huit catalogues bornés
   facteur 1,25, CBS configuré 1 s/64 Mio : **192/192 arrivées**, configuration
   consommée, oracle de corps balayés et mémoire passent. Préparation séparée
   du chrono CBS, pas de moteur physique hôte externe qualifié.
4. **Consommateurs historiques** : **183/183** contrats de la sélection dérivée
   des scopes incremental/incremental-scale/cbs-scale/coordination/studio-all ;
   les **102/102 Studio**, 24 scènes du catalogue, corpus Recast et mondes édités
   dans les deux sens sont conservés. C++/C/Java, Gradle check/nativeTest/Javadoc/
   publication passent sur le DLL final. Reçu `20261014-090703-d8f0c4d4` ; pas de suite
   native-all complète ni de contrôle interactif GUI. Le premier scope 22/22
   appartient à l’essai avant extraction et n’est pas la preuve du DLL final.
5. **Performance réelle** : huit triplets de production sans compteur/profiler,
   contrôles dans les deux sens, ancienne politique native-common inchangée.
   **21/21 anciens contrats et 21/21 comparaisons contrôlées** passent avec
   workloads/baselines protégés, champs hors temps et ressources comparés.
   Profils séparés 199 Hz, DWARF32 K, parents/feuilles inconnus 0/0 % ; traces
   brutes, producteurs, SHA et CRC relus intégralement. Exécution lourde série.

| Catalogue | `fix` référence | `fix` prédicat | Réduction |
|---|---:|---:|---:|
| catalog-24-volume-False-mixed-exact | 38,991,637 | 6,697,894 | 82.82 % |
| catalog-24-volume-True-order-bounded_arrival | 7,015,282 | 1,238,863 | 82.34 % |
| catalog-12-volume-False-bounded_arrival | 3,537,361 | 628,715 | 82.23 % |

La mesure finale porte sur **`build_ms`**, un rebuild monde/routes/catalogue
mixte exact à 24 agents, **0 pas**, 1M/4096/64 Mio, CPU0. `recovery_ms` n’est
pas un chrono CBS isolé. L’essai initial mesurait −5,14 % ; la normalisation
du contrat a modifié 16 octets de `.text`, donc sa mesure n’a pas été réutilisée
pour qualifier le résultat final −2.78 %. Les deux campagnes
et les sources/binaires distincts restent retenus, sans sélection de passages.

Les piles générales montrent encore pression, clearance, sampling et filtre
Volume. Parts inclusives recouvrantes, jamais additionnées ; `State::fix` passe
de 4,64 à 2,64 % du CPU propre dans ces captures. Chaque profil attribue ses
propres échantillons ; sa durée/part ne démontre pas un gain temporel. Les
mesures contrôlées précédentes sont la preuve de performance.

![Réparations du tas, compteurs séparés](calls.png)
![Préparation complète contrôlée](timing.png)
![Piles complètes de référence](reference-flamegraph.png)
![Piles complètes finales](candidate-flamegraph.png)

Largeur : part de CPU de chaque capture ; hauteur : profondeur ; couleurs :
symboles. Noms abrégés pour l’affichage, poids conservés. SVG recherchables
[référence](reference-flamegraph.svg) et [final](candidate-flamegraph.svg).

| Benchmark historique | Référence ms | Final ms | Verdict |
|---|---:|---:|---|
| clearance | 32.083 | 32.018 | passed |
| registry-pipeline | 616.671 | 617.679 | passed |
| navigation-pipeline | 440.104 | 436.136 | passed |
| kinematic-pathfinding | 1211.468 | 1217.204 | passed |
| runtime-scalability | 1524.775 | 1530.982 | passed |
| world-state | 29.915 | 30.613 | passed |
| snapshot-cow | 96.806 | 97.200 | passed |
| production-runtime | 169.007 | 176.467 | passed |
| volume-query | 42.425 | 42.735 | passed |
| surface-navigation | 37.564 | 38.079 | passed |
| navigation-engine | 34.600 | 34.009 | passed |
| ground-navigation | 209.785 | 206.333 | passed |
| ground-streaming | 482.112 | 476.762 | passed |
| ground-scenarios | 17.006 | 16.963 | passed |
| avoidance | 63.411 | 62.687 | passed |
| multi-domain | 16.061 | 16.144 | passed |
| trajectory | 81.137 | 81.413 | passed |
| trajectory-retarget | 38.874 | 39.020 | passed |
| path-following | 92.384 | 92.037 | passed |
| advanced-runtime | 69.855 | 69.502 | passed |
| link-publication | 7.214 | 6.959 | passed |

[Résumé](summary.json), [preuve complète](evidence.zip),
[perf référence](perf-reference.zip), [perf final](perf-candidate.zip) et
[manifeste](manifest.json). Les ZIP perf restent chacun sous 50 Mio.
Le build Windows initial refusait l’import du contrat privé dans le test ;
accès PRIVATE ajouté au seul test incrémental, sans exposer le helper au SDK ni
modifier les warnings. Le reçu refusé et les erreurs des compteurs privés sont
conservés. Référence native b3071d31, commit8622246c puis gardes/docs a1319060 ;
archives et arbres configurés réutilisés, overlay du seul TU incrémental, sources
Linux d’archive sans `.git`. Aucun nouveau worktree ni VCS root IDE.

**Suite :** instrumenter les prochains filtres/clearance/sampling et les bornes
de matching ; conserver contrôles, mémoire, contrats et anciens consommateurs.
Huit exacts, préparations restantes, autres workstreams et ARCH-001 restent ouverts.
