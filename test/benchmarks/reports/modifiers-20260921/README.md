# Modificateurs — 21 septembre 2026

Base `1fe84fcd`. Windows ARM64, Release LLVM MinGW 20260826, Java 25.0.3.
[Contrat et limites](../../../../docs/navigation_modifiers.md).
`evidence.zip` contient les journaux initiaux/finals, XML, audits, CSV natif et
un manifeste SHA-256. `routes.png` est générée à partir de ce CSV et inspectée.

- Rejeu complet : **159/159**, incluant Recast, les 21 contrats de benchmarks,
  terrains édités et tests éditeur. Le cas de détour ajouté pour l'image est
  ensuite validé séparément.
- Minimal : **97/98 au premier passage** ; le nouveau cas de détour utilisait
  l'algorithme par défaut alors que son oracle supposait des expansions A*.
  Après sélection explicite d'A*, comme dans le contrat historique, le rejeu
  ciblé passe : **98 contrats distincts validés**. Aucun algorithme ni seuil changé.
- Java complet/minimal : suites FFM et javac strict passent, y compris le
  pipeline compilé utilisé après fermeture de la politique et de son magasin.
  Spotless/Javadoc passent.
- Clang-tidy : six unités propres après correction des includes directs et
  séparation de deux assertions portant sur des appels mutateurs successifs.
- Parité : **284 fonctions, 15 configurations**, builders et champs vérifiés.
  Défauts générés synchronisés ; registre numérique : 73 candidats. Les deux
  ajouts sont des initialisations ABI de sortie/masques existants.
- Une seule racine Git IDE ; aucune branche ni worktree créé.

La preuve de compilation `modifiers-contract-before.log` refuse l'ancien filtre
comme politique commune ; le même contrôle passe avec le nouvel adaptateur.
Les contrats natifs couvrent Ground/Surface/Volume, aller/retour, coût ×3,
refus d'usage, ancien filtre, snapshots indépendants et destructions. C/Java
vérifient les bits hauts, toutes les propriétés, clear/retrait/mise à jour,
historique d'invalidation et conservation de la génération.

Le premier oracle de coût comparait une longueur après post-traitement à un coût
de recherche pondéré ; les deux ne sont pas le même résultat. Il a été remplacé
par la comparaison de deux politiques homogènes. Les premiers refus et leurs
valeurs sont conservés, ainsi que le refus Java d'un contexte de test sans domaine.
Le cas visuel compare point par point le nouveau port à l'ancien filtre A*.
La zone échantillonne les destinations d'arêtes : elle ne certifie pas tous les
segments traversant son intérieur, notamment avec des recherches any-angle.

Audit AST : 1124 fichiers, 6410 méthodes, 128 fichiers avec erreurs de parsing ;
zéro clone exact substantiel de production/support. Normalisés substantiels :
C++39, Java43. Les nouveaux rapprochements concernent l'énumération indexée,
les compteurs et l'écriture/lecture FFM de contrats distincts ; aucune logique
sémantique ou recherche n'a été recopiée. PMD : 13 groupes exacts C++ historiques,
zéro Java/support ; jscpd conserve les deux clones d'imports Java et son refus
au seuil zéro. Les rapports complets sont retenus, sans prétendre à un dépôt
entièrement exempt de duplication ou à la clôture de LINT-002.

Pas de nouveau comparatif temporel : aucun algorithme ni défaut de recherche
existant n'est changé. Le refus antérieur 20/21, REG-002 et la validation Linux
indisponible restent ouverts. L'occlusion autonome et les accès directs des
providers empêchent encore de clore ARCH-001.

Rejeu visuel :

```powershell
# Ajouter les DLL natives à PATH, puis :
build/Windows/native-dev/native/tests/beyond-the-stars.modifier-api.exe build/modifiers-routes.csv
python tools/visualization/render_modifiers.py --input build/modifiers-routes.csv --output build/modifiers.png --configuration 'Release · Windows ARM64'
```
