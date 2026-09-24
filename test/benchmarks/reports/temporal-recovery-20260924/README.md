# PLAN-001 — reprise temporelle des groupes au repos

24 septembre 2026, Windows ARM64 Release. ABI 1.83, 456 fonctions et 42 configurations.
`.delay(true)` expose la recherche de départs différés via C++/C/Java et Studio.
Le même scheduler borné admet les attentes initiales, les corps non participants
et les buts jusqu'à la dernière arrivée possible. Publication atomique ; délais
alignés sur le pas sans dépasser le budget temporel de la table. Aucun corps en
mouvement n'est figé. Studio peut repartir après le freinage d'un conflit.

## Preuves

- Suite Windows **203/203**, minimal **131/131**, ciblée initiale **9/9**.
- Java réel FFM, Gradle build/publication et garde de parité passent ; préfixes
  ABI 48/56 octets acceptés et extensions partielles/inconnues refusées.
- Deux agents : reprise des routes croisées après freinage dans les deux sens,
  pas 1/60 s, limites physiques préservées et arrivée au repos. Quota des points
  incluant l'attente et passage occupé refusent sans publication partielle.
- Studio : freinage de conflit puis reprise automatique, séparation corporelle,
  persistance, snapshots de chronologie et commandes manuelles conservées.
- Recast initial/édité dans les deux sens : **26/32 arrivées**, **22 freinages et
  reprises**, six routes indisponibles déjà présentes et quatre arrivées avant
  le déclenchement au pas 10. Ce corpus n'est pas annoncé à 32/32.
- 13 unités clang-tidy passent. L'audit AST ne trouve pas de duplication exacte
  substantielle de production dans le scope analysé ; 157 fichiers avec erreurs
  de parsing restent explicites. jscpd refuse toujours quatre clones de blocs
  d'imports Java (0,05 %), sans ajout de suppression pour fabriquer un zéro.
- Trois comparatifs temporels historiques (`navigation-engine`, `path-following`,
  `trajectory`) passent avec contrôles référence, politique inchangée. Le rapport
  est un diagnostic borné, pas une campagne temporelle globale.

Les logs conservent le diagnostic de conversion float/double, les includes
manquants initiaux et la correction de format des constantes générées. Les
sorties brutes, sources des campagnes et hashes se trouvent dans l'archive.

## Limites

Ordre prioritaire conservateur : un groupe peut être refusé alors qu'un autre
ordre ou une autre route réussirait. Ce scheduler ne remplace pas CBS. Actions,
modèles dynamiques, mutations, replanification géométrique et intégration fine
des autres services PLAN-001 restent ouverts. Les corps doivent continuer à
occuper leur place après le dwell (Studio renouvelle cette occupation). Les
attentes sont explicites dans les horaires ; `steps` exclut leur durée.

## Rejeu

Construire le profil Release puis lancer CTest avec `-R
"reservation|temporal|braking|coordination"`. Java utilise `run_tests.ps1` avec
la DLL et l'outil de layout issus du même build. `tools/visualization/
render_reserved_runner.py` génère l'image depuis les rapports JSON du runner.
Les commandes et la politique des mesures sont archivées ; ne pas relancer une
campagne refusée jusqu'au vert.

![Reprise temporelle](temporal.png)
