# PLAN-001 / PUB-001 — Résidence adaptative, 22 septembre 2026

Parent : `20acde62`. Windows/Linux ARM64, Release.
[API, exemples et limites](../../../../docs/terrain_residency.md).

Volume et Surface partagent l'anticipation par vitesse, le classement des intérêts,
les pins de corridors, le biais de conservation/coût de reconstruction et la
sélection des victimes sous quotas. Les réglages sont opt-in ; le comportement
historique reste celui par défaut. Un remplacement refusé préserve les victimes
envisagées. Le loader natif Surface intercepte désormais les exceptions comme
Volume et comptabilise son refus sans interrompre les admissions suivantes.
Les six nouvelles entrées ABI 1.69 et les configurations Java utilisent ces
mêmes décisions natives.

## Résultats

- Windows : **156/157** lors de la première suite fonctionnelle. Le garde des
  valeurs par défaut détectait le nouvel initializer C des hints. Après revue,
  ses deux zéros sont classifiés comme métadonnées neutres (sans pin ni coût
  connu) dans la baseline ; toutes les anciennes entrées sont conservées.
  Le rejeu passe. Les **21/21 benchmarks** historiques passent ensuite en série,
  sans compilation/Java/WSL concurrents. Après ajout du test d'injection et correction
  transactionnelle, la campagne fonctionnelle passe **158/158** ; le dernier rejeu
  ciblé passe **7/7**. Avec les 21 benchmarks, **179 tests distincts** sont validés.
- Linux : **9/9**, puis confirmation des dernières sources **9/9** : résidence,
  trois nouveaux corpus de résidence, trois corpus Ground historiques et deux
  contrats ABI streaming. Le test d'injection porte la suite à **10/10**, réussie.
  Cela ne constitue pas une campagne Linux globale.
- Java : suites complètes réussies sur profils natifs complet et minimal,
  dont anticipation, pins, libération, quotas et provider conservé après éviction.
  Profil minimal natif final : **3/3**, résidence, injection et exports.
- Clang-tidy : **10 unités, zéro diagnostic** après ajout des includes directs et
  méthodes de fixture rendues const. Le premier rapport reste dans l'archive.
- AST : **1 249 fichiers, 7 336 méthodes, 141 fichiers avec erreurs de parse** ;
  aucun groupe exact substantiel de production. Les candidats courts/normalisés
  et les limites du parseur restent visibles ; pas de garantie « zéro duplication ».
- Spotless, parité **401 fonctions C / 30 configurations**, layouts ABI,
  générateur, baseline numérique et mappings IDE : réussis. Éditeur recompilé,
  contrats/headless/visuels historiques rejoués, interface non lancée.

Les nouveaux tests natifs couvrent la compatibilité par défaut, refus de deux
remplacements, priorité géographique, protection/libération des pins, coût de
reconstruction, hystérésis de score, prédiction avant/arrière/arrêt, quotas et
entrées invalides. Les 48 scénarios d'admission précédents sont conservés.
Les nouveaux tests externes chargent réellement les meshes Recast `dungeon`,
`nav_test` et `undulating` dans Surface : quatre changements de résident,
terrain modifié sur les deux dernières phases, requêtes dans les deux sens et
comparaison avec un provider fraîchement construit. Les parcours complexes
Ground et leurs lots du précédent rapport sont également rejoués.

## Refus d'allocation pendant un remplacement

La relecture a révélé que le bookkeeping pouvait encore allouer après publication.
Le nouveau test échoue avant correction à l'allocation **23 pour Volume** et
**50 pour Surface** : liste des résidents et monde queryable désynchronisés.
Les deux runtimes préparent désormais le bookkeeping avant publication ; Surface
groupe ajout et retrait des providers dans une transaction du planner existant.
Le stockage temporaire des résidents est réservé au plafond du nombre de résidents.
Le paramètre privé d'ajout direct, devenu inutilisé, est supprimé.

Après correction, **25 refus Volume et 50 refus Surface** sont injectés un à un
sur les allocations scalaires ordinaires de la transaction ; chaque état est
cohérent et la reprise réussit. Ce balayage n'intercepte pas toutes les familles
d'allocations du système et ne clôt pas PUB-001 ni le plafond mémoire global.

## Preuves et portée

[Archive avec manifeste SHA-256](evidence.zip) : sources, patch, scripts,
journaux natifs/Java/Linux, échecs initiaux, XML CTest, lint et audit AST.
[Image de régression native](obstacle-3d.png) : mur, marge et réouverture ; il
s'agit du contrôle visuel historique, pas d'une visualisation de prédiction.

Les 21 benchmarks ne constituent pas une mesure de gain de cette nouvelle
politique, ni un comparatif apparié de débit des évictions. Aucun gain général
n'est annoncé. La pression peut trier les résidents pour chaque candidat ; les
admissions sans remplacement n'en recalculent pas la somme des octets ni les
victimes. REG-002 et l'horloge WSL restent ouverts.

La prédiction est une boîte balayée conservative, les coûts sont fournis par
l'hôte et les pins se libèrent explicitement. Les budgets comptent les estimations
résidentes ; ils ne bornent pas les allocations transitoires ni les anciennes
captures retenues. Le cache de build Ground, leases automatiques de corridors,
contrôles/persistance éditeur et mesures de charge restent à raccorder. Congestion,
réservations espace-temps, LPA*/D* Lite, flow fields, formations, MAPF/CBS, carving
et GPU restent ouverts dans PLAN-001.
