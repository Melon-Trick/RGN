# Réception Ground et fraîcheur de publication

KIN-001 / ARCH-001 / REG-002, à partir de `2f571cba`, 28 octobre 2026.
Le contrat natif existant passe **144 situations dans cinq catégories par OS**,
sans changement du SDK, de l'ABI, des réglages ou des plafonds. Les 120 situations
de la chaîne de saut historique restent passantes après extraction de leur
fixture commune.

| Catégorie | Variantes par OS | Résultat vérifié |
| --- | ---: | --- |
| Reconstruction refusée en vol | 24 | Publication inchangée, réception admise, arrivée finale au repos ; commandes identiques au contrôleur de réception isolé. |
| Publication remplacée en vol | 24 | Vol possédé par l'hôte conservé ; réception puis `staleVolume`, aucune commande ordinaire ni nouvelle requête dans ce tick. |
| Publication remplacée après acquittement | 24 | L'acquittement déjà en attente n'autorise pas la reprise sur une nouvelle source. |
| Mauvais plancher et publication remplacée | 24 | Refus physique `noPath` avant la récupération pour source périmée. |
| Support perdu après acquittement | 48 | Support courant inconnu ou non supporté : `noPath`, même après une observation locale supportée et une publication remplacée. |

Trois échelles, deux translations, deux orientations et deux sens de parcours.
Les changements arrivent avant la proposition de vol 16/32, ou entre la mise
en attente de l'acquittement et sa consommation. Une reconstruction complète
réussie des mêmes triangles publie une nouvelle identité ; la reconstruction
refusée utilise une configuration invalide et doit laisser l'ancienne identité
intacte. Les clocks, identités d'action/requête et extrémités capturées ne
changent pas pendant la publication. Les doubles acquittements sont refusés.

![Résultats natifs des cinq catégories](metrics.png)

L'ancien support reste cohérent et contient toujours le point de réception après
la reconstruction. Cela **ne le rend pas courant**. Le contact reçu dans le tick
d'acquittement et le certificat du plancher d'origine sont vérifiés avant la
fraîcheur de la route. Un nouveau maillage ne transforme donc pas un échec
physique en récupération automatique.

Pour une réception physiquement valide sur une source remplacée, la façade
Engine expose son état existant `awaitingPath` avec `staleVolume` sous l'intention
de destination conservée. Une observation ultérieure peut déclencher la
replanification prévue par son contrat. Ce lot vérifie le tick de transfert ;
il ne prétend pas interdire cette politique ni qualifier ses crédits cumulatifs.

## Propriétaires conservés

`NavigationRequestSettings` et le profil portent l'intention ; Ground prépare
la route et `MotionPlan` ses candidats. La contrainte retenue et les révisions
portent le certificat. `ActionStep::validateLanding` reste le propriétaire de
l'admission de réception ; `NavigationActionSystem` consomme le résultat avec
le support observé. L'hôte garde l'autorité du vol jusqu'à l'acquittement,
puis la session peut reprendre le mouvement ordinaire après validation.
Aucune seconde autorité, aucun nouvel algorithme ou événement global ajouté.

La fixture C++ partagée vit dans
[`rgn_test/ground_jump/fixture.h`](../../../../native/tests/include/rgn_test/ground_jump/fixture.h).
Approche, vol proposé, observation du contact, acquittement et suite de route
sont séparés. L'observateur synchrone du test publie avant l'appel Engine,
sans réentrer dans sa mise à jour. La matrice historique réutilise les mêmes
opérations dans le même ordre, avec observateur vide. Son ancienne copie locale
est supprimée ; géométrie, réglages, limites et contrôleur témoin restent partagés.

## Validation ciblée et preuves

Windows : un contrôle initial de la seule chaîne historique, puis les deux
tests du lot. Linux : ces deux seuls tests. Format, revue stricte et cognitive
des trois fichiers C++ passent. Les sorties de la chaîne historique concordent
avant/après ; les archives SDK entières restent identiques sur chaque OS.
Aucun benchmark, profil de performance, campagne Java ou Studio ajouté pour
ce lot de tests. Aucun gain CPU ou mémoire de production revendiqué.

```sh
python tools/test/development.py --scope ground-landing-publication --jobs 1 --build build/Windows/editor --path native/tests/include/rgn_test/ground_jump/fixture.h --path native/tests/ground_jump_journey_tests.cpp --path native/tests/ground_jump_publication_tests.cpp --path native/tests/CMakeLists.txt --path tools/test/development.json
python test/benchmarks/reports/ground-landing-publication-20261028/verify.py --check-source
```

L'archive conserve le refus du premier fichier de politique incomplet, avant
tout build, puis l'erreur de typage `MotionPlan::segment` (option de plan,
pas pointeur). Le typage est corrigé sans toucher aux contrôles. Rapports WSL
écrits dans `/tmp`, copiés après terminaison puis retirés ; mêmes arbres de
build configurés, aucune copie SDK/source de comparaison.

Ce périmètre couvre une empreinte radiale positive/hauteur sur deux plateformes
horizontales, vol hôte analytique sans plafond ni mur, publication monolithique
de même géométrie et support déclaré par l'hôte. Il ne certifie ni capteur de
contact réel, ni corps non sphérique, ni collisions arbitraires pendant le vol,
ni mutation physique ajoutant un obstacle/plancher mobile, ni chaîne modèle
piloté, ni cette nouvelle matrice via C/Java/Studio. Ces portées restent dans
KIN-001/ARCH-001. La case composite de `remaining` reste ouverte : 127/222
cochées, 95 ouvertes, 11 tickets actifs.
