# Propriétaires des modèles physiques — 22 octobre 2026

ARCH-001, référence `fa37ac4b`, ABI1.138/configuration/défauts conservés.
Véhicule et six degrés de liberté ont chacun leur implémentation sous
`native/src/motion/models/built_in/`, derrière `INavigationMotionModel` existant.
Le fichier d'origine garde les contrats de données et de validation communs.
Le kernel privé partage les calculs de finitude, clamp et intégration, sans
copier les algorithmes. Les209 anciennes lignes remplacées sont retirées.
Aucun registre parallèle, type public ou algorithme nouveau.

| Rôle | Contrat conservé |
| --- | --- |
| Intent | état, contrôles, environnement et configuration possédée par le modèle |
| Candidate | `NavigationMotionStep` calculé depuis une entrée, sans publication de monde |
| Certificate | validation de données seulement ; ce résultat ne certifie ni collision ni séparation collective |
| Admission | reste chez le driver/exécuteur et ses consommateurs, pas dans le modèle numérique |
| ExecutionAuthority | progression possédée par les consommateurs existants ; aucun nouvel état d'exécution dans les kernels |

Cinq catégories :

- **Substitution et données.**486 configurations par plateforme sous le même
  port polymorphe : deux modèles, trois masses, trois vitesses dont les deux
  côtés du seuil existant, trois pas, trois environnements et trois contrôles.
  Les7776 pas et tous leurs champs binaires sont identiques avant/après sur
  chaque OS. Dix requêtes invalides par OS gardent leurs exceptions typées.
  Aucune identité numérique inter-OS n'est revendiquée.
- **Propriété et références.**19 contrats par OS couvrent API C++/C, registre,
  réentrance, copies/déplacements, callbacks et erreurs, drivers/actions,
  Engine, dynamiques Studio et continuation. Le contrat API natif existant
  compare aussi1000 pas par modèle avec le transport C et conserve son CSV.
  Les deux CSV avant/après sont identiques, octet par octet par OS.
- **Ports et invariants.**Java complet/FFM/publication locale et un contrôle
  d'exports C supplémentaire passent par OS ; ownership des packages et
  configuration sont inclus. Aucun algorithme Java ni réglage recopié.
- **Code et mémoire.**1940 tokens de cinq corps/kernels sont conservés ; seules
  portée/liaison `inline` des helpers communs et organisation changent. Six
  étapes Clang passent après retrait de deux imports inutiles, diagnostic
  initial retenu. Memcheck du contrat API :97 allocations/libérations,
  zéro erreur/fuite et zéro suppression.
- **Coût de composition.**Callgrind conserve la somme des instructions
  inclusives des deux fonctions de pas :17988641 sur le même probe Linux.
  Attribution véhicule9247520→9247960 et vol8741121→8740681, soit440 instructions
  redistribuées dans chaque sens. Cela ne mesure ni RSS, ni temps mural, ni FPS
  global ; aucun gain CPU revendiqué. Aucune modification supplémentaire des
  validations n'est intégrée sur la base d'un coût hypothétique.

![Mesures natives inchangées des deux modèles](models.png)

Orange = véhicule, bleu =6-DoF ; positions et vitesses produites par le contrat
C++/C,1000 pas de0,002s, masses1400/1000kg. Les axes spatiaux ont la même échelle ;
la chute du modèle spatial correspond aux contrôles/environnement de la fixture,
pas à une trajectoire de navigation certifiée. Figure inspectée, générée avec
l'outil existant depuis le CSV Linux final.

L'inspection corrige aussi trois mentions périmées de `algorithm_strategies.md` :
post-traitement Volume, géométries Studio et destinations de comportements ont
réellement leurs contrats, registres et implémentations séparés. Leurs sources
sont retenues pour vérifier cette propriété ; ce n'est pas une nouvelle campagne
fonctionnelle de ces trois familles. L'adaptateur de partition Ground reste à
revoir avant déclaration de migration entière ; ARCH-001/PLAN-001 restent ouverts.

Reproduction : les recettes `tools/test/development.py` avec policy et les probes
sont dans `evidence.zip`. `python verify.py --current` contrôle les reçus et
sources sans reconstruire les deux SDK. Les binaires de référence privés restent
sous `build/motion-model-owners-20261022` et `/tmp` pour les diagnostics actifs ;
aucun worktree, nouveau mode, seuil relâché ou fonctionnalité livré.
