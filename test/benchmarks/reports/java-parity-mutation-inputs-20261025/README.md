# Mutations du garde de parité Java

Le garde Windows dépassait deux fois sa limite CTest de 60 s. Ses mutations
relisaient les mêmes fichiers de fixture : le profil mesure 47 236 appels au
lecteur de source pour 67 audits. Les overlays lisent maintenant le snapshot
immuable déjà possédé par la fixture ; le vrai audit initial reste obligatoire.
Le garde de production et son cache limité à un appel restent inchangés.

## Contrats conservés

Les 14 tests passent et couvrent cinq catégories : dépôt réel et configuration,
identités/inscriptions d’algorithmes, transports et statuts C/Java, appelants et
persistance Studio, fraîcheur des modifications/découvertes de fichiers. Les
deux derniers tests utilisent explicitement le lecteur disque original sur
leur répertoire temporaire ; aucun cache entre audits n’est autorisé.
Les 67 audits et 44 556 traitements Java sont conservés dans les deux profils.

Sous Windows, CTest passe en **28,32 s** sous les mêmes 60 s, puis le graphe
Gradle check/nativeTest/build/verifyPublication passe. Son premier essai Java
avait échoué sur le verrou du cache Gradle hors sandbox ; seule cette étape
a été reprise avec l’accès requis. La référence Linux finit ses **16 contrats**
et Java/FFM/publication ; les 14 tests de fixture modifiée passent aussi seuls
en 25,05 s. Ces validations ciblées ne qualifient pas tout le projet.

Le profil Windows passe de 63,90 à 30,96 s ; les lectures de source diminuent
à **4 231**, les audits restent à 67. Ces mesures diagnostiquent le coût du
garde, sans revendication de gain de navigation ni de benchmark multiplateforme.
Pour A audits, F fichiers et S caractères, les overlays évitent les relectures
O(A×S) ; parsing O(A×S), découverte O(A×F), snapshot disque O(S+F) et mémoire
retenue O(S+F) demeurent, avec les audits disque de fraîcheur dédiés.

## Preuves et limites

[Archive vérifiée](evidence.zip), [empreintes et reçus](manifest.json).
Les timeouts originaux et les deux lancements de profil invalides sont conservés :
un premier n’exécutait aucun test, un second rencontrait la longueur maximale
de chemin Windows pendant la création de fixture. Leur code de sortie ne vaut
pas un passage ; seuls les journaux confirmant 14 tests et OK sont retenus.

Aucun SDK ni défaut, budget, seuil ou algorithme de navigation modifié.
REG-002/ARCH-001 restent ouverts ; 120 cases cochées et 102 ouvertes inchangées.
Prochaine action : qualifier l’élimination générique des estimations de routes
structurellement dominées, puis reprendre le prototype Ground sauvegardé.
