# Admission initiale observable sans recopier le solveur

Qualification du 22 octobre 2026, parent `805c770a`. PLAN-001/ARCH-001 restent
partiels : **108/212 actions cochées, 104 ouvertes, 11 tickets actifs et neuf
grands Ground ouverts**. Ce lot ne produit aucune arrivée supplémentaire.

Le contrat public expose maintenant le premier couple de tubes initiaux refusé,
avec les indices dans les entrées mobiles ou fixes capturées. Le certificat
existant produit ce reçu ; propriétaire C++, port C, Java et rapport Studio le
transportent. Aucun consommateur ne refait la recherche géométrique. Le refus
ne retient ni candidats, ni contrôleurs, ni terrain, ni points de préparation.
Le reçu est un diagnostic historique scalaire, pas un certificat de validité
actuelle ni d'impossibilité générale MAPF. Le scan initial conserve son travail
O(N²), ses crédits et son prédicat ; extraction O(1), mémoire O(1), aucune
allocation supplémentaire pour le couple. Aucun gain CPU revendiqué.

## Diagnostic réel et prochaine action

Les six captures précoces des 64 corps, frames 128/256 sous trois permutations,
ont des dépendances nominales **acycliques** : 22 puis zéro arête, aucune cible
nominale en contact avec une autre cible. Leur coût de déplacement à vitesse
constante est estimé à environ 38 744/30 552 pas cumulés pour 14 272 disponibles
dans ce diagnostic. Ce calcul flottant ignore accélérations, obstacles et essais :
ce n'est pas une preuve formelle de borne inférieure. Le plafond d'un acteur
source ne devient pas implicitement le même plafond TOTAL d'une cohorte.

La capture suivante vise le véritable instant de récupération : phase de
freinage, toutes les vitesses ET accélérations natives exactement nulles,
avant publication de l'ancien guidage individuel. La requête privée utilise
l'API publique de préparation avec une marge explicitement demandée de 0,05 m,
2 Mio d'admission de préparation, un ordre et 100 000 contrôles de certificat.
Les plafonds ne deviennent ni des défauts ni une permission collective implicite.

| Ordre | Frame | Arrivés / à préparer | Contrôles initiaux | Premier couple mobile | Distance corporelle |
| --- | ---: | ---: | ---: | --- | ---: |
| forward | 1815 | 49 / 15 | 75 | M0/M11 → acteurs 4/52 | 0,600169 m |
| reverse | 1087 | 23 / 41 | 72 | M0/M8 → acteurs 4/19 | 0,600137 m |
| shuffle-19 | 1123 | 25 / 39 | 89 | M0/M25 → acteurs 2/44 | 0,600065 m |

Les indices d'acteurs sont ici à base zéro. Les trois préparations retournent
`noPath` avec **zéro ordre, zéro candidat et zéro pas physique**. Les rayons
corporels cumulés valent environ 0,600000 m et les tubes demandés 0,700000 m.
Les corps restent légèrement séparés ; leurs tubes sont incompatibles. Le reçu
natif et celui du rapport sont identiques. Trajectoires observées, états terminaux,
premiers échecs, propriétaire précédent et arrivées avant/après sont préservés.
L'ancien propriétaire de guidage garde son propre ledger : les 2 Mio de cette
préparation ne constituent pas un plafond RSS global.

![Trois conflits initiaux observés](initial-conflicts.png)

Disques pleins : enveloppes corporelles ; tirets : tubes demandés ; points :
centres. Chaque paire est translatée à son milieu, sans rotation, avec les mêmes
axes et échelles. Coupe XY de centres coplanaires ; aucun mouvement publié.
L'arithmétique indépendante des distances complète le diagnostic natif sans
remplacer son certificat de collision. Captures réelles **C++/Studio Windows** ;
la parité C/Java est couverte séparément par les contrats synthétiques.

La prochaine action est donc l'admission explicite de la marge de coordination
**avant le contact**, puis la progression couplée. Une nouvelle permutation ou un
budget CBS plus grand ne répare pas cette précondition déjà refusée. Ne pas
réduire la marge, déplacer des corps garés, ajouter des exceptions de scène,
renouveler gratuitement un grant ou promouvoir une permission individuelle en
autorisation collective. Les huit optima exacts restent hors du périmètre de
clôture opérationnelle accepté ; les refus exacts demeurent conservés.

## Cinq catégories de validation

1. **Certificat et ownership.** Le témoin provient du scan initial existant,
   conserve les espaces membres/fixes et ne dépend plus des sources vivantes.
   Aucun faux témoin sur entrée invalide, scan interrompu/incomplet ou refus
   ultérieur. L'injection d'échec d'allocation vérifie l'extraction sans heap.
2. **Frontières C++/C/Java.** C++ et Java ajoutent chacun 36 variantes
   (trois échelles, quatre rotations, trois catégories de couples).
   C11 couvre mobile/mobile, mobile/fixe et fixe/fixe, avec canaris sur
   capacités **192/200/224/232 octets**. L'ABI 1.138 conserve le préfixe 1.137,
   refuse les témoins partiels et laisse les octets futurs intacts. La table
   reste à 4 632 octets ; Java requiert 1.138 et conserve son ancien constructeur.
3. **Mémoire et contrôles.** Trois exécutables natifs sous Valgrind 3.22 :
   41 964 allocations et libérations, 24 859 941 octets alloués cumulés,
   zéro erreur/fuite et tout libéré. Cela couvre certificat, propriétaire et
   façade C11, sans exécution physique Jolt/Studio sous Valgrind. Les refus
   réels ne consomment aucun pas de prévision ni aucune réservation publiée.
4. **Consommateurs et revue.** Retour large Windows/Linux **53/53 chacun**,
   FFM et publication Maven locale ; après réparation des imports directs,
   retour final **20/20 chacun**, FFM/publication. Le dernier nettoyage de
   fixture C est suivi de **8/8 core chacun**. Six unités C++ passent compilation
   Clang 22 stricte et tidy ; la dernière revue C11 passe aussi. Les premières
   revues rouges et leurs diagnostics restent dans l'archive : imports directs,
   initialisation C11, canari borné et diagnostic statique `fputs` corrigés,
   sans suppression de règle ni hausse de seuil. Ce n'est pas un scan global.
   Le rendu ajoute six refus de données invalides avant remplacement de sortie ;
   la fonction de rendu historique reste identique par AST et l'image est inspectée.
5. **Historiques et benchmarks protégés.** Neuf paires de rapports complets
   conservent tous les faits hors CPU, y compris les refus à zéro pas et les
   grands résultats 61/23/25 sur 64 à 3 600 pas. Les SDK et le rapporteur complets
   du parent sont gelés avant modification, identifiés par SHA-256. Les 21 clients
   protégés sont recompilés séparément contre les anciennes/nouvelles déclarations
   ABI appropriées : **21 binaires liés identiques, 42 contrats absolus réussis**.
   Aucun objet natif remplacé ; aucune modification des sources de benchmark,
   baselines ou seuils. L'identité binaire rend une comparaison CPU additionnelle
   inutile pour ces clients ; aucun nouveau gain CPU ni flamegraph revendiqué.

## Preuves et rejeu

`manifest.json` identifie les sources qualifiées et tous les artefacts de
`evidence.zip`. Les chemins ci-dessous sont relatifs à `evidence/` après extraction.
Les binaires/objets et SDK complets restent des entrées locales de validation,
exclus de l'archive ; hashes, commandes et sources de sondes sont conservés.

| Périmètre | Entrée conservée |
| --- | --- |
| Frontières réelles | `actual-windows-wxrlaex4/qualification.json`, `witness-checks.json`, `witness_boundary.cpp` |
| Captures et dépendances précoces | `actual-windows-0dsygo_j/qualification.json`, `dependencies.json`, `client.cpp` |
| Large Windows/Linux | `windows/20261022-030806-3c7c25f2/regression.json`, `rgn-rested-cohort-final-33y24p3g/development/20261022-030806-940f65f6/regression.json` |
| Final Windows/Linux | `final-windows/20261022-032807-c702d5c8/regression.json`, `rgn-initial-conflict-final-hj83nsu8/development/20261022-032807-4ba86022/regression.json` |
| Dernière fixture C | `fixture-windows/20261022-033516-4a908a9a/regression.json`, `rgn-initial-conflict-fixture-83rodql7/development/20261022-033516-ee112899/regression.json` |
| Revue stricte finale | six C++ dans `rgn-initial-conflict-review-p0r_shfq`, C11 dans `rgn-initial-conflict-c-review-wk7wxznz` |
| Mémoire | `rgn-initial-conflict-memory-q_jw2otk/qualification.json` et logs memcheck |
| Historiques / benchmarks | `rgn-initial-conflict-historical-qrholafq/qualification.json`, `rgn-initial-conflict-benchmarks-124ukac9/regression.json` |
| Provenance | `reference.json`, `reference-headers.json`, `archive-stability.json` |
| Rendu | `visual-checks.json`, `initial-conflicts-visual.json`, `visual.py` |

```powershell
python test/benchmarks/reports/cohort-spatial-dependencies-20261022/verify.py --current
python tools/test/development.py --scope stationary-cohort-core --scope bindings --publication --build build/Windows/editor --jobs 2
```

Retour large : ajouter `--scope stationary-cohort-preparation` et
`--scope initial-braking`. Sous Linux employer l'arbre headless configuré et
`stationary-cohort-preparation-headless`. Les scripts de campagne conservent les
commandes complètes, versions, déclarations et hashes réellement utilisés.
Rendu après extraction :

```text
python tools/visualization/render_stationary_cohort.py evidence/initial-conflicts-visual.json initial-conflicts.png --initial-conflicts --context "Captures C++/Studio · Windows GCC13 Release · 64 corps · marge demandée 0,05 m"
```

Le [guide SDK](../../../../docs/sdk_development.md) donne les points d'entrée,
les petits retours de développement et le chemin d'extension. Le
[contrat de cohorte](../../../../docs/stationary_cohort_preparation.md) fixe
ownership, permissions, garanties et refus. Ce diagnostic ne clôt ni la
composition collective Ground ni la qualification architecturale du projet.
