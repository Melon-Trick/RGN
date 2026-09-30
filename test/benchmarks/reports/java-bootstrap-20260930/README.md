# Contexte ABI partagé

Base `87db2312`, Windows ARM64/JDK 25, 30 septembre 2026.

`calls/runtime/NativeCallContext` possède la négociation ABI, la lecture de
version, les erreurs et le protocole de sortie des handles. `NativeFunctions`
consomme ce contexte. Les corps et vérifications restent identiques ; la
vérification finale de version se fait après le branchement de tous les appels.

Le garde de parité découvre les unités de `calls`, couvre toujours **551** entrées
C et **51** configurations et recherche les consommateurs hors de l'unité
déclarante. Une mutation supprimant `GET_VERSION` du contexte est refusée.

Six contrôles CTest, contrats Java, suite FFM complète, Spotless, Javadoc et
publication locale passent en **33,95 s**. Les quatre tests Python de parité,
incluant les mutations de champs et d'algorithmes historiques, passent aussi.
[Rapports complets](validation.zip). Pas de modification d'algorithme natif.

La séparation des familles d'appels, du kernel natif et de Studio reste ouverte.
