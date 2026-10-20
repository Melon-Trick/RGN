# Continuations du suivi : contre-exemples et décisions

Diagnostic du 20 octobre 2026, code livré `a3a73e14`, documentation `fefc3745`.
Aucun prototype décrit ici n’est intégré. La qualification opérationnelle reste
[47 suivis isolés sur 50](../ground-prediction-gate-20261020/README.md), avec trois
refus de suivi et neuf grands refus locaux Ground ouverts.

## Traces sans changement des commandes

Une instrumentation privée conserve exactement les observations natives des
trois suivis refusés : position, vitesse et accélération à chaque pas, jusqu’aux
refus 195/164/220. Elle observe le choix des commandes sans ajouter de requête
au support. L’anticipation est déjà utilisée de nombreuses fois :

| Diagnostic isolé | Première anticipation, pas indexé depuis zéro | Anticipations acceptées | Première échéance de refus réactif prédit | Refus réel |
| --- | --- | --- | --- | --- |
| Aller, acteur 4 | 124 | 64 | 31 pas | 195 |
| Aller, acteur 10 | 24 | 122 | 31 pas | 164 |
| Aller, acteur 38 | 72 | 135 | 31 pas | 220 |

Six, sept et neuf de ces commandes ont une vitesse physique identique à la
commande nominale rejetée par la prévision ; les autres la modifient. Le problème
ne se réduit donc pas à une anticipation jamais déclenchée. Les traces ne
prouvent pas que chaque alternative possède une continuation sûre, ni que les
états antérieurs sont tous récupérables.

## Trois variantes privées, mêmes plafonds

Le SDK natif complet est figé et identifié par SHA-256. Chaque prototype remplace
seulement l’objet de prévision ; les scènes, profils, corps, horizons, intégration
et quotas des diagnostics restent ceux de la référence. Les 50 suivis isolés
excluent les autres agents mobiles et le propriétaire de récupération Studio.

| Variante | Résultat observé | Décision |
| --- | --- | --- |
| Exiger un préfixe réactif après la commande anticipée | Le premier groupe aller dépasse la limite de processus de 240 s ; aucun rapport natif final pour ce groupe. Référence : 2,887 s observées, sans comparatif de performance contrôlé. | Écartée de l’intégration. Les cas suivants, dont la variante prévue sur toutes les récupérations, ne sont pas exécutés. |
| Appliquer toujours l’anticipation existante au suivi et à sa prévision | 49/50 : les trois refus initiaux arrivent, mais l’acteur 14 de l’ordre mixte est perdu ; Recast devient `incomplete` à 1 800 pas. | Écartée : les gains isolés ne compensent pas les régressions. |
| Suivi réactif prioritaire ; alternative anticipée vérifiée avec sa propre continuation anticipée | 47/50, aucune réussite perdue ; les trois refus arrivent un pas plus tôt, à 194/163/219. Recast conserve son arrivée à 29,983334897 s. | Aucun correctif intégré : cela ne résout pas les trois cas. |

La limite de 240 s est une borne du processus diagnostique, pas un nouveau budget
natif. Un timeout ne donne aucun verdict de sûreté ou d’arrivée pour le prototype.
La campagne arrêtée conserve ses étapes terminées ; aucune relance automatique
ni hausse de quota ne transforme ce refus en passage. Les sources privées,
commandes, rapports bruts et résultats négatifs sont dans l’archive.

## Suite sous contrat

La prochaine expérience doit certifier la continuation dynamique d’une commande
jusqu’à un état de freinage admissible, avec les limites de jerk et le même
intégrateur. Il faut distinguer un préfixe fini, un arrêt certifié et la progression
vers le but ; modifier un plafond scalaire de courbure ne démontre aucun des deux
derniers. Cette orientation est une hypothèse de travail, pas un algorithme livré
ni une preuve de faisabilité des trois cas.

Le Dynamic Window Approach sélectionne des vitesses atteignables permettant de
s’arrêter avant les obstacles ; son modèle de robot diffère de celui de RGN.
Cette exigence d’admissibilité inspire la prochaine vérification, sans transférer
ses garanties au jerk et à l’intégration binary32 de notre noyau.
[Article des auteurs, 1997](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf).
Nav2 associe régulation de courbure/proximité et vérification temporelle des
collisions ; sa documentation demande aussi des chemins compatibles avec le
robot. Copier ces réglages ne résoudrait pas notre contrat physique.
[Documentation officielle](https://api.nav2.org/nav2-jazzy/html/md_nav2_regulated_pure_pursuit_controller_README.html).

Conserver les seuils, budgets et régressions actuels ; toute nouvelle sélection
appartiendra au noyau de suivi sous contrat explicite, avec orchestration séparée.
Qualifier ensuite la réparation des occupations fixes et sa publication sur le
propriétaire, puis les autres chantiers PLAN-001. Aucun ticket ou case n’est clos.

## Preuves conservées

[Manifest](qualification.json) et [archive intégrale](evidence.tar.xz).
Les recettes contiennent les chemins de compilation et d’entrées de cette
campagne ; le corpus initial est aussi conservé dans le rapport de qualification
47/50 lié plus haut. Elles documentent les expériences, sans constituer un
nouveau point d’entrée de production.

Le vérificateur autonome contrôle les hashes, les trois préfixes natifs identiques,
les choix observés et les gains/pertes de chaque variante terminée :

```sh
python3 test/benchmarks/reports/ground-preview-continuation-20261020/verify.py
```
