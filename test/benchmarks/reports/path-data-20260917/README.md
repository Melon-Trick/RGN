# Path complet — Windows ARM64, 17 septembre 2026

Contrat natif `path-data` accepté. Suite Java complète avec `JavaPathDataTest`,
layouts natifs, Spotless/Javadoc, parité 191 fonctions / 7 configurations et
deux unités clang-tidy acceptés. Journaux initiaux et corrigés conservés dans
`evidence.zip` avec manifeste SHA-256 vérifié.

La couverture comprend un chemin réellement généré par la recherche volumique,
une valeur Java contenant chaque famille de données, les identifiants 64 bits,
les dégagements infinis, les vues partageant un snapshot, les plages de cellules,
la fermeture de la source et les refus transactionnels de données invalides.
Les buffers FFM sont copiés avant libération du propriétaire natif.

Ce lot ciblé n'est ni une certification physique, ni une campagne comparative
de performances, ni une validation Linux/macOS. Les loaders/archives et le
consommateur de modèles physiques de l'éditeur restent dans ARCH-001.
