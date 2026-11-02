# Portes natives de composition Service

Lot engagé le 2 novembre, terminé le 3 novembre 2026 ; parent `b36ef2f0a`.
ARCH-001/KIN-001 restent ouverts. Qualification de contrats existants, sans
changement de production, nouveau mode public ou hausse de défaut/budget.

## Question et résultat

Le nouvel adaptateur physique Lab atteint-il les mêmes portes que les autres
producteurs du Service, avant toute capture/publication/application ? Les essais
appellent réellement `ServiceUpdate::updateAll` avec
`JoltServiceCohortAttempt<1,1>`, un vrai provider Volume, une route complète,
un agent enregistré et un contexte physique indépendant. Aucun faux statut de
capacité ni allowlist de production n'est ajouté.

Le garde est déjà unique dans `ServiceUpdate::MovementBatch::bind/prepareIntent`.
Il n'y a donc pas de second prédicat à extraire ou à recopier dans les bindings.
Trente essais par OS, cinq catégories et six variantes 0/4/8/12/16/20 :

| Catégorie | Résultat natif | Préparations / publications / Updates | Crédits physiques |
| --- | --- | --- | --- |
| Continu | published | 1 / 1 / 1 | 7 |
| Observation seule | memberRefused / unsupportedContext | 0 / 0 / 0 | 0 |
| Replanification sur déviation | memberRefused / unsupportedContext | 0 / 0 / 0 | 0 |
| Requête annulée avant tentative | memberRefused / unsupportedContext | 0 / 0 / 0 | 0 |
| Configuration driver invalide | memberRefused / invalidInput, driven=invalidRequest | 0 / 0 / 0 | 0 |

Les variantes couvrent trois échelles, deux sens de route et les corps des
fixtures. Chaque refus conserve statut/requête, sortie sentinelle, absence de
reçu, frame et stamp physiques. Le producteur n'est pas appelé : aucune branche
physique créée, aucun crédit physique consommé. Cela ne signifie pas que le
Service n'alloue pas ses propres métadonnées de batch. Les six cas acceptés
publient puis appliquent exactement leur prédiction ; aucun acquittement d'arrivée
ou maintien physique futur n'est déduit d'un seul pas.

## Frontières et limites

Les nouveaux cas utilisent une cohorte à un membre. Les parcours historiques à
un/deux/trois agents actifs et contacts entre trois corps restent identiques,
mais ce lot ne qualifie pas les mélanges observation/action/formation dans un
groupe. Ces mélanges, la saturation de génération et les autres conditions du
garde gardent leurs obligations de validation distinctes.

Les ports `IServiceCohortPreparation`/`IServiceCohortAdmission` sont internes.
L'audit ciblé ne trouve pas leurs identités directement dans les headers publics,
le transport C ou les consommateurs Java/Studio inspectés. Il ne prouve pas
l'impossibilité de toute orchestration équivalente sous d'autres noms. La parité
publique de ce raccord reste **non qualifiée** ; aucun port/enum/capability public
n'est inventé pour la déclarer verte. `composition-capabilities.csv` conserve son
périmètre de préparation stationnaire et n'est pas modifié par ces essais.

Le guide SDK est réconcilié avec les propriétaires réels : admission Service et
tentative Lab natives existent maintenant ; la branche individuelle conserve
son refus des scènes multiples, sans fallback vers la branche collective. Les
contacts Studio et les nouveaux ports publics ne sont pas qualifiés par ce fait.

## Validation et provenance

Référence réutilisée du [lot précédent](../jolt-service-cohort-owner-20261102/README.md),
phases `focused-windows`/`focused-linux` : leurs cinq inputs compilés correspondent
aux blobs du parent. Commandes, sources, rapport et logs importés sont conservés
octet pour octet et reliés à l'archive d'origine authentifiée. Aucun rebuild de
référence ou copie de SDK ajouté.

Cinq seuls CTests `rgn.lab-shared-scene-{0..4}` par OS, via
`tools/test/development.py --scope lab-shared-scene` avec les deux chemins
explicites. Candidat puis seul rejeu final après nettoyage ; arbres, outils
configurés et racine de sorties Linux conservés. Chaque build recompile vraiment
`shared_scene_tests.cpp`. Aucun Java/Studio, benchmark ou autre contrat natif lancé.

Les **10 950 anciennes lignes par OS sont exactement conservées**, sans
normalisation ou exclusion, après retrait des trente lignes nouvelles.
Les stdout du candidat et du final sont identiques. Source/format/revues finaux
concordent avec les deux inputs compilés sous Windows et Linux.

La première revue stricte demandait l'import direct du contrat de completion ;
diagnostic conservé puis corrigé. Quatre revues strictes/cognitives finales
passent, sans suppression. La fixture `ObservedCohortSource` possède désormais
initialisation et registration communes à quatre consommateurs. Compteur déclaré
avant backend, retrait du listener avant destruction ; default constructor,
quatre blocs de setup répétés et flag de listener devenu inutile retirés. Aucun
gain mémoire/CPU global annoncé par ce nettoyage. Le candidat et le final gardent
les mêmes observations, statuts et crédits.

![Portes observées](capture.png)

Valeur identique sur les six variantes de chaque catégorie et les deux OS.
« Travail » compte les crédits physiques, pas le coût ou les allocations du
Service. Les 24 refus ne créent aucune nouvelle permission ni retry.

## Preuves et rétention

`evidence.tar.xz` conserve référence importée, commandes/logs compactés,
sources, diagnostics, audit des frontières, métriques et scripts. `archive.json`
authentifie chaque fichier logique et déduplique les octets identiques.
`storage.json` décrit le retrait vérifié du seul scratch possédé, budget16 MiB ;
builds, références et familles communes conservés. Le vérificateur relit aussi
l'archive de référence précédente, déjà versionnée.

```powershell
python -X utf8 test/benchmarks/reports/service-cohort-capabilities-20261102/verify.py
```

Suite : qualifier les cohortes mixtes et leurs refus, puis les frontières
C++/C/Java/Studio avant exposition. Aucun constat global n'est clos ici.
