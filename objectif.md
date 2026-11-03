# Objectif RGN

Conduire la refonte définie dans le [cahier des charges](cahier_des_charges.md),
selon [l’organisation approuvée](docs/architecture.md), avec un petit noyau,
des sous-projets Gradle et une première tranche verticale qualifiée.

## Tâche courante — T03 : établir le build Gradle/C++ minimal

### Contexte et périmètre

L’utilisateur approuve l’organisation C++/Gradle et autorise sa réalisation.
Il souhaite reprendre le Studio existant comme base de test du nouveau produit.
Les anciennes sources de navigation restent retirées ; aucune bibliothèque
GitHub n’est récupérée. Le premier lot rétablit le build avant le portage du
Studio. Il n’expose pas de faux solveur ou de capacité de navigation factice.

### Décisions de cette tâche

- **D01 — Gradle compose, CMake possède le natif.** Accord T02, sources
  S15/S16/S17. Réutiliser la distribution Gradle déjà installée et les outils
  CMake/Ninja/compilateur relevés dans les caches locaux, sans les recopier.
  Versions et checksum du wrapper explicitement retenus après inspection.
- **D02 — Seulement les propriétaires utiles.** Créer le premier sous-projet
  `rgn-kernel`. Java reste absent jusqu’au choix du transport ; le sous-projet
  Studio sera ajouté dès sa première tranche exécutable. Pas de projets vides
  donnant une impression de SDK/Studio déjà livrés. Accord T02, S18/S21/S03.
- **D03 — Contrat de build minimal, pas d’algorithme prématuré.** Une cible CMake
  publique de kernel portant standard C++, métadonnées de version générées et
  package consommable. Compiler un vrai consommateur de ce contrat ; ne pas
  inventer une fonction de navigation pour forcer une bibliothèque compilée.
  Les métadonnées sont structurelles, sans réglage comportemental. S16/S18/S21.
- **D04 — Sorties possédées.** Gradle nettoie uniquement ses sorties ; jamais
  tout `build/`, une référence Git ou un SDK utilisateur. Les arbres configurés
  sont réutilisés après échec et entre essais. La campagne reste courte et
  l’espace disque est mesuré. Exigence utilisateur, S15/S16/S17.
- **D05 — Code nouveau privé, notices historiques conservées.** Appliquer un
  avis de droits réservé au code original nouveau sous `modules/`, distinct des
  licences historiques/amont. Aucun changement de visibilité ou révocation de
  droits anciens. Pas de code tiers intégré par ce lot. Exigence utilisateur,
  textes S26/S27/S28 ; pas une nouvelle licence de distribution commerciale.
- **D06 — Adapter la validation au produit réintroduit.** Remplacer la porte
  temporaire interdisant tout build par une porte de fondation ; garder la
  protection contre le retour de l’ancien Engine, des vieux bindings et de
  ses lanceurs. Préserver les preuves historiques et les entrées utiles.

### Validation attendue — cinq catégories ciblées

1. Graphe Gradle et compilation d’un consommateur C++ du kernel.
2. Package CMake autonome installé et consommé hors graphe Gradle.
3. Réutilisation incrémentale du même arbre et absence de copie de SDK.
4. Configuration invalide refusée sans effacer le dernier arbre valide.
5. Clean borné et conservation des références/fixtures/profilage.

Les preuves ne qualifieront pas une recherche, des agents, un binding ou Studio.
Conserver les commandes et limites dans la documentation de réalisation.

### Prochaine action

Relever outils/caches et versions, écrire le petit graphe Gradle/CMake, générer
le wrapper depuis la distribution locale, puis qualifier ces cinq catégories.
Après clôture : documenter le résultat dans `docs/` et remplacer ce contexte par
la tâche de reprise des bases Studio (rendu/édition sans ancien runtime).
