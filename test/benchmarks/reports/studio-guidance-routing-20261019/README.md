# Routage de guidance indépendant — 19 octobre 2026

La guidance Studio peut maintenant posséder sa requête de graphe, indépendamment
de la capture fine choisie pour le trajet source. Le choix est explicite sous
`arrival_placement.guidance_routing` ; omission/null conservent l'héritage et ses
refus, `{}` utilise les défauts générés. Aucun backend, quota, horizon ou réglage
source n'est remplacé silencieusement. Aucun algorithme natif, ABI ou défaut
numérique n'est modifié. PLAN-001/ARCH-001 restent partiels.

## Contrat et architecture

`ArrivalPlacementPolicy` possède la configuration optionnelle. Le proposant la
capture par valeur pour la chaîne proposition/préparation, avant callback ; la
transaction commune conserve freinage, read-set, quotas et publication atomique.
Le document, ses snapshots et les rapports utilisent le même codec. Les panneaux
d'acteur et de guidance partagent un adaptateur GUI de réglages empruntés ; les
trois implémentations natives existantes restent sélectionnées par leur registre.
La sélection ne copie ni route ni graphe : configuration de taille fixe, ownership
du ledger partagé conservé. Aucun gain CPU ou plafond RSS n'est revendiqué.

Les plafonds sont décodés par un contrat entier partagé : pas de signe négatif,
fraction, booléen, arrondi ou wrap vers un grand entier. Le propriétaire impose
la positivité. La sérialisation ne possède pas les pointeurs du runtime.

Le schéma sauvegardé passe à 5 pour faire refuser ce choix par les anciens lecteurs.
Les entrées 1–4 restent lisibles. La frontière de migration de la cadence reste
fixée à 4, indépendamment de la version courante. Les scènes de comparaison
initialement en version 3 matérialisent leur cadence historique lors du passage
explicite à 5 ; aucune augmentation du plafond effectif n'est admise.

## Cinq catégories de validation

1. **Régression et comportement** : le test maintenu échoue sur les bibliothèques
   antérieures, avec header de layout correspondant, car le choix indépendant est
   perdu. Six publications sous les trois stratégies CPU et deux ordres passent ;
   quota insuffisant, ledger distinct, capture fine incompatible et Vulkan/LPA*
   refusent sans publication ni substitution. Les variantes historiques restent.
2. **Configuration et consommateurs** : 13 contrats ciblés passent sous Windows
   et Linux, puis les deux contrats renforcés finaux. Persistance de stratégie,
   backend et plafonds, snapshot indépendant et neuf entrées invalides par
   propriétaire (acteur/guidance) sont vérifiés. Trois cadences version-4 restent
   indépendantes. Desktop Windows recompilé, garde de frontière final passant.
   Six contrôles Clang/clang-tidy des consommateurs GUI passent. Aucune session
   GUI interactive ni qualification globale Studio n'est annoncée.
3. **Historiques par plateforme** : 108 replays, 768 arrivées ; 18 scènes Ground,
   27 rapports et 96 arrivées ; huit catalogues CBS bornés, 192 arrivées. Tous les
   faits hors durées sont identiques à la référence livrée, sauf le numéro de
   schéma 4→5. Les anciens refus de préparation/placement sont conservés.
4. **Grands contre-flux** : six demandes héritées et six demandes indépendantes
   par plateforme, 1 800 pas, sûres. Les réglages indépendants choisissent
   explicitement D* Lite CPU et les mêmes plafonds que l'essai privé antérieur.
   Les sorties reproduisent cet essai hors durées et champs de format/configuration,
   avec préservation individuelle de chaque arrivée et état terminal existant.
5. **Architecture, refus et identité** : sept contrôles stricts sur huit passent.
   Le huitième retient `formation_json.h`, complexité cognitive 31 > 25, reproduite
   sur la référence avec header inchangé ; aucune règle supprimée. Les anciens
   lecteurs refusent le schéma 5. L'archive native conserve SHA-256
   `e1c356b4cd45f58179c2fd3af9f0d3ba40188215b937930176db1c9506595dad`.
   Les preuves natives/FFM/profils antérieures restent datées et héritées par
   identité ; aucune nouvelle campagne CPU globale n'est prétendue.

| Ordre / permissions explicites | Fins héritées | Fins avec routage indépendant | Arrivées, inchangées |
| --- | ---: | ---: | ---: |
| Aller / guidance | 46 | 46 | 26 |
| Aller / guidance + finalisation | 64 | 64 | 26 |
| Retour / guidance | 23 | 44 | 15 |
| Retour / guidance + finalisation | 23 | 44 | 15 |
| Mélange / guidance | 28 | 43 | 21 |
| Mélange / guidance + finalisation | 28 | 43 | 21 |

![États terminaux natifs, même axe et verdicts conservés](guidance-routing.png)

Gris : demande héritée ; bleu : choix indépendant. Une fin observée est un acteur
garé au repos dans sa région ; elle ne supprime pas l'alerte antérieure et ne crée
pas un événement d'arrivée rétroactif. Tous ces grands rapports restent `failed`.
Retour/mélange publient 41/39 plans, avec pics observés 271 992/263 228 octets.
La finalisation explicite de l'aller conserve 64 fins, sans prétendre résoudre les
neuf grands scénarios locaux ni les huit grands optimums CBS exacts exclus.

## Échecs et limites conservés

Le premier build Windows échouait sur un accès au document hors portée : corrigé
par le read-set propriétaire. La première compilation Linux a été interrompue
volontairement pour réparer une référence potentiellement pendante ; contrôles
et compilation sont ensuite repris. Les revues initiales et corrections restent.
Un lancement final Linux sans l'adaptateur Git hôte a été interrompu avant tout
build/test, après vérification du processus, puis repris avec l'adaptateur existant.

Le premier comparateur confondait `{}` (défaut généré LPA*) et D* Lite explicitement
choisi. Une recette suivante omettait de matérialiser la cadence migrée d'une scène
version 3 ; ses quatre différences de métadonnées/configuration sont conservées,
sans les qualifier comme équivalence. Une erreur de clé facultative du résumé est
également retenue ; les sorties natives complètes ont été réutilisées, sans relance
inchangée. Les six replays finaux corrigent la demande et comparent strictement
les mêmes choix effectifs. Aucun seuil de validation n'a été assoupli.

La suite est d'observer les 20/21 membres encore non terminaux après publication
de guidance : dépendances mobiles, nouvelles occupations fixes et admission locale.
Pas de relance aveugle, budget renouvelé ou exception par scène. Le contrat actuel
reste une tentative par propriétaire ; aucune progression universelle promise.

## Preuves et rejeu

`qualification.json` porte le périmètre et les empreintes des sources.
`manifest.json` donne la taille et les SHA-256 de chaque membre de `evidence.tar.xz`,
relus après compression. L'archive contient les sorties complètes, les résultats
négatifs, les commandes et recettes, ainsi que les sources du lot ; aucun binaire.
Utiliser les scopes/commandes retenus avec les builds configurés documentés dans
`tools/test/DEVELOPMENT.md`. Les chemins absolus de runtime sont des identités de
validation locales, pas des dépendances du produit.
