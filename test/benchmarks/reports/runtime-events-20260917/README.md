# Événements runtime — Windows ARM64, 17 septembre 2026

Contrats `events-api` et `c-api` : 2/2. Suite Java FFM, Spotless/Javadoc, parité
188 fonctions / 7 configurations et clang-tidy des quatre unités passent.
Couverture : trois payloads natifs, phases réelles scheduler/registre, génération
des handles, ordre de publication, éviction bornée et compteurs de pertes, drain
nul/partiel/invalide, maintien du producteur après fermeture du handle de stream.

Les erreurs de compilation et de lint initiales restent dans `evidence.zip`,
ainsi que le test non exécuté avant création de son binaire. Manifeste SHA-256
et CRC vérifiés. Ce lot ciblé ne revendique pas de preuve temporelle ni Linux.
