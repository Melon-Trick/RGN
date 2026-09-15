# Vol par agent, Timeline et nettoyage — 15 septembre 2026

Le vol est une permission du profil, distincte du domaine choisi pour le programme
et des données disponibles dans le monde. `flight()` C++/Java ajoute Volume à la
liste existante ; le C ABI transporte cette même liste. Aucun booléen concurrent,
appel terminal de builder ou changement de layout ABI n'est ajouté.

Dans l'éditeur : **Autoriser le vol**, puis **Déplacement → Vol 3D** dans la popup
de l'agent. Ground et Volume peuvent cohabiter. Les gabarits volants ne modifient
pas la construction Ground ; chaque acteur garde sa contrainte de déplacement,
avec avoidance commune et contrôle du corps. Les scènes 1/2 sont migrées au
schéma 3 sans écraser leurs permissions explicites.

[Scène marcheur / volant](../../../../tools/editor/examples/mixed-ground-flight.json).
Les commandes du runner sont dans **Chronologie**, avec Timeline, Bilan et Mesures.
Les calques ne portent plus les commandes ni les métriques d'exécution.

## Validation conservée

- **24/24 cartes**, **24/24 variantes de fluidité** et **4/4 croisements mixtes**
  sur Windows ARM64 et Linux ARM64. Les hashes des 24 scènes et leurs durées
  simulées sont identiques au lot fluidité précédent sur chaque hôte.
- Régression avant/après Windows : l'ancien runner autorise le vol malgré une
  liste Ground explicite ; le nouveau renvoie `domain_denied`. Conservation des
  droits personnalisés, import historique et refus d'une liste vide vérifiés.
- **85/85 contrats natifs Windows**, dont Recast, après suppression du helper.
  Suites éditeur : **10/11 Windows**, **9/10 Linux**. L'unique refus est l'ancien
  second saut projeté hors portée (environ 4,17 m pour 4 m), conservé sans changement.
- Tests ImGui Windows : case Vol limitée à l'agent sélectionné, révocation et
  commande Pas depuis l'historique. Captures du vrai exécutable inspectées.
- Java/FFM Linux : vol permis, marcheur refusé avec `NO_PATH`, permission révoquée,
  API et ABI existantes. Les tests utilisent la bibliothèque native complète du
  lot précédent : le builder relaie les IDs déjà pris en charge par cette ABI.
- clang-tidy : toutes les unités C++ modifiées passent. Ruff passe.
- Audit de duplication : couverture libclang des 96 fichiers signalés par
  Tree-sitter, douze passes CPD, **894 candidats revus**. Trois empreintes sont
  actualisées après lecture : les deux vues typées de debug et les expansions
  des sérialiseurs JSON. Les règles et seuils restent inchangés.

Les durées simulées inchangées ne sont pas une mesure de performance CPU. Aucun
nouveau résultat des 21 benchmarks historiques n'est revendiqué dans ce lot.

## Code inutilisé : portée réelle

CLion n'est plus installé à son ancien emplacement ; son moteur d'inspection
n'a donc pas été exécuté. clang-tidy utilise la base de compilation Windows.
Cppcheck 2.13.0 est extrait localement depuis les paquets Ubuntu, sans installation
administrateur, et analyse **355 unités** du build Linux complet et de l'éditeur.

Son rapport brut contient 141 candidats de fonctions inutilisées. Les exemples
contrôlés comprennent des exports publics, setters, callbacks et fonctions de
dépendances : `compareItem<0/1/2>` est passé à `qsort`, et `verdictLabel` ainsi que
`ViewOptions::show` sont utilisés par le GUI absent du build headless. Les deux
signalements Morton lisent une branche `if constexpr` qui n'existe pas en 2D.
La macro de plateforme Jolt et une expansion nlohmann limitent encore le parsing.
Ces sorties ne constituent pas une preuve globale de zéro code mort.

Le retrait confirmé concerne `NavigationTestVolume::estimatedOcclusionFraction` :
seules sa déclaration et sa définition existaient dans `git grep`, et cette
bibliothèque sert uniquement aux tests. Les cibles complètes se reconstruisent et
les 85 contrats passent sans elle. L'ancien membre `Document::groundMode`, une
remise à zéro redondante et l'include devenu inutile après déplacement du panneau
sont aussi supprimés. Les API publiques et les interfaces de dépendances restent
conservées ; les limites de l'audit restent dans `remaining.md`.

## Rejouer

```sh
ctest --test-dir build/Linux/editor-headless/tools/editor -R 'editor-(domains|campaign|fluidity)' --output-on-failure
python tools/editor/headless.py --all
```

Sous Windows, utiliser `build/Windows/native-dev/tools/editor` avec CTest ;
`editor-input` vérifie les contrôles ImGui sans lancer de fenêtre. Les captures
ont été produites séparément avec l'exécutable graphique et `--capture`.

Les programmes de l'éditeur ne changent pas automatiquement entre sol et vol ;
décollage/atterrissage et simulation complète des contacts restent à intégrer.
Les rapports conservent `physics=not_simulated`.

`summary.json` conserve les verdicts et l'empreinte de `evidence.zip`. L'archive
contient les rapports natifs, contrôles, audits et le diff du code validé ; elle
exclut exécutables, caches, paquets téléchargés et captures PPM non compressées.

![Timeline native](timeline.png)

![Permission dans la popup agent](agent-flight.png)
