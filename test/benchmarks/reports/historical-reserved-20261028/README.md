# Identité des entrées réservées historiques

REG-002 / KIN-001 / ARCH-001, à partir de `dd7461c8`, 28 octobre 2026.
Le producteur commité `8c344e79` retrouve **les mêmes 96 départs/buts et centres
d'édition**, au bit près et avec les mêmes phase/provider/ordinal, que les
[fixtures conservées](../../../fixtures/coordination/reserved-ground-20261028/README.md).
L'hypothèse précédente de poses différentes n'est donc pas confirmée pour ce
producteur. Aucun export brut complet des poses du run de septembre n'est disponible.

Les trois cas historiques terminent sous 600 s inchangées : Dungeon 4,56 s,
Undulating walk 172,42 s, links 471,65 s. Ils retrouvent leurs **41 arrivées,
20 refus initiaux et 35 cas ignorés**, sans refus pendant le mouvement. Les
35 cas ignorés ont tous **zéro segment dans leur plan**, et non une transition
démontrée par le helper. Les ancres sont des sorties distinctes : seules 40 des
61 ancres historiques disponibles correspondent aux ancres courantes.

| Classe du producteur reconstruit | Cas | Premier pas brut courant valide | Brut refusé | Parcours depuis l'ancre courante |
| --- | ---: | ---: | ---: | ---: |
| Arrivée | 41 | 41 | 0 | 41 |
| Refus initial | 20 | 1 | 19 | 20 |
| Plan vide, ignoré | 35 | 18 | 17 | 35 |
| Total | 96 | 60 | 36 | 96 |

Les colonnes courantes proviennent des sorties natives déjà conservées du
[lot figé](../reserved-pinned-20261028/README.md), sur Windows et Linux. **Aucun
nouvel essai des mêmes parcours courants** : les identités des CSV, réglages de
construction/streaming, sources de comportement et archives SDK entières
concordent. Le vérificateur relie chaque ligne aux événements réellement
enregistrés, pas seulement aux totaux. Le lot présent constate ces résultats ;
il ne s'attribue pas les correctifs antérieurs.

![Matrice des observations natives](metrics.png)

Les 36 refus bruts conservent leur contrat. Les écarts à l'ancre vont de 0,452
à 3,312 m dans le [diagnostic de pose](../initial-pose-contract-20261028/README.md).
`navigate` n'autorise aucune relocalisation du corps réel ; l'expérience ancrée
est choisie explicitement par l'hôte. Premier pas valide et parcours complet
restent deux preuves distinctes.

## Cinq catégories et limites

1. **Source** : sélecteur, helper et constantes générées concordent avec le
   manifeste ancien ; sept autres empreintes du manifeste divergent du commit
   publié, dont schéma/header de contrôleur/CMake. Aucun contenu manquant n'est
   inventé. Les sources de référence sont extraites une seule fois : environ 16,8 Mo.
   Recherche complémentaire : 413 blobs des sept chemins dans l'histoire
   antérieure à `8c344e79`, comparés en brut/LF/CRLF, aucun correspondant,
   aucun blob exclu par taille. L'état exact indiqué par ces sept empreintes
   n'est donc pas retrouvé dans cette histoire Git ; son contenu n'est pas deviné.
2. **Reconstruction bornée** : trois commandes d'origine, mêmes mondes OBJ,
   réglages et plafonds ; deux observateurs de fixture lisent poses/plans/contexte
   sans ajouter de requête ou de commande de mouvement. L'ancien SDK ne compile
   pas sans adaptation sous le GCC disponible : erreur d'inlining de vector,
   puis déréférencement potentiellement nul dans le bookkeeping. Échecs retenus ;
   `-fno-inline` est limité à une unité, les avertissements restent fatals selon
   les exceptions numériques historiques, et une disparition de handle validé
   arrête l'extracteur. Le code d'insertion provisoire rejeté est restauré.
   Ces adaptations de référence ne modifient pas le SDK courant.
3. **Identité d'entrée** : 96 clés uniques, 576 coordonnées départ/but et 288
   coordonnées d'édition identiques en binaire32 ; 14 affectations de build,
   cinq de streaming et tous les défauts runtime agent/controller déjà présents
   concordent. Les géométries OBJ sont identiques. Ancres et diagnostics de routes
   sont comparés séparément, sans les substituer aux observations physiques.
4. **Preuves réutilisées** : le lot précédent qualifie les 96 parcours ancrés
   par OS, réservations/replan/destination collective/placement fin, ainsi que
   17 contrats d'entrée. Le SDK courant est identique avant/après et correspond
   à ce lot. Aucun test Java, Studio, benchmark ou campagne globale ajouté.
5. **Contre-preuve conservée** : la reproduction intégrale du rapport ancien
   **échoue**. Dix champs `checked_points`/`unsupported_points` diffèrent dans
   les six résumés. Dungeon initial : 33 570→33 601 points vérifiés, 20→42 points
   hors support. Cette différence reste à expliquer avec les sept empreintes
   divergentes ; aucune cause de compilateur n'est affirmée pour ces écarts,
   aucun seuil ou contrôle n'est relâché. L'identité des entrées reconstruites
   ne prouve pas l'identité intégrale du run ancien.

`verify.py --check-source` vérifie cette portée précise, les événements datés,
la matrice, les entrées/sources courantes inchangées et les contre-preuves.
Sans l'option, il vérifie la preuve datée. Les commandes de reconstruction,
manifestes, adaptations exactes, sorties et contrôles refusés sont dans l'archive ;
aucun binaire SDK ou nouvelle copie des anciennes grosses archives n'y est inclus.
La référence configurée unique reste active pour expliquer les écarts encore
ouverts, environ 46 Mo de source/objets/exécutable. Les essais rejetés et copies
de preuves remplacées sont retirés après comparaison du manifeste. Aucune
nouvelle copie de source ou de SDK n'est créée lors des reprises.

**La case composite reste ouverte**, avec la fidélité historique intégrale,
les contacts, autres corps et mutations du monde après publication à qualifier.
Corps ponctuels hérités, source stable pendant chaque parcours, mondes édités
avant navigation ; aucune physique hôte arbitraire certifiée.
127/222 cases cochées, 95 ouvertes ; aucun ticket global clos.
