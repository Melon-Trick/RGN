# Composition des domaines CBS — 9 octobre 2026

PLAN-001 / ARCH-001, extraction depuis `bf4a358f`. Le scheduler mélangeait
l'orchestration physique et cinq choix de représentations imbriqués. Il fournit
désormais géométrie, services, recherche configurée et comptabilité à
`CbsPhysicalDomainComposition`, sous le contrat statique `CbsDomainComposition`.
Le module compose uniquement l'admission relative, ses ressources et le
fallback général. Il n'inclut aucun moteur ou stratégie de recherche.

Les domaines, certificats, factories, ordre des allocations et charges restent
ceux de la référence. Le témoin et l'enrichisseur sont liés plus tôt : leurs
constructeurs ne font qu'emprunter les services, sans travail ni allocation.
Seul `restartGeneral` autorise la reprise ; les propriétaires relatifs meurent
avant le domaine général. Résultats possédés, quotas, compteurs communs,
géométrie, diagnostics et publication restent dans leurs propriétaires.
API/ABI/Java inchangés ; aucune accélération nouvelle ou économie annoncée.

Quatre catégories de validation :

1. **Contrat et ressources** : 141 substitutions de recherche, succès,
   exhaustion, reprise, annulation, quota, exception hôte et allocation refusée.
   Deux horloges, cinq capacités aux frontières int8/int16/int64, deux largeurs
   de routes ; fallback sans certificat. Le scratch relatif appartient au PMR
   fourni et disparaît avant reprise ; options rendues possédées, compteur
   d'admissions conservé. Garde sur207 headers, six fautes de dépendances/cycles
   injectées, dont composition dépendant d'une stratégie. Revue Clang22 stricte
   du runtime et de la fixture, complexité cognitive au seuil17, aucune nouvelle
   suppression. Les avertissements des dépendances hors périmètre sont explicitement
   exclus de ce verdict local.
2. **CBS fini exact/borné** : `cbs-bounds` **18/18**, oracles exhaustifs,
   contraintes, budgets, caches et anciens consommateurs Studio.
3. **Corpus extérieur/historique** : `cbs-scale` **21/21**, Recast Dungeon et
   Undulating, mondes édités et deux directions.
4. **Consommateurs** : `coordination --publication` **38/38** natifs, C/Java FFM,
   Javadoc et vérification Maven locale. Aucun double runner Java.

[Manifestes, commandes et verdicts](validation.json), rapports complets sous
`development/`, revues [runtime](runtime-review.log) et [tests](test-review.log).
Le premier build refusé (span readonly traité à tort comme propriétaire dans
la nouvelle fixture) et la [revue négative des imports](test-review-before.log)
sont conservés ; propriétaires de catalogues et imports directs corrigés.
Windows GCC13 Release strict, Ground/Avoidance activés, Vulkan désactivé, JDK25.
TEMP/TMP du runner utilisent le workspace ; aucune règle de production n'est
adaptée au sandbox. Aucun seuil de test ou avertissement n'est relâché.

Cette extraction caractérise l'ownership et les reprises, sans prétendre être
une preuve indépendante du moteur CBS. Prochaine action : comparer une
composition minimale du domaine fini d'options à la composition optimisée, avec
un oracle exhaustif indépendant et les métriques ressources/travail. Les huit
grands catalogues exacts refusés restent ouverts ; temps, mémoire transversale,
GUI desktop, autres plateformes et architecture globale non qualifiés.
