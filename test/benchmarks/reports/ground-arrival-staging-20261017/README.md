# Records de préparation des arrivées Studio

Qualification ciblée du **17 octobre 2026**, PLAN-001 / ARCH-001. La préparation
conserve uniquement son payload publié, au lieu d'un `ActorState` entier par
participant. À 32 acteurs : **1 125 760 → 1 094 272 octets (−2,80 %)** dans le
compteur contractuel de préparation. Ce gain ne résout pas les neuf grandes
foules locales, ni les limites de préparation du groupe à 64 au quota omis.

## Contrat et complexité

Propriétaire : `tools/editor/src/coordination/arrival/placement.cpp`.
`ArrivalRoutePreparation` reste le port de requête synchrone injecté ;
`ArrivalPlacementTransaction` possède snapshot, admission et publication.
Le record privé conserve exactement route, contrôleur, politique effective,
aperçu, routage retenu, information incrémentale, durée et statut déjà publiés.
Un candidat `ActorState` temporaire sert chaque requête. Les champs d'historique,
actions, réservations et dynamique restent dans l'acteur vivant.

Avant et après : **O(n + P) en stockage**, n participants et P octets agrégés
des chemins admis. Le gain porte sur la constante des records : 984 octets par
participant sur ces captures GCC13 Release. Le transfert effectue O(n) mouvements
de champs, sans copie des buffers des chemins. Hors requêtes, admission et
libération donnent **O(n + S + R)** dans les deux versions : S spans de topologie
parcourus et R travail de destruction des payloads remplacés/abandonnés. Les
requêtes gardent leur propre complexité. Ces hypothèses figurent aussi dans le
commentaire détaillé de l'optimisation ; aucune destruction n'est annoncée O(1).

Les vecteurs utilisent le ledger existant ; les buffers de routes et snapshots
gardent leur décompte conservateur. Le contrôle annulation/échéance/révision et
la publication complète sans exception restent communs. Les cibles demandées
ne changent pas. La pile temporaire, les courbes, aperçus et données du monde
restent hors de ce compteur selon leurs propriétaires existants : **pas de gain
RSS ni de borne mémoire totale du processus revendiqués**. Aucun réglage,
algorithme, mode, ABI, seuil ou défaut numérique ajouté ; baseline164 inchangée.

## Cinq catégories retenues

1. **Admission mémoire.** Nouvelle régression permanente `arrival_storage.py` :
   populations8/16/32, deux poses et trois ordres répartis sur quatre variantes.
   Quotas explicitement choisis, 1 100 000 octets à32, proportionnels aux plus
   petits groupes. L'ancien binaire d6a8d4c9 refuse dès le groupe8 ; le candidat
   admet les quatre cohortes. Un octet sous chaque pic refuse sans publication.
   Il s'agit d'une cible de performance sur ces requêtes, pas d'une garantie
   d'admission de toute scène à ces quotas. Les captures n'observent qu'un pas.
2. **Transactions et consommateurs.** Windows :23/24 au premier passage,
   `editor-crowd-smoothing-3` timeout180,03s après35/36 variantes ;6/6 au dernier
   scope, dont le même test isolé **36/36 en105,90s**, délai180s inchangé.
   Union de24 contrats distincts qualifiés, aucune campagne unique24/24 annoncée.
   Linux :19/19 ciblés puis5/5 après réparation des includes directs. Le `.text`
   du rapporteur avant/après cette réparation est identique. Rapports, contrats
   physiques d'arrêt, reprises, replan-corpus, sous-régions, launcher et frontière
   passent dans ces scopes. Desktop Windows relié une dernière fois ; pas de GUI
   interactive ni de qualification globale des tests Studio.
3. **Non-régression des données et du SDK.**14 paires Linux :8 au démarrage et
   6 jusqu'à l'arrivée sur porte/îlot/flux opposés à8 et16. Rapports récursivement
   identiques hors champs de temps suffixés `_ms`/`_ns` et `preparation_bytes` ;
   tous les audits balayés passent. Les six paires complètes arrivent,72 acteurs
   par version. Le SDK natif statique Linux et le DLL C Windows sont byte-identiques
   à la livraison d6a8d4c9. Les21 anciens contrats/comparatifs et FFM/publication de
   [ce lot](../ground-nearby-arrivals-20261017/README.md) sont conservés par cette
   identité, **sans les annoncer comme relancés**. L'orchestration réactive complète
   C/Java, les corps mixtes/inclinés et la physique hôte restent ouverts.
4. **Architecture et durée de vie.** Deux unités strictes : adaptation et fixture
   C++ de placement ; cinq includes directs réparés, refus initial retenu.
   Complexité cognitive maximale14 dans l'unité de production. GCC13 et Clang22
   ASan/UBSan passent avec ces deux unités instrumentées, dépendances régulières :
   qualification partielle, pas sanitizer global. Ownership privé, ordre RAII du
   ledger, rollback et champs publiés revus. Format, syntaxe, IDE et diff passent.
5. **Mesures et profils.** Démarrage48 au quota omis, politique native-common
   inchangée,1 warmup et8 paires avec contrôle :112,75→114,32ms, contrôle113,69ms,
   non-régression qualifiée. **Aucun gain CPU revendiqué.** Deux profils499Hz,
   DWARF64K, à16 : mêmes953 pas,826779 prévisions,502519 contrôles de paires et
   110032 octets de prévision ;16 arrivées, aucune perte signalée ni symbole inconnu.
   La préparation représente environ0,19/0,29% inclusif de ces profils ; les
   prévisions d'arrêt environ52,37/53,09%. Ce sont des attributions échantillonnées,
   pas un gain mesuré. Images et stacks symbolisées retenues ; bruts perf locaux.

## Stockage mesuré

Même scène explicite de grille, un pas, quota de préparation omis2Mio. Le
diagramme compare le compteur contractuel, avec un axe commun et le quota en tirets.

| Acteurs | Avant (octets) | Après (octets) | Gain (octets) |
| --- | ---: | ---: | ---: |
| 8 | 281,440 | 273,568 | 7,872 |
| 16 | 563,136 | 547,392 | 15,744 |
| 32 | 1,125,760 | 1,094,272 | 31,488 |
| 48 | 1,688,640 | 1,641,408 | 47,232 |

![Pic de préparation](preparation.png)

Même exécution à16, même configuration : courbes/traces identiques. Traits et
disques verts : arrivées ; régions demandées en tirets gris. Les contrôles
numériques balayés établissent la sécurité dans ce périmètre, pas l'image seule.

![Routes conservées](routes.png)

## Refus conservés et prochaine action

Les neuf cas locaux64 du rapport `ground-intent-continuation-20261015` sont
rejoués sur le binaire d6a8d4c9 conservé : porte20/21 arrivées selon ordre,
îlot et flux opposés0 au premier arrêt. Les neuf restent en échec sûr.
Les pilotes de placement omis2Mio refusent : gabarit géométrique de la grille
ou du périmètre insuffisant pour certains groupes ; la grille de flux opposés
atteint le quota des routes. Après compaction, ce dernier refus intervient à
la62e préparation, contre60 précédemment : **pas une admission complète**.

Diagnostic distinct, public et explicite : grille64 avec préparation3Mio,
tous les autres réglages conservés. Les64 routes occupent2 188 544 octets et
sont publiées ; premier arrêt strict au pas493 (8,22s),0 arrivée. La même
configuration observée à3600pas via `--observe-stalls` donne **36/64 arrivées à60s**,
28 premières alertes conservées, verdict `failed`. Audit balayé positif,
séparation minimale≈7,76µm ; physique hôte non simulée. L'observation ne transforme
ni le premier refus ni ces28 alertes en succès et ne démontre pas une impossibilité
de progression future. Le quota omis reste2Mio ; ce profil3Mio est un diagnostic.

Gauche : arrêt strict de cette même exécution ; droite : observation prolongée,
pas un avant/après du correctif. Vert : arrivées ; rouge : alertes d'échec
conservées ; orange : non terminés ; tirets gris : régions finales.

![Observation des 64 acteurs](observation.png)

Prochaine action : analyser les routes d'accès et les28 acteurs restants sous
congestion, puis les autres contre-exemples locaux/réservés. Ne pas poursuivre
une hausse du quota comme solution unique. PLAN-001/ARCH-001 et `remaining`
restent ouverts ; huit grands optimums exacts CBS toujours hors clôture selon
la décision du14octobre, sans changement de leur contrat ni de leurs refus.

L'essai de ledger partagé des snapshots n'est pas intégré : il passe son contrat
isolé mais ne fait pas admettre le groupe64, les buffers directs dominant le coût.
Helper, test et cible expérimentaux retirés de l'arbre propriétaire. L'hypothèse
initiale «64 doivent tenir dans2Mio» est rejetée ; ce n'était pas un contrat
préexistant à assouplir. Ses refus et ceux du prototype restent dans les preuves.

## Rejeu et pièces

```powershell
python tools/test/development.py --scope arrival-storage --build build/Windows/editor --configuration Release --jobs 2
python tools/editor/tests/arrival_storage.py build/Windows/editor/tools/editor/rgn.editor-report.exe build/arrival-staging-replay
```

[Qualification structurée](qualification.json), [index et SHA256](evidence-index.json),
[preuves et commandes](evidence.tar.xz). Archive :505 fichiers
vérifiés individuellement ; les exécutables, objets et bruts mémoire de perf
restent dans les références locales. Les fenêtres et politiques de chaque
capture figurent dans leurs scènes/commandes. Les reports live Linux étaient
sous `/tmp`, copiés après achèvement. Référence de validation conservée ; aucun
worktree ajouté aux racines VCS de l'IDE. Aucun fichier Foxglove modifié.

[Flamme de référence](flame-reference.png) · [Flamme candidate](flame-candidate.png).
Largeur : temps CPU échantillonné inclusif ; les deux profils servent à
l'attribution des coûts et conservent les mêmes observations/counters.
