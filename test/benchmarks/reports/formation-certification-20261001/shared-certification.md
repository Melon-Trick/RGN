# ARCH-001 — certificat commun aux pas et aux déformations

Le contrat privé `FormationSweepInput` emprunte les positions initiales/finales et
les décalages des réservations. Le même certificat spatial sert aux pas physiques
et aux propositions de déformation ; aucune seconde implémentation de balayage.
Les pas réutilisent leur scratch, les propositions le libèrent à leur retour.
Les quotas, l'annulation, la mémoire et le prédicat continu restent partagés.
C++ public, C ABI et Java sont inchangés.

Les 630 dispositions sont vérifiées contre l'oracle exhaustif indépendant, avec
les décalages du monde puis avec des décalages explicites dans le repère local.
Les anciens contrats de déformation contrôlent toujours les paires et les
allocations imbriquées. **33 tests natifs + Java passent**, quatre unités
clang-tidy passent, aucun nouveau doublon substantiel détecté dans le périmètre.
Les 213 erreurs de parsing globales restent une limitation de l'audit.

Le comparatif final conserve huit alternances et les contrôles de stabilité,
sans modifier les seuils. À 128 agents, 2 000 certifications passent de
**775,65 à 64,28 ms** ; les six tailles passent. Ce microbenchmark ne mesure
pas la navigation complète. Les limites de réorganisation restent ouvertes.

[Contrats](shared-contracts.json), [mesures](shared-timing.json),
[audit et empreintes](shared-summary.json), [logs et sonde](shared-validation.zip).
