# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T19e : qualification de la navigation régionale à grande échelle

### Contexte et exigences

U07–U09 demandent une navigation sobre sur de longues distances et des
mesures reproductibles. Le [raffinement T19d](docs/kernel.md#regional-route-repair)
choisit et exécute une suite de fenêtres puis recalcule après un refus
local établi. Le corpus mesure actuellement 4 et 12 fenêtres de 16 unités.
Il conserve le détail physique de deux fenêtres au plus. Le chemin
abstrait est borné par la requête et sa taille suit le nombre d'étapes.
Les exigences de précision, de changement de domaine et de disponibilité
à grande distance restent à vérifier.

### Travail et critères de fin

1. Étendre le banc régional existant à plusieurs distances et séparer
   le travail de sélection, le chargement, la préparation, la conduite
   du mouvement et le recalcul. Garder la résolution et les plafonds
   comparables. Mesurer les pics et octets retenus du trajet abstrait
   et du détail physique, et le retour des ressources sur échec.
2. Tester des repères éloignés avec des cas représentables et des cas
   hors tolérance explicite. Vérifier le transport de l'état complet,
   la garde de précision et le franchissement observé. Qualifier le
   raccord Ground–Volume natif dans le même parcours régional.
3. Exercer la couverture partielle ou une révision au loin en cours
   de trajet. Distinguer un préfixe physiquement confirmé, un itinéraire
   abstrait disponible et une arrivée observée. Respecter le permis et
   le repli de l'autorité active si la suite devient indisponible.
4. Qualifier trois à cinq catégories ciblées Windows, Linux et
   ASan/UBSan. Capturer un profil CPU opté avec FlameGraph, dans un
   répertoire existant et sous une limite de taille. Comparer les
   mesures répétées avant de proposer une optimisation. Publier les
   distances, budgets, précision et limites réellement vérifiés.

### Sources à confronter

- Les tuiles Detour donnent un précédent pour les identités locales et
  la géométrie résidente. RGN doit qualifier ses propres raccords
  physiques. [Detour](https://recastnav.com/DetourNavMesh_8h_source.html).
- VDB distingue les repères d'index et du monde. Ce découpage motive
  des comparaisons à résolution locale constante.
  [Museth, VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf).
- L'espacement des flottants croît avec leur magnitude. Le seuil de
  précision appartient aux données de l'essai, avec vérification
  d'aller-retour. [Goldberg](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html).
- Les piles échantillonnées indiquent où le CPU passe du temps. Leurs
  poids restent distincts des crédits d'opération et des octets alloués.
  [Gregg, Flame Graphs](https://www.brendangregg.com/flamegraphs.html),
  [perf record](https://man7.org/linux/man-pages/man1/perf-record.1.html).

### Prochaine action

Auditer les compteurs et les plafonds des bancs D85 et D93. Définir
les longueurs de comparaison, le plafond du trajet abstrait et les
cas de précision avant de mesurer les parcours régionaux plus longs.
