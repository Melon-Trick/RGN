# Objectif RGN

## Tâche courante — Streaming automatique et budget par frame

U07, U08, U10, U11, U18 et U25. La [résidence géométrique](docs/navigation.md#regional-geometry-residence)
mutualise le détail Ground et Volume sous quota. Le [raffinement régional](docs/navigation.md#regional-detail-observation)
expose la révision du détail qu'il attend. Le [plan](docs/navigation.md#regional-streaming-plan)
demande le regroupement des demandes et le préchargement automatique avec
un budget de soumission et de publication par frame.

Reprendre les baux et les réservations existants. Séparer la recherche d'un
détail résident, la réservation avant soumission et la publication après
construction. L'exécuteur est fourni par l'hôte. Chaque travail possède sa
révision et ses ressources privées bornées, sans partager un WorkBudget
ni solliciter un callback hôte dont le contrat est limité au propriétaire.
La réception transfère le détail immuable et la durée de vie de sa mémoire
au cache. La décision de publication, les échéances et l'avancement des
requêtes restent sur le propriétaire. La somme des enveloppes en vol reste
bornée avant et après transfert. La fin de travail d'une ancienne demande
est isolée même si une nouvelle demande porte la même région.
[LCM, file et budgets par frame](https://lcmnav3d.github.io/settings.html) ·
[Epic, concurrence de génération](https://dev.epicgames.com/documentation/unreal-engine/navigation-mesh-settings-in-the-unreal-engine-project-settings) ·
[C++ Core Guidelines, transfert de données entre threads](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#cp31-pass-small-amounts-of-data-between-threads-by-value) ·
[Paper, snapshots de chunks](https://jd.papermc.io/paper/26.1.2/org/bukkit/ChunkSnapshot.html).

La priorité donne la première place au détail actuellement attendu. Le
préchargement suit les régions du corridor selon l'horizon configuré.
L'appelant conduit l'avance par frame et fixe demandes, publications et
travail admis. Conserver les requêtes non servies sous un plafond commun
de file et rendre la saturation observable. Une recherche purement
synchrone reste la référence A/B. Un thread interne obligatoire
élargirait l'ownership et compliquerait les hôtes à exécution imposée.
Un préchargement par simple distance peut charger des régions absentes
du corridor. La politique de file sera choisie avec ses coûts explicites
et la mesure de l'accès prioritaire sous pression.
[LCM, préchargement de corridor](https://lcmnav3d.github.io/settings.html) ·
[Epic, streaming de données de navigation](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh) ·
[Detour, mises à jour progressives](https://recastnav.com/classdtTileCache.html).

Prochaine action. Définir le contrat de réservation et de reprise du cache
autour de sa composition et un exécuteur déterministe de banc. Tester
demande unique multi-agent, priorité avec plafond par frame, réponse en
retard ou annulée, saturation avec baux actifs et fermeture. Rejouer avec
de vrais workers dans le même périmètre. Mesurer attente, p95 du passage
propriétaire, travaux uniques, octets résidents et réservations. Les
révisions physiques et l'admission détaillée restent suivies au lot suivant.

U30 et les solveurs Theta* et Lazy Theta* restent dans [remaining.md](remaining.md).
Le périmètre d'intervention reste RGN.
