# Réconciliation du backlog V1 individuel

3novembre2026 — ARCH-001 / PLAN-001, à la demande explicite de l'utilisateur.
Contrôle documentaire uniquement : aucune suppression d'API ni qualification
d'un parcours natif n'est démontrée par ce rapport.

L'ancien `remaining.md` à `a29a45ca0` contient222 cases,128 cochées et94 ouvertes.
Les128 qualifications historiques ne sont pas réévaluées ou recomptées ici.
Chaque ancienne action ouverte a un sort explicite dans `mapping.json` :

- Six exigences purement collectives sont retirées par décision utilisateur,
  sans être déclarées corrigées : caches/bornes CBS spécifiques, progression
  des foules, réorganisation des formations, champs de foule, formations mixtes
  et grands groupes CBS.
- Les88 autres actions sont conservées ou recentrées sur leurs obligations
  individuelles. Les items mixtes gardent mémoire, physique, actions, graphes,
  budgets, plateformes et contrats individuels ; leurs volets collectifs sont retirés.
- Sept étapes de retrait sont ajoutées : admission, C++/C, Java, Studio,
  schémas/outillage, documentation/distribution et contrats réutilisables pour V2.

La nouvelle liste comprend donc **95 actions ouvertes**, identifiées et regroupées
par propriétaire. Ce n'est pas un pourcentage de livraison recalculé à partir
des anciens222 points. Les résultats datés restent dans leurs rapports et Git ;
les longues suites de checkpoints ne sont plus le corps du backlog courant.
Le retrait de code reste en cours et n'est pas prouvé par cette réécriture.

Le vérificateur lit le document original dans Git, vérifie son empreinte LF,
les94 identités de ligne, les six retraits, les88 correspondances individuelles,
les sept nouvelles étapes et l'absence de case cochée sans preuve. Les anciens
liens publics vers mémoire et planification gardent leurs ancres explicites.
Après intégration, il vérifie le snapshot d'introduction dans Git ; `--current`
vérifie le backlog de travail et ne s'applique qu'à cet état initial. Les futures
clôtures prouvées ne changent pas rétroactivement cette réconciliation.

```text
python -B -X utf8 test/benchmarks/reports/v1-remaining-reconciliation-20261103/verify.py
```

Ce contrôle n'a pas lancé de compilation, de campagne native/Java/Studio ou de
benchmark ; les tests d'admission en cours ont un périmètre et des preuves séparés.
