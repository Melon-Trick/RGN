# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T120 — Compléter la composition de steering en C et Java

### Contexte et exigences

[T119](docs/build.md#java-steering-preferences) expose les termes
pondérés et les axes distance, tangente et cap. Pour U04, U05, U06,
U07 et U19, rendre utilisables les variantes restantes de
SteeringComposition dans les bindings. Les services de choix de cible,
les extensions de registre et l'admission physique ont des contrats
distincts et restent à raccorder.

### P01 — Projeter les variants natifs sur le transport existant

Raccorder le mouvement de base, les consignes directes de vitesse,
d'accélération et de freinage, la translation passive et la correction
normale. Exposer les observations angulaires et orbitales requises par
le registre, les réglages de plan et de rendez-vous, et la limite de
vitesse terminale effective. Préserver les unités, la présence de
valeurs nulles, les exclusions entre axes et les époques exactes.

En C, une consigne choisit un variant fermé par une étiquette et des
données typées. En Java, des types distincts représentent les variants.
Les identifiants de stratégies restent des clés de registre. Un record
numérique générique rendrait ambigus les unités et les champs actifs.
Des points d'entrée séparés pour chaque recette dupliqueraient le
transport et empêcheraient de composer les axes dans une évaluation.
Réutiliser le même calcul natif et distinguer toute préférence de
l'admission physique.
[Reynolds, composition et niveaux de contrôle](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[van den Berg et al., préférence et contraintes de vitesse](https://gamma-web.iacs.umd.edu/ORCA/) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Préserver les appels existants et les quotas

Ajouter le transport de composition étendu à l'ABI 3 en conservant
les dispositions C et les signatures Java de T119. Employer un seul
décodage par variante et une seule évaluation native, avec des
données locales ou empruntées pendant l'appel. L'arena Java, la
conversion C++ et le scratch natif restent séparés. L'évolution
directe des records C exposerait les anciens appelants à des lectures
au-delà de leurs données. Un chemin d'évaluation parallèle ferait
diverger les résultats et leur comptabilité. Voir les trois sources de
P01.

### P03 — Partager le préfixe et les observations

Le record C étendu contient le record d'axes de T119, auquel il
ajoute les entrées et réglages propres aux nouvelles variantes.
L'ancien et le nouveau point d'entrée passent par le même décodage
d'axes et le même builder. Le rapport étendu réutilise le rapport
commun et ajoute la translation passive et le plafond terminal avec
sa présence. Java conserve le rapport et l'API initiaux.

La consigne C utilise une union à membres typés et un tag explicite.
Le tag invalide est refusé avant lecture du membre. En Java, le
binding généré écrit le seul membre porté par le type de consigne.
Le stockage natif temporaire est constant pour une composition.
Les clés restent empruntées et comptées dans le grant. Étendre la
structure existante en place ou laisser Java interpréter les axes
fragiliserait respectivement l'ABI et la parité. Voir P01 pour les
sources et P02 pour les limites de durée de vie.

### Critères de fin

1. Qualifier les consignes directes et passives avec le cap, les limites
   et les diagnostics natifs.
2. Qualifier la correction normale et les entrées de cap supplémentaires
   avec les repères et époques de l'hôte.
3. Vérifier les orbites, leurs variantes et les observations cinématiques
   avancées en C et Java, avec les mêmes préférences que le builder.
4. Vérifier les variants et combinaisons invalides, les données
   périmées, les plafonds et les anciens appels de T119.
5. Rejouer les contrats directs et le paquet applicable sur leurs
   plateformes. Documenter la frontière de parité atteinte.

### Prochaine action

Les contrats étendus, leurs régressions et le paquet Windows passent.
Publier le lot et remplacer le bloc par la tâche suivante.
[Bilan de réalisation](docs/build.md#java-steering-extended).
