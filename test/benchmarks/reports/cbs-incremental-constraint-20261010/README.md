# CBS : mise à jour d’une contrainte relative

10 octobre 2026, référence `9c1e3e58`, GCC13 Release x86_64 Windows, CPU,
ABI1.124. **Les huit grands exacts restent au million de contrôles, sans
arrivée.** Ce correctif réduit le travail d’une transition ; il ne clôt pas
PLAN-001 et ne prouve aucun progrès universel sous quota.

Une contrainte ajoutée à un parent déjà satisfait ne nécessite pas de reprendre
tous les départs. La matrice enfant fermée propage d’abord son unique nouvelle
demande ; seuls les sauts du minimum unaire réintroduisent un départ dans la
liste de travail. La fermeture de matrice commence par la colonne et la ligne
de l’arête : leurs améliorations identifient les cellules restantes qui peuvent
changer. Chaque relaxation examinée reste facturée. L’admission numérique,
l’oracle géométrique, l’objectif, les capacités et la publication sont partagés.

Les deux comportements ont leurs contrats explicites dans `difference_bounds`.
Le domaine relatif injecte la fermeture ; `ReservationDelayBands` consomme les
contrats de fermeture et de propagation. Les stratégies utilisent respectivement
deux et un mots locaux de64bits, sans allocation propre. Au-delà de64 acteurs,
elles réutilisent les algorithmes complets existants. Le plein parcours reste
nécessaire au repli et au contrat général ; il n’est pas supprimé comme code mort.
Ces mots ne constituent pas une mesure de la pile ni de la mémoire du processus.

## Cinq catégories retenues

| Catégorie | Résultat et portée |
| --- | --- |
| Départs indépendants | 21 440 enveloppes, 2/3/4 acteurs, deux fenêtres, 16 graines, quatre calendriers unaires, unités1/3. Énumération des horaires entiers contre les inégalités originales et la nouvelle arête, indépendante des kernels natifs. 1 364 sauts et1 532 refus unaires. Travail31 148 contre261 852 pour le parcours complet. |
| Matrices et représentation | 85 760 fermetures comparées cellule par cellule à Floyd indépendant et au parcours dense, sur dense, diagonale implicite, int8 et int16. 285 176 relaxations contre514 000. Les entrées sont bornées par la capacité admise, y compris leur borne négative. |
| Frontières et nombres | Largeurs1/63/64/65/128 ; repli65/128 exactement facturé comme l’algorithme complet. Capacités0/1/127/32767/INT64_MAX÷4 ; layouts compacts sélectionnés uniquement dans leur plage. |
| Refus et sensibilité | 108 préfixes d’interruption de fermeture,52 de propagation ; exceptions conservées. Deux mutants compilés échouent à l’exécution : saut unaire oublié et cellules intérieures oubliées. Clang22 ASan/UBSan et revue stricte passent ; trois fonctions de fixture24/21/57 ont été séparées, seuil17 respecté. Refus initiaux conservés. |
| Consommateurs et mesures | 3 456 compositions physiques recompilées : neuf champs fonctionnels identiques à l’oracle retenu. CBS/Recast21 tests passants et garde d’organisation repris1/1 ; coordination38/38, Java FFM/Javadoc/publication locale passants. Dix anciens grands bornés :216 arrivées, sécurité indépendante et rapports complets identiques hors travail/conflits/durées. Huit grands exacts : quotas inchangés, aucun succès. |

Le scope CBS initial est marqué en échec à cause du nettoyage d’un temporaire
Windows protégé ; ses21 tests natifs passent. Le garde isolé passe ensuite avec
un temporaire du workspace, puis repasse dans coordination38/38. Le premier
Gradle est refusé sur son verrou de cache extérieur ; la même commande passe
après accès autorisé. Aucun délai ni seuil n’a été relâché.

Le benchmark modifié `navigation-engine` passe ses contrats absolus et son
comparatif contrôlé : médianes50,28ms avant et47,11ms après, huit mesures par
rôle et contrôle de référence dans les deux sens. Le premier lancement sans
runtime GCC accessible est conservé (`0xc0000135`), puis l’environnement est
corrigé. Les19 autres sections de code de benchmark sont identiques ; elles
conservent leurs preuves datées, dont le refus streaming. Cette identité n’est
pas une nouvelle campagne globale. L’archive native conserve383 de ses384
objets ; seul l’objet CBS change.

![Bornés](bounded_arrival.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Chaque figure utilise une
échelle commune. Les bornés conservent les routes, coûts et arrivées ; seules
leurs charges évoluent. Les petits oracles et quotas ne certifient pas toutes
les géométries ou tous les calendriers.

![Exacts](exact.png)

Les exacts explorent davantage d’états, mais leur front et leur pic PMR augmentent
et ils échouent encore. Aucun gain de mémoire globale ni optimalité d’une solution
absente n’est revendiqué. Pas de nouveau contrôle GUI, de Vulkan ou de plateforme
ARM64/macOS dans ce lot ; les captures Studio interactives antérieures sont datées.

## Preuves et suite

[Mesures exactes](measurements.json), [anciens bornés](bounded-measurements.json),
[mutants](mutants.json), [reçu](receipt.json), [identité d’archive](archive-identity.json).
[Artefacts bruts](evidence.zip) et [producteurs/sources](producers.zip) sont audités
par CRC et SHA256, avec le [manifeste](manifest.json). Le binaire physique figé et
son overlay sont identifiés séparément du build intégré ; les relinks initiaux
ne remplacent pas les trois fixtures ensuite recompilées ni les scopes natifs.

La prochaine piste est la décomposition de groupes indépendamment optimaux,
avec alternatives de même coût avant fusion, selon [Standley](https://trevorstandley.com/papers/ID_for_MAPP.pdf).
Notre adaptation doit réutiliser le moteur CBS, les vrais indices de catalogue,
les occupations complètes et un unique budget global ; elle reste privée jusqu’à
qualification des projections, petits quotas et anciens consommateurs. Les huit
exacts et `constrainedPairBounds` préexistant à22 restent ouverts sous PLAN-001 /
ARCH-001.
