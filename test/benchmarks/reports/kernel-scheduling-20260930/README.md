# Kernel : identités et ordonnancement — 30 septembre 2026

Base `c2850ded`, Windows ARM64 LLVM-MinGW Release. ARCH-001 reste ouvert.

Les identifiants typés et la file prioritaire stable sont désormais possédés par
`framework/identity` et `framework/scheduling`. Engine conserve admission,
annulation et cycle de vie des requêtes. Les types C++ et le header public
historique restent compatibles ; aucun changement ABI ni stratégie Java ajouté.

- Équivalence normalisée : deux implémentations et sept consommateurs inchangés,
  hors includes et format. Ancien header compilé dans une unité distincte.
- Tests isolés du kernel : ordre prioritaire/FIFO, retrait sans capacité refusé
  sans mutation, vidage complet, identifiants et contrats techniques précédents.
- Scope `framework` : 28/28 tests natifs et Java/publication passent en complet
  (138,03 s) et minimal (120,16 s), avec réentrance des deux schedulers,
  destruction/copies, admission, refus d'allocation et contrats C/Java.
- Clang-tidy : deux unités, headers `framework` inclus, avertissements en erreurs.
- `git diff --check` et garde des racines VCS passent.

[Rapports, commandes et équivalences](validation.zip), archive vérifiée par SHA256.
Ces durées sont celles du feedback de développement, pas un benchmark de gain.
Le contrôle d'exécution métier, Studio et la revue globale restent ouverts.
