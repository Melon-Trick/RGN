# Admission de masse physique Lab

29 octobre 2026 — KIN-001 / ARCH-001. Périmètre : représentation de la masse
dans l’adaptateur Jolt de Lab, sans changement de configuration ou de budget.

Le probe isolé retrouve deux masses finies positives, `denorm_min` et `1e-39`,
acceptées par Scenario et World, puis un premier Update terminé avec observation
non finie (`nonfiniteObservation`). Jolt stocke `1 / mass` en float dans
`MotionProperties::SetMassProperties` ; ces deux inverses débordent. Le nouveau
contrat corporel échoue également contre le World antérieur, dès l’admission.

La préparation du candidat privé refuse désormais cet inverse non représentable
avant création des corps. Le diagnostic reste sur la façade existante ; le monde
publié, sa configuration épinglée et son observation sont conservés. Ni clamp,
ni masse minimale arbitraire, ni changement de `AgentSettings::valid()`, du
vendor ou des inerties de rotation inutilisées par ce corps translationnel.

![Résultats mesurés du probe](outcomes.png)

`1` signifie oui, `0` non ; `no step` indique le refus avant Update. Les trois
masses représentables du probe conservent leur pas fini. Cette table est issue
des sorties natives Windows et a été inspectée ; elle ne mesure aucun gain CPU.

| Catégorie permanente | Résultat par OS |
| --- | --- |
| Admission initiale | 6 refus, trois masses/sphère et capsule ; aucun intervalle consommé |
| Remplacement | 18 refus, trois échelles/deux corps ; 96 pas suivants identiques au contrôle |
| Plages représentables | 36 admissions, dont la frontière voisine de l’inverse maximal ; 24 pas moteurs et six maintiens finis, six refus de force explicites |

La masse float maximale reste admise : son inverse est représentable. Pour le
pas demandé par la fixture, `mass / dt` déborde dans le servo et déclenche son
refus préexistant `unrepresentableForce`, temps consommé zéro et observation
finie. Le premier test attendait à tort un Update réussi dans ce cas ; les reçus
de cet échec sont conservés, puis la fixture vérifie le refus exact. Le contrôle
de masse ne prétend certifier toute future commande ni toutes les opérations
numériques de Jolt.

Six seuls contrats directs sont couverts par OS : agent-body, update-observation,
ground-physics, procedural-hills, physics-admission et jolt-runtime. Les cinq
autres passent lors du premier lot ; après correction de la seule attente de
fixture, agent-body seul est rejoué et passe. Les deux unités modifiées passent
les revues stricte et cognitive Linux, sans suppression ni seuil modifié.
Pas de campagne globale Native, Java, Studio, CBS ou de benchmark supplémentaire.

Les captures réelles sont comparées au parent conservé : par OS, 12 CSV Ground
et quatre fichiers procéduraux sont identiques ; le résumé complet ne diffère
que par `metrics.initial_query_milliseconds` et `metrics.wall_clock_milliseconds`.
Le vérificateur relit les archives des deux versions et refait ces comparaisons.

## Revue d’architecture

La responsabilité reste au propriétaire de l’adaptation physique : Scenario
porte l’Intent, Implementation est le Candidate privé, le contrôle de l’inverse
fait partie de son Certificate limité, le swap de World porte l’Admission et
l’ancien World conserve son ExecutionAuthority lors d’un refus. Aucun Update
pendant cette admission, aucun propriétaire concurrent ou nouvelle interface.

SRP : contrôle de représentation dans l’adaptateur ; OCP : aucune branche de
consommateur ajoutée ; LSP : les réglages restent des valeurs valides, le refus
backend déjà prévu est explicite et préserve le monde précédent ; ISP : façade
inchangée ; DIP : aucun lien Jolt introduit dans le noyau Native ou les bindings.
La substitution ne donne aucune garantie de physique arbitraire. Le calcul
constant supplémentaire n’est pas présenté comme une optimisation.

Restent ouverts : contacts/support et coutures, autres formes/bornes et dérivés
numériques, défauts Lab manuels, pannes d’allocation et composition de la réponse
physique avec le modèle. Aucune case remaining ni ticket global clos :128/222.

Les deux scratchs Linux sont archivés sous manifestes vérifiés puis retirés,
métadonnées CTest restaurées et outils de cache inchangés. Les sources, commandes,
échecs initiaux et captures sont conservés ; les binaires privés reconstructibles
ne sont gardés que par leur empreinte. `storage.json` décrit le retrait vérifié
du propriétaire clos et des trois répertoires de sorties Lab, sans toucher aux
builds configurés ni références actives et sans revendication de compaction VHD.
Retrait vérifié :156 fichiers,23 735 807 octets logiques Windows ; archive
2 155 108 octets et table PNG inspectée. Aucun scratch Linux du lot ne subsiste.

```powershell
python -B test/benchmarks/reports/lab-mass-admission-20261029/verify.py --check-source
```
