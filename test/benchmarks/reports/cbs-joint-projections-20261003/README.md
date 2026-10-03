# Rejet spatial conjoint CBS

PLAN-001 / ARCH-001. Campagne commencée le 3 octobre, terminée le 4 octobre
2026 ; référence `701df4ac`, Linux x86_64, Clang 22 Release, CPU.
Le rejet conservateur exploite conjointement les six projections déjà stockées.
Il conserve le contrat de calcul pur `ReservationSpatialBounds`, les feuilles
continues exactes, les charges de visite, les quotas et les 72 octets par borne.
Aucun mode public, stockage, callback ou algorithme Java supplémentaire.

Pour un déplacement v=(x,y,z), les projections positives vérifient
‖Pv‖²=‖v‖²+(x+y+z)²≤4‖v‖² ; les négatives vérifient
‖Nv‖²=3‖v‖²−(x+y+z)²≤3‖v‖². Le service réutilise les distances entre
boîtes arrondies vers le bas avec rayons projetés arrondis vers le haut,
respectivement 2r et √3r. Un chevauchement conserve l'oracle exact ; une
séparation certaine permet de rejeter le nœud. Aucun nom de scène, ordre,
effectif, coordonnée ou identité de fixture ne sélectionne ce comportement.
Ce helper de valeur n'est pas une nouvelle famille sélectionnable.

Cinq catégories de validation :

1. **Géométrie et régression rouge/verte.** L'ancien code visite trois nœuds
   sur le cas conservé ; le nouveau rejette dès la racine, en une visite,
   aux trois échelles et dans les deux ordres. Décalages, holds et transformation
   rigide complètent les 3 516 comparaisons de premier contact. Le contrôle
   fini de 150 000 paires conserve 9 893 contacts, tous les anciens rejets et
   ajoute 47 rejets sûrs ; stockage inchangé. La régression rouge, ses sources,
   commandes et sorties sont dans `initial-evidence.zip`.
2. **Contrats natifs et corpus externe.** `cbs-bounds` 11/11 et `cbs-scale`
   18/18, dont les oracles optimum/noPath à trois/quatre routes, Dungeon et
   Undulating avant/après édition dans les deux directions. Plafonds et anciens
   tests conservés ; ces passes sont limitées aux scopes listés.
3. **Consommateurs et parité.** Coordination 35/35, C ABI, Java `nativeTest`,
   Javadoc et publication locale passent par le scope de développement.
   Aucun changement d'ABI ou de capacité publique.
4. **Studio et variations.** Quatre scènes originales et six variantes
   d'ordre, repère et corps/dynamique. Audits continus des trajectoires et
   marges conservés. Les deux scènes à 12 arrivent avec les routes, coûts et
   mémoire exacts ; les huit scènes à 24 refusent explicitement au million
   de contrôles. Le rapport indique `physics=not_simulated` : ces traces
   n'établissent pas une certification des contacts d'un hôte physique.
5. **Qualité et mesures contrôlées.** Clang-tidy strict sur les deux unités
   consommatrices, imports Java, identité RGN, racines IDE et diff contrôlés.
   Les huit catalogues historiques à 2/16/64/128 agents gardent 41 métriques
   exactes dans 26 sorties. Comparatif du binaire final : huit rounds,
   préchauffage et contrôle référence/candidat/référence, politique
   `native-common.json` inchangée. Les détails de temps et dispersion sont
   dans `summary.json` ; aucune accélération CPU annoncée. Les binaires du
   prototype diffèrent du binaire final, donc les deux campagnes de timing
   sont conservées séparément. Médianes natives finales : 1 070,076 →
   1 075,709 ms ; MAD 9,819/4,927 ms, contrôles stables, limite 1 177,084 ms.

| Original Studio | Contrôles avant → après | États avant → après | Résultat |
| --- | ---: | ---: | --- |
| 12 aller | 740 652 → 739 510 | 907 → 907 | 12 arrivées |
| 12 retour | 184 081 → 183 261 | 54 → 54 | 12 arrivées |
| 24 aller | 1 000 000 → 1 000 000 | 333 → 333 | budgetExceeded |
| 24 retour | 1 000 000 → 1 000 000 | 183 → 186 | budgetExceeded |

![Comptes natifs, échelle commune](comparison.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Les barres mesurent les
contrôles natifs, pas le temps CPU. Les variantes et leurs ressources restent
dans l'archive même lorsqu'un quota permet davantage d'états après le correctif.

`initial-manifest.json` et `manifest.json` donnent tailles et SHA-256 de
chaque entrée ; les archives sont relues intégralement et leurs CRC vérifiés.
Archive finale : 120 entrées, 1 199 978 octets,
SHA-256 `e2660f2753aa90098604d54a6cb555887deb92f97d536445419314030e31a3b6`.
Archive initiale : 97 entrées, 5 537 417 octets,
SHA-256 `4662b019238bf1a86f3fe06c3f49fe5b6da87369bab1cf6e6eb1a38bde9e805a`.
Les producteurs, sources, configuration, traces Studio et reçus sont conservés.
La bibliothèque de référence demeure un input isolé, jamais un autre root IDE.

PLAN-001 reste partiel : aucun 24 résolu et aucune preuve d'impossibilité.
Prochaine action : mesurer les égalités des clés de priorité immuables et
l'ambiguïté des routes avant de choisir une politique sous contrat partagé.
ARCH-001 reste ouvert ; aucune qualification globale d'architecture, de GPU,
de plateforme ou de totalité du catalogue CTest n'est déduite de ce lot.
