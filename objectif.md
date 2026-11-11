# Objectif RGN

Conduire la refonte complète du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète ; terminer une
unité ne ferme ni cet objectif ni une obligation globale non démontrée.

## Tâche courante — T172 — Composition fluide native et parité Java

### Contexte et résultat visé

U19/U25 imposent les grands chaînages définis d'abord en C++, puis exposés par
les vrais bindings Java : corps/mouvements, routing/réparation, smoothing,
steering/gardes/axes, évitement/reprise, limites et agent/monde/but. U03/U20
laissent les mouvements et requêtes physiques chez l'hôte. U04/U07 gardent
les couches communes/par profil et les quotas publics. Le backlog **17/22**
et le produit complet restent la cible.

Consommer les propriétaires existants : [profil fluide natif](docs/kernel.md#native-profile-following-chain),
[capture et requête](docs/kernel.md#native-navigation-context) et
[composition générale C/Java](docs/kernel.md#captured-source-composition-binding).
Le transport ABI 11 expose les sources Ground/Volume, ports/transferts, profils
et corps. Le même catalogue natif compose les mouvements déclaratifs et
les modèles hôtes.

### Action courante — P37 — chaînage complet profil, demande et session

Le profil, le contexte capturé et les requêtes natives possèdent leurs
entrées. Le transport ABI 11 donne aux modèles hôtes les mêmes capacités
de référence cubique et de reciblage que le contrat natif. Les preuves
couvrent les sous-chaînes et les parcours ciblés. Il reste à rendre la
composition complète lisible et utilisable depuis les points d’entrée
ordinaires C++ et Java.

#### Prochaine action concrète

1. Confronter l’exemple approuvé par l’utilisateur à U19–U25, aux points
   d’entrée publics et à leurs consommateurs. Écrire une utilisation
   complète C++ sur un hôte générique. Relever les écarts précis de
   vocabulaire, d’ownership, de sélection des domaines et de composition
   des conditions ou des opérateurs.
2. Reprendre les propriétaires et sous-chaînes existants. Pour chaque
   écart, documenter le choix, les alternatives et les limites avec
   trois sources primaires indépendantes avant de changer le contrat.
   Exposer les services et diagnostics qui manquent à la chaîne réelle.
3. Vérifier la parité Java à partir du C++, y compris les refus, les
   quotas, la sélection des mouvements et les transitions d’autorité.
   Qualifier trois à cinq catégories ciblées sur Windows et Linux
   dans les arbres existants. Archiver les preuves dans docs/, puis
   commiter et pousser les unités cohérentes.

#### Invariants

Le C++ porte les contrats et les services. Les chaînes C++ et Java
conservent les mêmes rôles, propriétaires, limites et révisions.
Les descriptions et la physique viennent de l’hôte. Une capacité
non disponible produit un diagnostic explicite. Les chaînes sont
composables sous quotas et leurs appels gardent un ordre de publication
explicite. Préserver les fichiers utilisateur, les fixtures et FlameGraph.

#### P37c — chaîne de navigation complète sur un hôte générique

Le profil et la demande choisissent désormais les domaines autorisés
et ceux des extrémités. Exercer un usage C++ complet depuis les
déclarations de l’hôte jusqu’à une session et à ses commandes reçues.
Composer catalogue de mouvements, routage et réparation, passes de
smoothing, programme conditionnel de steering, suivi et reprise en
utilisant les sous-chaînes existantes. Montrer les quotas et les
rapports qui restent sous contrôle de l’hôte.

Comparer le même usage Java au contrat natif. Relever les ruptures
concrètes de chaînage des opérateurs, des conditions ou des étapes
d’exécution. Corriger celles qui empêchent l’exemple convenu et
qualifier les parcours, refus, ressources et durées de vie sur
Windows et Linux. Les choix d’API nouveaux suivent la revue sourcée
prévue ci-dessus. Archiver l’exemple compilé et les preuves avant
de faire évoluer le lot suivant.

##### P37c2 — steering conditionnel pendant le suivi

Le [parcours compilé](docs/kernel.md#mixed-fluent-chain) a montré la
frontière à raccorder. Le steering local lit le programme possédé du
profil. Le suivi possède sa clé linéaire ou ses axes, et transforme sa
préférence en raccord physique sous l'autorité de la session.

- Donner au suivi un choix explicite du programme du profil. Résoudre
  les recettes admissibles et leurs besoins d'observation avec les
  propriétaires existants. Une recette non réalisable à partir du
  guide et des capacités de l'hôte doit produire un refus précis.
  Un remplacement automatique de la clé ou des axes rendrait les
  profils existants ambigus. La sélection de contrôleur explicite et
  la consommation du plan sont des frontières comparables dans
  [Nav2](https://docs.nav2.org/jazzy/tutorials/plugin_tutorials/writing_new_controller_plugin/writing_new_controller_plugin/).
- Évaluer les gardes sur l'état courant à un point de décision déjà
  autorisé du suivi. La recette choisie propose une préférence qui
  traverse l'évitement, les essais bornés et les validations physiques
  actuelles. Préserver les jonctions fixes, les horizons et l'unique
  autorité. Démarrer une phase locale concurrente dupliquerait la
  propriété des effets. La séparation entre préférence et locomotion
  suit [Reynolds](https://www.red3d.com/cwr/papers/1999/gdc99steer.html).
  L'ordre préférence puis projection évite d'annuler la contrainte
  de sécurité par un recalcul de préférence après
  [ORCA](https://github.com/snape/RVO2/blob/main/README.md).

Prochaine action concrète. Auditer `prepareFollowing`, les entrées
réellement disponibles au calcul de préférence linéaire et orientée,
et les besoins des recettes du registre. Documenter le contrat précis
d'admission, de diagnostics et de coûts avant de changer les types
publics. Exercer les deux choix pendant le vrai suivi, les combinaisons
prises en charge avec les axes et l'évitement, les refus et la durée
de vie des grants. Porter le contrat C++ en C et Java et qualifier les
régressions ciblées Windows/Linux.
