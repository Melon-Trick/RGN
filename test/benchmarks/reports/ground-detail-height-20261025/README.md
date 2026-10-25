# Échantillonnage des hauteurs Ground

Qualification ciblée ARCH-001/LINT-002, 25 octobre 2026, source de référence
`a9b95bbc`, intégration après le nettoyage `b139f130`. Ce lot corrige une
conversion indéfinie publique et extrait la recherche de hauteur dans le
propriétaire géométrique privé existant. Aucun mode, réglage, défaut, budget,
seuil de benchmark ou ABI n'est ajouté ou relevé.

## Cause et contrat

Avec `cellSize=1e-40`, `cellHeight=agentHeight=1`, une surface finie de
12×12 cellules et l'échantillonnage de détail activé, le réciproque horizontal
devient infini en binary32. L'ancien `getHeight` convertissait ensuite son
produit en entier ; UBSan reproduit ce défaut. Le même terrain sans
échantillonnage réussissait. Réduire aussi la hauteur verticale donne un autre
cas : son refus `invalidInput` est légitime et reste identique.

`HeightPatchView` emprunte les cellules du candidat. `heightPatchCoordinate`
préserve le calcul flottant ordinaire, utilise binary64 lorsque le calcul
réciproque sort de sa plage, puis borne la coordonnée à la vraie fenêtre avant
conversion. Le biais historique de 0,01 cellule devient une constante nommée,
avec sa convention d'arrondi documentée ; ce n'est pas une nouvelle tolérance.
`detailGridRange` vérifie les extrémités du treillis avant leurs conversions.
`heightSearchRadius` borne le rayon à la géométrie réelle avant conversion.

`sampleHeight` conserve centre prioritaire, premier anneau de Chebyshev utile,
meilleure différence verticale stricte et ordre historique des égalités. Les
quatre côtés sont parcourus dans cet ordre, avec leurs intervalles coupés à la
fenêtre. L'ancien helper local et ses deux consommateurs concurrents sont retirés.
Le marqueur de hauteur absente reste inchangé ; une entrée non représentable
refuse le candidat privé sans publier un résultat partiel.

Pour un rayon **R borné à la fenêtre** et **K cellules visitées**, le parcours
coûte **O(1+R+K)**, avec **O(1)** mémoire auxiliaire et retenue ; un centre
renseigné reste O(1). L'ancien parcours pouvait visiter O(rayon demandé²)
positions hors fenêtre. Préparation des coordonnées, rayon et treillis : O(1).
Il n'y a ni allocation, cache ni callback dans ces helpers ; les coûts des
fonctions mathématiques et de l'environnement, ainsi que la création et la
destruction de la fenêtre chez le propriétaire, sont exclus de ces comptes.

## Composition et propriété

Les cinq contrats restent chez les propriétaires existants :

| Contrat | Propriétaire et garantie |
| --- | --- |
| Intent | Configuration publique Ground capturée avant construction ; dimensions horizontale/verticale indépendantes. |
| Candidate | Builder de détail et fenêtre privée, empruntée synchroniquement en lecture seule par le helper. |
| Certificate | Préparations vérifiées et statut natif ; le helper ne certifie ni terrain complet ni mouvement physique. |
| Admission | Publication existante du provider/Engine après construction réussie ; refus vertical conservant le provider précédent. |
| ExecutionAuthority | Autorité existante inchangée ; l'échantillonnage ne publie ni ne fait avancer un corps. |

Le contrat de valeurs est partagé par les deux appels de détail ; aucune
hiérarchie virtuelle ou émission d'événement par cellule n'est ajoutée.
La frontière de construction conserve ses transitions et refus existants.
C/Java transportent les mêmes réglages et résultats natifs, sans algorithme Java.

## Cinq catégories de validation

1. **Calcul et régression publique.** 71 280 comparaisons par OS avec l'ancienne
   spirale dans son domaine défini : fenêtres rectangulaires, origines variées,
   centres, rayons, cellules absentes, hauteurs et égalités. 6 147 comparaisons
   d'arrondi ordinaire, coordonnées subnormales, bornes entières et refus de
   stockage incomplet. 30 constructions publiques et 12 refus verticaux par OS,
   sur les trois partitions ; aucune identité de fixture dans la production.
   Les deux reproductions UBSan deviennent des succès, le refus vertical reste 2.
2. **Contrats et ports.** 36 contrats natifs Windows et 36 Linux passent, puis
   un contrôle final du propriétaire par OS après correction des dépendances
   directes et des index de l'oracle. Gradle FFM et publication locale passent
   dans les deux graphes puis lors de leur rafraîchissement final. Le nouveau
   test Java fait 30 constructions directes et 30 publications Engine par OS ;
   les deux anciens tests d'échantillonnage restent appelés une fois chacun.
3. **Architecture et mémoire.** Quatre unités/header passent la revue Clang 22
   avec les règles du projet, sans nouvelle suppression. Deux producteurs et
   la fixture sont instrumentés ASan/UBSan/float-cast ; le reste du SDK ne l'est
   pas. Memcheck du SDK complet correspondant : 6 319 allocations/libérations,
   8 944 563 octets cumulés, zéro erreur et zéro octet vivant à la sortie.
   Les 193 headers publics et trois entrées de configuration sont inchangés ;
   ABI 1.139 et baseline numérique 164 conservés.
4. **Consommateurs historiques.** 208 paires JSON Recast et 24 paires CSV
   concordent sur trois mondes édités, dans les deux directions. Seuls les quatre
   timers explicitement nommés et les identités de source sous bijection vérifiée
   sont normalisés ; le CSV omet seulement `query_ms`. Les 29 routes sérialisées
   sont identiques octet par octet. Studio Windows est relié et ses six contrats
   consommateurs passent ; aucune session GUI interactive n'est revendiquée.
5. **Ressources et coût.** 427 membres SDK par OS, dont exactement les deux
   producteurs de détail modifiés ; les 425 autres sont identiques. Les 21
   contrats absolus de benchmark passent pour les deux rôles : 18 clients sont
   identiques et trois comparaisons temporelles passent leur politique inchangée.
   La boucle historique de 32 requêtes mesure 167,936→171,7705 ms, contrôle
   169,8055 ms, toutes observations sous 320 ms. C'est une non-régression dans
   la politique existante, sans gain CPU global revendiqué.

Le profil Callgrind isolé mesure **23 196 063→4 283 instructions Ir**, avec
checksum 524 280 dans les deux rôles : huit appels, fenêtre 3×5 entièrement
absente, rayon demandé 200. Allocation, initialisation et destruction sont hors
collecte. Ce gain explique la suppression des visites hors fenêtre, sans
qualifier toutes les recherches ni leur temps mural. Le premier setup sans
include privé n'a produit aucune mesure. La mesure suivante était terminée
quand son parseur a lu `summary: 0` : récupération des mêmes `totals`, égaux aux
`Collected` de Valgrind, sans répétition de mesure. Ces diagnostics et le premier
refus Clang sont conservés.

![Régression publique](public-comparison.png)

![Profil isolé](kernel-profile.png)

## Preuves, stockage et limites

Le [manifest](manifest.json) décrit 849 fichiers, 266 276 746 octets décodés,
conservés dans une [archive de 1 175 289 octets](evidence.zip). Chaque membre
est relu et comparé avant publication par le propriétaire d'archivage existant.
Les SDK, exécutables et objets restent hors de cette archive ; une référence
statique par OS et les arbres configurés sont réutilisés. Les deux captures
corpus devenues redondantes sont retirées après comparaison avec cette archive :
278 461 150 octets Windows logiques, [reçu](retirement-windows.json). Le doublon
Linux avait déjà été retiré dans le lot de nettoyage, sans recompter son gain.
Leurs sources/commandes et diagnostics restent rejouables.

```text
python test/benchmarks/reports/ground-detail-height-20261025/verify.py
python test/benchmarks/reports/ground-detail-height-20261025/verify.py --check-source
```

Le vérificateur relit les membres, résultats JUnit, logs FFM/mémoire, captures
normalisées, routes et profils bruts ; le second mode contrôle aussi les sources
courantes. Il ne certifie pas une triangulation exacte, toutes les requêtes en
aval ou la physique sur toutes les échelles. Le marqueur de hauteur absente,
les autres conversions et identités régionales restent à auditer. Les neuf
grands refus Ground, LINT-002, ARCH-001 et PLAN-001 restent ouverts ; aucune
case globale close, **120 validés / 102 ouverts**.
