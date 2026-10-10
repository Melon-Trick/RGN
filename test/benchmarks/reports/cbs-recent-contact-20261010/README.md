# CBS : suivi du dernier contact, essai refusé

PLAN-001 / ARCH-001, **10 octobre 2026**, code livré `fbf12659`.
Le suivi du dernier contact passe ses contrôles géométriques, mais ne résout
pas le grand aller exact : million de contrôles,579 états contre603 pour la
référence, zéro arrivée. **Aucun changement de production intégré.**

## Cinq catégories

1. **Contrats et composition.** Rétention initiale/récente sous port statique ;
   kernel following, curseurs, scan positif et collision continue partagés.
   Composition privée centrale. Après chaque contact réel, seuls les curseurs
   locaux et le segment préféré changent ; indices immuables, aucun nouveau
   certificat sans `firstConflict`, aucun callback/host/allocation conservé.
   Traversées et annulation restent chargées. Pas de changement CBS, ABI,
   identité publique ou Java. Sonde280 octets, comme la référence.
2. **Géométrie et garde historique.** 36 croisements denses, trois échelles,
   deux repères, deux ordres, trois densités ;2268 bits vérifiés par
   énumération indépendante des segments. Variantes et cache historique
   de `cbs_contact_band_tests.cpp` rejoués. Le premier prototype conservait
   l'admission locale initiale après renouvellement : garde de franchissement
   du segment rouge, source/log retenus. Sa correction permet les vérifications
   voisines après un primaire renouvelé manqué ; garde verte, aucun seuil
   relâché. Cette réussite locale ne constitue pas un progrès de recherche.
3. **Contrôle et mémoire.** Sept préfixes interrompus sur la nouvelle sonde,
   reprise déterministe, aucune allocation de requête, scratch des indices
   libéré. Contrôles historiques fixe/suivi initial conservés. GCC13 strict
   de fixture et Clang22 ASan/UBSan,NDEBUG,leak detection passent. L'unité
   native Clang et sa revue cognitive/stricte ne sont pas qualifiées ici.
4. **Consommateurs et physique.** Trois anciens consommateurs reliés à l'archive
   privée passent :catalog,reservations,domain-composition. Quatre replays
   Windows CPU, caps originaux1M/4096/64MiB,1800 pas/120 s. Borné24 et deux12
   arrivent et passent l'audit physique ;exact24 refuse au budget. Les réussites
   bornées ne clôturent pas l'exact ni l'optimum global. Le tableau conserve
   aussi les hausses de travail et les états explorés avant refus.
5. **Isolation et preuves.** Archive384 membres,383 identiques à la référence ;
   seul l'objet CBS change. Archive principale inchangée. Commandes, sources,
   refus et rapports dans les ZIP ;CRC et SHA de chaque entrée contrôlés.
   Figure issue des sorties natives via `tools/visualization` et inspectée.

| Catalogue | Travail référence | Travail essai | États référence / essai | Arrivées essai |
| --- | ---: | ---: | ---: | ---: |
| catalog-24-volume-False-exact | 1000000 | 1000000 | 603 / 579 | 0 |
| catalog-24-volume-False-bounded_arrival | 674233 | 675433 | 226 / 226 | 24 |
| catalog-12-volume-False-bounded_arrival | 210116 | 211233 | 67 / 67 | 12 |
| catalog-12-volume-True-bounded_arrival | 183449 | 184350 | 69 / 69 | 12 |

![Travail et arrivées](work.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Échelle commune, pas de
verdict temporel. Sept autres grands exacts,Java/Recast/GUI,timings contrôlés,
RSS et conformité globale non requalifiés. PLAN-001/ARCH-001 restent ouverts.

Le classement par dépendances payées a déjà été refusé dans
[l'ancien lot](../cbs-paid-dependency-selection-20261008/README.md) ; il n'est
pas répété. Prochaine action : mesurer des propositions de contact locales
aux routes courbes sous le contrat de témoin, avec certification des vrais
segments et repli complet. La distinction entre géométrie et annotations
temporelles de [PSIPP-CTC](https://github.com/omron-sinicx/PSIPP-CTC) reste une
référence de conception ; son code et ses gains ne sont pas intégrés/transférés.

[Mesures](measurements.json), [isolation](archive-isolation.json),
[reçu](receipt.json), [preuves/refus](evidence.zip),
[producteurs](producers.zip), [SHA](manifest.json).
Les scripts privés nécessitent les arbres/binaries Windows et références
datées ;ils complètent les scopes de `tools/test/development.py` sans les
remplacer. Aucun ticket clos ni progrès universel.
