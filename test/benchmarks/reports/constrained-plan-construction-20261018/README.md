# Construction contrainte sous admission explicite

Qualification ciblée du **18 octobre 2026**, base `70f26b80`.
PLAN-001/PUB-001/ARCH-001 restent partiels ; la guidance reste expérimentale.

Le constructeur natif `MotionPlan::buildConstrained` accepte maintenant un
ledger de construction **explicitement choisi**. Il admet le propriétaire et
le chemin adopté avant allocation, puis réutilise le fitter natif borné pour
la copie du chemin, les courbes/candidats simultanés et le scratch couvert par
son contrat. Après certification, la charge du chemin original détruit est
réduite ; le propriétaire et la courbe restent imputés jusqu’au dernier alias.
Ce quota couvre donc aussi les plans préparés encore vivants, pas seulement
la durée de l’appel. Copies et alias ne rechargent pas les mêmes propriétaires.

Le handle est passé par valeur pour préserver le ledger pendant les callbacks
ou la réclamation ; un diagnostic lint local propose une référence qui
supprimerait cette propriété, suppression ciblée et documentée. Les deux
protections antérieures des constructeurs route/courbe restent en place.
Le contrat de référence reste celui de l’ownership partagé, voir
[C++ Core Guidelines R.37](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines).

La surcharge ordinaire reste non bornée. **Engine ne transmet pas son ledger
de rétention à cette nouvelle admission de construction** : son contrat exclut
le scratch. Aucun réglage, quota, défaut, mode ou ABI C n’est modifié. Le port
direct de construction est ici C++ ; les consommateurs Engine C/Java restent
vérifiés, sans revendiquer un nouveau port direct C/Java ni une guidance publique.

## Cinq catégories de preuves

| Catégorie | Résultat limité à ce périmètre |
| --- | --- |
| Admission et ownership | **45 variantes** : trois échelles, trois mutations du handle appelant et cinq lissages, dont les deux optimiseurs avec candidats simultanés. Refus avant propriétaire et pendant fitting, pression d’un second plan sans altérer le premier, reprise après libération, charges exactes dans les cas testés et dernier alias libéré. Les 36 contrôles antérieurs des deux autres entrées sont conservés. |
| Compatibilité et erreurs | Un témoin indépendant reproduit une régression du premier candidat : l’entrée ordinaire absorbait une exception mémoire hôte. Référence exit0, candidat initial exit1. Version finale : propagation conservée sans ledger ; refus explicite et rollback avec ledger. Les deux gardes sont permanentes. |
| Compilateurs et consommateurs | GCC13/Clang22, strict ciblé et GCC/Clang ASan/UBSan sur l’unité modifiée et la fixture passent ; reste du SDK non instrumenté. Windows : **22 CTest**, Recast édité/deux directions, suite Java FFM, Javadoc/Spotless/gardes et publication locale passent. Quatre consommateurs Linux recompilés passent. |
| Exécution privée | Trois captures natives, **64/64** chacune, mêmes états terminaux et **691/634/2786** pas supplémentaires. Graphes et nouveaux plans partagent le plafond explicite **3 Mio** ; ledger à zéro en fin de continuation. Audits indépendants d’intégration binaire32, dynamique stricte, séparation et régions originales passants. Les trois rapports initiaux restent failed. |
| Non-régression et profils | **31 replays** sûrs identiques hors temps. 3 exécutables modifiés remesurés et 18 qualifications conservées par identité binaire ; 21 comparatifs relatifs qualifiés. Le plafond absolu streaming reste refusé : rapport global `passed=false`. Une nouvelle flamme de continuation conserve tous les faits, sans perte signalée ni symbole inconnu. Aucun gain CPU revendiqué. |

![Continuations natives avec le ledger de construction partagé](continuations.png)

Traces natives, vert : fin au repos ; croix orange : entrée de continuation.
Axes de même échelle et origines recentrées. Image inspectée ; cette campagne
sur sphères/sol plat n’est ni une qualification de toute géométrie ni de Jolt.

Médianes contrôlées en millisecondes, workloads/seuils historiques inchangés :

| Charge | Référence → candidat |
| --- | --- |
| navigation-engine | 34.359032 → 35.289082 |
| avoidance | 65.638612 → 66.055995 |
| trajectory | 81.664519 → 82.819442 |

Ces résultats qualifient la non-régression du périmètre, pas une accélération.
Le profil à 499 Hz/DWARF64K couvre la capture transformée et ses 2786 pas.
Ses pourcentages inclusifs se recouvrent ; un symbole absent peut être inliné.
La télémétrie/JSON de cette sonde fait aussi partie de la charge profilée.

## Architecture, refus et suite

Pas de nouvel algorithme ni de moteur parallèle : une seule construction
contrainte, le fitter existant, et une capture RAII du propriétaire. Commentaires
de coûts près du code : P éléments source, S samples et K travail de fitting ;
complexité héritée O(P+S+K), bookkeeping supplémentaire O(1). Allocations,
callbacks, contention et destructions ont leurs propres coûts. Capture cognitive5,
constructeur17 ; `buildRoute` hérité113 reste à revoir, sans conformité globale.

Le premier candidat passait déjà 22 contrats Windows et Java mais changeait
la propagation des exceptions hôtes : il est rejeté comme résultat final et
conservé avec son témoin. Le premier strict de fixture manquait un include,
puis celui du paramètre partagé proposait la perte d’ownership : diagnostics
retenus, include corrigé et suppression locale justifiée. Aucune règle globale
du lint ni aucun seuil de test n’a été assoupli.

La nouvelle admission exclut le chemin déjà alloué par l’appelant avant entrée,
les snapshots/captures des contraintes, control blocks, métadonnées d’allocateur
et le petit diagnostic de refus. La sonde privée n’admet pas encore toute sa
télémétrie et ses captures de corps ; le quota n’est **pas une borne RSS totale**.
Aucune annulation/stamp/publication de groupe n’est implicitement fournie.
Les états de départ en échec et les refus hors quota restent conservés.

La suite doit contractualiser autorité de déplacement, régions originales,
read set immuable, annulation/stamps et publication atomique, puis qualifier
la guidance dans C++/C/Java/Studio. Les propositions de libération doivent être
dérivées des dépendances observées, sans importer les listes de barrières
fournies aux captures privées. Lecture de
[PIBT](https://arxiv.org/abs/1901.11282) et
[Push and Rotate](https://aamas.csc.liv.ac.uk/Proceedings/aamas2013/docs/p87.pdf) :
leurs garanties reposent sur des modèles de graphes et hypothèses structurelles.
En retenir une piste de coopération est une inférence d’intégration ; aucune
garantie de complétude n’est transférée à nos corps/dynamiques/graphes finis,
aucun code copié ni bibliothèque ajoutée.

## Reproduction et artefacts

`evidence.tar.xz` et `archive.json` conservent producteurs, commandes, sources,
témoins négatifs, journaux strict/sanitaires/Windows/Java, replays, comparatifs,
trois continuations et flamme portable, avec SHA-256 et relecture complète.
SDK immuable : `/home/riege/rgn-construction-admission-20261018/candidate-final/native.a`,
SHA-256 `079407e335c680f4661de65281c200f3c7b229799897da5226d823bf37a141bf`. Son identité de build contient le premier
passage de la fixture ; `fixture-qualified` identifie la fixture finale étendue
à cinq modes, compilée et liée séparément au même SDK. Les objets, exécutables,
SDK et capture brute perf ne sont pas versionnés.

```powershell
python tools/test/development.py --scope motion-plan-admission --build build/Windows/editor --configuration Release --publication
python tools/test/development.py --scope docs
python tools/lint/check_ide_vcs.py
```

Réutiliser le JDK25 et le MinGW du build configuré. Gradle `nativeTest` est
déjà dans ce scope, aucun runner Java autonome supplémentaire. Les scripts
Linux utilisent les archives/commandes Release gelées et les sources courantes
des unités sélectionnées, sans rebuild global de l’ancien snapshot WSL.
