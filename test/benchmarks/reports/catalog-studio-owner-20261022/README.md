# Propriétaire privé de préparation du catalogue Studio

Qualification bornée du **22 octobre 2026**, ARCH-001/PLAN-001, depuis `ca39ebd3`.
**60 contrats Windows / 38 Linux**, FFM/publication par plateforme, revue Clang
appariée, ASan/UBSan ciblés et **50 rapports historiques concordants par OS**. ABI **1.138**,
schéma, choix utilisateur et stratégies CBS conservés. Aucun ticket clos.

`Runner::prepareReservationCatalog` regroupait collecte, quotas, ressources,
production des alternatives, publication et installation. Son contexte privé
`Runner::ReservationCatalogPreparation` possède désormais les candidats, prévisions,
vues et ressources pendant le même appel synchrone. Il est non copiable/non
déplaçable ; document, configuration, contrôles et indices sont empruntés à l'appel.
Une déclaration opaque privée est ajoutée à `runner.h`, aucun membre de données de
Runner ni nouveau fichier de production. L'ancien corps est remplacé.

| Rôle | Propriétaire et frontière conservés |
| --- | --- |
| Intent | Document, acteurs et contrôles capturés par l'entrée Runner ; mêmes validations, échéances et flags d'annulation. |
| Candidate | Contexte privé : occupants, plans physiques, prévisions et `MemberProducer` satisfaisant `CatalogRouteProducer`. Le noyau commun conserve l'ordre membre/alternative et les quotas logiques de points. |
| Certificate | Contraintes physiques, arrivées et prévisions existantes ; coordination sous les garanties natives du catalogue fourni. |
| Admission | `publishCbsCatalogChecked` puis table native collective. Les callbacks supplémentaires de revalidation restent vides comme auparavant : cette extraction n'ajoute pas de contrôle de source ou de garantie hôte. |
| ExecutionAuthority | Installation dans les acteurs seulement après publication réussie ; aucune proposition privée n'autorise le mouvement. |

Les propriétaires de payloads sont détruits avant leur lease, ressources et ledgers.
Capacités réservées, budget et exceptions gardent leurs frontières existantes.
Le traitement de `noPath` conserve le témoin pour l'alternative d'affectation de
formation déjà autorisée par son appelant ; les autres refus ne déclenchent pas
de retry. Les diagnostics et compteurs restent ceux du comportement antérieur.

## Cinq catégories validées

| Catégorie | Résultats et limites |
| --- | --- |
| Architecture et substitution | Douze étapes Clang22/clang-tidy appariées : compilation et revue avant/après production et tests. Entrée cognitive **98 → 12**, producteur24, unités de production extraites **≤24** ; nouveaux helpers de test4/11 et scénario existant23→24. Concept partagé contrôlé à la compilation ; ses deux producteurs de test natifs restent dans la campagne. |
| Refus et durée de vie | **32 refus mémoire par OS** : Ground/Volume, deux directions, quatre caps dérivés du pic, avec/sans ledger partagé. Aucune sélection/horaire partiel retourné, aucun succès d'admission ; attentes initiales à deux points et poses conservées, table échantillonnée au début/milieu/fin de chaque attente. Au moins un refus après préparation privée par configuration ; crédits partagés libérés avant retour. Même test enrichi passé sous Windows **avant l'extraction**. ASan/UBSan ciblés sur le propriétaire et le test enrichi : huit parcours/32 refus terminent sans diagnostic, avec détection de fuites activée et sorties identiques. Les autres bibliothèques courantes sont liées sans instrumentation supplémentaire ; aucune qualification sanitaire globale. |
| Parcours complets | Huit scénarios Studio : deux domaines × deux directions × réservations ordinaires/catalogue, jusqu'aux deux arrivées. Sorties des huit nombres de frames identiques à l'exécution pré-extraction Windows, sur les deux OS. Les32 refus supplémentaires s'exécutent dans la même suite. |
| Consommateurs historiques | **50 rapports complets par OS** : Ground/Volume, familles de routage existantes, murs, transformations/ordres, profils physiques variés et grands catalogues. Faits identiques au corpus retenu, hors neuf champs de télémétrie CPU. Grands refus conservés ; aucune nouvelle situation déclarée résolue. Windows ajoute les contrats de frontière, rendu, tâches, entrées et intentions du scope `editor-architecture`, avec compilation desktop. |
| Ports et compatibilité | Scopes `arrival-subregions`, `coordination-variants`, `cbs-bounds`, et `editor-architecture` sous Windows : **60/38 contrats**, Gradle check/nativeTest/build/verifyPublication par plateforme, C/Java/FFM/layout/style/documentation/publication locale. Contrats Engine, dix configurations Ground et exact/borné rejoués dans leurs périmètres ; pas de modification des transports. |

La première revue a signalé une conversion de helper et des includes directs
manquants, dont celui de l'identité de route déjà absent du test hérité. Ils sont
corrigés dans les sources qualifiées. Pour la revue appariée, la copie de référence
du test reçoit uniquement cet include propriétaire ; son original et son corps
inchangé sont conservés/vérifiés. Les premières compilations interrompues ou en
échec restent provisoires et ne comptent pas comme validations.

## Vérification

```text
python test/benchmarks/reports/catalog-studio-owner-20261022/verify.py --current
```

`qualification.json` inventorie et empreinte les artefacts de `evidence.zip` :
rapports officiels/logs/XML, revue, production pré-extraction, test de référence,
replays, sanitaires, essai Memcheck incomplet, scripts et trois sources maintenues. Les scripts supposent les
outils et builds locaux mentionnés dans leurs commandes.

Les rapports Studio complets sont conservés par overlays JSON sans perte sur
l'[archive du contrat partagé](../catalog-member-contract-20261022/README.md),
référencée par SHA-256. Le vérificateur reconstruit chaque objet JSON complet avec
sa télémétrie CPU actuelle, et contrôle ses empreintes canoniques. Les neuf noms
CPU exclus de la comparaison fonctionnelle sont explicités dans les comparaisons.
Le SHA du rapport brut est retenu pour provenance ; son formatage textuel n'est
pas reproductible depuis ces overlays.

## Limites et suite

Aucune optimisation algorithmique, amélioration CPU/RSS ou identité des traces
d'allocations globales annoncée. Pas de nouveau mode, API ou défaut. La mémoire
retournée et les capacités budgétées gardent leurs contrats ; les essais finis ne
prouvent pas tous les cas d'allocation hôte ni toutes les compositions.
Memcheck s'arrête avant le premier parcours sur une instruction Jolt non reconnue
par LibVEX ; le journal négatif est retenu. Son résumé sans erreur ne constitue
pas un passage. Les sanitaires ciblés utilisent le CPU et les bibliothèques
courantes, sans changer les sources, les réglages physiques ou les assertions.

Le découpage des propriétaires des catalogues Engine/Studio est qualifié dans ce
périmètre. Poursuivre la revue du contexte de tentative entre opérations, des
provenances, portées de quotas et transitions d'autorité, puis les parcours
individuel/dense/perturbé avant généralisation. Aucun grant global de travail,
nouvelle validation de source Studio après callback ou atomicité physique externe
démontré. Les neuf grands refus Ground et ARCH-001/PLAN-001 restent ouverts ;
le lot fonctionnel ABI1.139 reste séparé.
