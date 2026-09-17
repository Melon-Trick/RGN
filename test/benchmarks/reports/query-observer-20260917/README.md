# Observateurs retenus — Windows ARM64, 17 septembre 2026

19/19 contrats C/ABI/plugins ciblés et suite Java FFM passent. Parité :
180 fonctions, 7 configurations. Spotless/Javadoc et clang-tidy de l'adaptateur
et de sa régression passent. Cinq algorithmes Volume, aller/retour, ancien préfixe,
fermeture du handle depuis un callback C, rétention asynchrone Java, échec du
callback, fermeture réentrante et mauvais SDK couverts.

Les premières erreurs de compilation/test/lint sont conservées. Une édition de
liens a rencontré la DLL verrouillée par notre suite Java concomitante ; elle
passe après la fin de cette suite. Ce lot ciblé ne revendique pas de campagne
globale, de mesure de performance ni de validation Linux.

[Contrat](../../../../docs/query_observers.md). Les journaux et JUnit sont dans
`evidence.zip`, avec manifeste SHA-256 vérifié à la création.
