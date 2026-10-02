# Bornes CBS et départs déjà contraints — 2 octobre 2026

Une route fixée peut déjà avoir un départ minimal imposé par les autres contraintes.
L’estimation précédente repartait du minimum unaire initial. Le cache distingue
maintenant les options `(route, départ minimal)` avec le contrat commun `CbsOption`.
Il conserve la séparation des valeurs exactes et partielles plafonnées.

Le matching glouton de paires peut changer quand une estimation locale augmente.
La borne finale garde donc **le maximum de l’ancienne estimation et de la nouvelle**,
et ne réduit jamais l’ancienne borne. Les routes encore libres conservent leurs
minima unaires ; aucune contrainte d’un autre choix de route ne leur est imposée.
Aucun mode public ajouté : mêmes contrats C++/C/Java et Studio.

## Vérification

- Sonde sur les anciens headers : borne **8**, contre optimum exhaustif **11**.
  Nouvelle borne : **11**. Ce garde de force heuristique échoue avant le changement ;
  l’ancienne borne était admissible, mais trop faible.
- **36** paires de minima comparées aux départs exhaustifs ; retour à une branche
  non contrainte après une branche contrainte, pour vérifier l’isolation du cache.
- **16/16** CBS/Recast, **34/34** coordination et Java/Spotless/Javadoc,
  **3/3** suites Studio, dont 76/76 arrivées ; **21/21** benchmarks historiques.
- Clang-tidy sans diagnostic propre au projet ; aucun nouveau groupe substantiel
  de duplication AST ni nouveau fichier en erreur de parse.
- Les huit CSV physiques Recast sont identiques au lot spatial précédent :
  empreintes conservées dans `recast-tracks.json` de l’archive, sans recopier les CSV.

## Mesures et limites

- Undulating 16, aller : **7 820 800 → 7 602 740 expansions**, 1 605 → 1 420 admissions.
- Retour : **1 578 407 → 1 610 316 expansions**. Ce coût supplémentaire est conservé
  dans les résultats ; aucun seuil n’est modifié. Les deux directions passent leur
  budget initial et produisent les mêmes mouvements. Le temps du corpus complet
  observé n’est pas un benchmark isolé de vitesse.
- Croisement Studio : **20 575 → 20 545 expansions**, mêmes traces. Huit alternances
  contre `544e743f`, avec contrôle de référence : **1 088,72 → 1 085,48 ms** ;
  non-régression validée, sans gain de temps significatif revendiqué.
- Le cache plus précis fait passer le pic de recherche de **957 224 à 1 022 760 octets**
  sur ce croisement. Les budgets d’admission restent inchangés.
- Catalogues Volume 12/24 : toujours refusés à **1 000 000 expansions**,
  356/11 admissions. Les neuf blocages Ground restent ouverts. **PLAN-001 non clos.**

## Essais écartés

La priorité au conflit de plus forte borne et la résolution par groupes indépendants
n’ont pas débloqué les catalogues. Le garde historique du nombre exact d’admissions
change avec les groupes (16 au lieu de 9) ; il n’a pas été relâché et le prototype
n’est pas livré. Une sonde de diagnostic à 16 millions d’expansions atteint encore
son plafond ; ce budget élargi n’est jamais compté comme validation de la scène.
La première variante des minima augmentait le coût d’Undulating à 9 615 513
expansions : elle est remplacée par la combinaison dominante décrite ci-dessus.

La piste des groupes provient de [Standley, Independence Detection](https://trevorstandley.com/papers/ID_for_MAPP.pdf).
Son adaptation continue reste expérimentale ; elle n’ajoute aucun algorithme livré.
Les prototypes et résultats négatifs sont archivés pour éviter de répéter ces essais.

Rejeu accepté : `python tools/test/development.py --scope cbs-bounds --build build/Windows/native-dev`,
puis `cbs-scale`, `coordination` et `formation-routing`. `build_reference.py` et
`benchmark.py` de l’archive décrivent le comparatif contrôlé ; le manifeste couvre
chaque artefact conservé. La [preuve visuelle précédente](../cbs-spatial-20261002/proof.png)
représente les mêmes trajectoires du croisement.
