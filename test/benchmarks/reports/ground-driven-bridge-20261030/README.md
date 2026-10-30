# Ground : qualifier le raccord entre modèle et actionneur

30 octobre 2026 — ARCH-001 / KIN-001. Diagnostic **Windows seulement**, avec
les bibliothèques courantes de `d51de030`. Aucun changement de production,
de mode, de défaut, de budget ou de test permanent. Les échecs restent rouges.

![Essai du raccord par le modèle libre](outcomes.png)

Chaque ligne couvre12 configurations : trois échelles, deux orientations XY,
deux sens initiaux, même obstacle et mêmes réglages que le témoin Ground.
`Support refusals` et `Control refusals` désignent les causes natives typées
de refus du candidat ; `Step caps` compte les autres parcours incomplets à
2 048 pas. Aucun aller-retour ne termine. Ce tableau décrit l'expérience,
pas le comportement des préparateurs7/8 sous leur hôte historique, qui conserve
sa qualification et n'est pas remplacé par cet essai.

## Quatre frontières vérifiées

1. **Commandes et réponses distinctes,54 configurations isolées.** Un modèle
   privé `FreeServoModel` implémente `INavigationMotionModel` en réutilisant
   `prepareVelocityServo`. Pour ce seul mover, throttle/steering/lift signés
   codent les consignes XYZ, multipliées par la vitesse sélectionnée ; les
   autres commandes sont sans effet, la rotation est verrouillée comme dans
   Lab. Trois échelles, trois axes, deux signes et trois plafonds physiques
   explicites, dont zéro. Les paramètres viennent de la vraie observation
   d'actionnement, copiée par valeur ; aucun World n'est capturé. Après
   `driveMotionModel`, appliquer les contrôles sélectionnés au vrai servo
   donne une erreur de vitesse maximale mesurée de **zéro**. Appliquer à la
   place la vitesse prédite à ce même servo donne **30 contre-exemples**,
   avec erreur maximale0,304766238. Deux Worlds indépendamment initialisés
   comparent ces deux exécutions ; aucun corps live n'est cloné, restauré ou
   déplacé par la préparation. Les18 cas à clamp nul ne deviennent pas des
   contre-exemples par une assertion artificielle.
2. **Préparation et autorité distinctes.** Chaque ajustement isolé est répété
   depuis le même snapshot : mêmes contrôles, état et compte de travail,
   aucune avance du World source. Le modèle retenu reste inchangé après
   l'avance réelle. Les54 appels autonomes respectent leur borne publiée de
   641 évaluations avec les réglages du driver utilisés. Cette borne vise
   `driveMotionModel`, pas les raffinements contraints et previews de
   `driveMovement`. Les vrais comptes cumulés de ces derniers sont conservés
   séparément, sans les transformer en budget de collision.
3. **Candidat et certificat distincts,36 parcours composés.** La seule fixture
   Ground est adaptée dans le scratch pour appeler `Engine.drive` avec le
   modèle libre. Chaque tick repart de la pose/vitesse/accélération physiques
   brutes ; le contrôle choisi est décodé en consigne du servo réel, et non
   remplacé par sa réponse. Le modèle ne reçoit aucun état de contact et ne
   promet pas de parking. Il applique la gravité choisie ; l'ajusteur peut
   sélectionner une force verticale, ce qui change la trajectoire physique
   par rapport à l'hôte ordinaire. Ce n'est donc pas un correctif équivalent
   livré en production. En linéaire : **8 refus de support candidat,1 refus de
   commande,3 plafonds** ; mode7 : **1 refus de commande,11 plafonds** ; mode8 :
   **5 refus de commande,7 plafonds**. Zéro perte du support effectivement
   observée, mais zéro aller-retour et aucune arrivée simple. Réparer seulement
   la différence commande/réponse ne démontre donc pas la progression.
4. **Réponse libre et réponse physique distinctes.** Sur46 874 pas physiques
   composés, **8 pas**, dans deux configurations linéaires, dépassent le seuil
   de comparaison float explicite du diagnostic. Les autres différences de
   position restent dans cette précision. Ce seuil ne modifie aucun contrôle
   de production. Les8 lectures géométriques après ces pas retournent
   `noOverlap` ; elles ne prouvent ni l'absence d'un contact spéculatif ou
   précédent, ni la cause de la différence. Aucun certificat de réponse aux
   contacts n'est établi. Dans les plafonds, les journaux gardent consigne,
   vitesse réellement observée, activité et compteur cumulé de contacts.
   Une consigne verticale non nulle peut coexister avec une très petite
   vitesse : ce n'est pas une preuve de parking, de sommeil ou de support.

Le modèle n'inverse pas les impulsions ni la gravité dans le servo partagé.
Il prépare une réponse libre aux forces effectivement choisies. Il ne reçoit
pas d'autorité pour projeter le corps, copier sa pose prédite vers Jolt, choisir
une autre route, recommencer un refus ou monter les quotas. La légère différence
d'arrondi entre intégration d'une ancre pied et d'un centre de corps est mesurée,
pas supprimée par réécriture de l'observation.

## Décision et prochaine extraction

Le port modèle existant peut exprimer ce mover et certifier sa proposition ;
**un nouveau port public de modèle n'est pas justifié**. Un branchement naïf
du résultat de `driveMovement` sur `World.step(desiredVelocity)` confondrait
la réponse prévue et l'entrée de l'actionneur. Le raccord expérimental correct
ne suffit toutefois pas à qualifier Ground. Il reste hors production ; les
contrôles et le modèle privés restent seulement comme preuves reconstructibles.

Prochaine tranche : extraire, à sémantique inchangée, la préparation complète
du pas Lab de son application physique, en réutilisant le servo, les faits
d'actionnement et le reçu existants. Nommer la commande réellement consommée,
ses hypothèses de source/observation, la décision d'activation et sa publication
sérialisée. Garder la revalidation et l'unique écriture dans World ; ne pas
exposer un candidat sans contrat de péremption ni une autorité concurrente.
Cette séparation doit permettre de comparer une proposition à sa réponse sans
recalculer implicitement un second servo. Elle ne donnera toujours pas à un
modèle libre les garanties d'un solveur de contacts. Les limites de préparation
des trajectoires et de maintien physique devront ensuite être traitées sous
leurs contrats, séparément des deux plafonds encore mobiles du contrôle exact.

| Contrat | Propriétaire et preuve dans ce lot |
| --- | --- |
| Intent | Engine conserve but, plan, réglages et état observé ; aucun but raster substitué à la pose physique. |
| Candidate | Modèle privé pur + ajusteur natif, puis contrôles décodés ;54 répétitions n'avancent pas le World. |
| Certificate | `driveMovement` vérifie la corde du modèle sous le support retenu ; pas les impulsions Jolt ou un futur parking. |
| Admission | Le candidat refusé n'est jamais appliqué ; les refus restent typés, les coûts réels ne sont pas remboursés. |
| ExecutionAuthority | World reste le seul écrivain physique ; la prochaine observation vient du backend, y compris après divergence. |

SOLID : responsabilités du modèle libre, du servo, de l'ajusteur, du certificat
et du World distinctes. Le contrat existant choisit l'implémentation au point
de composition de la fixture ; aucune branche algorithmique hôte dans le noyau.
La correspondance des contrôles est propre à ce mover. La substitution de son
modèle libre à une dynamique de contact n'est **pas** qualifiée. Aucun nouveau
framework, bus, héritage de production ou fichier de stratégie inactif n'est
ajouté. Ce n'est pas une optimisation, aucun gain CPU n'est revendiqué.

La [documentation primaire Jolt5.5 de CharacterVirtual](https://jrouwe.github.io/JoltPhysicsDocs/5.5.0/class_character_virtual.html)
décrit une locomotion commandée en vitesse, avec intégration de gravité à la
charge du caller et résolution de contraintes propre à ce contrôleur. Elle ne
rend pas interchangeable notre corps dynamique à forces avec ce contrôleur.
Aucun changement de backend ou de comportement de contact n'est intégré ici.

## Validation et rétention

Deux petits probes compilés avec les commandes et bibliothèques du cache Windows,
warnings du dépôt actifs. Le modèle et la copie d'une seule fixture restent dans
`evidence.tar.xz` ; aucune copie de SDK ni nouvel arbre configuré. Une seconde
cohorte ajoute seulement les faits terminaux/lectures de divergence : les36
CSV sont identiques à la première cohorte, dont les sources/logs/empreintes sont
retenus. Les commandes et codes de retour sont conservés, y compris les trois
retours1 attendus des parcours incomplets.

Le seul `development.py --scope lab-ground-physics --path
test/lab/tests/ground_physics_tests.cpp --build build/Windows/editor --jobs 2`
passe son CTest historique ; ses12 CSV plats sont identiques au parent. Les
métadonnées CTest temporairement redirigées sont restaurées octet par octet.
Aucune qualification Linux, Studio, Java, benchmark, performance ou globale.
Les sources de production restent inchangées et empreintées.

`verify.py --check-source` relit sorties natives, comptes, refus, captures,
empreintes et reçu du scope exact. Les binaires/objets reconstructibles sont
identifiés puis supprimés avec le seul scratch après vérification de l'archive.
`storage.json` décrit ce retrait ; builds/références conservés, aucun gain VHD
revendiqué. Aucune case close : **128/222,94 ouvertes**.

```powershell
python -B -X utf8 test/benchmarks/reports/ground-driven-bridge-20261030/verify.py --check-source
```
