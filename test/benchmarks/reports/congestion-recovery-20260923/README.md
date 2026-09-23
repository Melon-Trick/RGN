# PLAN-001 — récupération des 16 refus sous congestion

Le même corpus passe de **80/96 à 96/96 chemins complets**, sans augmenter le
quota de **1 024 expansions high-level** ni changer les budgets locaux.
Les identifiants et coordonnées des demandes sont identiques. Aucun des 80
anciens succès ne coûte davantage ; deux passent de 126,723801 à 126,520332.
La comparaison tolère les arrondis flottants, mais le ratio maximal effectivement
mesuré sur les anciens succès est exactement 1.

| Corpus, deux directions et deux états du terrain | Avant | Après |
| --- | ---: | ---: |
| Recast dungeon, monolithique et streaming | 32/32 | 32/32 |
| Recast undulating, marche | 24/32 | 32/32 |
| Recast undulating, liens activés | 24/32 | 32/32 |

Release, Windows ARM64, LLVM MinGW 20260826, `-O3`. Référence fonctionnelle du
défaut : `327344d1`. Les CSV `before/` et `after/`, `comparison.json`, le test
rouge `red-undulating.log` et les empreintes `provenance.json` sont conservés.
`baseline-export.patch.gz` conserve le harness de collecte appliqué à cette
référence (format/includes régularisés). Il accepte les refus appariés à l’oracle
pour les mesurer ; tous les refus enregistrés sont bien `budgetExceeded` et ne
comptent pas comme des succès. Le test courant exige un succès.

## Correction et garanties

Les coûts personnalisés peuvent pénaliser ou réduire arbitrairement les segments.
Leur distance géométrique n’est donc pas une borne inférieure générique. La
recherche complète utilise deux fronts de Dijkstra dirigés et répartit également
les expansions de sa phase d’amélioration. L’expansion inverse appelle toujours
le provider dans le sens réel du trajet ; elle n’invente aucun lien retour.

Lorsque les deux fronts pourraient dépasser le quota même en visitant chaque
état une seule fois, une recherche géométrique bornée cherche d’abord une route
réalisable. Elle utilise les vrais coûts et contraintes des providers et consomme
le même compteur global : au plus `max(1, min(256, quota / 4))` expansions.
Ses états sont ensuite rouverts pour Dijkstra. Comme dans la recherche précédente,
une route complète déjà trouvée peut être rendue à épuisement du quota ; son coût
n’est alors pas certifié minimal. Les requêtes partielles et les algorithmes locaux
restent distincts. L’extraction et le ledger de scratch sont partagés.

Le premier prototype bidirectionnel remplaçait silencieusement des échantillons
quand la requête d’identité échouait. La sélection part désormais d’une requête
sans politique et exige aussi le succès de la politique d’identité. Le comparateur
rejette tout échantillon absent/remplacé, tout endpoint modifié, tout refus et toute
hausse de coût d’un ancien succès. Les essais négatifs, dont une hausse de 0,61 %
avec une répartition par distance, sont conservés dans `investigation.zip`.

Le dépassement préexistant de 600 lignes dans `navigation_mapf.cpp` empêchait une
nouvelle configuration CMake. Le service, la recherche de conflits et la recherche
de paires ont été séparés sans changer les règles CBS ni relever ce seuil.

## Validation

- 96 demandes natives et Engine comparées à une politique hôte indépendante de
  densité uniforme ; terrains initiaux/édités, monolithique/streaming, deux sens.
- 576 comparaisons avec Floyd-Warshall : coûts ordinaires, majorés, asymétriques
  et nuls ; liens dirigés, reconstruction des endpoints.
- Amélioration d’un premier chemin géométriquement attirant mais trop coûteux ;
  quota partagé, annulation avant/pendant préparation, délai, refus mémoire et
  restitution du scratch après succès/échec.
- Build minimal : trois contrats ciblés passent sans Ground ni avoidance.
- Suite Java complète, dont demandes complètes congestionnées dans les deux sens,
  via le même C ABI ; aucune nouvelle configuration publique ni version ABI.
- Clang-tidy ciblé, clang-format et Spotless conformes. Tree-sitter examine
  1 339 fichiers / 7 872 méthodes : pas de nouvelle duplication substantielle
  exacte dans ce lot. Ses 153 fichiers avec erreurs de parsing incluent la valeur
  par défaut `{}` d’un paramètre du helper de test ; le compilateur et clang-tidy
  valident ce fichier. Les comparateurs/constructeurs normalisés étaient déjà
  présents et conservent des contrats distincts.
- jscpd conserve les trois blocs d’imports Java préexistants, 0,04 % ; son seuil
  global zéro reste rouge. Aucun nouveau clone C++ et aucun seuil relevé.
- Campagne complète : **172/172 contrats natifs** candidat, **144/144** référence.
  **21/21 contrats de benchmark et 21/21 comparatifs historiques** passent ;
  résultats dans `regression.json`, sorties brutes dans `validation-logs.zip`.

Le petit rejeu CLI historique (`dungeon.obj 1`) est aussi conservé : le nouveau
harnais exigeait à tort huit échantillons même lorsque seulement deux demandes
étaient fournies. Le contrôle de disponibilité original (au moins un cas) est
restauré ; les requêtes sélectionnées doivent toujours toutes réussir. Les
douze groupes du corpus complet comptaient chacun huit cas : leurs branches
de contrôle restent identiques. Le gate complet précède cette seule correction
du harnais ; le petit rejeu initial/édité passe ensuite, dans les deux sens.

Les temps des CSV/figures sont des mesures de diagnostic, parfois sous charge
concurrente. Ils ne démontrent pas un gain de latence. Le gate de benchmarks
utilise ses contrôles de référence et ses seuils inchangés. Les budgets continuent
à pouvoir refuser d’autres workloads ; ce lot ne livre ni collecte automatique
du trafic, ni exécution des réservations, ni contrôles Studio correspondants.

## Rejeu

```powershell
$exe = 'build/Windows/native-dev/native/tests/beyond-the-stars.ground-corpus.exe'
& $exe test/fixtures/recast-v1.6.0/dungeon.obj 64 walk 42 build/replay/dungeon
& $exe test/fixtures/recast-v1.6.0/undulating.obj 14 walk 42 build/replay/undulating-walk
& $exe test/fixtures/recast-v1.6.0/undulating.obj 14 links 42 build/replay/undulating-links
python tools/test/compare_congestion_corpus.py `
  test/benchmarks/reports/congestion-recovery-20260923/before `
  build/replay build/replay/comparison.json
python -m unittest discover -s tools/test -p test_compare_congestion_corpus.py -v
```

Créer `build/replay` avant l’export. Les tests CTest du corpus exigent aussi les
succès sans option d’export. La campagne historique utilise
`tools/test/regression/profiles/native-common.json`, la référence conservée
`build/Windows/congestion-reference` (`441c3faa`) et `build/Windows/native-dev`.

![Trajet natif sous congestion](congestion.png)

![Terrain édité, direction inverse](congestion-edited-reverse.png)

Les figures lisent les JSON natifs comprimés avec
`tools/visualization/render_congestion.py`. Les corridors, endpoints et altitudes
ne sont pas reconstruits par Python ; le relief est affiché ×4 dans la vue 3D.
