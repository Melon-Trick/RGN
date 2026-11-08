# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T137 — Partager la topologie locale Ground entre repères distincts

### Contexte et exigences

[T136](docs/studio.md#studio-equivalent-regional-detail) retire la
reconstruction de la dernière fenêtre. Le parcours Ground de huit
corps sur 32 passages consomme encore 32 001 756 crédits. Le quota
standard de 30 millions s'arrête après 29 passages. Chaque région
précédente construit encore un mesh complet. U07–U09 demandent
un coût et une résidence bornés, avec des contrôles de précision,
de révision et de mouvement conservés.

Une sonde Linux mesure 40 entrées sur les parcours de 8 et 32
passages. Les 40 possèdent 12 triangles ordonnés et une même
empreinte après passage au repère local. L'édition Ground produit
aussi une entrée à 24 triangles et une autre empreinte dans la
nouvelle époque. L'empreinte est un diagnostic de ce corpus.
L'admission d'un réemploi demandera une égalité exacte.

### P01 — Définir l'identité du calcul topologique

Distinguer les entrées effectives de Recast, la topologie locale
immuable et le contexte de publication par tuile. Mesurer le
coût de préparation, de comparaison et de rétention du témoin.
Conserver la validation des coordonnées, le contrôle d'aller-retour
dans chaque repère, les limites de cellules et les paramètres
effectifs du calcul. Définir un comparateur exact des triangles
orientés, bornes et réglages effectifs dans leur ordre utile.
Une approximation, un nombre de triangles ou une empreinte seuls
n'autorisent aucun partage. Vérifier les différences minimales,
les limites de précision et les éditions.
[Recast, données locales et configuration](https://recastnav.com/group__recast.html) ·
[WG21, égalité de deux séquences](https://eel.is/c++draft/alg.equal) ·
[Bazel, réutilisation à partir des entrées d'une action](https://bazel.build/remote/caching).

### P02 — Comparer un réemploi borné à la construction actuelle

Comparer une topologie partagée derrière des vues qui possèdent
chacune leur repère et leur révision. Rechercher le témoin parmi
les détails Ground déjà résidents du propriétaire courant.
Préparer les offres dans le repère et le monde de la demande.
Vérifier qu'une égalité de topologie ne vaut jamais preuve de
collision, de capacité ou de révision de la source. Le refus
sous quota doit rester explicite. Mesurer les scènes sans
réemploi pour éviter de pénaliser les géométries différentes.
Un cache global de meshes ferait croître la rétention et
compliquerait l'invalidation. La réutilisation d'un mesh monde
ferait perdre l'identité de chaque repère. Une reconstruction
identique reste la référence pour le contrôle de parité.
[Recast, représentation locale](https://recastnav.com/group__recast.html) ·
[WG21, dernière propriété et libération](https://eel.is/c++draft/util.smartptr.shared) ·
[Bazel, correspondance des entrées et des résultats](https://bazel.build/remote/caching) ·
[Kalibera et Jones, mesure comparative](https://kar.kent.ac.uk/33611/).

### Critères de fin

1. Qualifier les entrées équivalentes et différentes, la précision
   des repères, les limites et les refus avec et sans réemploi.
2. Vérifier la topologie, les offres et les preuves physiques sur
   les parcours de 8 et 32 passages, l'édition et des tuiles
   non répétées. Mesurer crédits, allocations, rétention et
   progression sous 30 millions. Garder les contrôles Volume.
3. Rejouer les catégories directes sous Windows et Linux, dont les
   refus, et ASan/UBSan sous Linux. Documenter les limites de
   comparaison, l'identité et la complexité des données conservées.

### Prochaine action

Le builder compare les entrées effectives exactes sous le même
propriétaire mémoire, après validation dans le repère demandé.
Les tableaux de topologie restent immuables et les offres sont
reconstruites. Le témoin peut être omis au quota de travail ou
de mémoire retenue. Le chemin ordinaire ne le conserve pas.
Les 32 passages terminent à 4 646 500 crédits sous le quota
standard, avec 38 réemplois sur les 40 demandes des deux longueurs.
Le quota d'essai de 3,5 millions arrête les huit corps au repos
après 22 passages. Les 51 cas par OS et huit catégories sous
ASan/UBSan passent.
[Résultats, limites, alternatives et preuves](docs/kernel.md#ground-local-topology-reuse).
Après commit et push, reprendre les départs après freinage devant
un voisin autonome, avec pose ou heure modifiée.
