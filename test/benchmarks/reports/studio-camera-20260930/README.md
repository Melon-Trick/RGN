# ARCH-001 — caméra Studio indépendante

Base `1666220e`, Windows ARM64 Release. Les valeurs et calculs Camera quittent
Application/viewport pour `presentation/camera`, cible sans GUI ni backend.
Formules, ordre des calculs, champ de vue et plans near/far conservés.

- 144 combinaisons : échelles 0,001 à 100 000, aspects 0,25 à 4,
  trois yaw et quatre pitch ; matrices finies, œil à l’origine, cible sur l’axe,
  aspect correct. Il s’agit du contrat du calcul, pas d’un nouveau mode caméra.
- `editor-camera` : 4/4, interactions et gardes compris, GUI compilé ; 24,55 s
  initial puis 14,77 s final. Quatre unités clang-tidy passent.
- Capture réelle du slalom identique pixel par pixel à la référence du lot
  précédent (empreinte et PPM conservés).

Préconditions du calcul documentées : distance/aspect positifs, pitch hors pôles.
Admission des gestes et lifecycle graphique restent hors de ce module.
