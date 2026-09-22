# Congestion et réservations natives — 22 septembre 2026

Base : `a246ebb6`. Implémentation : `756ecd20`, sur `main`.
Contrats : [coordination](../../../../docs/navigation_coordination.md).
Les journaux, empreintes des sources et données brutes sont dans `evidence.zip`.

## Résultats

| Contrôle | Résultat |
| --- | --- |
| Windows ARM64, LLVM MinGW, Release | 160 tests fonctionnels distincts validés après les rejeux ciblés décrits ci-dessous |
| Benchmarks historiques Windows | 21/21, rejoués en série après les compilations ; plafonds inchangés |
| Linux ARM64, Release | 5/5 ciblés : coordination, politiques et trois campagnes Recast |
| Java 25 | Suites complètes avec bibliothèques complète et minimale ; layouts ABI et appels FFM vérifiés |
| Parité déclarative | 415 fonctions C, 32 familles de configuration |
| clang-tidy | 8/8 unités modifiées, aucun diagnostic |
| Duplication | Aucun groupe exact substantiel dans le nouveau module ; transport Java `advance/release` factorisé |

La suite Windows complète conserve son journal initial : 158/160 après correction
de la portée monde. Deux campagnes ont ensuite été reprises avec l'oracle de coût
équivalent ; les quatre tests du rejeu passent. Ce cumul n'est pas présenté comme
un passage unique de 160 tests. Les refus de budget détaillés ci-dessous restent
dans les résultats. Les anciens constats de support Ground restent aussi visibles.

L'analyse de duplication normalisée retrouve des constructeurs/defaults typés et
des conversions d'enums. Deux headers rencontrent les limites connues du parseur
Tree-sitter sur les arguments par défaut ; compilation réelle et clang-tidy passent.
Ce rapport ne revendique pas zéro duplication ou zéro diagnostic dans tout le dépôt.

## Réservations

Les contrats vérifient les intersections entre échantillons, échanges de sens,
attentes, passages superposés en 3D, changements de révision, expiration, refus
de remplacement et admission concurrente. Les échelles 0,01, 1 et 100 passent.
Le buffer C trop grand est refusé avant conversion ; les handles fermés sont rejetés.

Le scheduler conserve une attente réelle au départ. Pour le croisement illustré,
l'agent B attend **0,75 s**. La distance minimale exportée est **0,530377 m** pour
une somme de rayons de **0,50 m**. Un contrôle indépendant à pas de 1 ms vérifie
les positions admises ; la détection native utilise les segments continus.
Un départ occupé pendant toute la fenêtre reste refusé avec budget épuisé.

![Trajectoires natives et séparation des corps](coordination.png)

## Congestion et corpus externe

Les trois domaines rejouent le même contrat aux trois échelles et dans les deux
sens. Les campagnes `dungeon`, `undulating-walk` et `undulating-links` ajoutent
**96 comparaisons** sur providers monolithiques/streaming, avant et après édition,
dans les deux directions. Le coût natif est comparé à une politique hôte
indépendante appliquant une densité uniforme identique de 2.

**80 comparaisons atteignent leur destination ; 16 refusent sur le budget
high-level**, avec le même refus dans la politique hôte. Les coûts augmentés
peuvent demander davantage d'expansions ; aucune limite n'a été relevée.
Ces 16 refus ne sont pas une amélioration de fluidité ni une navigation réussie.
Ils restent à traiter dans PLAN-001. Les requêtes historiques sans congestion
gardent leurs contrôles de portée, coût, actions et support.

Les premiers essais ont révélé une autre erreur : appliquer un stamp de provider
unique au streaming refuse les projections des autres tuiles. Le mode monde
corrige ce défaut avec une génération invalidable partagée. Les captures de portée
locale gardent leur contrôle exact de publication. Java et C++ vérifient le refus
d'une ancienne politique globale après mutation.

Les premiers journaux rouges sont conservés : portée locale incorrecte, affirmation
trop forte d'arrivée malgré un coût différent, exports C et sorties générées à
actualiser. Le garde compare désormais la même politique des deux côtés et
conserve explicitement les refus. Les deux ajouts au baseline numérique sont les
initializers de résultats ABI à zéro ; les onze paramètres sont dans le schéma.

## Rejeu

```text
cmake --build build/Windows/native-dev --parallel 4
ctest --test-dir build/Windows/native-dev -R "coordination|query-policy|ground-corpus" -V
ctest --test-dir build/Windows/native-dev -L benchmark --parallel 1 --output-on-failure
python tools/test/check_java_api_parity.py
python tools/config/generate_navigation_config.py --check
python tools/visualization/render_coordination.py --input build/Windows/native-dev/coordination.csv --output build/coordination/coordination.png
```

Les profils de régression et leurs limites de mesure restent ceux de
[NATIVE_REGRESSION.md](../../../../tools/test/NATIVE_REGRESSION.md).
Ce lot n'annonce aucun gain de performance ni résolution de REG-002.

## Périmètre restant

Services autonomes C++/C/Java uniquement : observations automatiques des foules,
arbitrage durable des routes, exécution physique des horaires, contrôles,
persistance, rapports et vues Studio restent ouverts. Les sphères linéaires ne
certifient ni le terrain ni les mouvements courbes/actions du contrôleur.
LPA*/D* Lite, flow fields, formations, MAPF/CBS et GPU ne sont pas implémentés par
ce lot. `remaining.md` coche seulement le service autonome effectivement vérifié.
