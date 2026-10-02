# Départs voisins certifiés — 2 octobre 2026

Le cache relatif CBS conserve désormais les contacts de départs voisins vérifiés
à partir d'un même segment témoin. Chaque bit positif passe par l'oracle continu
existant. Un essai manqué ne prouve pas une absence de collision : son bit reste
inconnu et la recherche complète s'applique lors de sa demande.

`ReservationContactEnrichment` fixe le contrat statique du certificat injecté.
`ReservationContactBand` possède le parcours temporel ; l'index partage les
extrémités réelles, attentes et occupations finales. Le cache possède les identités
et évictions. Aucun tableau supplémentaire, changement d'objectif CBS ou réglage
public ; C++, C, Java et Studio consomment le même moteur natif.

## Preuves

Référence `c7d42198`, Release Windows ARM64, quotas et seuils inchangés.

- **76 368** comparaisons avec le parcours continu complet : échelles, directions,
  départs communs, ordre permuté des requêtes, attentes, queues stationnaires,
  cache absent et évictions forcées. Le croisement dense demande 82 recherches
  complètes pour 1 032 requêtes, les autres réponses provenant de certificats/cache.
- **17/17 CBS/Recast**, **34/34 coordination + Java FFM/Spotless/Javadoc** et
  **21/21 benchmarks historiques** passent. Huit CSV Recast sont identiques.
- Croisement Studio : **15 410 → 12 633 expansions**, mêmes routes et trajectoires,
  mémoire de recherche inchangée à **1 252 136 octets**.
- Huit alternances contrôlées : médianes **1 102,20 → 1 094,72 ms**, contrôle de
  référence **1 078,33 ms**. Le garde passe ; aucun gain global significatif affirmé.
- Clang-tidy propre. Aucun nouveau groupe substantiel exact ou normalisé dans
  l'audit AST ; 213 fichiers avec limites de parsing préexistantes restent signalés.

Rejeu : scopes `cbs-bounds`, `cbs-scale`, `coordination` de
`tools/test/development.py`. L'archive et son manifeste conservent les commandes,
rapports, variantes rejetées et empreintes. Les trajectoires du croisement restent
visibles dans [l'image de référence](../cbs-spatial-20261002/proof.png).

## Limites et suite

Les catalogues Volume 12/24, aller et retour, restent à `budgetExceeded` sous
un million d'expansions : **1 263 / 1 271 / 167 / 74 admissions**. Aucun refus
n'est converti en réussite. Avec une seule route, les deux cas à 12 arrivent ;
les deux cas à 24 sont démontrés `noPath` dans la fenêtre de départ configurée.
Cela ne prouve pas l'impossibilité du catalogue à quatre routes.

La borne calculée tardivement n'a résolu aucun refus et a dégradé un ancien
compteur d'admission : prototype retiré. La simple réutilisation d'un instant
témoin améliore le travail mais laisse les quatre refus ; elle est remplacée
par les certificats de segments, sans mémoire supplémentaire.

Suite : réduire les réévaluations des combinaisons de routes et qualifier la
faisabilité des grands catalogues. Neuf blocages Ground, fluidité, capacités
mixtes et limites GPU demeurent ; aucun des quatre lots PLAN-001 n'est clos.
