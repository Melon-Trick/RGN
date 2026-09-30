# Refus de projection à 128 agents — diagnostic conservé

Base `6f74fe68`, Windows ARM64 Release. Scène issue du contrat existant
`crowd_routes_tests` : Ground, D* Lite, destination commune de rayon 10 m,
128 corps de rayon 0,3 m sur le cercle initial de rayon 20 m.

Le premier refus est l'admission de capacité : 128 agents pour un maximum de 64.
Avec maximumAgents=128, sans autre changement, le runner refuse le pas à 2,5 s :
prévision à 8 192 pas épuisée et solveur physique de l'agent 16 épuisé. Une sonde
à 4 096 itérations physiques au lieu de 512 refuse exactement au même instant.
Ces sondes ne modifient ni les valeurs par défaut ni les seuils de régression.

Le rapport JSON expose maintenant séparément `last.forecast_status` (PathStatus
natif) et `last.reactive` (statut, agent, itérations). Il faut toujours lire
`last.admission` pour savoir si un mouvement a effectivement été publié.
Le contrat headless passe avec ces champs ; clang-tidy passe sur le sérialiseur.

La capture temporaire de huit systèmes de contraintes est conservée. Une sonde
géométrique 2D trouve des points admissibles pour les contraintes originales,
alors que leur intérieur resserré utilisé par la projection est vide. Ce constat
explique pourquoi augmenter le nombre d'itérations ne suffit pas ; il ne prouve
pas encore une trajectoire complète, ni une vitesse float certifiée en natif.
La sonde instrumentée a été retirée des sources avant commit.

Le [lot suivant](../narrow-projection-20260930/README.md) corrige ce premier
défaut de marge ; il conserve le nouveau refus de continuation au pas suivant.

Les entrées, rapports, systèmes capturés et contrôles figurent dans l'archive,
avec empreintes dans `manifest.json`. Ces captures initiales restent inchangées.
