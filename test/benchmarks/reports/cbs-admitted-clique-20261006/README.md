# CBS : historique dans la capacité déjà admise

PLAN-001 / ARCH-001 / REG-002, **6 octobre 2026**, référence `04f82ea7`
(code natif de rétention `5d645b64`). Le groupe physique utilise des identités
complètes dans les mots du cache déjà payé. Un contrat stateless sélectionne
l’étendue : politique historique fixe et politique de capacité admise dans leurs
fichiers, moteur d’historique partagé. Aucune allocation supplémentaire ni
admission indépendante. 2 048 mots permettent 147 enregistrements complets,
contre 64 dans l’ancien préfixe de 960 mots ; le reliquat est laissé intact.

Les groupes disjoints partagent validation, budgets et objectif. La sélection
à quatre membres réutilise le triangle et les probes de paire ; elle admet
une amélioration seulement après cinq probes supplémentaires et la preuve
complète de l’objectif entier. Le kernel technique calcule le minimum exact
du clique **uniforme** : `n*floor(w/2)+(w impair ? n−1 : 0)` ; pour des poids
hétérogènes, utiliser leur minimum donne une borne conservatrice. Ce n’est
pas un solveur exact de graphe pondéré. Overflow, couverture incomplète,
coût hors grille ou identité inconnue déclinent cette amélioration.

**Les dix gardes Studio passent, mais les huit cas à 24 restent refusés au
million de contrôles.** Aller12 :704 224→695 132 contrôles,
3 173 964→3 167 436 octets,907→895 états. Retour12 identique.
Aller24 :scratch5 317 472→5 316 984 ; retour24 identique en mémoire.
Ordre aller24 :5 310 048→5 295 320, soit14 728 octets de moins ;
repère aller24 :−6 648 ; repère retour24 :−144. Les autres variantes sont
stables en mémoire. Les variations d’états et conflits sont conservées.
Les scènes arrivées gardent la certification indépendante des corps balayés.

## Cinq catégories de preuves

1. **Mathématiques et numérique** :48 cliques uniformes (0–7 variables,
  poids0–5),4 096 graphes pondérés à quatre membres et permutation des
  sommets, cinq limites uint64 ;24 576 adaptateurs sur six exposants
  −1074/−1022/−17/0/40/900, couverture incomplète et NaN refusés.
  Oracle indépendant unique, conservé et partagé par les fixtures.
  Le kernel est aussi exécuté sans navigation/Engine dans le test framework.
2. **Ownership, substitutions et transitions** :491 584 contrôles de
  l’historique, cinq capacités fixes et onze admises, largeur entière,
  masques/ticks complets, collisions, canaries et deux propriétaires ;
  aucun pool supplémentaire.24 576 résultats matching admissibles face à
  l’oracle, six améliorations strictes de clique à quatre membres et64
  préfixes de budget. Anciens parcours1 728/refus32/PMR144 conservés,
 40 refus du second membre/duplicata et40 transitions des cinq probes
  supplémentaires : absence, coût non positif, infeasibilité, normalisation,
  exception hôte, annulation et NaN. Clang/GCC et ASan/UBSan ciblés passent.
3. **Consommateurs historiques et parité** :framework1/CBS11/Recast18,
  mondes édités dans les deux sens, coordination35, Gradle nativeTest,
  Javadoc/publication locale passent.1 081 anciens fichiers natifs comparés
  avant substitution, seules les différences possédées admises. Les fixtures
  finales sont retenues ; après réparation ODR/namespace/imports directs et
  séparation des refus/canaries, framework1/CBS11 repassent sans changement
  de bibliothèque native. L’identité attendue de la composition numérique
  désigne la nouvelle famille ; les anciens tests numériques restent présents.
4. **Studio et ressources** :quatre originaux puis six variantes passent,
  puis le build intégré reproduit leurs champs natifs. Deux12 arrivent ;
  aucun succès24 revendiqué. GCC13 compile l’unité native Studio Release,
  le vrai `tools/editor/run.ps1` passe les trois chemins build/import/absence ;
  capture inspectée. L’essai initial à historique fixe est conservé :+552
  octets sur24aller, arrêt au troisième garde. Le diagnostic reproduit ses
  champs natifs ; sur12aller,62 triangles mais aucun candidat à quatre.
  Avec la capacité admise :33 triangles, toujours aucun candidat à quatre
  sur ce replay. Les gains natifs ne sont donc pas attribués au nouveau kernel.
5. **Architecture et performances bornées** :contrats source empruntée,
  étendue, identities/retained, gain et groupes ; composition centrale,
  algorithmes par fichier, kernels/budgets/objectif uniques. Cinq unités
  prototypes, trois unités intégrées et deux unités finales réelles passent
  le lint strict ; nouvelles fixtures≤17 après séparation de l’historique22,
  moteur CBS22 inchangé.19 benchmarks relinkés identiques ; navigation-engine
  passe son contrat absolu et huit tours avec contrôles de référence. Huit
  catalogues physiques2/16/64/128, deux sens, passent ressources et temps
  process/natif contrôlés. Aucun gain CPU, mémoire process globale ou
  qualification universelle revendiqué ; pas de seuil relâché.

La formule uniforme est constructive : pour `w=2m`, tous les termes valent
`m` ; pour `w=2m+1`, un terme vaut `m`, les autres `m+1`. Si le plus petit
terme est inférieur ou égal à `m`, les contraintes imposent aux autres
`w−minimum` ; sinon tous sont au moins `m+1`. Cela prouve le minimum,
indépendamment des coûts physiques dont la grille est certifiée séparément.
Les contraintes de couplage décrites par [WDG](https://www.ijcai.org/proceedings/2019/0063.pdf)
motivent ce sous-problème ; les [adaptations CCBS](https://arxiv.org/abs/2101.09723)
ne constituent pas une preuve pour les corps et départs quantifiés de RGN.

Limites :historique serial query-local, propriétaire/étendue pinnés après
admission, au plus64 indices dans le graphe de mots, absence décline des probes
payées et ne prouve ni coût ni absence de chemin. Les coûts ont besoin de la
preuve complète de grille/headroom ; quatre membres est la capacité privée
actuelle. Les politiques de groupes peuvent modifier l’ordre de recherche et
les pics sur d’autres entrées ; les quotas et refus restent impératifs.
C++/C/Java/Studio consomment le même moteur, aucun nouveau mode public/ABI,
aucun algorithme Java ajouté. GPU/autres plateformes/domaines, architecture
globale et arrivée24 restent ouverts ; aucun ticket clos.

Prochaine action : certifier une borne pondérée plus forte dans ce même
sous-graphe borné, puis varier objectifs, membership, quotas et consommateurs
avant les gardes historiques. Ne pas ajouter de solveur global non borné.
Les anciens refus576/552 et l’essai fixe à quatre restent archivés.

Sources, commandes, scènes, sorties, receipts et refus dans `evidence.zip` ;
CRC et SHA par entrée vérifiés. Reproduction : recettes archivées,
DEVELOPMENT.md et NATIVE_REGRESSION.md. Les références sous build sont des
entrées de validation ; la racine IDE reste uniquement le dépôt principal.

![Écarts mesurés](resources.png)

Vert : baisse ou égalité ; rouge : hausse interdite. Configurations et quotas
inchangés. Les valeurs affichées sont les différences mesurées, sans verdict
de mémoire totale ou de vitesse.

![Studio Windows, import réel](studio-import.png)
