# Conventions du dépôt

## Références de types Java

Les noms de types qualifiés par leur package vont uniquement dans les imports.
Utiliser les noms simples dans les signatures, méthodes, annotations et Javadoc ;
les imports statiques et explicites remplacent les qualifications répétées.
Conserver les qualifications syntaxiquement nécessaires des déclarations de
package et du descripteur de module. Les types imbriqués peuvent être nommés
depuis leur propriétaire importé (`NativeAbi.StructureHeader`). En cas de
collision de noms, séparer les responsabilités dans leurs fichiers propriétaires.
Cette règle vise Java ; elle ne change pas les conventions des espaces de noms C++.
Le contrôle `tools/lint/check_java_imports.py` fait partie de CTest et des
scopes Java de `tools/test/development.py`.

## Valeurs métier et configuration

Le hard coding des réglages métier est interdit. L’utilisateur choisit ses valeurs
via le contrat public ; les défauts viennent du schéma `config/navigation.schema.json`
et de ses constantes générées, sans littéraux recopiés ni overrides cachés dans les
consommateurs. Appliquer le mandat détaillé de [CODE_REVIEW.md](CODE_REVIEW.md),
y compris la justification des constantes mathématiques/structurelles et la
conservation des choix C++/C/Java/Studio. Le baseline numérique ne sert pas à
autoriser de nouveaux réglages manuels.

## Identifiants de formats et chaînes

Les noms de champs persistés appartiennent au catalogue de leur format, partagé
par les lecteurs et écrivains. Pour Studio, modifier
[le catalogue de clés](modules/rgn-studio/serialization/keys.json) et appliquer
[son parcours de génération et de compatibilité](modules/rgn-studio/serialization/README.md).
Ne pas recopier les noms dans les consommateurs ni les convertir en enum métier.
Les ensembles fermés d'états/modes utilisent leurs types et catalogues de valeurs ;
les identifiants extensibles, diagnostics et labels gardent leurs contrats propres.
Un renommage de membre sérialisé par macro peut changer le format : le vérifier
comme une modification de schéma. Les attendus de compatibilité des tests gardent
des littéraux indépendants.

## Architecture SOLID

Appliquer obligatoirement la [revue SOLID](CODE_REVIEW.md#solid-obligatoire)
à chaque composant modifié : responsabilités cohérentes, extension par contrat,
substitution comportementale, interfaces adaptées aux consommateurs et dépendances
vers les abstractions. La composition choisit les implémentations. Conserver
les cinq contrats de navigation et leurs autorités ; ne pas ajouter de hiérarchies
ou de fichiers artificiels pour satisfaire un sigle. Les constats hérités restent
suivis sous ARCH-001 et le ticket propriétaire jusqu’à preuve de leur correction.

## Titres des commits

Pour un travail suivi dans [tickets.md](tickets.md), utiliser :

```text
[TICKET-ID] type(scope): changement concret
```

Le préfixe est obligatoire pour un travail rattaché à un ticket. Reprendre son
identifiant exact : `STREAM-001`, `PERF-001`, `REG-002`, `LINT-002`, etc.
Le scope est facultatif. Choisir **un seul type**, selon le changement réel :

- `fix` : corriger un défaut établi.
- `feat` : ajouter une fonctionnalité.
- `perf` : améliorer une performance mesurée en conservant le comportement.
- `test` : ajouter ou renforcer des tests et benchmarks.
- `refactor` : réorganiser le code sans changer son comportement.
- `docs`, `build`, `ci`, `chore` : documentation, compilation, CI, maintenance.

Exemples :

```text
[STREAM-001] fix(ground): preserve action endpoints across tile seams
[STREAM-001] test: retain divergent corpus routes for geometric review
[PERF-001] perf(flamegraph): reduce streaming query median by 20.2% with closed-state pruning
[REG-002] test: add bounded reference timing controls
```

Ne pas empiler les types (`feat: perf:`). Séparer les changements indépendants.
Si un même changement indivisible traite plusieurs tickets, les citer dans un
seul préfixe : `[STREAM-001, KIN-001] fix: ...`.
Pour un travail sans ticket, `type(scope): description` reste admis ; ne pas
inventer un identifiant de dette uniquement pour nommer un commit.

Le corps explique le problème, le comportement obtenu, les validations utiles
et les limites restantes. Un commit `perf` cite le scénario, la configuration et
la mesure avant/après ; conserver les workloads, contrôles fonctionnels et seuils
validés. Un préfixe rattache le commit au ticket, sans annoncer sa clôture.

Cette convention s'applique aux nouveaux commits, sans réécrire l'historique.

### Fréquence et taille

Créer un petit commit dès qu'une unité cohérente est validée, sans attendre la
fin d'un chantier entier. Chaque commit doit rester compilable et comprendre
les tests/preuves nécessaires à son périmètre. Séparer les corrections
indépendantes, extractions architecturales et nouvelles fonctionnalités ; garder
ensemble les changements de contrat et leurs consommateurs indispensables.
Ne pas découper artificiellement un ABI en états intermédiaires incompatibles.
En équipe sur le même checkout, seul le coordinateur indexe, commit et pousse.

## Tickets : identité et type

Un identifiant suit `DOMAINE-NNN`, avec un compteur par domaine. Il est stable,
unique et jamais réutilisé, même après suppression du ticket clos. Chercher dans
le suivi actif et l'historique Git avant d'en créer un.

| Famille | Périmètre |
| --- | --- |
| `STREAM`, `SURF`, `KIN`, `MOT` | Streaming, Surface, cinématique, mouvement |
| `PERF`, `REG` | Performances, contrôles de non-régression |
| `LINT`, `DUP`, `ARCH`, `SEM` | Analyse statique, duplication, architecture, sémantique |
| `PUB`, `WIN`, `MORTON`, `TOOL`, `EDIT` | Publication, Windows, codes spatiaux, outillage, éditeur de bureau |

Le **type du ticket** décrit son objectif : `bug`, `performance`, `fonctionnalité`,
`architecture`, `qualité`, `validation` ou `outillage`. Il est indépendant du type
de commit : un ticket `bug` peut recevoir des commits `test`, `fix` et `docs`.
De nouvelles familles sont possibles si aucun propriétaire existant ne convient.

## Statuts et preuves

| Statut | Signification |
| --- | --- |
| Ouvert | Travail identifié, critères non satisfaits |
| En cours | Lot actif ; préciser ce qui est réellement en exécution |
| Partiel | Une partie est validée ; obligations restantes explicites |
| Bloqué | Aucune suite utile possible sans une dépendance précisément nommée |
| Clos | Critères du périmètre démontrés ; retirer le ticket du suivi actif dans le commit de clôture |

Un fichier absent ne bloque pas tout un ticket si d'autres reproductions permettent
d'avancer. Un test vert ou un correctif local ne ferme pas une garantie générale.
Une régression confirmée restaure le ticket concerné avec son identifiant et sa reproduction.

## Documents à maintenir

- [tickets.md](tickets.md) : tickets actifs, type, statut, acquis, prochaine action et preuves.
- [debt.md](debt.md) : diagnostic détaillé des tickets actifs, périmètre, critères et limites.
- [remaining.md](remaining.md) : actions concrètes ; cocher uniquement le périmètre prouvé.
- [strat.md](strat.md) : décisions d'architecture et stratégies retenues.

À chaque lot, actualiser les lignes concernées, dater l'état et joindre le rapport
ou la commande de rejeu. Conserver les résultats négatifs. Ne pas convertir le
nombre de tickets ou de commits en pourcentage de maturité. Une clôture indique
sa configuration et ses limites ; la présence d'une CI ne prouve pas son exécution.

Modifier l'état existant, sans ajouter de journal chronologique en tête ou en
queue de ces quatre fichiers. Les rapports versionnés conservent les résultats
datés et Git les anciens états. Distinguer défaut reproduit, fonctionnalité
manquante et validation non effectuée. Un ancien relevé n'est pas un scan actuel.
Maintenir [la passation](docs/HANDOFF.md) pour les points d'entrée, prérequis et
rejeux ; les statuts détaillés restent dans le suivi actif.

## Suppression des tickets clos

Dès que le périmètre est entièrement validé, supprimer la ligne de `tickets.md`
et la section correspondante de `debt.md` dans le commit de clôture. Ne pas créer
une deuxième liste ou un fichier d'archive de tickets clos : Git conserve
l'historique. Un ticket partiel reste actif avec ses obligations restantes.
Mettre à jour les liens entrants et conserver les tests de non-régression utiles.
