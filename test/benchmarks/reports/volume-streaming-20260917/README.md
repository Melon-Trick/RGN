# Loaders Volume — Windows ARM64, 17 septembre 2026

Contrat natif `streaming-api`, suite Java complète incluant `JavaStreamingTest`,
layouts, Spotless/Javadoc, contrôle de parité 206 fonctions / 8 configurations
et deux unités clang-tidy. Les journaux incluent les diagnostics initiaux et
leurs corrections ; manifeste SHA-256 et CRC conservés dans `evidence.zip`.

Cas couverts : callback retenu/libéré, fermeture des volumes/chunks après
complétion, mutations et fermeture réentrantes refusées, demande échappée,
chargement/déchargement et hystérésis, compteurs/événements natifs, chargement
dupliqué invalide, erreur de loader suivie d'une reprise, et snapshot utilisable
après déchargement puis destruction du système.

Ce lot ciblé ne prétend pas valider Linux/macOS, les archives, les frontières
générées ni un plafond de mémoire processus. Les campagnes globales restent
distinctes des preuves de ce port hôte.
