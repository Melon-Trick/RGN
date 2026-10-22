# Composition transactionnelle — cadrage du 22 octobre 2026

Tickets : ARCH-001 / PLAN-001. Référence de documentation : `9bcd8157`.
Ce lot modifie les règles et leur cartographie ; il ne livre pas un nouveau
solveur, un nouveau propriétaire d'épisode ou une qualification comportementale.

## Décision et simplification

Le [mandat canonique](../../../../CODE_REVIEW.md#composition-par-cinq-contrats)
définit Intent, Candidate, Certificate, Admission et ExecutionAuthority comme
rôles des propriétaires existants. Il impose contexte de tentative, crédits
cumulés, refus typés, portée des certificats, publication interne atomique et
frontière d'application/acquittement hôte. CBS reste une stratégie de coordination.
Les nouveaux algorithmes sont différés pendant la qualification de composition.

Le [guide SDK](../../../../docs/sdk_development.md#pipeline-globale-de-navigation-multi-agent)
conserve le diagramme et une table des cinq rôles/propriétaires. Les deux tables
répétant les étages et garanties du brouillon sont remplacées par cette table
unique ; les invariants normatifs restent dans CODE_REVIEW.md.
Une ancienne formulation de l'audit affirmant que les chemins physiques CBS
restaient entièrement à raccorder est remplacée par les périmètres actuels.
Aucun code de production n'est supprimé ou qualifié par ce lot documentaire.

## Premier parcours et lacunes

La [matrice existante](../../../../docs/extensibility_audit.md#qualification-des-compositions)
cartographie les cinq rôles dans Engine, les remplacements privés, la publication
CBS et l'autorité d'exécution. Les tests Ground existants ont une destination
commune ; les tests de croisement du catalogue sont Volume. Ni les uns ni les
autres ne prouvent déjà deux routes Ground croisées avec passage fermé en cours
d'exécution. Les tests de continuation autonome gardent leur propre périmètre.

Prochaine tranche : parcours Ground croisé, puis perturbation, avec sources,
horloge, état physique, crédits, publication et autorité contrôlés. Les parcours
individuel/dense/perturbé et la matrice exécutable restent à qualifier. Un éventuel
CoordinationEpisode doit répondre à un manque reproduit, sans algorithme embarqué
ni tâche asynchrone supplémentaire. Aucun type universel de plan n'est créé.

## Vérifications bornées

Les résultats et chemins contrôlés sont dans [checks.json](checks.json).

- Liens locaux, ancres canoniques et présence des cinq rôles dans les trois
  documents de référence ; contrôle des propriétaires et consommateurs cités.
- Résolution du plan de validation `arrival-subregions` + `movement-continuation`
  avec `tools/test/development.py --plan`, sans compilation ni exécution de tests.
- `git diff --check` limité aux fichiers de ce lot et contrôle des racines VCS IDE.

Les logs correspondants sont conservés avec le rapport. Ces contrôles valident
la cohérence documentaire et la disponibilité du plan de retour, sans établir
la matrice exécutable ni l'absence globale de code mort. Aucune case de
remaining.md et aucun ticket ne sont clos. Les neuf grands refus Ground restent
ouverts ; les huit optimums exacts CBS restent hors critères acceptés de clôture.

Le lot natif local de catalogue complet reste distinct et non intégré : son
passage Windows ciblé et l'interruption Linux ne constituent pas une qualification
de ces trois nouveaux parcours. Les sources et preuves en cours sont préservées.
