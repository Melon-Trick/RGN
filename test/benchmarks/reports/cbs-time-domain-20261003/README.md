# Phase temporelle de préparation CBS

ARCH-001 / PLAN-001, **3 octobre 2026**. Référence `a91a4d0c`, Linux x86_64
WSL Ubuntu, Clang 22 Release, JDK 25 ; même configuration que les
[contrats de sélection](../cbs-conflict-contract-20261003/README.md).

La préparation native mélangeait les règles temporelles avec capture de table,
admission mémoire, oracles, recherche et sortie. `cbs/time_domain.h` isole deux
contrats de valeur privés : `cbsDelayWindow` aligne les départs dans le plafond
configuré ; `cbsRouteHorizon` valide les knots et inclut cette fenêtre dans
l'horizon commun. Ces calculs purs ne forment pas un nouvel algorithme
sélectionnable : aucune stratégie, identité publique ou interface virtuelle
supplémentaire. La composition les utilise après la validation des participants.

Les préconditions sont explicites : groupe non vide et catalogues empruntés
avec routes non vides. La fenêtre refuse domaine non fini ou non indexable.
L'horizon charge chaque knot dans le même ordre et propage l'annulation.
Aucune allocation, mutation de route, copie de forecast ni rétention de callback.
Les types optionnels n'occupent que la pile ; un refus conserve `invalidRequest`.

## Revue et caractérisation

- Comparaison du code normalisé : mêmes calculs/guards après adaptation des
  paramètres et du résultat ; boucle/horizon et ordre des charges identiques.
- Préfixe de capture/verrou/budgets/callback et toute la partie qui suit
  (conflits fixes, occupancy, géométrie, domaines et sortie) inchangés.
- Contrats ajoutés : alignement non entier du pas, groupes 1/4/64, délai nul,
  débordement participants/ticks, plafond infini, mêmes horizons via les vues
  fixe/catalogue, routes inchangées, timestamps non monotones, horizon infini,
  propagation de l'annulation et nombre exact de knots chargés.
- Le premier build du test refuse une initialisation par liste d'une `span` ;
  le test utilise désormais le tableau emprunté. Ce refus de test reste archivé.
- Clang-tidy strict : deux unités propres, aucune suppression ajoutée.
- Inventaire cognitif à seuil zéro : `preview` **125 → 111**, fenêtre **3**,
  horizon **13**. Moteur **22**, sélection **6**, admission de borne **3**
  inchangés. Cette tranche n'établit pas SRP pour toute la préparation.

## Validation

CBS ciblé **10/10**, élargi/Recast **17/17**, parité C++/C **35/35**, Java FFM
`nativeTest`, Spotless, Javadoc et publication locale réussis.
Studio **6/6** à deux workers, Volume isolé **185,45 s**, formations **74 s** :
douze scènes / 36 arrivées et huit refus de capacité explicites.

Comparatif contre le binaire conservé `a91a4d0c`, huit rondes alternées avec
contrôles de référence, garde commun **10 % / 5 ms** inchangé :

| Mesure | Référence médiane | Candidat médiane | Contrôle référence | Résultat |
| --- | ---: | ---: | ---: | --- |
| Processus avec adaptateur | 1 429,43 ms | 1 459,54 ms | 1 507,62 ms | +2,11 %, conforme |
| Binaire natif, lancement inclus | 1 369,21 ms | 1 397,86 ms | 1 443,75 ms | +2,09 %, conforme |

Écarts absolus médians natifs 33,08 / 38,09 ms. Les contrôles passent dans les
deux sens ; aucune accélération ou absence universelle de coût n'est annoncée.
**41 métriques identiques**, admissions/travail/pic mémoire et digest complet.
Les 26 logs bruts de chaque comparatif CBS sont aussi comparés comme entiers
pleine largeur. Précision du diagnostic : le parseur vérifie leur finitude avec
un flottant mais conserve le texte original ; l'égalité fonctionnelle du digest
était donc déjà exacte. L'arrondi concerne la comparaison numérique des seuls
compteurs de ressources. Leur durcissement est une correction REG-002 distincte.
Les 21 benchmarks globaux ne sont pas requalifiés.

```sh
python tools/test/development.py --scope cbs-bounds --build build/Linux/clang-dev --configuration Release --jobs 2
python tools/test/development.py --scope cbs-scale --build build/Linux/clang-dev --configuration Release --jobs 2
python tools/test/development.py --scope coordination --build build/Linux/clang-dev --configuration Release --jobs 2 --publication
python tools/test/development.py --scope coordination-maps --build build/Linux/clang-dev --configuration Release --jobs 2
```

[Archive](evidence.zip), [manifest SHA-256](manifest.json) : **167 entrées**,
2 091 500 octets, SHA-256
`8d573ee91cba6af12a14dcdf6f16d3889d6994f77a8c9155fb1d68f1c46c415d`.
Sources finales/hashes, sources et binaire de référence, reçus/CTest/XML/Gradle,
premier refus de compilation du test, revue normalisée, inventaires/lint,
mesures contrôlées et sorties natives Studio sont conservés avec leurs
producteurs. `receipts/full-width-metric-equivalence.json` garde les valeurs
exactes des logs et leur comparaison indépendante. Archive et correspondance
des quatre sources compilées vérifiées.

La séparation des services géométriques, de l'admission mémoire et de la sortie
reste sous A11/ARCH-001/PLAN-001. Catalogues Volume à 24, blocages Ground,
fluidité et plateformes restent ouverts. Aucun contrôle fini ne démontre une
cohérence universelle ni ne transforme un refus de quota en impossibilité.
