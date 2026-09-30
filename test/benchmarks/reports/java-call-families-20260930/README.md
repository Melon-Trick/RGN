# Dispatch Java par fonctionnalité

Base `c5783864`, Windows ARM64/JDK 25, 30 septembre 2026.

`NativeFunctions` compose **46 familles**, de 1 à 31 méthodes. Les 548 handles
métier ont un propriétaire unique ; les trois entrées bootstrap restent dans le
contexte commun. 102 consommateurs migrés, y compris le chargement Surface et
les références de méthodes utilisées lors de la destruction. Le helper de sortie
scalaire est partagé avec le protocole des handles et des erreurs.

Comparaison conservée : **541 méthodes métier** inchangées après normalisation
des espaces et qualification du contexte ; **548 descripteurs de binding**
strictement identiques après normalisation des espaces. Pas d'algorithme Java
ajouté, de changement ABI ou d'API exportée. Initialisation toujours immédiate,
vérification finale de version après branchement des familles.

Six contrôles CTest, contrats Java, suite FFM complète, Spotless, Javadoc et
publication Maven locale passent en **31,97 s**. La garde des frontières a
11 tests et interdit la réintroduction de downcalls dans la composition.

Analyse jscpd : 48 fichiers couverts, seuil 15 lignes / 150 tokens. Le contrôle
brut refuse 15 clones (4 %) : revue des 30 intervalles, tous limités aux imports
avant déclaration de classe. Aucun corps exécutable parmi ces signalements.
Les seuils et le rapport refusé sont conservés, sans masquer ces imports dans les
sources pour satisfaire l'outil. Cela ne prouve pas une absence globale de duplication.

[Archive vérifiée](validation.zip) : manifestes, équivalence, compilation initiale
refusée puis corrigée, campagne complète et revue des clones. Le kernel natif,
Studio et la revue globale des fonctionnalités restent ouverts sous ARCH-001.
