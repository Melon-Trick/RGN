# Certificat du pas piloté — 30 octobre 2026

ARCH-001/KIN-001, référence `19544742`. Le propriétaire du mouvement fournit
maintenant le certificat du segment qui prépare réellement le pas. La prévision
ne le déduit plus de `modelSteps` ni du curseur après complétion.

## Défaut démontré

Après une réception d’action à la destination, le pas suivant peut préparer un
parking explicite avec **zéro évaluation de modèle**. L’ancien forecast gardait
alors le certificat du terrain de départ : `modelSteps > 0` conditionnait son
changement. Les douze variantes de la référence trouvent huit certificats faux
et quatre justes sur chaque OS. Après correction, les douze sont justes ; les
huit parkings gardent exactement zéro travail de modèle.

Les variantes utilisent deux vrais providers Volume, les deux directions,
deux translations, modèles véhicule/6DoF et destinations égales ou distinctes
de la réception. Le prédicteur pur de fixture propose la réception sous le
contrat d’action externe ; cela ne qualifie pas sa réalisation physique.
Aucun nom de scène, coordonnée ou nombre d’agents n’entre dans la correction.

![Certificats conservés](outcomes.png)

Valeurs lues dans les sorties natives archivées : nombre de certificats de
destination corrects, dont les parkings sans évaluation de modèle. Aucun temps
CPU ou parcours physique ne se déduit de ce tableau.

## Propriétaires et contrats

`StepContext` prête un reçu optionnel de type existant
`TrajectoryConstraintStamp` pour un seul appel synchrone. Le propriétaire de
mouvement capture le plan avant toute mise à jour du contrôleur, y compris pour
les attentes réservées/parkings ; l’adaptateur d’action capture le segment avant
acquittement. Un pas réellement préparé après réception fournit le certificat
de ce nouveau segment, même sans travail de modèle. Le reçu est abandonné
lorsqu’aucune proposition physique applicable n’est retournée.

`prepareActionBody` garde le calcul pur du corps complet, ses refus et exceptions,
sans service, contrôleur, plan/oracle ou horloge d’action. L’orchestration garde
admission, complétion externe et observation suivante. `classifyDrivenFrame`
adapte les faits de cycle de vie au rollout existant ; son usage du statut
`parked` reste une condition de complétion, jamais une preuve de provenance.
Les anciens blocs entrelacés et la sélection par compteur sont retirés ; aucun
nouveau fichier C++, mode, registre ou hiérarchie n’est ajouté.

| Contrat | Propriétaire conservé |
| --- | --- |
| Intent | Observation et requête d’action/contrôleur existantes, déjà admises. |
| Candidate | Modèle/parking et prédicteur d’action purs ; proposition privée complète. |
| Certificate | Le producteur capture le segment préparé ; source/révision ne viennent pas du statut ou du travail. |
| Admission | Vérifications de support/réservation et publication inchangées ; aucun vecteur partiel sur refus. |
| ExecutionAuthority | Application hôte uniquement ; le reçu ne déplace aucun corps. |

SRP sépare préparation/classification/admission, DIP conserve les modèles et
prédicteurs interchangeables existants. Aucun consommateur ne choisit un
algorithme d’action par identité. Le reçu est une valeur empruntée au caller,
sans état persistant d’agent, bus ou crédit supplémentaire. Copie du certificat
O(1) mémoire ; le getter garde sa traversée existante des wrappers de plan.
Aucun callback terrain/modèle supplémentaire pour obtenir ce fait, aucune
allocation de certificat ni nouveau budget. Aucun gain CPU revendiqué.

La prévalidation de présence du certificat actif reste avant les callbacks.
Les refus, exceptions, quotas cumulés, occupation publiée et acquittement sur
observation fraîche ne changent pas. Les déclarations publiques et déclarations
de représentation privée de `NavigationService` sont identiques à la référence :
seules ses méthodes privées changent. Aucun champ public C/C++/Java ni API publique ajouté.
L’origine **d’actionnement** modèle/parking/action/attente reste un contrat distinct
à raccorder au consommateur physique et à qualifier entre ports ; ce reçu de
terrain ne la remplace pas.

## Cinq catégories ciblées

| Catégorie | Qualification par OS |
| --- | --- |
| Réception sans modèle | Huit variantes corrigées, trois ticks, `model_work=0` préservé. |
| Reprise avec modèle | Quatre variantes,41 ticks, même compte de travail qu’à la référence. |
| Source et transformation | Identités des deux providers distinctes, sens inversé, translation, deux modèles ; un certificat par corde et hold final. |
| Refus et publication | Douze prévisions × refus, exception et quota :36 contrôles, vecteur vide même prérempli ; lifecycle vivant inchangé. |
| Consommateurs historiques | Trois seuls CTests Engine avant/après : driven, interruption et trafic composite ; anciennes assertions et sorties natives conservées. |

Le scope `driven-provenance` construit/exécute ces seuls trois contrats via
`tools/test/development.py`, builds Windows/editor et Linux/editor-headless
existants, jobs2, mêmes CMake/Ninja/compilateurs en cache. Aucun arbre neuf ni
reconstruction complète. Le seul module Python `test_development_scopes.py`
passe ses neuf tests Windows pour l’ajout déclaratif du scope ; la sélection et
le catalogue réels passent sur les deux OS. Aucun Java, C transport, Studio,
Lab, benchmark, Recast ou campagne générale ajouté à ce retour ciblé.

Six stdout natifs sont comparés par nom de test après normalisation CRLF/LF.
Seuls les huit flags de certificat passent de0 à1, et les neuf diagnostics
d’échec attendus disparaissent ; les autres lignes imprimées, pas et comptes de modèle
sont identiques par OS. Les assertions des tests portent leurs propres états ;
l’identité de stdout ne prouve pas celle de tout état non imprimé.

Clang-tidy22 strict passe sur six unités. Les cinq unités de production passent
le cognitif au seuil25. Le diagnostic intégral `composedReplay`55 de la fixture
est conservé : corps strictement identique en LF à la référence, sous
LINT-002/ARCH-001/KIN-001. Les nouveaux helpers n’ajoutent aucun constat cognitif.
Les premières revues ratées (includes directs, conversion optional, fonctions
entrelacées) restent dans les preuves ; elles sont réparées sans suppression ni
hausse du seuil. Clang-format22 est appliqué aux seuls fichiers modifiés.
Les sources sont figées pendant chaque build/revue ; les cohortes intermédiaires
ne remplacent pas la qualification finale.

## Preuves et limites

[Qualification](qualification.json), [entrées en LF](inputs.json),
[manifeste](archive.json), [archives vérifiées](evidence.tar.xz),
[stockage](storage.json). Commandes, sources avant/après, rouges des deux OS,
JUnit, stdout, diagnostics et comparaisons sont retenus. Les scratchs WSL sont
copiés/vérifiés puis retirés, caches et références actives conservés.
Les parcours synthétiques et historiques listés ne qualifient pas tous les
domaines/contact/mutations, le nouvel exécuteur physique ou une parité nouvelle
C/Java/Studio. Aucun défaut, budget ou contrôle collision/qualité relâché.
Compteur128/222,94 ouvertes,11 tickets actifs : aucun ticket global clos.
