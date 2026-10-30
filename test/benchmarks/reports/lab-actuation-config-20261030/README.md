# Lab : configuration et admission de l’actionnement

30 octobre 2026 — ARCH-001 / KIN-001. Les paramètres physiques de la consigne
ne viennent plus de valeurs cachées dans World ou du constructeur Jolt : le
scénario possède gravité, amortissement linéaire et plafond de vitesse du corps.
Les valeurs omises restent exactement celles de l’ancien hôte. Ce lot ne
résout pas les12 parcours Ground linéaires bloqués et ne livre pas de modèle
de réponse aux contacts.

![Contrats natifs ciblés](outcomes.png)

Les nombres décrivent cette matrice, pas une qualification générale. `Input /
numeric refusals` sépare15 refus d’entrée/intervalle et cinq refus de calcul
physique dérivé. Le zéro update concerne une demande refusée avant Jolt ; le
plafond nul consomme réellement ses2 400 pas sans atteindre le but. La table
provient des sorties natives conservées et a été inspectée.

## Configuration possédée

| Choix utilisateur | Propriétaire | Défaut préservé |
| --- | --- | --- |
| `gravity` | `Scenario`, vecteur du monde en coordonnées navigation Z-up | `(0,0,-9.81)` |
| `linear_damping` | `AgentSettings`, amortissement du corps | `0.2` |
| `maximum_linear_velocity` | `AgentSettings`, clamp de vitesse du backend | `500` |

Les cinq composantes scalaires viennent de `runtime.labPhysics` dans le schéma
canonique, avec constantes C/C++/Java et référence générées. Tous les anciens
éléments du catalogue et leurs rendus sont inchangés. Le baseline numérique
reste164 ; aucun défaut, budget, marge ou tolérance existant n’est augmenté.
La gravité indépendante des modèles natifs reste à sa valeur antérieure :
une adaptation doit consommer les paramètres réellement choisis pour l’hôte,
sans déduire sa physique d’un autre défaut.

World capture les cinq valeurs dans ses entrées d’initialisation et ses corps.
Modifier ou détruire le scénario appelant ne change pas le monde admis ; seul
un remplacement réussi adopte de nouvelles valeurs. La conversion des vecteurs
linéaires reste distincte des positions Jolt. La lecture d’actuation inclut
désormais la force réellement accumulée, sans exposer de corps ou de référence
mutable. Ni ce snapshot ni le clamp ne sont des permissions futures.

Le champ de vitesse du corps est distinct de `maximum_speed`, consigne de
navigation. Un clamp nul n’est pas un arrêt instantané ni un verrou de pose :
les impulsions/corrections de contact restent au backend. La gravité est
appliquée avant le facteur d’agent choisi. Les JSON existants restent valides ;
les nouveaux champs sont optionnels et nécessitent le lecteur mis à jour.
Studio garde son contrat d’import de géométrie/profil, sans replay des forces
Lab. Aucun nouveau mode ou layout de l’ABI de navigation n’est ajouté.

`io/scenario_keys.h` possède les49 identités de champs lues. Le lecteur entier
réutilise ce catalogue ; schéma JSON indépendant et fixtures littérales
vérifient les noms sauvegardés. Aucun enum métier ne remplace les chaînes.

## Admission avant mutation

Le candidat d’initialisation refuse un plafond dont le carré binary32 déborde,
car Jolt compare des vitesses au carré. Zéro reste valide. Les valeurs finies
du scénario ne certifient pas toutes les combinaisons d’un pas futur.

Avant de déplacer l’obstacle ou d’ajouter une force, World vérifie l’intégration
libre force/gravité/amortissement/clamp et ses bornes, dans l’ordre Jolt, avec
la force déjà accumulée. Un résultat non représentable retourne
`unrepresentableResponse`, phase rejetée et temps consommé nul. Aucun vecteur
ou réglage utilisateur n’est corrigé silencieusement. La pose calculée pour
cette admission **n’est jamais appliquée** ; Jolt reste l’unique écrivain.

Cette vérification porte sur une étape numérique libre et les bornes du corps,
pas sur les impulsions, le support, le CCD ou la faisabilité future des contacts.
Le corps peut répondre autrement que la consigne. Le calcul propre est O(D)
en temps/stack, D=3, sans allocation ni état retenu ; locks, bornes de forme,
Update et libération ont leurs coûts séparés. Aucun gain CPU n’est revendiqué.

## Cinq catégories qualifiées par OS

1. **Défauts :** trois mondes lisent les valeurs historiques exactes depuis
   leurs corps initialisés ; les anciens éléments du catalogue sont conservés.
2. **Choix explicites :**18 mondes,72 pas libres réels, trois axes/signatures
   de gravité, deux signes et trois échelles ; amortissement et clamps choisis,
   dont zéro. L’oracle de réponse indépendant inclut le clamp, sans contact.
3. **Refus :**15 refus d’entrée/intervalle préservent le monde précédent ;
   cinq demandes aux entrées finies refusent avant Update pour gravité,
   norme de vitesse, translation ou bornes non représentables. Les25 scalaires
   directs conservent75 refus non finis, avec neuf autres sur la gravité.
4. **Ownership :**15 modifications des sources après admission,240 pas
   comparés au contrôle, transfert de World puis remplacement explicite.
5. **Format et parcours composés :**18 choix JSON,17 refus et omissions
   historiques ;49 clés rapprochées du schéma et du lecteur. Deux parcours
   complets du Runner terminent en591/593 updates. Le clamp nul garde
   l’échec après2 400 updates réels ; la réponse débordante refuse avec zéro
   update, clock et événement à zéro, observation finie conservée.

Les deux arrivées configurées gardent le facteur de gravité nul du scénario
historique `procedural_hills` ; seuls les paramètres explicitement décrits et
la cadence d’enregistrement changent. Les essais libres couvrent une gravité
effective non nulle. Aucun échec Ground n’est réparé en désactivant sa gravité.
Les budgets physiques/de recherche et attentes du scénario sont conservés.
La cadence1 des quatre nouveaux parcours permet de comparer chaque frame
terminale à l’horloge exacte ; le scénario historique échantillonne autrement.

## Contre-épreuves et non-régression

Recompiler seulement l’ancien World, avec les en-têtes/consommateurs actuels,
donne129 vérifications en échec dans la nouvelle matrice. L’ancien lecteur
ignore également le premier choix explicite. Le probe composé utilisant
l’ancien World atteint même le but en591 updates à vitesse5 malgré un clamp
utilisateur nul. Les sources exactes, commandes et sorties sont conservées ;
ce ne sont pas des assertions sur une ancienne ABI binaire.

Six seuls CTests physiques directs passent par OS, puis13 tests Python du
seul module de catalogue. Après les changements du seul test composé, seul
`lab-physics-admission` est rejoué. Les quatre unités C++ sont qualifiées en
revue stricte/cognitive dans leurs cohortes décrites : Scenario inchangé depuis
la première revue, World/agent dans la finale, test composé dans son dernier
replay. Le helper JSON initial à26 est réparé sous25, sans suppression.

Les deux échecs intermédiaires de fixture sont conservés : sous-dossier non
créé dans son helper, puis oracle de frame finale avec une cadence échantillonnée.
Le helper possède désormais la création ; le test demande explicitement la
cadence1, sans changer ses assertions, la physique ou les horizons. JUnit
tronque stdout ; les compteurs tardifs viennent aussi de `LastTest.log`, avec
un seul replay Agent Windows pour conserver ce journal complet.

Les36 CSV physiques Windows des modes0/7/8 restent identiques au parent.
Sous chaque OS,7/8 gardent chacun12/12 allers-retours ;0 garde7 refus/5 plafonds.
Les17 captures ordinaires par OS (12 CSV plats et cinq fichiers procéduraux)
restent identiques au parent hors deux métriques CPU du résumé. Pas de
qualification temporelle, Java/Studio ou générale déduite de ces replays.

## Revue de composition et limites

Intent reste dans le scénario/Engine. Le servo pur produit son candidat de
force ; l’adaptateur Jolt possède la vérification de représentation. Admission
d’initialisation garde son candidat privé et son swap ; un pas refusé ne publie
aucun mouvement. World seul avance puis observe le corps, et le Runner
consomme reçu/horloge avant ses publications. Il n’y a ni nouveau contrôleur,
bus global, capture de World mutable dans un forecast, ni rollback physique.

SRP : valeurs, format, calcul du servo, admission Jolt et orchestration gardent
leurs propriétaires. OCP/ISP/DIP : le contrat de paramètres est consommé dans
l’adaptateur existant, sans branches d’algorithme dans les consommateurs.
LSP : défauts et refus historiques conservés, limites numériques et de contact
explicites. Les paramètres ne substituent pas un moteur de forces au modèle
ordinaire d’application exacte d’une vitesse.

Suite : qualifier la liaison candidat de trajectoire/actionnement/réponse,
en examinant `INavigationMotionModel` et `driveMovement` avant un nouveau port.
Les12 parcours linéaires, autres corps et mutations restent ouverts. Autres
défauts Lab manuels, friction/ressources et plages dérivées restent à traiter.
Le catalogue C/C++ monolithique a aussi provoqué des rebuilds de dépendants
Native/Editor (610s Windows, build Linux dans le reçu conservé) pour cet ajout
Lab : constat de coût de développement sous ARCH-001, pas un benchmark global.

Remaining128/222,94 ouvertes ; aucun ticket clos. `verify.py` relit les archives,
sources, commandes/reçus, contre-épreuves et captures parentes. Les scratchs
Linux sont retirés par leurs propriétaires après copie vérifiée ; `storage.json`
décrit le retrait Windows après vérification, sans toucher aux builds/références
actifs ni revendiquer de compaction VHD.

```powershell
python -B -X utf8 test/benchmarks/reports/lab-actuation-config-20261030/verify.py --check-source
```
