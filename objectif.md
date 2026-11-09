# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T171 — Spline cubique naturelle et réalisation physique

### Contexte et exigences

U24 exige des passes natives sélectionnables/composables préservant jonctions,
événements et contraintes physiques ; U04/U07 imposent réglages publics et
ressources bornées ; U19–U22 gardent les mouvements chez l'hôte ; U25 demande
le même service via le binding. L'utilisateur a précisé « naturelle » pour sa
question sur Cubic Spline Path Smoothing. Cela identifie une famille, sans
transformer Catmull–Rom en cette spline ni prouver sa présence actuelle.

Le registre propose greedyShortcut, catmullRom et gradientDescent. La naturelle
reste absente du noyau et du binding. Le contexte de la tâche précédente est
archivé dans [docs/build.md](docs/build.md#profile-local-steering-java).

### Constat vérifié

SmoothingPass.reshape ne reçoit que des nœuds internes ; les états et temps
extérieurs restent fixes, y compris les vitesses. Catmull–Rom recalcule les
tangentes intérieures et garde celles des bords. Copier cette pratique ne
prouverait ni une naturelle ni la continuité C² du mouvement exécuté.

Une naturelle impose les dérivées secondes nulles aux extrémités de son paramètre.
Ses dérivées premières résultent de l'interpolation : elles ne coïncident pas
en général avec deux vitesses physiques imposées. Distinguer géométrie et temps
physique. Une courbe n'est pas une preuve de collision, de dynamique réalisable
ou d'arrêt. applyShape et la réalisation des modèles restent à auditer.

### Décisions et alternatives à instruire

Réutiliser registre, préparation physique et publication existants. Algorithme
concret sous motion/smoothing/algorithms/ ; seuls mécanismes partagés utiles
sous detail/. Aucun moteur de courbes/autorité parallèle. Définir le paramètre,
les conditions de bord et la réalisation avant d'ajouter l'API ou une clé.

Étudier le système tridiagonal non uniforme, trois composantes et factorisation
commune : cible O(N) construction/stockage pour N nœuds, sous quotas, assembly/
élimination/substitution débitées. Séparer coûts de lookup/évaluation, modèle,
validation et résultat. Pas de matrice dense, échantillonnage illimité ou grant
renouvelé. Implémenter nos formules, sans importer le code consulté ni ajouter
une dépendance de production à ces projets.

Comparer spline temporelle naturelle avec refus des vitesses de bord incompatibles,
géométrie naturelle avec réalisation/retiming explicites par les mécanismes hôtes,
et interpolation à dérivées imposées. Cette dernière reste une alternative,
pas une naturelle rebaptisée. Ne pas affaiblir les états protégés pour réussir
un exemple. Si un contrat commun doit évoluer, documenter unités, ownership,
capacités, quotas, ABI et consommateurs avant son implémentation.

Traiter dégénérescences, paramètres non croissants, non-finis, overflow et
sous-résolution explicitement ; aucun epsilon comportemental privé. Vérifier
compatibilité mathématique et physique ; ne pas promettre C² final si une
passe suivante modifie la courbe. L'API détaillée n'est pas encore arrêtée.

### Sources indépendantes revérifiées

- [Carl de Boor, cubspl / A Practical Guide to Splines](https://pages.cs.wisc.edu/~deboor/pgs/cubspl.f) :
  système tridiagonal non uniforme, conditions de dérivées et coefficients.
  Source primaire consultée, aucun code repris ; ne certifie pas nos mouvements.
- [SciPy, CubicSpline](https://docs.scipy.org/doc/scipy/reference/generated/scipy.interpolate.CubicSpline.html) :
  distingue natural/clamped/not-a-knot/periodic, abscisses finies croissantes
  et dérivées. Oracle de développement éventuel, pas de dépendance runtime.
- [Boost Math, cardinal cubic B-spline](https://www.boost.org/doc/libs/latest/libs/math/doc/html/math_toolkit/cardinal_cubic_b.html) :
  alternative à pas uniforme, dérivées de bord et construction linéaire ;
  ses conditions ne définissent pas notre naturelle non uniforme.
- [OMPL, validation états/mouvements](https://ompl.kavrakilab.org/stateValidation.html) :
  endpoint/géométrie insuffisants, validateurs hôtes et limites du contrôle
  discret ; conserver la validation physique existante.

Les décisions détaillées doivent confronter ces apports et leurs différences
aux contrats du dépôt ; trois liens ne remplacent pas la justification.

### Qualification et critères de fin

Cinq catégories ciblées dans les arbres Windows/Linux existants :

1. Mathématiques : interpolation, dérivées aux jonctions et conditions naturelles
   aux bords, avec exemples analytiques indépendants des formules implémentées.
2. Numérique : deux nœuds, points confondus, intervalles non uniformes, non-finis,
   temps sous-résolus et translations lointaines ; refus explicites.
3. Physique/propriété : réalisation sol/volume, états et vitesses protégés,
   collisions, corps/modèles hôtes ; aucune autorité sur refus ou tangente
   extérieure modifiée silencieusement.
4. Composition/ressources : seule et en chaîne, jonctions remappées, plafonds
   nœuds/travail/scratch/sortie, pic cumulé, entrée conservée.
5. Transport/Java : algorithme natif identique, profils/permissions/provenance,
   FFM régénéré si nécessaire, direct et paquet installé.

Mettre la portée dans tools/test/DEVELOPMENT.md avant les nouveaux tests.
Rejouer smoothing et ses seuls consommateurs directs ; pas de campagne entière
Studio/Paper. Format/noms, sources et provenance éventuelle obligatoires.
Aucun gain de performance sans mesure comparable. Après preuve, archiver
contexte/résultat/limites dans docs/, actualiser audit/backlog, commit/push,
puis remplacer entièrement cette tâche.

### Prochaine action

Auditer applyShape, modèles de réalisation, nœuds protégés et exposition C/Java.
Établir sur des données analytiques un raccord réalisant vraiment les conditions
naturelles et conservant les contrats physiques. Documenter cette décision
sourcée, puis implémenter le noyau commun et ses consommateurs. Aucun accord
d'architecture supplémentaire dans ce périmètre délégué. T171 et l'objectif
global restent ouverts.
