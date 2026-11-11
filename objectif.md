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

##### P37c5 — audit de livraison du grand chaînage C++ et Java

U25 demande une composition native utilisable des profils, demandes et
sessions. Les sous-chaînes et le [regard conditionnel du suivi](docs/build.md#guide-program-facing)
ont leurs preuves ciblées. Vérifier maintenant l'exemple complet depuis
les points d'entrée ordinaires avant de déclarer le grand DSL qualifié.
Le backlog global reste 17/22 et les autres exigences restent applicables.

Prochaine action concrète. Confronter l'exemple utilisateur et U19–U25
aux consommateurs `joined_movement_tests.cpp::nativeChain`,
`SourceCompositionContract chain` et `OrientedContextContract program-facing`.
Construire une correspondance précise entre vocabulaire natif, façade Java,
propriétaires et terminaux. Vérifier corps, mouvements explicitement choisis,
domaines, recherche/réparation, smoothing composé, steering conditionnel,
évitement, suivi/reprise, quotas et commandes observées. Distinguer les
réglages de profil des données live et des permissions d'admission.

Relever les entrées avancées qui demandent encore une invocation directe
et les capacités manquantes. Corriger les écarts qui empêchent réellement
la composition convenue par les propriétaires existants. Pour chaque
nouveau choix de contrat, documenter raisons, alternatives, limites et
trois sources primaires indépendantes avant l'implémentation. Les
[décisions du raccord de regard](docs/architecture.md#guide-program-facing)
restent applicables et ne demandent aucune nouvelle approbation.

La validation vise trois à cinq catégories de comportement couvrant les
trajets composés, les refus, les ressources et les durées de vie sur
Windows et Linux, en ciblant seulement les composants modifiés et leurs
régressions directes. Une capacité avancée déjà disponible par une entrée
Java directe doit être documentée. Une capacité absente reste explicite
au backlog. Archiver l'exemple compilé, la correspondance et les preuves
dans docs/ avant de clore ce lot et de choisir la tâche suivante.
