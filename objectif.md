# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T34 — Qualifier la résidence de plusieurs passages coordonnés

### Contexte et exigences

Le [banc de portée](docs/kernel.md#regional-route-scale) traverse
128 fenêtres avec un pic de détail stable. Le
[partage de résidence](docs/kernel.md#shared-regional-residence)
mesure deux corps intercalés sur 12 fenêtres chacun. Le
[repli T33](docs/studio.md#studio-regional-pair-fallback) règle
une traversée sous forces après refus. Il reste à vérifier ces
propriétés ensemble au fil de plusieurs passages coordonnés.
U02, U07 et U08 demandent une navigation multi-agent peu
gourmande sur des destinations éloignées.

### P01 — Séparer l'itinéraire distant de l'admission courante

Auditer les propriétaires de route et de résidence avant de
composer le banc. Garder l'itinéraire abstrait et préparer le
détail physique quand le prochain passage le requiert. Employer
le calendrier, les preuves de maintien et les reçus déjà
qualifiés pour le passage courant. Un préfixe appliqué libère
ses fenêtres après règlement, et un reçu inconnu conserve les
fenêtres qu'il engage. En cas de plafond, exercer le refus et
le repli observé. Conserver les mêmes limites et règles de
preuve quand on augmente le nombre de régions.

Écarter la préparation physique intégrale du trajet et
l'extension automatique de l'horizon ou du budget au premier
refus. Les sources distinguent les conflits traités sur
l'horizon courant, le renouvellement des plans et la
progression réellement observée. Le banc couvre un petit
nombre de corps et de goulets déterministes. Ses mesures ne
fixent pas à elles seules les objectifs de production.
[Silver, recherche coopérative à horizon borné](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Li et al., horizon glissant](https://arxiv.org/abs/2005.07371) ·
[Hönig et al., progression et dépendances d'exécution](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Deux corps franchissent plusieurs passages depuis des routes
   régionales et atteignent leurs destinations observées.
2. Comparer deux longueurs en séparant mémoire du résumé,
   fenêtres physiques résidentes, scratch et travail cumulé.
3. Vérifier la restitution après reçu, le refus sous quota
   et le repli au milieu d'une route avec préfixe confirmé.
4. Rejouer les régressions directes de résidence et de
   coordination et consigner les limites mesurées.

### Prochaine action

Identifier le point commun entre le fournisseur à bail du
banc T29 et le conducteur du passage Studio. Composer le
premier trajet à plusieurs passages avec les autorités et
quotas existants.
