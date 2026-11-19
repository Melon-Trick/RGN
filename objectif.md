# Objectif RGN

## Tâche courante — Streaming régional, référence et demande de détail

U07, U08, U09, U10 et U18. Le [plan de streaming](docs/navigation.md#regional-streaming-plan)
porte la liste des lots et des extensions. Mesurer le chargement actuel et
observer la demande qui bloque le raffinement, avant d'ajouter un cache
ou un exécuteur.

Le fournisseur régional reste synchrone sur son thread propriétaire.
La topologie connaît les ancrages, ports et révisions avant le chargement.
Le banc Ground de 128 fenêtres attribue 70 840 530 de ses 85 739 840 crédits
au chargement. Ces crédits mesurent le travail et orientent le chronométrage.
Rejouer la référence Ground et Volume avec l'hôte déterministe existant ou
un petit adaptateur de banc lorsque la latence doit être injectée. Mesurer
sur les mêmes parcours et séparer temps de chargement, temps du propriétaire
et durée d'attente des agents.
[Contrat régional](modules/rgn-kernel/include/rgn/planning/regional_movement.h) ·
[Référence U07](docs/kernel.md#u07-performance-qualification) ·
[Google Benchmark, protocole de mesure](https://google.github.io/benchmark/user_guide.html).

Chercher d'abord si un rapport existant permet à l'appelant d'identifier la
région et la révision attendues. Ajouter une observation au point où le
raffinement les connaît seulement s'il manque cette information. L'appelant
doit pouvoir distinguer détail absent, détail périmé et refus par quota.
Une notification optionnelle à chaque consultation créerait du bruit sur
les parcours chauds. Une détection par distance pourrait précharger des
régions que le corridor n'emprunte jamais. Préférer le fait observé par
le planificateur et garder sa projection légère. La demande reste distincte
des preuves du monde courant et des autorisations d'exécution.
[LCM, préchargement de corridor](https://lcmnav3d.github.io/settings.html) ·
[Epic, chargement et déchargement par tuiles](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh) ·
[Recast, opérations sur le cache de tuiles](https://recastnav.com/classdtTileCache.html).

Point de départ vérifié sur Windows x64 Release avec la cible existante
`rgn.native-regional-contracts`. Les cinq contrats CTest `availability-ground`,
`availability-volume`, `availability-refusals`, `scale-ground` et `scale-volume`
passent. Ce contrôle reproduit les contrats synchrones avant la mesure A/B.

Valider les catégories résident, détail indisponible puis disponible,
révision périmée et plafond de travail sur un banc déterministe. Vérifier
la continuité du préfixe et l'absence de travail hôte ajouté sur le parcours
résident. Consigner les compteurs, la médiane et le p95, la dispersion et
les mesures mémoire. Vérifier les exécutables et les arbres disponibles via
les scopes de [test ciblé](tools/test/DEVELOPMENT.md). Fixer le protocole A/B
avant d'implémenter la résidence partagée. Conserver la reproduction et les
résultats dans docs, puis avancer le contexte actif au lot suivant.

U30 et les cibles du JAR Maven Local restent suivis par la
[matrice native](docs/build.md#native-platform-matrix) et [remaining.md](remaining.md).
Indra reste hors du périmètre d'intervention.
