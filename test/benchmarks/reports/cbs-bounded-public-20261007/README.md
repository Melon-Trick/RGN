# Recherche CBS physique bornée publique

PLAN-001 / ARCH-001 / EDIT-001, **7 octobre 2026**, référence `71fe11e0`.
Clang22 Linux x86_64 Release ; GCC13 Linux/Windows ; ASan/UBSan et NDEBUG.
ABI **1.122**, recherche exacte par défaut. Ce lot ne clôt aucun ticket.

## Contrat, architecture et compatibilité

Deux familles `exact` / `boundedArrival` satisfont `CbsSearchStrategy`, dans
leurs fichiers distincts, enregistrées par une table immuable typée. Le moteur
unique conserve domaines relatif/général, admission, budget, certificats,
conflits, déduplication, rétention et publication. Le mode MAPF reste distinct.
Le contrat de factory possède le facteur puis construit un propriétaire PMR
non copiable/non mobile ; aucun emprunt de la factory ne subsiste. Le plancher,
la préférence et le plafond ont leurs ports/fichiers propres. Le helper
`framework/numeric/conservative_factor_ceiling.h` réutilise les arrondis de `framework/math/nonnegative_float_bounds.h`, sans navigation. Admission du mode borné :IEEE binary64/arrondi au plus proche/subnormales graduelles ;environnement incompatible → invalidRequest, aucun changement de mode appelant.

La file bornée éligibilise les planchers sous un plafond conservateur du facteur
fois le minimum. La préférence choisit coût décroissant, plancher croissant,
puis serial ancien ; elle ne certifie ni conflit ni faisabilité. Retrait O(n)
dans la file, stockage O(nœuds admis), aucune géométrie gratuite ajoutée. Sur un
domaine fini complet à minorants admissibles et objectifs terminaux exacts, le
coût réussi est borné relativement à l'optimum du catalogue préparé. Ni optimum
de tous les chemins du monde, ni délai physique observé ne sont garantis.
Les refus/annulations/délais et quotas restent applicables.

Le schéma commun génère mode exact et facteur un en C++/C/Java. Facteur fini >=1,
exact exige un. C++ conserve le préfixe agrégé existant. C ajoute les champs
48/52/56 dans un réglage64 octets ; préfixes40/48 conservés, queues partielles
refusées, reserved nul. Le lecteur transporte les vieux defaults exact/un
explicitement, même face à une valeur produit évoluée injectée dans le contrat.
La limite du groupe ABI1.122 est dérivée de son dernier champ, indépendante
d'un futur append. Java garde les constructeurs4/5, transporte le facteur et
l'enum ; aucun algorithme Java. Documents anciens Studio → exact/un ; contrôles,
scènes, snapshots et rapports consomment le même catalogue de capacités.

## Cinq catégories vérifiées

1. **Plafonds/ownership** :384 traces/18432 pops, facteur un/ordre exact,
   destruction de configuration après bind, refus avant allocation, clear et
   payloads sans fuite ; ancien56/60 conservé. Trois modes d'arrondi incompatibles refusés sans mutation du mode appelant ;16414 plafonds binary64 vérifiés
   avec `Fraction` exact, valeurs extrêmes/subnormales/non dyadiques, sur chacun
   des quatre builds Clang/GCC/Windows/ASan-UBSan, NDEBUG actif.
2. **Objectifs et sécurité** :2304 recherches de graphes/294912 combinaisons,
   trois échelles/six facteurs/deux sélecteurs, même oracle/kernel partagé.
   Trois facteurs physiques1/1,25/2, chacun trois largeurs/256 catalogues,
   optimum indépendant énuméré et paires de corps balayés vérifiées ; oracles
   exacts historiques conservés. Préparation de fixtures/oracle/validation
   séparées, aucune identité de fixture en production.
3. **C++/C/Java** :CBS15, élargi/Recast18, coordination36 avec ABI/annulation/
   quota/publication ; Gradle check, nativeTest, Javadoc et publication locale
   passent. Gardes d'outillage et trois mutations de catalogue/valeurs C/Java
   passent. Un seul nouveau candidat numérique manuscrit :reserved0 protocole,
   modes/facteurs générés et aucun ancien default/budget modifié. Revue stricte
   des sept unités initiales puis corrections et defaults/revue ABI actualisés,
   seuil17 inchangé ; fixture C de développement main24→15, fonctions modifiées<=17. Les
   findings MAPF29/21/67 et anciennes fixtures22/23 restent ouverts.
4. **Consommateurs Studio** :49 replays :dix exacts,dix bornés1,25,cinq facteur1,
   puis12 cartes exactes et12 bornées sur warehouse-chicanes/canyon-ledge/
   flight-offset-rings/flight-shaft, deux sens et LPA*/D* Ground. Volume ordinaire
   explicite, sans relever les quotas du graphe fin. Tous les oracles physiques
   passent ; cinq références exactes et facteur1 sont égales dans tous les
   champs non temporels, dix bornés égaux à l'essai privé retenu. Sur huit24,
   cinq arrivées et trois retours refusés ; huit24 exacts restent refusés.
   Six variations supplémentaires des retours aux facteurs1,5/2 restent toutes
   refusées, budgets inchangés. Windows desktop/contrat domaine et Studio borné
   passent ; launcher3 et deux captures inspectées (lancement/import, pas une
   preuve de clic manuel du nouveau contrôle).
5. **Régressions et mesures** :19/20 benchmarks transférés par identité exacte
   d'exécutables complets de la référence71 ; aucun ancien objet C++ lié à une
   nouvelle ABI de réglage. Seul moteur modifié passe son garde absolu et huit
   rondes contrôlées. Huit catalogues2/16/64/128 aller-retour,41 métriques et
   timings natif/processus passent les gardes existants. Aucun gain CPU de la
   file bornée n'est qualifié. Les builds de référence restent détachés et
   l'IDE ne déclare que main.

## Matrice physique mesurée

Arrivées sur12 ou24 participants ; contrôles natifs, facteur1,25 public,
Linux/Clang22/CPU, mêmes paramètres de scènes et quotas. Le coût d'un refus
n'est pas un objectif réussi.

| Scène | Arrivées exact | Contrôles exact | Arrivées borné | Contrôles borné | Coût préparé borné |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 12 | 690750 | 12 | 220537 | 62.50000325962901 |
| catalog-12-volume-True | 12 | 163975 | 12 | 273689 | 62.90000328049064 |
| catalog-24-volume-False | 0 | 1000000 | 24 | 920890 | 134.83334036543965 |
| catalog-24-volume-True | 0 | 1000000 | 0 | 1000000 | 0.0 |
| catalog-24-volume-False-mixed | 0 | 1000000 | 24 | 544321 | 146.3500076327473 |
| catalog-24-volume-False-order | 0 | 1000000 | 24 | 870307 | 134.35000700689852 |
| catalog-24-volume-False-transform | 0 | 1000000 | 24 | 853290 | 134.83334036543965 |
| catalog-24-volume-True-mixed | 0 | 1000000 | 24 | 556050 | 147.05000766925514 |
| catalog-24-volume-True-order | 0 | 1000000 | 0 | 1000000 | 0.0 |
| catalog-24-volume-True-transform | 0 | 1000000 | 0 | 1000000 | 0.0 |

![Quatre premiers grands cas](large-matrix-1.png)
![Quatre autres grands cas](large-matrix-2.png)

Bleu :arrivée vérifiée ; rouge :refus au quota. Échelle commune0–1230000
contrôles dans les deux images, valeur mesurée et nombre d'arrivées sur chaque
barre. Le changement d'objectif est affiché ; aucun verdict temporel du focal.

## Refus et limites retenus

Les premiers builds refusés (include interne, promotion double), enregistrement
sans facteur, lint/imports C/Studio, compteur de boucle flottant, defaults et
Spotless restent archivés. La tentative de référence issue d'une source mixte
a été refusée par SHA avant utilisation. Le garde final du premier producteur
de replay a refusé le checkout modifié pendant la campagne (format Java et
centralisation équivalente des defaults) ; ses49 contrôles étaient terminés.
L'ajout final du contrôle d'environnement flottant change les binaires ;les49
replays et six variantes de retours sont donc exécutés de nouveau sur la version
finale, avec un garde de source stable passant. Scopes CBS/Recast/C-Java-publication,
Studio Windows, quatre builds numériques, revue stricte et benchmarks/catalogues
contrôlés sont également revalidés. Les anciens gardes rouges restent archivés.
Le nouveau contrat public comporte sa documentation et rejoint la liste explicite
du garde des stratégies. Le garde global Doxygen reste rouge sur12 anciens en-têtes,
tous déjà non documentés dans HEAD ;diagnostic conservé sous LINT-002, pas de
qualification globale de documentation.

Cette implantation est un focal guidé par coût, distinct d'EECBS et de ses
estimations apprises/recherches bas niveau. Les sources primaires ont été
relues :[Li/Ruml/Koenig, AAAI2021](https://ojs.aaai.org/index.php/AAAI/article/view/17466)
et [implémentation des auteurs](https://github.com/Jiaoyang-Li/EECBS).
Leur garantie/temps ne sont pas transférés aux corps continus de RGN.

Prochaine action :mesurer le guidage des conflits sur les trois retours,
réutiliser les observations payées via un contrat de valeur et comparer au
guidage de coût sans activer un essai non qualifié. Ground/modèles mixtes hors
du corpus, GPU, streaming, audit transversal ARCH-001, autres plateformes et
sessions GUI longues restent ouverts.11 tickets actifs, aucune perfection
universelle ni qualification globale annoncée.

## Reproduction et intégrité

`evidence.zip` conserve sources, producteurs, configurations, logs, JUnit,
scènes/reports/snapshots, références SHA, timings et refus. `manifest.json`
donne le SHA de chaque entrée et de l'archive ; CRC et SHA relus sous Linux
puis Windows avant intégration. Les commandes exactes sont dans les reçus.
Voir [contrat public](../../../../docs/physical_cbs.md),
[boucle de développement](../../../../tools/test/DEVELOPMENT.md) et
[protocole de régression](../../../../tools/test/NATIVE_REGRESSION.md).
