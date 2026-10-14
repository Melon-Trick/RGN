# Ground : raccord discret certifié dans le look-ahead

Qualification du **14 octobre 2026**, PLAN-001/ARCH-001. Une cause partagée de
commande invalide est corrigée ; **Ground reste partiel**. Les neuf blocages
historiques à64 agents, sept variantes sphériques à16 et neuf capsules à8 restent
ouverts. Aucun défaut numérique, quota, watchdog ou ABI modifié.

## Contrat et architecture

Après déplacement près d'un angle, les raffinements discrets suivaient la corde
entre la pose observée et le prochain waypoint. Cette corde peut être bloquée
alors qu'un raccord au segment actif est sûr. Le follower projette la pose sur
cette jambe, dans le même volume/repère et dans la portée utilisateur.

**Le raccord consomme sa longueur avant le preview ordonné** : il n'ajoute pas
gratuitement de portée. L'origine d'arc passée au helper partagé vaut cette
longueur, puis le budget restant échantillonne la route. Le curseur est conservé.
L'oracle `TrajectoryConstraint` certifie chaque candidat ; l'origine exacte
remplace sa sonde déjà permise, avec au plus R+1 sweeps. Aucun raccourci non
certifié, état persistant, allocation, branche de scène ou algorithme Java ajouté.

La projection appartient au follower discret ; la visibilité bornée reste
partagée avec le suivi de courbe, derrière un sampler statique et un oracle
empruntés pendant l'appel. L'origine est possédée par valeur immuable.
Les deux consommateurs passent Clang22 strict. Les champs/dispatch/ownership,
le suffixe constant et les contrats du [lot d'arrivée](../ground-arrival-region-20261014/README.md)
restent préservés. L'audit architectural transversal reste ouvert.

Le binaire final et le prototype qui décompte le raccord ont les mêmes entrée,
segments PT_LOAD et octets chargeables hors build-id GNU ; leurs ELF/debug/SHA
diffèrent. [Preuve](loadable-image-equivalence.json). Cette équivalence relie les
campagnes au code final, sans créditer le prototype non borné refusé.

## Campagnes identiques avant/après

| Cas | Référence | Correction | Audits actuels |
| --- | ---: | ---: | ---: |
| Sphères8,3 dynamiques×2 transformations×3 ordres |9/18|18/18|18/18|
| Sphères16, mêmes axes |8/18|11/18|18/18|
| Capsules verticales8, mêmes axes |9/18|9/18|18/18 sous certificat limité|
| Matrices historiques,9 scènes×2 transformations×3 ordres |36/54|36/54|54/54|

Aucune réussite antérieure perdue dans ces comparaisons. Le groupe original à8
passe de0/8, commande invalide au pas388, à8/8 en1059 pas/
17.65s simulées. Le groupe original à16 reste bloqué.
Les durées d'un arrêt précoce et d'une arrivée ne constituent pas un gain CPU.

![Traces natives, mêmes axes](rejoin8.png)

Vert : arrivé ; rouge : échec ; ocre : non terminé à l'arrêt du rapport ;
pointillés : rayon final utilisateur. Disques à la taille mesurée des corps.

Les capsules ont un rayon commun0,3m et une hauteur1,2m. Elles restent verticales,
avec recouvrement vérifié de leurs axes sur toute la plage de hauteur des pieds.
La distance balayée est alors exactement celle des centres en XY, et
l'interpolation linéaire conserve ce recouvrement. Seules les données d'audit
sont projetées ; la simulation garde ses corps/positions. Aucun oracle général
des boîtes, corps inclinés, dimensions mixtes ou axes disjoints n'est qualifié.
Le verdict natif garde `physics=not_simulated` ; physique rigide hôte externe
et progression universelle ne sont pas démontrées.

## Contrats et consommateurs

**152 CTests distincts par union :65 puis88, dont104/104 Studio et catalogue24/24**,
sans skip ni seuil modifié. JUnit et logs CTest complets conservés.

- GCC13 rouge/vert natif : trois échelles, cinq budgets, raccord invisible,
  portée insuffisante/nulle, volume/repère incompatible, préfixe ordonné.
 27 déclinaisons sur trois axes/échelles/budgets vérifient le décompte du raccord ;
  le même harness échoue contre la projection non bornée et passe après correction.
  Le helper partagé couvre aussi axes, signes, échelles et quotas.
- Garde `editor-crowd-route-rejoin` :18 variantes à8 ; scope
  `editor-crowd-diverse` : dix CTests. Les diagnostics à16/capsules restent négatifs.
- Mouvement, coordination, actions, anciens consommateurs Ground/Volume,
  C ABI/Java FFM, Spotless/Javadoc/publication locale, Recast externe édité dans
  les deux sens. La montagne conserve ses huit replays courts/longs,
  avant/après édition, aller/retour ; le vrai refus512 points reste protégé.
  Aucun contrôle interactif GUI revendiqué.
- Huit catalogues CBS bornés24,1s/64Mio, facteur1,25 :192 arrivées ; périmètre
  exact retiré des critères de clôture inchangé.
- Microbenchmark historique du suivi : contrat absolu et comparaison contrôlée
  du framework de régression passent. Médianes96.153→
  95.749ms, contrôle
  96.356ms. Aucun gain CPU
  revendiqué ; ce benchmark ne mesure pas tous les oracles de foule.

Le retour Volume28 conserve104,65s simulées,983091 contrôles,12754 pas de travail
et9737248 octets, comme dans le lot précédent. Son arrivée ne clôt pas le défaut
de fluidité ni les arrêts de réorganisation ; le journal complet reste conservé.

## Profils et limites

Deux captures CPU199Hz/DWARF64K, piles inconnues0% parents/feuilles. Tous les champs
natifs hors temps correspondent exactement au pilote non profilé. SVG/PNG
inspectés ; largeur = période CPU, hauteur = pile, couleur = identité visuelle.
Les enveloppes de vitesse, la prévision et le support dominent ces charges.

[Flux opposés64 : SVG](counterflow64-flamegraph.svg) · [PNG](counterflow64-flamegraph.png) ·
[Trou8 : SVG](island8-flamegraph.svg) · [PNG](island8-flamegraph.png).

Le flux opposé à16 admet461 prévisions certifiées
sans épuisement de quota avant stagnation. Les matrices gardent passage20/21/21
arrivées dans l'original,18/23/21 après transformation ; trou/flux opposés0/64.
Les sept variantes sphériques à16 et neuf capsules à8 non terminées restent
des échecs documentés. Prochaine action : dépendances des flux opposés et
raccords encore stagnants, puis coordination persistante sous les quotas existants.

Repères primaires consultés le14octobre :
[Dergachev/Yakovlev2021](https://arxiv.org/abs/2107.00246) combine évitement et MAPF
local pour les groupes bloqués ; [PIBT](https://arxiv.org/abs/1901.11282) garantit
la progression sous des hypothèses de cycles du graphe. Leur transfert à nos
corps/dynamiques reste à établir. Traiter les dépendances persistantes plutôt
que relever le budget CBS est notre inférence, pas une garantie externe.

## Preuves et rejeu

[Résumé](summary.json), [identité/sources](identity.json), [matrices](matrix-results.json),
[variantes](variant-results.json), [référence](reference-variant-results.json),
[capsules](capsule-results.json), [référence capsules](reference-capsule-results.json),
[catalogues bornés](campaign-results.json), [profils](profile-results.json),
[Clang](lint-results.json), [manifestes et relecture SHA256](manifest.json).

Archives XZ/CRC64 : entrées/rapports natifs complets, verdicts négatifs,
recettes, JUnit/logs, profils et sources. SHA256 de chaque membre vérifiée après
relecture. Les essais non borné, à seuil et avec préférence initiale sont refusés
avec leur preuve : le premier atteint32/36 mais casse la montagne et dépasse la
portée ; les autres repassent la montagne mais perdent des arrivées lentes à8.
Leur campagne interrompue n'est pas une qualification globale du code final.

```powershell
python tools/test/development.py --scope motion-tracking
python tools/test/development.py --scope editor-crowd-diverse
python tools/test/development.py --scope editor-crowd-generality
python tools/test/development.py --scope bindings --publication
```

Les policies combinées et campagnes Linux exactes sont archivées. Un scope
ciblé ne remplace pas la campagne diagnostique complète, encore refusée.
