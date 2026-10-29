# Observation d’actuation et frontière du modèle physique

29 octobre 2026 — ARCH-001 / KIN-001. Extraction à comportement conservé dans
l’hôte Lab et qualification des hypothèses du modèle, avec les mêmes budgets.

`PhysicsWorld::actuationObservation()` fournit une valeur copiée des entrées
réelles du servo : vitesse, damping, gravité du monde/facteur du corps, inverse
de masse, plafond de vitesse backend, masse utilisateur et accélération
d’actuation choisie. `stepWithReceipt` compose désormais cette même observation
avec la préparation pure existante. L’ancien bloc de lecture dans le pas est
retiré. Un seul lock de corps, O(1) champs/stockage, aucune allocation explicite,
callback de prédiction ou référence retenue vers un corps ; aucun gain CPU revendiqué.

L’observation est absente sans agent initialisé. Les appels sont sérialisés entre
pas ; une copie demeure utilisable après destruction/transfert de World mais
ne devient ni source fraîche pour un autre pas, ni certificat de contact ou
permission de publication. Une vitesse non finie réellement observée n’est pas
remplacée par zéro. L’inverse backend reste distinct de la masse utilisateur :
aucun aller-retour par son réciproque arrondi pour modifier le servo.

## Mesures et limites

![Métriques issues des contrats natifs](outcomes.png)

Les colonnes indiquent les comptes et l’erreur maximale mesurés sur chaque OS.
Le modèle libre existe uniquement dans les tests de ce lot. Il prépare la même
force pure, puis applique l’ordre d’intégration libre Jolt avec les paramètres
réellement observés ; il ne capture ni n’avance World et reste sous le plafond
de vitesse backend.

| Catégorie | Qualification par OS |
| --- | --- |
| Valeurs et ownership | 3 échelles, absence avant initialisation, source mutée, diagnostic/refus conservés, trois transferts et valeurs après destruction |
| Réponse libre | 108 configurations/432 pas, trois échelles/cadences/axes, deux sens, gravité nulle ou active ; erreur maximale de vitesse0 dans cette campagne |
| Contacts | 18 corps sphère/capsule à trois échelles/cadences,72 updates réels ; les18 configurations invalident l’usage du modèle libre comme prédiction de contact |

Les54 premiers pas à demande de vitesse nulle sous gravité ont une vitesse
réelle non nulle en espace libre. Appliquer exactement `desiredVelocity` ne
représente donc pas cet hôte. La tolérance du nouveau test est liée au format
float (`64*epsilon*max(1,|v|)`) et demeure une tolérance de fixture ; aucune
tolérance d’exécution ni ancien seuil n’est modifié. L’erreur mesurée nulle ne
constitue pas une preuve pour tous les floats, clamps, contacts ou toolchains.

Le parcours Ground linéaire avec barrière est rejoué sous Windows avant/après
l’extraction : **7 refus du contrôleur,5 plafonds de pas,0/12 allers-retours**.
Les12 traces originales sont identiques octet par octet et restent des échecs.
Pour le premier cas (échelle0,5, gravité0,5, pas1/64), les maxima indépendants
d’écart de vitesse réelle à la commande précédente sont environ
0,002521217 / 0,001091540 / 0,077333659 sur X/Y/Z. Les résidus sont recalculés
depuis les CSV en reconstruisant d’abord leurs valeurs binary32 ; ils ne
déterminent pas à eux seuls la causalité de chaque refus ou la validité du support.

Les six seuls contrats directs passent sur Windows/Linux : agent-body,
update-observation, ground-physics, procedural-hills, physics-admission et
jolt-runtime. Après correction d’un usage de l’objet source après move dans la
fixture et clarification de son libellé de contact, seul agent-body est rejoué
par OS. World passe strict/cognitive au premier lot ; le test final passe ces
deux revues. Diagnostic initial conservé, sans suppression ni hausse de seuil.

Par OS,12 CSV plats et quatre fichiers procéduraux sont identiques au parent ;
le résumé complet ne diffère que par `metrics.initial_query_milliseconds` et
`metrics.wall_clock_milliseconds`. Le vérificateur relit les archives des deux
versions, les12 traces échouées Windows et les résidus, puis refait les comparaisons.

## Contrats à composer

Le forecast ordinaire applique la vitesse commandée exactement et ses politiques
déclarent exclure contacts/physique hôte. Le contrat existant
`INavigationMotionModel` traite des actuateurs normalisés et d’un état complet ;
sa réutilisation pour ce servo exige une adaptation explicite. Ce lot ne prouve
pas qu’un nouveau port Native soit nécessaire. `NavigationSupportState::unknown`
reste distinct d’un support observé ; le compteur cumulatif de manifolds ajoutés
de World ne doit pas devenir un grounded artificiel.

Les références externes confirment que ces responsabilités sont distinctes :
Jolt5.5 fournit `Character` et `CharacterVirtual` pour la locomotion, avec des
mécanismes de suivi du sol propres à ces contrôleurs. La version vendue est
également5.5.0. [Documentation Jolt](https://jrouwe.github.io/JoltPhysicsDocs/5.5.0/index.html).
Recast ajuste localement la position de corridor à partir du mouvement reçu ;
cette position contrainte est une localisation de navigation, à distinguer de
la pose brute d’un corps physique. [Contrat dtPathCorridor](https://github.com/recastnavigation/recastnavigation/blob/main/DetourCrowd/Source/DetourPathCorridor.cpp).
Ces références guident la composition ; aucun backend de personnage, projection
de pose ou nouvel algorithme n’est introduit ici.

Intent reste Scenario ; Candidate et Certificate restent les préparations natives
et physiques limitées ; Admission reste le swap/les reçus existants ; World seul
garde ExecutionAuthority. L’observation copiée n’accorde aucune de ces autorités.
SRP : lecture physique chez World et calcul pur séparé ; OCP : aucune branche de
consommateur par modèle ; LSP : mêmes refus/exécution et traces historiques ;
ISP : une valeur pour les faits nécessaires au modèle ; DIP : le calcul isolé
dépend de valeurs, sans capture d’un World mutable ou dépendance Jolt dans Native.
Types et layouts antérieurs conservés ; l’API ajoutée appartient à l’outil Lab,
aucun mode/ABI/configuration du SDK C++/C/Java n’est ajouté.

Prochaine action : qualifier la fraîcheur/provenance du contact physique et le
contrat de réponse compatible avec l’hôte, puis corriger la locomotion Ground
avec les propriétaires existants. Préserver les observations réelles et les
refus, sans calibrage par scène, faux support ou modèle libre déclaré sûr aux
contacts. Remaining demeure128/222 ; la progression Ground générale reste ouverte.

Mêmes arbres/outils de build ; rapports Linux sous `/tmp`, restaurations des
métadonnées et archives vérifiées avant retrait des scratchs. `storage.json`
décrit le retrait du propriétaire et des trois sorties Lab, avec conservation
des preuves, des builds configurés et des références actives. Aucun gain de
performance global ou contraction du VHD n’est déduit.
Retrait vérifié :168 fichiers/24 346 149 octets logiques Windows ; archive
2 825 496 octets et table PNG inspectée. Aucun scratch Linux du lot ne subsiste.

```powershell
python -B test/benchmarks/reports/ground-response-composition-20261029/verify.py --check-source
```
