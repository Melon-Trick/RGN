# Routage incrémental des agents — 25 septembre 2026

ABI 1.103 : 498 fonctions C, 46 configurations et dispatch de 4 016 octets.
Les agents Engine peuvent conserver un contexte LPA*/D* Lite ou partager un champ
complet entre transitions de providers. Les coûts viennent des requêtes fines,
avec les capacités et politiques de l'agent. Les segments sélectionnés sont
rematérialisés et conservent corridors, actions et preuves de révision.
[Utilisation et limites](../../../../docs/incremental_routes.md).

## Validation conservée

- Campagne complète Windows : compilation en 113,64 s, 226/227 tests en 342,38 s,
  dont les 21 contrats de benchmark. Échec conservé : `provider-link-motion`
  attendait une arrivée alors que l'observation annonçait encore 4 m/s. Depuis
  fc777185, le contrôleur attend l'arrêt réel. Le test vérifie désormais le
  freinage en mouvement puis la réussite à vitesse/accélération nulles ; aucun
  seuil ni code de mouvement n'a été assoupli. Correction séparée : 23139fa4.
- Après correction et dernier contrôle des compteurs : 6/6 tests ciblés passent
  en 1,50 s. Il ne s'agit pas d'une deuxième campagne complète de 227 tests.
- Corpus Recast dungeon/nav_test/undulating, élévations modifiées et deux sens :
  540 comparaisons Engine, dont 480 routes et 60 refus identiques au mode normal.
  Les quatre combinaisons LPA*/D* Lite × route/champ conservent exactement les
  positions, longueurs et coûts des chemins fins de référence.
- Actions réservées : 10 relectures bidirectionnelles de 141 ticks, avec 33
  propositions refusées par relecture. Mutations, annulation, profil, source
  extérieure, partage, détachement et durée de vie native sont contrôlés.
- Profil minimal sans Ground : 3/3 tests, 0,21 s.
- C/Java : cinq contrats ABI/configuration/parité, suite FFM, Spotless, Javadoc
  et publication locale passent. Dernier cycle bindings : 53,60 s. Les erreurs
  intermédiaires de compilation des nouveaux tests/imports restent archivées.
- clang-tidy passe sur les 15 unités modifiées et sur le test de freinage.
  jscpd conserve trois clones historiques d'imports Java ; aucune affirmation
  de zéro duplication globale. Le garde IDE conserve uniquement le dépôt principal.
- Trois comparatifs du framework contre 209a4af3 : multi-domain,
  navigation-engine et registry-pipeline passent avec alternance et contrôles
  référence, sans modifier les seuils. `diagnostic_passed` indique ce sous-ensemble ;
  le champ global `passed` reste faux car aucune campagne globale n'est déclarée.
  Ces benchmarks vérifient le mode existant, pas un gain du nouveau mode optionnel.

## Limites ouvertes

Le routage retenu porte sur les états de transition entre providers. Les solveurs
internes Ground/Volume ne sont pas remplacés ; avec un seul provider sans lien,
la recherche fine est recalculée normalement. Graphes fins partagés, Studio,
mesures multi-agents du nouveau mode, coordination physique complète et GPU
restent dans PLAN-001. Les quotas bornent les cardinalités ; le budget mémoire
global en octets reste distinct. La dette d'horloge WSL n'est pas clôturée.

`evidence.tar.xz` contient commandes, résultats positifs et négatifs, XML CTest,
manifestes des sources et comparatifs. Les rendus ne sont pas modifiés par ce lot.
