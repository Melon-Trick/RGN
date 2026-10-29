# Bornes physiques admises par Lab

29 octobre 2026 — KIN-001 / ARCH-001. Agent et obstacle Jolt, admission initiale,
remplacement et proposition de mouvement ; aucun nouveau mode ou réglage.

Le probe isolé retrouve une capsule de rayon/demi-hauteur finis dont la somme
déborde : `AABox::IsValid()` accepte les bornes infinies ordonnées, World publie
le corps et le premier Update termine avec une observation non finie. Un second
cas, cible mobile finie proche du maximum float, produit également une observation
non finie ; il possède des bornes dérivées invalides et peut aussi déborder dans
le calcul de vitesse cinématique. Le garde des bornes suffit à refuser cette
proposition ; il ne prouve pas que les bornes sont sa seule cause numérique.
Le contrat permanent ajouté échoue contre le World antérieur dès l’admission.

Le même propriétaire pur privé vérifie maintenant les bornes locales, puis les
bornes à la pose proposée en utilisant `Shape::GetWorldSpaceBounds` de Jolt.
Il contrôle ordre, endpoints, centre et taille binary32 ; `IsValid()` seul ne
certifie pas leur représentation. `AABox::sBiggest` documente notamment la taille
finie nécessaire. Aucun seuil de taille/coordonnée arbitraire ni équation de
forme copiée. Le transform est celui des corps de ce World : rotation identité,
échelle unité et conversion navigation Y/Z existante.

Les formes et positions initiales sont préparées avant les ressources physiques.
Un échec conserve l’ancien monde. La cible d’obstacle est aussi vérifiée avant
MoveKinematic, force et Update via le même helper : refus typé existant
`unrepresentableObstacle`, temps zéro et observation conservée. L’ancienne
validation limitée à la position est remplacée, pas conservée en parallèle.

![Sorties natives avant et après](outcomes.png)

`1` signifie oui, `0` non ; `No update` indique un refus avant avance physique.
Les quatre autres cas extrêmes avaient une observation finie tout en publiant
des bornes dérivées invalides : le tableau conserve cette distinction.
Table générée à partir des sorties natives Windows et inspectée, sans gain CPU
ou qualification générale du solveur déduit.

| Catégorie permanente | Résultat par OS |
| --- | --- |
| Bornes initiales | 25 refus : somme de capsule, span de sphère/boîte, translations, trois axes et deux signes selon la géométrie |
| Remplacement | 150 refus ; six mondes sphère/capsule à trois échelles, puis 96 pas identiques au contrôle |
| Proposition d’obstacle | 4 cibles finies refusées sans avance sur deux axes/deux signes ; quatre reprises explicitement demandées à une phase représentable |

Les six seuls contrats directs passent sous Windows et Linux : agent-body,
update-observation, ground-physics, procedural-hills, physics-admission et
jolt-runtime. Les deux unités modifiées passent les revues stricte et cognitive
Linux, sans suppression ni seuil modifié. Les contrats existants de masse,
entrées possédées, servo et corps compacts restent inclus dans agent-body.
Aucune campagne Native, Java, Studio, CBS ou benchmark sans rapport.

Comparaison des captures réelles au parent : par OS,12 CSV Ground et quatre
fichiers procéduraux identiques ; résumé complet identique hors
`metrics.initial_query_milliseconds` et `metrics.wall_clock_milliseconds`.
Le vérificateur relit les archives des deux versions et refait ces comparaisons.

## Revue de composition et SOLID

Scenario est l’Intent ; Implementation prépare le Candidate ; le helper porte
un Certificate limité de représentation des bornes ; World publie par swap
(Admission) ; un seul World conserve ExecutionAuthority. Un refus de pas ne
réessaie rien et ne modifie pas l’horloge fournie par l’hôte. Les poses/corps
réels restent observés après chaque Update terminé, y compris en erreur.

SRP : adaptation numérique chez World, pas dans Scenario ni le solveur Native.
OCP : Jolt Shape fournit ses propres bornes derrière son interface existante,
aucune branche de consommateur par forme. LSP : garder le refus d’admission
backend et ses invariants de non-publication, sans modifier la validité des
réglages scalaires ou promettre un futur succès physique. ISP : aucune nouvelle
façade publique. DIP : aucun accès Jolt dans le noyau Native/bindings ; calcul
pur, préparation, publication et exécution gardent leurs propriétaires existants.
Pas de nouvelle hiérarchie ni fichier de production pour ces helpers cohésifs.

Limites ouvertes : contacts/support et coutures sous gravité réelle, autres
opérations numériques du solveur, construction mesh/BVH extrême, vitesse
cinématique dérivée, balayage temporel, panne d’allocation et défauts Lab manuels.
La finitude de ces bornes ne certifie ni absence de collision ni progression
universelle. Le prochain lot doit composer la réponse pure du servo et les
observations dans les contrats de modèle existants, pour revenir au parcours
Ground normal ; cet audit n’est pas une recherche exhaustive de tous les floats.
Aucune case globale close :128/222.

Même cache et outils conservés, aucune reconfiguration/copie SDK. Rapport Linux
sous `/tmp`, métadonnées CTest restaurées puis archive vérifiée/copiée et scratch
retiré. Sources, commandes, échec initial et sorties restent archivés ; les
binaires privés sont reconstructibles et identifiés par empreinte. `storage.json`
porte le retrait vérifié du propriétaire et des trois sorties Lab, sans toucher
aux builds configurés ni références, sans compaction VHD revendiquée.
Retrait vérifié :149 fichiers/23 213 455 octets logiques Windows ; archive
2 142 468 octets et PNG inspecté. Aucun scratch Linux du lot ne subsiste.

```powershell
python -B test/benchmarks/reports/lab-shape-admission-20261029/verify.py --check-source
```
