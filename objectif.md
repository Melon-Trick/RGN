# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T19a : référence très longue distance sous quotas

### Contexte et exigences

Le cahier des charges demande la navigation sur de très longues distances
avec des budgets explicites et peu de mémoire. [D83](docs/studio.md#studio-mixed-journey)
et [D84](docs/studio.md#studio-mixed-resume) qualifient les parcours mixtes
locaux et la reprise. Les origines translatées qualifient le repère, tandis
que les parcours existants couvrent des distances courtes. La prochaine
tranche doit mesurer les vrais coûts d'une route qui traverse un grand monde
et déterminer le premier point d'extension du noyau commun.

### Travail et critères de fin

1. Auditer le coût de construction, les états, les propositions, le contrôle
   physique et la rétention du chemin dans Ground et Volume. Séparer la
   géométrie partagée, les allocations par requête et les sorties de preuve.
2. Construire un corpus déterministe Ground et Volume avec une distance
   réelle croissante, des détours, des points de raccord mesurables et un
   oracle indépendant du résultat. Conserver la densité locale, la précision
   et les unités déclarées pour interpréter les coûts. Mesurer crédits,
   états, mémoire résidente et pic par étape, avec temps de référence
   répétables et profil FlameGraph opté si le coût le justifie.
3. Mesurer les ruptures de couverture et les limites de travail/mémoire
   séparément d'une absence de chemin. Comparer ensuite un graphe monolithique,
   des tuiles reliées par ports et une recherche hiérarchique avec raffinement
   physique. Documenter le compromis sur les résultats et une cible réaliste
   pour l'implémentation suivante, sans présumer d'une stratégie gagnante.
4. Qualifier trois à cinq catégories et les régressions directes sous Windows,
   Linux et ASan/UBSan. Garder les données du corpus déterministes et les
   traces optées bornées dans les arbres de développement existants.

### Sources à confronter

[Botea, Müller et Schaeffer, HPA*](https://www.researchgate.net/profile/Adi-Botea/publication/228785110_Near_optimal_hierarchical_path-finding_HPA/links/09e41508fc2fed9a72000000/Near-optimal-hierarchical-path-finding-HPA.pdf),
[Detour, représentation d'un maillage tuilé](https://recastnav.com/DetourNavMesh_8h_source.html),
[Museth, volumes creux hiérarchiques VDB](https://ken.museth.org/OpenVDB_files/Museth_TOG13.pdf).

### P01 — Une référence monolithique à résolution locale constante

Ground retient N états et C choix, avec O(N*C) vérifications par expansion
avant les coûts de validation. Volume garde sa géométrie creuse séparée
des variantes et reconstruit le voisinage à partir des faces visitées.
La recherche physique conserve ses propres états, file et chemin, puis
réalloue du scratch pour la séquence préparée. Les compteurs natifs et une
ressource PMR d'essai séparent les propriétaires sans déduire le RSS.

Le corpus génère des couloirs avec des portes alternées à espacement fixe.
Ground rasterise les surfaces de support, Volume classe le même couloir
en espace libre. Agrandir la longueur change le nombre de portes et la
profondeur du Volume, en gardant la plus petite cellule à taille fixe.
Les mouvements rest-to-rest suivent des segments validés avec l'empreinte.
Un oracle séparé contrôle le côté de chaque porte au franchissement et une
borne inférieure de longueur. Les tests contrôlent le trajet préparé et
les statuts. Le pilote opté mesure construction, génération, recherche
et préparation avec les compteurs et des temps répétés. Les sorties sont
textuelles et le banc ne crée aucun fichier.

Un couloir ouvert mesurerait surtout le déplacement direct. Changer la
résolution ou seulement l'origine confondrait longueur, précision et coût.
Les portes mesurent des raccords comparables sans figer un graphe de test
à la place des providers. Les tuiles de Detour, les amas de HPA* et la
hiérarchie spatiale de VDB servent de comparaisons après mesure. Ces
approches ne fournissent pas à elles seules le contrôle du corps, la
couverture des liens ou la résidence par requête.

### P02 — Isoler les propositions Ground avant le raffinement longue distance

À 512 unités le cas Ground consomme 8 538 403 crédits de recherche, avec
1 821 états vus et 137 757 balayages. Les piles CPU confirment le coût
conjoint de l'énumération et de la préparation physique. La référence
Volume montre la croissance d'un voisinage local sur son graphe propre.
Indexons d'abord les états Ground, sans changer le modèle physique, les
choix ni le sens des raccords. Une tuile borne la construction locale.
Une hiérarchie réduit les détails explorés au prix d'un contrat de
raffinement et d'une comparaison des ports. La géométrie creuse de
Volume ne borne pas la séquence finale. Les trois approches et leurs
limites sont documentées avec les sources ci-dessus.

### Validation et prochaine action

La [référence D85](docs/kernel.md#long-distance-baseline) conserve la méthode,
les compteurs, les médianes et les profils. Les dix tests ciblés passent sur
chaque OS, les quatre nouveaux sous ASan/UBSan. Formatage et nommage passent.
Ouvrir T19b pour viser au plus la moitié des crédits de recherche Ground à
512, avec la parité des propositions et la même validation physique.
