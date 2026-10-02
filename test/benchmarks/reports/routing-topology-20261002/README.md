# Topologie partagée entre destinations — 2 octobre 2026

PLAN-001. Référence `80a12576`, Release Windows ARM64. Les copies de routes
retenaient déjà une topologie commune, mais changer leur destination reconstruisait
les arêtes. Studio recréait aussi un provider Volume pour chaque place. Le noyau
partage maintenant les arêtes uniquement pour une même publication, identité de
stockage et mode de coût ; les coûts, frontières et champs restent indépendants.
Studio utilise ces copies entre destinations compatibles du même monde.

## Preuves

- Contre-test natif : 194 432 octets supplémentaires avant, 51 528 après, sous la
  borne inchangée de 147 456 octets. Huit combinaisons LPA*/D* Lite, champs et sens.
  Le contexte initial conserve ses coûts ; chaque retour égale une recherche fraîche.
- 21 contrats natifs, dont Dungeon/Undulating édités et inversés ; Java FFM,
  Spotless/Javadoc passent. Huit tests CPU/GPU matériel/Studio passent également.
- Trois suites Studio passent : dix nouvelles scènes, **72/72 arrivées** avec
  oracle indépendant des corps balayés, plus anciens contrats formations/CBS.
- Volume 12 dans les deux sens : 23 439 752 octets retenus sous **128 Mio** ; avant,
  refus au septième acteur. Volume 24 : 28 358 888 octets, puis refus CBS distinct.
- Huit alternances contrôlées selon la politique de régression existante :
  préparation de six membres **1 458,53 → 942,60 ms** (−35,4 %), contrôle de
  référence 1 459,34 ms. Coûts, affectations et traces strictement identiques.
  La mesure du processus complet passe aussi. Ce gain concerne cette charge.
- Clang-tidy : aucune alerte dans les unités modifiées après correction des copies
  inutiles. Audit AST : aucun nouveau groupe substantiel ni fichier en erreur ;
  213 fichiers conservent leurs limitations de parse historiques. Aucun zéro absolu revendiqué.

`validation.zip` conserve sorties, rapports, replays, tests négatifs et mesures ;
`manifest.json` contient leurs SHA-256. Le rendu `proof.png`, inspecté, provient
uniquement du rapport natif et de `tools/visualization/render_reserved_runner.py`.

## Rejeu

```powershell
python tools/test/development.py --scope incremental --build build/Windows/native-dev
python tools/test/development.py --scope compute-gpu --build build/Windows/native-dev
python tools/test/development.py --scope formation-routing --build build/Windows/native-dev
```

## Limites ouvertes

Le nouveau groupe Volume 24 publie désormais toutes ses routes mais CBS refuse
les horaires dans la limite originale de 100 pas de départ. L'activation du
catalogue révèle encore des graphes retenus pour les politiques de variantes.
Ces refus restent archivés et ne sont pas comptés comme réussites. Ground 24
arrive ; les neuf échecs de foule locale historiques restent distincts.
Aucun des quatre lots n'est clos par cette correction.
