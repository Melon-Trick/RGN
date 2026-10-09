# Ablation de la composition relative sur les grands catalogues

Diagnostic du 9 octobre 2026, PLAN-001 / ARCH-001, référence principale
`af40668f661281e3fba7328462bb1b83e30e99ba`, GCC13 Windows x86_64 Release strict.
**Candidat rejeté, aucun changement de production intégré.** Le guidage EES,
le moteur, la physique, les admissions et les plafonds sont identiques ; seule
la composition des domaines est substituée par le domaine minimal d'options.

## Résultats et décision

Dix captures historiques, EES1,25, plafonds4096 nœuds / 1000000 contrôles /
64Mio : **1/10 arrivée**, neuf refus `budgetExceeded` à un million. Les dix
contrôles de sécurité passent, les refus n'exposent aucune route partielle.
Le retour12 et les huit catalogues24 refusent. La seule arrivée est l'aller12 :
219288 contrôles, contre118593 avec les domaines relatifs.

Trois références sont rejouées sur le binaire final exact `af40668f` :

| Scène | Relatif final : arrivée / contrôles | Minimal : arrivée / contrôles |
| --- | --- | --- |
| 12 aller | 12 /118593 | 12 /219288 |
| 12 retour | 12 /163301 | 0 /1000000 |
| 24 aller | 24 /875809 | 0 /1000000 |

Leurs métriques catalogue sont exactement identiques à celles du lot EES
précédent. La référence complète **7/10** est celle de la phase publique
précédente, explicitement identifiée dans son rapport ; **seules ces trois
références sont de nouveaux replays sur le binaire final**. Pas de nouvelle
qualification globale ni de timing comparatif.

[Comparaison](comparison.csv), [verdict](diagnostic.json),
[référence finale ciblée](current-reference-summary.json),
[candidat complet](candidate-summary.json),
[lot EES et limites de sa référence](../cbs-ees-20261009/README.md).

Les domaines relatifs paient davantage dans les petits catalogues3456, mais
leur retrait complet perd des arrivées sur les grands. Ils ne sont donc pas
du code mort. Ce résultat démontre l'utilité de **la composition**, pas celle
de chaque cache, borne ou helper individuel. La suite doit les isoler bloc
par bloc sous leurs contrats, puis regrouper les helpers cohérents ; aucune
suppression globale, exception de scène ou hausse de plafond n'est justifiée.
Les gains CPU, mémoire totale et grands exacts restent ouverts.

## Trois catégories de preuve et isolation

1. Build strict de l'adaptateur minimal sous `CbsDomainComposition`, par le
   même contrat déjà confronté à l'oracle physique3456 dans le lot précédent.
   Même moteur et services d'occupation/départ ; pas d'algorithme recopié.
2. Dix replays / ordre / profils mixtes / rotation-translation / aller-retour,
   avec l'oracle indépendant de corps balayés et de places finales existant.
   Neuf refus sont conservés comme refus, pas comme arrivées.
3. Trois contrôles sur le binaire final, caps/configuration/source identiques,
   source/archive/runner principal inchangés avant/après. Vérification des
   archives : **un seul objet différent sur384**, tous les autres membres
   byte-identiques : [isolation](archive-isolation.json).

L'adaptateur est un header d'override privé, dans le build d'expérience. Il
implémente le même port de composition et choisit uniquement
`ReservationCbsOptionDomain`. Les symboles du scheduler gardent leurs signatures.
La discovery native n'inclut cette composition que dans
`navigation_cbs_reservations.cpp` ; la publication inclut sa déclaration
`cbs/scheduler.h`, pas l'implémentation. Pas de mélange d'autres implémentations
inline par substitution de plusieurs unités.

[Flags, commandes et hashes](inputs.json), [build](compile.log), [link](link.log),
[adaptateur évalué](minimal-composition.h). L'archive et le runner candidats
restent des entrées locales de validation ; ni leur objet ni leur bibliothèque
ne sont intégrés. Les copies d'objets utilisées pour comparer les archives sont
retirées après leur vérification. La source et les binaires principaux sont
restés byte-identiques ; ils restent ceux du lot EES validé.

## Reproduction et portée

Les producteurs exacts du diagnostic sont conservés :
[construction isolée](build_minimal_probe.py), [dix candidats](replay_ees.py),
[trois contrôles finaux](replay_current_reference.py). Ils utilisent les arbres
locaux sous build, l'archive existante et les captures dont les originaux sont
retenus dans le rapport EES. Les commandes sont des arguments structurés,
sans shell pour compiler, archiver et lier. Mettre le runtime MinGW dans PATH,
TEMP/TMP dans un répertoire writable, puis lancer les producteurs depuis la
racine. Un diagnostic rouge doit conserver son exit1 et ses rapports.

Pas de comparaison de durées, ni de modification de CMake/ABI/C/Java/Studio en
production pour ce lot. Les contrats CBS25, consommateurs41/Java et cartes
Studio12/36 du commit `af40668f` restent leurs qualifications datées ; ils ne
sont pas réannoncés comme de nouveaux tests du candidat rejeté. Aucun ticket
clos. Prochaine ablation : coût des minima/caches de paires et du raffinement
matching au sein du domaine relatif, avec oracles, grands cas et caps inchangés.
