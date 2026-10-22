# Contexte de tentative de cohorte — 22 octobre 2026

Extraction ARCH-001/PLAN-001 sans changement de comportement, référence
`a5b03eab0cf4da09c9aa9a951b8706ae35c1250d`, ABI1.138 conservée.

`CohortAttemptContext` retient l'autorité par transfert du handle paramètre,
sans nouvelle référence partagée. Il fige le grant avant tout callback, vérifie
l'identité du contrôle, réduit les trois quotas du travail hérité et débite au
même emplacement qu'avant, y compris refus et exceptions. Aucune comptabilisation
implicite au destructeur. L'ancienne orchestration locale d'héritage et sa lambda
de calcul des débits sont retirées. Aucun fichier de production ni API ajouté.

| Rôle | Propriétaire |
| --- | --- |
| Intent | grant figé, contrôle emprunté exact, `CohortAttemptContext` |
| Candidate | `CapturedStationaryCohort`, préparation série sous crédits communs |
| Certificate | certificat continu natif, générations/observations capturées |
| Admission | `CohortPublicationWorkspace`, revalidation et swaps groupés |
| ExecutionAuthority | continuation réservée, application/acquittement hôte séparés |

Cinq catégories :

- Huit variantes adversariales passent avant/après : parent refusé, contrôle
  copié, trois quotas épuisés, débit refusé, travail nul et mutation du grant.
- Héritages réels : freinage jusqu'au repos appliqué, contrôle original, refus
  débité, répétition épuisée et exception étrangère épuisant les limites restantes.
- 23 contrats par OS, Java complet via Gradle nativeTest et publication locale
  Windows/Linux. Reçus natifs transportés sans algorithme Java.
- Douze étapes Clang comparées passent. Cognition de l'entrée27→17, héritage5,
  compte3. Deux diagnostics initiaux sont conservés puis corrigés sans suppression.
- Memcheck ciblé des transactions et héritages réels, objets de production
  inchangés. L'essai des deux suites complètes s'arrête sur une instruction Jolt
  non reconnue par Valgrind3.22 ; il reste inconclusif et n'est pas un passage.
  Échec d'accès initial au cache Gradle Windows conservé ; rejeu autorisé passant.

Les grants des commandes indépendantes restent distincts. Aucun plafond global
ou rollback de physique externe ajouté ; le ledger n'est pas le RSS du processus.
Aucun gain CPU revendiqué. Capacités composées et parcours complets restent les
portes de migration à terminer ; ARCH-001/PLAN-001 restent ouverts.

Reproduction : scopes `stationary-cohort-publication`, `initial-braking`,
`movement-continuation`, `stationary-cohort-core` avec `tools/test/development.py
--publication --build <arbre configuré>`. `python verify.py --current` contrôle
les preuves et sources du lot, sans reconstruire les deux SDK.
