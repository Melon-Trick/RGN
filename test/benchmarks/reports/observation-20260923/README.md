# ARCH-001 — observation sans locomotion

23 septembre 2026, Windows ARM64 Release, LLVM MinGW clang 23.1.0.
Implémentation : `effc7371d0fb16e9dfd075c42e79f9be72635c8c`.

`noLocomotion()` calcule et conserve les routes sans construire de MotionPlan,
commander un mouvement ou engager un exécuteur. Le suivi prend les positions
fournies par l’hôte ; déviation et changement de terrain utilisent le scheduler
Engine existant. Configuration chaînée C++/C ABI 1.76/Java, 445 fonctions et
39 familles de configuration contrôlées. [Contrat](../../../../docs/navigation_observation.md).

## Contrats vérifiés

- Hôte immobile : commande invalide/nulle, aucun faux blocage ni arrivée.
- Progression, destinations successives, boucles et départ/arrivée coïncidents.
- Déviation : délai configurable, nouveau départ observé, destination conservée,
  attente asynchrone sans locomotion ; annulation et invalidation du terrain.
- Liens personnalisés : permissions conservées, aucune factory d’exécuteur appelée,
  aucune action externe engagée ; arrivée après téléportation observée.
- C : flags stricts et limites invalides refusés ; ancien point d’entrée conservé.
- Java : noLocomotion, désactivation du recalcul, réactivation de la locomotion,
  récupération d’un agent actif, disposition mémoire et suite complète.
- Recast dungeon/undulating : observations dans les deux sens, providers
  monolithiques et streaming, avant/après édition ; au moins huit routes acceptées
  par invocation. Les fixtures synthétiques complètent ce corpus externe.

## Validation

Framework `native-common` accepté : **144/144 référence, 171/171 candidat,
21 benchmarks**, huit tours alternés et contrôles de référence, seuils inchangés.
Référence conservée `441c3faa4078ad1d3e95e114dcd9fd730608aebd` ; candidat basé sur
`1a2bd6d1` avec modifications identifiées par empreintes. Cette référence précède
plusieurs lots : aucun gain isolé attribué à noLocomotion n’est revendiqué.

Après cette campagne, la relecture a ajouté un garde terminal au signal de recalcul
(la seule différence de production native après les mesures). Le contrat échoue
avant et passe après : annuler une déviation, ajouter une destination, puis
observer ne doit pas ressusciter le mouvement. **10/10** contrôles finaux passent,
dont session, Engine, publication, scheduler, C/ABI et benchmark Engine ; Java
complet, minimal et clang-tidy sont rejoués. Les 21 comparatifs portent sur la
version avant ce dernier garde ; leurs empreintes sont conservées séparément.
Java complet, Spotless et Javadoc passent ; configuration minimale : 2/2.
Clang-tidy : 10 unités modifiées, aucun diagnostic final. Garde des valeurs
numériques inchangé (73 candidats), génération de configuration et mapping IDE
vérifiés.

L’audit AST contre le dépôt ne trouve pas de nouvelle duplication substantielle
exacte. Il retrouve un groupe exact de fixtures déjà présent (BoxProvider) et neuf
groupes normalisés préexistants (façades typées, conversions, callbacks de setup).
Cinq fichiers ont des limites de parsing (macros ABI et arguments par défaut) :
ce contrôle n’est pas une preuve de zéro duplication globale.

## Échecs conservés et corrections

Le premier replay échoue sur l’arrivée au but demandé après projection Ground :
le chemin est entièrement observé, mais son endpoint est à 1,20167 unité du but
sur undulating, et à 0,466667 sur dungeon. Le suivi utilise maintenant l’endpoint
résolu, comme le contrôleur existant, sans augmenter la tolérance.
La première campagne complète passe 170/171 ; le manifeste d’exports omet le
nouveau symbole configuré. L’ajout explicite du symbole corrige le garde ABI.
Un signal de déviation restait visible après annulation : la régression ciblée
le reproduit, puis le garde limite ce signal aux états de suivi actifs.
Le premier émetteur de layout répétait la nouvelle clé dans plusieurs blocs ;
le test Java l’a refusée. L’émission unique est corrigée et revérifiée.
La capture CSV initiale empruntait une route temporaire ; la preuve conserve
maintenant son propriétaire pendant l’écriture et le renderer exige les trois traces.
Les journaux initiaux sont inclus, sans réécrire leurs résultats.

## Reproduction et périmètre

`beyond-the-stars.navigation-engine <routes.csv>` produit les données de l’image.
`python tools/visualization/render_observation.py <routes.csv> <routes.png>` les
rend avec axes de même échelle. Les positions oranges sont les entrées hôtes du
contrat natif ; aucune intégration physique n’est simulée.

![Chemin initial, positions hôtes et recalcul après déviation](routes.png)

Le SDK expose le tracé du planner, pas une trajectoire physique exécutée/certifiée.
Le coût de projection est O(N) sur le suffixe restant, sans allocation par update.
Le runner Studio reste physique : ni contrôle ni persistance de cette option GUI
ne sont revendiqués. Aucune nouvelle validation Linux/macOS dans ce lot.
ARCH-001 et les intégrations de coordination de PLAN-001 restent ouverts.

Les journaux, deux jeux d’empreintes, sorties natives et résultats du framework
sont conservés dans [evidence.zip](evidence.zip).
