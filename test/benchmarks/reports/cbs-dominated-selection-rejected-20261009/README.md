# Consultations de rang dominé : contre-exemple et retrait

Essai sur `0ae391d2`, Windows GCC13 Release. L'idée :après avoir certifié un
conflit, ne consulter la géométrie que si le rang pur d'une paire peut remplacer
le rang retenu. Chaque paire ignorée conservait une admission de travail et
d'annulation. Le comptage complet EES restait inchangé. Aucun scratch, nouveau
champ Node, API/ABI ou exception liée à une fixture.

La sélection abstraite était correcte :4 608 cas (64 graphes ×24 ordres ×3
échelles), ties et absence identiques, comptage complet à six consultations.
Deux graphes complètement conflictuels ne faisaient plus qu'une consultation
géométrique au lieu de six, sous les mêmes six admissions. Le test rouge sur
l'ancien header et vert sur l'essai est retenu ;cela ne qualifie pas le produit.

**Le garde de ressources rejette l'essai.** Sur le corpus configuré3 456 cas,
28 valeurs de `optimized_work` augmentent :20 de+1, six de+2, deux de+14.
Premier contre-exemple :trial9/routes1/variant1/facteur1,25,245→247 contrôles.
L'agrégat baisse1124615→1117707 (-6908), mais aucune hausse individuelle n'est
acceptée par le garde existant. Coûts, statuts, admissions et pics sont tous
exacts ;958 valeurs de travail baissent (domaines minimal/relatif confondus).
Les deux totaux ne remplacent pas la comparaison de chaque cas.

Le corpus EES conserve ses51 840 valeurs, dont1139920 contrôles au total.
Ces modes consomment l'évaluation complète, pas la sélection tronquée. La
production est restaurée ;header identique au blob précédent, archive SHA256
`a54f18973f9a3128fba635bdbb211a437dd9dac06a1809d4932bbdb7e4718560`
et runner `70aa2324bb1b2d56d5ed13dd206c8939c066bfb772d7306b2d8600bcc458da08`
inchangés. Les deux corpus finaux conservent exactement103680 valeurs.

Le service de conflits peut alimenter des caches et enrichir des certificats
partagés avec les calculs suivants. Les consultations sans effet sur le rang
ne sont donc pas nécessairement inutiles. La perte de cette préparation du
cache est l'explication déduite des effets du port et de l'essai ;ce lot ne
fournit pas encore une attribution de chaque hausse à un hit/miss particulier.
Il interdit de supprimer ces appels sur leur seul rang.

Trois catégories finales :

- **Classement sous contrat** :4 608 nouvelles variations conservées en natif,
  ordonnance et échelles, deux ties/décroissances, six admissions, annulation
  au troisième contrôle. Les anciens768 graphes/1536 recherches et393216
  combinaisons indépendantes restent présents. GCC13 et Clang22 ASan/UBSan,
  revue de l'unité réelle/fixtures au seuil cognitif17 passent. Aucun champ
  ou helper de pruning gardé dans les sources du produit.
- **Consommateurs après retrait** :CBS/Recast25/25, coordination41/41, Java FFM,
  Spotless/Javadoc et publication locale passent sur la production restaurée.
  Les mêmes passes du candidat restent dans leurs dossiers séparés ;ils ne
  valident pas ses ressources. Pas de nouvelle qualification GUI interactive.
- **Non-régression de ressources** :deux corpus3 456,28 hausses du candidat
  conservées comme échec ;deux corpus finaux103680 valeurs exactes. Aucun seuil
  modifié ni ancien test supprimé. Figure rendue depuis ces sorties et inspectée.

![Hausses conservées](resource-refusals.png)

Légende :nombre de valeurs refusées pour chaque hausse de contrôles natifs.
Ni temps CPU ni mouvement des grands catalogues mesuré par ce graphique.
Les sorties finales sont sous `final-*`, le refus dans
`rejected-corpus-regression.json` (`passed:false`). Les sources rejetées en
`.txt`, le patch et le rouge/vert sont des inputs de reproduction hors produit.
`red_green.py` utilise ces snapshots privés ;les tests natifs finaux conservent
les variations correctes sans exiger le comportement du candidat refusé.

`compare_corpus.py` porte le garde qui a échoué. `audit_corpus.py` conserve
toutes les hausses sans les rendre vertes ;`audit_final.py` exige l'égalité
complète après retrait. Les références de corpus viennent du
[lot de propagation](../cbs-closed-departure-20261009/README.md).
Les trois sorties CSV exactement identiques à ces références ne sont pas
recopiées :`corpus-aliases.json` garde leurs chemins et SHA256, les nouveaux
logs/receipts gardent les exécutions. Le CSV configuré du candidat refusé est
conservé intégralement. Aucun input de validation n'est perdu.

Suite PLAN-001/ARCH-001 :attribuer les effets des consultations sur les caches
et les certificats déjà disponibles, distinguer inspection readonly et
résolution/enrichissement derrière leurs contrats. Garder la seule composition
native, les contrôles partagés, et les trois retours EES refusés au million.
Aucun gain intégré, progrès universel ou grand exact supplémentaire qualifié.
