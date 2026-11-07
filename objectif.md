# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T41 — Coordonner des routes au-delà de l'horizon d'admission

### Contexte et exigences

Le [calendrier T40](docs/kernel.md#coordination-simultaneous-slots)
choisit des créneaux simultanés ou individuels pour des trajets déjà
préparés. Son but reste l'arrivée de tous les corps dans l'horizon.
Quand une route dépasse cet horizon, le plafond peut refuser même
une progression locale physiquement admissible. U02, U07 et U08
demandent une coordination bornée, avec une perspective de longue
distance. Le conducteur doit pouvoir appliquer une portion sûre,
régler ses reçus et préparer la suite vers les mêmes buts.

### P01 — Enchaîner des préfixes sous la même intention

Comparer un calendrier global conservé et des fenêtres de recherche
renouvelées aux jonctions observées. Le premier conserve une recherche
sur la longueur totale. Une fenêtre borne la recherche mais doit
distinguer un préfixe utilisable, l'arrivée finale et l'absence de
progression prouvée. Comparer la projection de sous-routes à une
recherche native des frontières admissibles du même calendrier.
Choisir selon la résidence, le traitement des conflits et la
possibilité de vérifier le chemin copié.

La fenêtre suivante doit conserver les buts, les progrès réellement
réglés et les crédits cumulés. Un reçu inconnu garde l'autorité du
créneau. Les maintiens en frontière et les effets de l'observation
courante restent soumis aux preuves physiques existantes. Exposer
la limite de fenêtre dans la configuration. Le banc initial emploie
les routes préparées de Studio. La résidence totale des routes
régionales et les garanties de progression pour toute configuration
gardent leur qualification propre.

Silver décrit la recherche espace-temps bornée par fenêtre. Li et
al. séparent l'horizon de résolution de la fréquence de replanification.
Hönig et al. traitent le règlement du mouvement réellement observé.
Ces références guident le découpage et ne prouvent pas les maintiens,
les contacts ni les reçus continus de RGN.
[Silver](https://ocs.aaai.org/Library/AIIDE/2005/aiide05-020.php) ·
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### P02 — Préfixe prouvé et phases confirmées

Le calendrier accepte une arrivée aux limites visibles ou un
préfixe qui avance au moins une phase à l'horizon. Une attente
seule ne peut pas renouveler la fenêtre indéfiniment. Pour G
corps et M avances, le coût G+1−M favorise l'arrivée visible et,
à horizon égal, le nombre de phases avancées. Le conducteur
borne aussi chaque radix à l'horizon. Il emprunte les phases
des routes déjà préparées.

Les reçus terminaux des deux propriétaires valident les progrès
à la jonction. Le calendrier suivant reçoit un nouvel identifiant,
les poses observées, les mêmes buts et les grants restants. Une
nouvelle recherche de route relève de la reprise après déviation.
Le mode est opté avec un plafond configurable de créneaux.

Un sous-but imposé d'avance pourrait exiger le passage d'un corps
qui doit d'abord attendre son pair. La recherche de préfixe garde
les choix conjoints, individuels et les attentes certifiées. La
progression reste limitée aux routes et à l'horizon déclarés.
Les trois sources de P01 motivent la séparation du plan et des effets.

### Critères de fin

1. Deux parcours Ground et Volume dépassent leur horizon local et
   arrivent par plusieurs fenêtres sous la même intention. Exercer
   une avance simultanée et une attente imposée.
2. Vérifier les reçus à la jonction, l'interruption, l'observation
   périmée et un refus de progression ou de quota sans effet.
3. Mesurer le travail cumulé, le pic des fenêtres et la résidence
   des routes séparément. Rejouer les régressions directes de T40
   et de la reprise après déviation.

### Prochaine action

Reproduire le refus d'une route compatible avec un horizon court.
Auditer le choix de but dans `CoordinationSchedule` et le règlement
d'une frontière dans le conducteur. Définir la sémantique des
préfixes et la façon de conserver les progrès sans double budget.
