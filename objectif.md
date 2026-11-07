# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T88 — Définir l'enveloppe mesurée de la première tranche

### Contexte et exigences

U07 à U09 et la section 5 du [cahier des charges](cahier_des_charges.md#5-ressources-mesures-et-critères-dacceptation)
demandent une navigation sobre, des parcours lointains et un profilage
reproductible. Le [backlog](remaining.md) demande des objectifs mesurables
de travail, de mémoire, de latence, de précision et d'échelle multi-agent.
Les [seuils T63](docs/kernel.md#reference-performance-thresholds)
couvrent déjà une partie des bancs. La
[coordination mixte T87](docs/studio.md#studio-staggered-mixed-calendar)
ajoute un départ commun, des jonctions décalées et un maintien terminal.
Il faut relier ces résultats à des limites vérifiables par usage.

### P01 — Un corpus borné et des indicateurs par propriétaire

Partir des bancs existants. Couvrir la préparation Ground et Volume,
le passage mixte avec deux corps, et un parcours régional dont la
distance et la population varient. Distinguer travail, mémoire du
monde, données partagées, fenêtre par corps et mémoire de transaction.
Relier chaque mesure au verdict physique, à la précision vérifiée et
à son corpus. Rejouer les refus de quota ou de couverture pertinents.
Établir les limites de régression à partir des compteurs déterministes
et des plafonds de ressources observés. Documenter les dimensions et
capacités couvertes.

### P02 — Mesures répétées et capture CPU séparée

Pour le temps CPU et la latence, comparer les mêmes entrées, réglages,
type de compilation et hôte. Séparer répétitions hors instrumentation
et collecte de piles. Conserver la dispersion et les commandes. Produire
un FlameGraph borné sur un cas représentatif assez long. Conserver
uniquement les preuves compactes et enlever les temporaires de collecte.
Une comparaison par débit global masquerait les pics par propriétaire.
Un seuil universel en millisecondes dépendrait du matériel et du
profil. La capture identifie où le CPU travaille. Les mesures répétées
établissent les coûts observés.
[Kalibera et Jones, répétitions et variabilité](https://kar.kent.ac.uk/33611/) ·
[Google Benchmark, mesure et agrégats](https://github.com/google/benchmark/blob/main/docs/user_guide.md) ·
[Gregg, interprétation des FlameGraphs](https://www.brendangregg.com/flamegraphs.html)

### Critères de fin

1. Le corpus, les versions, le domaine et les tailles d'entrée sont
   reproductibles et rattachés aux verdicts physiques des bancs.
2. Travail, mémoire, CPU, latence, échelle et précision disposent
   de résultats ou de limites chiffrées dans ce périmètre.
3. Les refus de ressources restent explicites. Les plafonds retenus
   et les mesures sensibles à l'hôte sont distingués.
4. Le profil CPU est borné et documenté. Les compteurs et les
   répétitions reposent sur la même version des exécutables.

### Validation et prochaine action

Les quatre catégories du corpus sont mesurées sur les deux arbres
Debug x64 existants. Les compteurs de travail et d'octets concordent
entre plateformes. Les plafonds mixte, les seuils T63 et les limites
du banc régional portent sur des compteurs déterministes. La latence
et le CPU sont caractérisés par plateforme.

Les 18 CTests ciblés passent sur chacun des deux OS. Deux bancs
instrumentés passent sous ASan et UBSan Linux. La capture mixte
compte 1 051 échantillons et le paquet de preuve occupe 61 419
octets, sans traces brutes. [Résultats](docs/kernel.md#measured-navigation-envelope)

Archiver la tâche et ouvrir l'essai de réduction du coût des bornes
de trajectoire identifié par le profil.
