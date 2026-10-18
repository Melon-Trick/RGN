# Sorties Gradle isolées par build natif — 18 octobre 2026

La boucle `tools/test/development.py` utilise désormais par défaut
`<build-natif>/java-development/` pour les sorties Gradle et son cache de projet.
Les builds Windows et Linux gardent ainsi leurs propres chemins et verrous.
`--java-build-dir` conserve le choix explicite de l'utilisateur ; le cache de
dépendances de l'hôte et les commandes Gradle directes restent inchangés.

Le défaut observé était un refus Spotless sous Windows : un chemin de source
Linux mémorisé était repris sous la forme `C:\mnt\c\…`, hors du projet Java.
Les 105 tests natifs de cette exécution avaient passé ; la phase Java s'arrêtait
sur le contrôle de formatage, avant les tests FFM. Le rapport refusé est conservé.
Isoler explicitement les sorties permet ensuite à la même validation Java de
passer ; l'isolation devient maintenant le comportement par défaut du runner.
Aucun cache existant n'est supprimé.

## Contrat et trois catégories de validation

| Catégorie | Preuve retenue |
| --- | --- |
| Régression de la commande | Nouveau contrat rouge avant correction : absence de `--project-cache-dir` quand l'option utilisateur est omise. Huit tests unitaires passent ensuite sous Windows et Linux : racines distinctes selon le build, override conservé, cache de dépendances non redirigé, même graphe `check nativeTest` et publication |
| Exécution Java réelle | Windows : ancien emplacement refusé par Spotless ; emplacement explicite isolé passant, puis omission de l'option avec le nouveau défaut passant. API contracts, Spotless, Javadoc, suite FFM, build et vérification de publication locale passent dans les deux exécutions isolées |
| Outillage élargi | Suite du runner sous Windows : 168 tests découverts, 166 exécutés, deux ignorés, aucune erreur. Les huit tests Linux sont conservés séparément ; aucune suite d'outillage Linux globale ni exécution FFM Linux avec le nouveau défaut n'est annoncée ici |

Le répertoire par défaut est dérivé du build CMake choisi par l'utilisateur,
qui appartient déjà à un hôte/toolchain. Le script d'initialisation Gradle et
les arguments exacts restent enregistrés dans chaque rapport. Les chemins
passent comme arguments et propriété système, sans interpolation dans du code
Gradle exécutable. Les classes sont compilées par Gradle et réutilisées par
`nativeTest` ; aucun runner Java autonome supplémentaire n'est lancé.

Ce lot corrige l'ownership des sorties de validation. Il ne change ni code
Java produit, ni ABI, ni algorithme natif, ni budget de navigation, et ne livre
aucun gain CPU. La DLL utilisée est celle du lot de lecture de points en cours,
identifiée dans `qualification.json` ; sa qualification native indépendante
n'est pas déduite de ce correctif d'outillage. Les preuves des autres chantiers
et leurs refus restent datés de leurs propres campagnes.

Les sorties anciennes restent disponibles. Pour les commandes Gradle directes
ou un override volontairement partagé, l'utilisateur reste responsable du choix
de répertoires adaptés aux hôtes. `remaining` conserve 108 cases cochées et
104 ouvertes ; REG-002 reste partiel pour ses autres obligations.

`validation.tar.xz` retient sources avant/après, régression rouge/verte, logs
Java et recettes, suite élargie et commandes Linux. `manifest.json` vérifie
taille et SHA-256 de chaque membre après réouverture. Aucun cache de dépendances,
exécutable natif ou sortie personnelle étrangère au lot n'est embarqué.
