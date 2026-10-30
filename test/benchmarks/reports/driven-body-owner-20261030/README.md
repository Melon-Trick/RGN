# Corps piloté : préparation isolée, origine distincte de l'achèvement

30 octobre 2026 — ARCH-001 / KIN-001. Extraction du calcul de corps dans son
propriétaire natif existant, après la [qualification du parking](../physical-parking-20261030/README.md).
Aucun nouveau mode, modèle physique, défaut, budget, API ou layout public.

![Contrats et sorties conservés](outcomes.png)

Par OS : six CTests ciblés avant/après, mêmes sorties natives pour les six tests.
Le seul module Python de sélection des scopes passe ses22 tests à la référence ;
il n'est pas rejoué après la seule modification C++. L'identité des stdout ne
prouve pas l'identité de chaque état non imprimé : les assertions des tests
restent la preuve de leurs propres contrats. Les temps CTest/build ne sont pas
comparés comme des performances de navigation.

## Frontière extraite

`prepareDrivenBody` reçoit profil d'agent, interface du modèle, réglages,
observation complète, commande d'intention, valeur de freinage et intervalle.
Il ne reçoit **ni contrôleur, ni Engine, ni plan/oracle, ni World**. Il réutilise
la même enveloppe V/A/J et le même ajusteur d'actionneurs que le code remplacé.
Il prépare exclusivement des valeurs privées ; le modèle reste soumis à son
contrat pur et thread-safe, sans mutation d'un corps vivant.

La préparation renvoie un candidat optionnel et son travail mesuré. Un candidat
contient l'état corporel complet et l'origine typée `model` ou `hostParking`.
Un refus d'admissibilité renvoyé ne contient pas de candidat, mais conserve
ses évaluations de modèle. Les exceptions continuent à se propager ; aucun
reçu de travail après exception ni mécanisme de quota supplémentaire n'est
inventé par cette extraction. Ces limites ne sont pas un remboursement ou une
permission de retry implicite.

Cette origine décrit **comment la proposition est calculée**, pas son admission,
son exécution physique ou sa fin. Un candidat doit encore passer les contrôles
existants de validité et de support. Le parking est toujours la promesse fournie
par le caller : aucun sommeil, état `grounded`, contact ou petite vitesse ne
crée cette capacité. Une capture peut rester `advanced` jusqu'à disparition de
sa différence de vitesse, conformément au comportement existant. L'origine
privée permet d'appliquer cette règle sans détourner le compteur de travail.

Le point d'orchestration `driveMovementStep` conserve :

- validation des entrées et du segment continu ;
- transaction et intention du contrôleur ;
- validité du candidat et certification de sa corde sous le support retenu ;
- enregistrement du progrès et publication unique du résultat natif.

L'ancien bloc de calcul corporel entrelacé est retiré de cette orchestration.
La preview et le pas final utilisent encore le même chemin. Aucune formule de
modèle, aucun ajusteur, état d'action, attente réservée ou exécuteur physique
n'est dupliqué ou remplacé. Le candidat ne quitte pas cet appel ; il ne retient
aucune référence au profil, modèle, commande ou source. L'état exporté est copié
uniquement après les contrôles, comme auparavant.

## Contrats et revue SOLID

| Contrat | Propriétaire |
| --- | --- |
| Intent | Contrôleur et intention déjà validée ; freinage transmis comme une valeur. |
| Candidate | Préparation corporelle privée, via les contrats existants du modèle et du driver. |
| Certificate | Validité complète et support retenu restent dans l'orchestration ; l'origine ne vaut pas certificat. |
| Admission | Transaction du contrôleur et publication native après les contrôles ; refus/exception sans commit de progrès. |
| ExecutionAuthority | Toujours l'hôte physique ; aucun effet World dans le calcul natif. |

SRP sépare calcul corporel et suivi/certification/publication. DIP/ISP remplacent
la dépendance directe au contrôleur par les valeurs et contrats nécessaires.
OCP conserve les modèles interchangeables derrière `INavigationMotionModel`,
sans branche hôte dans les consommateurs. LSP conserve préconditions, unités,
états complets, seuils, refus, exceptions et compte de travail renvoyé dans les
contrats couverts. Le port C et Engine consomment les mêmes types publics.
La carte [frameworks](../../../../docs/frameworks.md) nomme ce propriétaire.

L'origine est un fait privé de préparation, **pas une nouvelle politique
sélectionnable**. La règle des familles d'algorithmes ne demande pas deux fichiers
de stratégie pour ces transitions existantes. Un enum, deux types valeurs et
une fonction privée dans le même fichier suffisent ; pas de nouvelle hiérarchie,
bus ou framework. Aucun événement de vie ou nouvelle autorité globale n'est ajouté.

Cette extraction ne revendique pas d'optimisation. Son commentaire distingue
le travail fixe sur D dimensions, O(D) temps/stack, du fitting et de ses appels
de modèle comptés. Coût/allocation des callbacks, support, rollback et effets
physiques gardent leurs propriétaires. Aucun gain CPU ou mémoire n'est déduit
du changement de forme du code ni du coût différent de reconstruction des caches.

## Validation ciblée avant/après

Le scope explicite `driven-body` sélectionne uniquement les cinq consommateurs
directs du calcul, sans Java/Python ajouté :

| Contrat | Responsabilité couverte |
| --- | --- |
| `driven-motion` | Modèles véhicule/vol, forecast/replay, bornes V/A/J, support, exceptions, parking et refus de politique. |
| `driven-motion-api` | Transport C et callbacks de modèle sous les assertions existantes. |
| `engine-driven` | Cycle de vie et prévisions pilotées via Engine. |
| `engine-driven-interruption` | Interruptions/actions et reprise des propriétaires existants. |
| `engine-composite-traffic` | Composition et arbitrage réservés sous les variantes existantes. |

`lab-agent-body` ajoute seulement le consommateur physique de parking : cinq
catégories18/18 par OS, dont les18 contre-exemples au replay des seuls contrôles.
Les six CTests passent avant et après, sans skip. Les sorties natives complètes
sont comparées par nom de test en excluant uniquement les enveloppes/temps CTest,
avec normalisation CRLF/LF. Elles sont identiques par OS ; notamment les quatre
résumés de forecast conservent leurs pas et nombres d'évaluations du modèle.
Aucun champ natif imprimé ou refus n'est retiré de la comparaison.

Le module Python exact `test_development.py` passe ses22 tests par OS à la
référence pour l'ajout du scope ; `--scope tools` n'est jamais utilisé seul.
La modification suivante concerne uniquement le C++ : seuls les six contrats
natifs sont rejoués. Les revues stricte et cognitive du seul C++ modifié passent
sous Linux, sans suppression ou seuil relevé. Le format du seul fichier C++ modifié est
appliqué avec `clang-format-22`, puis vérifié avec `--dry-run --Werror` ; les mêmes
six contrats et deux revues sont rejoués sur cette version finale. La cohorte
avant formatage et son source restent conservés, avec sorties natives toujours
identiques. Sources figées pendant chaque build/test/revue ; même toolchain et
mêmes arbres configurés après chaque phase.

La référence remet à jour les cibles C/API requises dans le cache courant ; le
coût de ce build n'est pas un avant/après algorithmique. Il n'autorise pas une
campagne globale. Aucun benchmark, autre famille native, Java, Studio ou Recast
supplémentaire n'est exécuté : recherche/provider, fitting de trajectoires et
contrôleur ordinaire ne changent pas. Aucun état Ground linéaire incomplet n'est
déclaré résolu ni requalifié par ce lot.

Les originaux, sources qualifiées, commandes, JUnit, stdout et revues sont
conservés dans `evidence.tar.xz`. Linux écrit ses rapports sous `/tmp`, les archive
et copie/vérifie le résultat terminé avant retrait du scratch. Le vérificateur
relit les données ; il ne reconstruit pas une navigation depuis des métriques.
Les caches et références actives sont conservés ; seul le scratch du lot est
retiré après vérification, selon `storage.json`. Aucun gain VHD revendiqué.

## Suite et limites

Cette tranche isole modèle/parking dans le calcul corporel et préserve les
consommateurs listés. Attentes réservées et prédicteurs d'action gardent leurs
propriétaires ; leur provenance devra rejoindre le contrat partagé avant le
raccord d'un exécuteur générique. Toute exposition d'un nouveau fait exige la
compatibilité et la parité C++/C/Java/Studio applicables. Ne pas déduire cette
origine d'un statut, d'une norme, d'un compteur ou d'un catalogue copié.

Aucune capacité de contact ou de réalisation du parking dans World n'est ajoutée.
Les autres dettes et refus restent ouverts. Aucun ticket/case clos :
**128/222,94 ouvertes**.

```powershell
python -B -X utf8 test/benchmarks/reports/driven-body-owner-20261030/verify.py --check-source
```
