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
  [perf record](https://man7.org/linux/man-pages/man1/perf-record.1.html),
  [Google Benchmark, répétitions](https://google.github.io/benchmark/user_guide.html#benchmark_repetitionscount-benchmark_repetitions).

### P01 — Comparer les portées à résolution fixe et éprouver les repères

Le même banc D93 traverse 12, 32 et 128 fenêtres de 16 unités, pour
des déplacements longitudinaux de 188, 508 et 2 044 unités jusqu'à
l'ancre intérieure. Ground garde le raster de 0,5 et Volume la
profondeur 3. Les trois longueurs partagent le plafond régional de
1 Mio, un plafond abstrait de 256 états, 512 entrées et 1 Mio et un
budget cumulé de 120 millions de crédits. Ce sont des paramètres
d'essai. La copie du chemin reste bornée par le plafond d'états.

Le compteur de chargement mesure le fournisseur natif. La préparation
mesure la résolution, l'assemblage de la fenêtre, le solveur physique
et la validation du guide. La sélection abstraite inclut la copie du
chemin. La conduite mesure admission, propositions et reçus. Un refus
suivi d'une nouvelle sélection est compté à part. La somme est comparée
au budget consommé. Les pics régionaux et abstraits sont mesurés séparément.

La translation lointaine dépasse la précision à l'unité du binaire32,
avec une tolérance explicite de 1e-7 en aller-retour binaire64. Un
repère vertical à 2^55 perd la hauteur de l'ancre et doit refuser le
chargement sans conserver de région. Un changement d'échelle local
ou un grand repère dans Recast aurait mêlé la portée et la résolution.
Le précédent tuilé de Detour, les repères de VDB et l'espacement des
flottants décrit par Goldberg motivent les deux axes de mesure.
[Detour](https://recastnav.com/DetourNavMesh_8h_source.html),
[Museth, VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf),
[Goldberg](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html).

### Validation de P01

[D95](docs/kernel.md#regional-route-scale) mesure 188, 508 et 2 044
unités et attribue tous les crédits aux étapes. Le pic PMR physique
reste à 93 888 octets Ground et 12 136 Volume. La copie du chemin
grandit de 416 à 4 128 octets. La grande translation est franchie sur
les deux domaines et le cas hors tolérance restitue les régions.
Les 26 tests ciblés passent sur Windows et Linux, et quatre nouvelles
catégories sous ASan/UBSan. Trois répétitions par portée et un profil
Ground à 128 fenêtres sont consignés. La préparation physique domine
les piles CPU Ground sur cette capture, alors que le chargement domine
les crédits.

### P02 — Relais entre domaines et perte de couverture après un préfixe confirmé

Le parcours mixte reprend les deux plateformes et le volume natifs de
D79. Une fenêtre monte et traverse le volume, la suivante atterrit et
rejoint le but Ground. Elles partagent l'ancre en vol, sa vitesse
verticale et le même propriétaire physique. Le fournisseur emprunte les
données natives immuables de ce banc. Les pics de chargement restent
qualifiés séparément par P01. L'hôte réserve un freinage vertical
jusqu'au maintien en vol avant de confirmer la frontière.

Le banc longitudinal perd la région exclusive de la fenêtre suivante
après 32 passages confirmés sur les 128 fenêtres visées. Le fournisseur répond `missingData`
sans charger une troisième fenêtre. La topologie publie une couverture
partielle et périme l'ancien itinéraire. L'hôte révoque le permis, refuse
le transfert et exécute le freinage réservé. Le préfixe reste observé et
aucune arrivée n'est publiée. Un arrêt instantané aurait ignoré la vitesse
et la disponibilité de la branche de repli. Changer de propriétaire au
passage aurait séparé observation et autorité. Les modes physiques, la
réserve d'un arrêt sûr et la confirmation des effets motivent le banc.
[LaValle, §7.3](https://lavalle.pl/planning/ch7.pdf),
[Fraichard et Asama](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf),
[RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

### Validation de P02

[D96](docs/kernel.md#regional-mixed-coverage) atteint le support final
sous la même autorité. Le refus d'atterrissage rend un maintien observé.
Sur l'itinéraire de 128 fenêtres, la couverture perdue après 32 passages
rend `missingData` et le corps s'arrête à 512,5 unités sans arrivée.
Les 22 tests ciblés passent sous Windows et Linux et les trois nouvelles
catégories sous ASan/UBSan. P01 et P02 qualifient le corpus T19e.

### Prochaine action

Consigner la clôture de T19e et reprendre le choix des créneaux de
coordination sur les contrats d'admission et de mouvement existants.
