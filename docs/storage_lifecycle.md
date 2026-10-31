# Cycle de vie du stockage

Décision du 24 octobre 2026, sous ARCH-001. Le relevé initial du checkout local
compte **173,913 Go** de fichiers, dont **163,116 Go dans `build/`** ; Go décimaux,
liens de répertoire non suivis. Cette accumulation de validations locales est
un défaut de gestion des artefacts, pas une taille acceptable du SDK distribué.
Après le nettoyage initial vérifié : **37,431 Go**, dont **26,634 Go dans `build/`**,
environ 136,5 Go récupérés ; références et preuves conservées.
[Périmètre, inventaire et limites](../test/benchmarks/reports/storage-cleanup-20261024/README.md).

## Développement et reconstruction

- Réutiliser les arbres CMake/Gradle configurés, y compris après un échec.
  `tools/test/development.py` redemande un build incrémental ; il ne crée pas
  une copie complète du SDK par tentative. Ne pas ajouter cette copie dans
  un wrapper de campagne.
- Après restauration de sources, vérifier que l'image exécutée correspond aux
  entrées restaurées. Une copie qui conserve un ancien horodatage peut laisser
  Ninja réutiliser l'objet instrumenté ; un CTest vert et un build sans travail
  ne prouvent pas cette correspondance. Si nécessaire, invalider seulement les
  entrées affectées, puis conserver la trace de recompilation et les identités
  des sources/images. Ne pas recréer le SDK ou supprimer l'arbre pour cela.
  [Échec conservé et restauration qualifiée](../test/benchmarks/reports/support-refusal-20261031/README.md#restauration--un-binaire-périmé-détecté).
- Avant de reconfigurer un arbre existant, relever et réutiliser ses exécutables
  `CMAKE_COMMAND` et `CMAKE_MAKE_PROGRAM`. Un changement d'outillage nécessaire
  doit être explicite et validé. Même un passage du chemin long du compilateur
  à son alias Windows 8.3 change la commande enregistrée par Ninja et peut
  invalider les objets alors que les sources sont identiques. Conserver ce
  diagnostic ; ne pas effacer les caches/objets pour le contourner.
  Le runner de développement sélectionne automatiquement les chemins CMake/CTest
  du cache, sans normaliser leurs alias. Si l'un manque, il refuse avant build ;
  un remplacement exige l'option explicite correspondante. Il ne relance pas
  automatiquement un build ou un test échoué et ne nettoie pas leurs objets.
- Avant une campagne volumineuse, relever l'espace libre, estimer ses sorties
  et choisir explicitement leur emplacement et leur rétention. Réduire la
  portée ou nettoyer les produits remplacés si l'espace ne suffit pas.
  Pour comparer des rapports volumineux, traiter une paire à la fois et conserver
  les écarts scalaires, compteurs et identités de routes. Référencer les captures
  déjà archivées/vérifiées ; ne pas sérialiser une seconde arborescence complète
  avant/après avec géométrie/scène/traces répétées. Mesurer aussi les résumés
  générés et retirer un dérivé redondant après vérification de ses sources.
  Un manque de place ne justifie ni une validation tronquée déclarée réussie,
  ni un benchmark rejoué jusqu'à réussite.
- Conserver l'arbre de travail courant, les outils nécessaires, la référence
  utilisée par la comparaison ouverte, les changements non intégrés et les
  diagnostics originaux. Les sources de régression et reçus restent utiles
  après suppression d'un ancien exécutable reconstructible.
- Une fois les résultats relus et les preuves archivées/vérifiées, supprimer
  les anciens objets, exécutables et copies de SDK devenus inutiles. Retirer
  aussi les extractions temporaires et doublons de profils ; conserver les
  profils nécessaires à une investigation encore ouverte.
- Faire le bilan à chaque lot terminé. Le scratch Linux/WSL compte aussi :
  copier une preuve terminée dans le checkout ne donne pas une raison de
  conserver indéfiniment sa seconde copie sous `/tmp`.

Un échec de test ne justifie pas une reconstruction complète : conserver les
objets réutilisables et relancer la portée nécessaire dans le même arbre.
Si un objet doit être reconstruit, son remplacement ne doit pas entraîner
la conservation d'une nouvelle copie complète du SDK. Garder un ancien binaire
seulement tant qu'une comparaison ou investigation ouverte l'exige.
Le [nettoyage complémentaire](../test/benchmarks/reports/storage-review-20261025/README.md)
conserve les arbres courants tout en retirant les doublons vérifiés ; les
références et diagnostics restent récupérables sans restaurer tous les lots.
La [réduction de huit autres conteneurs](../test/benchmarks/reports/storage-compact-20261025/README.md) retire encore
1,366 Go logiques après comparaison intégrale, sans nouvelle copie du SDK.
Le [retrait des comparaisons closes](../test/benchmarks/reports/storage-final-20261025/README.md) conserve les sept sources en attente, les références actives et les builds courants : `build/` passe de 21.726 à 19.713 Go logiques. Huit lots terminés sont retirés après conservation des entrées/résultats ; huit ZIP et deux conteneurs bruts sont remplacés sans perte. 184.93 Mo Linux logiques sont retirés de 63 scratchs fermés. Sept vérificateurs historiques et 27 empreintes préservées passent ; aucun rebuild déclenché. Rétention des autres writers toujours ouverte, aucune contraction du VHD revendiquée.
Ce relevé local ne mesure ni la taille installée du SDK ni l’allocation du VHD.

La conservation d'un échec signifie préserver son entrée reproductible,
sa commande, ses paramètres, son identité de source/binaire et sa sortie,
pas conserver sans limite toutes ses reconstructions intermédiaires.
Ne supprimer une référence de comparaison encore nécessaire qu'après son
remplacement vérifié. Garder les worktrees détachés requis et leur enregistrement Git.

Une nouvelle tentative utilise donc le même arbre configuré. Si un arbre doit
réellement être remplacé pour corriger une incompatibilité, conserver d'abord
le diagnostic et l'identité des entrées, puis retirer ses produits remplacés ;
ne pas garder une copie complète de chaque tentative. La recompression sans
perte des preuves reste possible après comparaison de chaque fichier : le
[complément du 25 octobre](../test/benchmarks/reports/storage-retention-20261025/README.md)
donne les remplacements de deux ZIP historiques et le retrait des copies WSL.

## Vérification Maven

Le writer Gradle de vérification possède un conteneur exclusif choisi par
`-Prgn.java.verificationDir`, par défaut `<build Java>/verification-publication`.
Il garde un résultat validé et au plus un candidat de tentative. `previous/` est
un état transitoire de renommage/récupération, pas une copie supplémentaire.
Le verrou est interprocessus ; liens, jonctions, chemins inconnus et dépôts non
possédés sont refusés avant nettoyage. Une publication échouée garde son candidat
jusqu’à la prochaine invocation explicite : archiver ce diagnostic avant reprise.
Les cinq payloads doivent correspondre octet pour octet aux sorties Gradle
courantes ; aucune génération historique ne peut compléter un candidat incomplet.
Le contrat ne borne pas la taille des JAR produits et ne couvre pas les autres
writers. Anciennes sorties, MavenLocal et dépôts utilisateur ne sont pas adoptés
ni effacés. [Cinq catégories de validation et limites](../test/benchmarks/reports/java-publication-retention-20261030/README.md).

<a id="Garde-headless-Studio"></a>
## Garde headless Studio

Le seul garde `editor-headless-launcher` utilise
`<sortie choisie>/retained-contracts`, marqué par son protocole. Il conserve une
seule `latest.zip`, vérifiée avec `campaign.evidence.archive_reports` avant
remplacement, puis retire son scratch exact. Les rapports natifs, entrées, logs,
commandes, résultats par cas et exception éventuelle sont dans cette archive.
La nouvelle invocation explicite remplace la preuve précédente, même échouée :
l’archiver ailleurs d’abord si son investigation reste ouverte. La réservation
`active` obtenue par mkdir exclut les concurrents ; sa présence signifie une
réservation ou une interruption, jamais une preuve de processus vivant.

Après timeout/interruption, l’état des descendants peut être inconnu : aucune
archive ni suppression du scratch n’est tentée. Un échec d’archivage ou de retrait
conserve également la réservation et interdit une nouvelle allocation lors
d’un retry. Lire `active/work.txt`, vérifier les processus réels, arrêter les
écrivains éventuels, préserver/vérifier la preuve nécessaire et seulement ensuite
retirer explicitement les sorties possédées et la réservation pour reprendre.
Ne jamais supprimer un chemin seulement parce qu’il figure dans ce fichier.
Il n’y a ni reprise implicite, ni expiration arbitraire du verrou.

Liens/jonctions et entrées inconnues du conteneur sont refusés avant mutation.
Les anciens `contracts-*`/`summary.json`, les campagnes utilisateur, Native et
les autres writers gardent leurs contrats ; aucun nettoyage par glob. Ce contrat
coopératif suppose un système local compatible et aucune mutation extérieure
des fichiers possédés. Il borne les générations, pas la taille du rapport produit.
[Qualification et limites](../test/benchmarks/reports/headless-retention-20261030/README.md).

## Produit et application hôte

La navigation ordinaire ne doit pas créer de fichiers de rapports, profils,
arbres de build ou caches persistants. Toute nouvelle écriture persistante
doit être explicitement activée, possédée par son service et documentée :
destination choisie par l'utilisateur, limites configurables en octets et/ou
rétention, nettoyage limité aux fichiers possédés, erreurs de stockage typées.
Vérifier aussi disque plein, arrêt/annulation et redémarrage. Aucun nettoyage
automatique ne doit supprimer les fichiers de l'application hôte ou d'un autre
projet. Les caches en mémoire gardent leurs contrats séparés.

L'installation CMake courante énumère les bibliothèques SDK, headers, métadonnées
CMake et notices ; elle n'installe pas le dossier `build/` complet
(`modules/rgn-engine/CMakeLists.txt`). Le runner de développement et les campagnes Studio
sont des outils explicites. Cela ne constitue pas un audit exhaustif de toutes
les extensions ou écritures de l'application hôte : vérifier chaque nouveau
writer à sa frontière, sans promettre une absence universelle d'I/O.

## Nettoyage local sûr

Inventorier et borner les chemins absolus à la racine visée avant toute
suppression. Refuser les liens/jonctions et les fichiers modifiés depuis
l'inventaire. Vérifier les processus actifs, les arbres configurés et les
références utilisés. Préserver les fichiers versionnés et les changements
utilisateur. Mesurer les octets retirés et le reliquat ; ne pas annoncer une
taille allouée NTFS à partir de la seule somme des tailles logiques.
