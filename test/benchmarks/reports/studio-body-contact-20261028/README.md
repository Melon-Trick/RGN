# Studio : formes et requêtes de contact partagées

KIN-001 / ARCH-001 / REG-002, base `d30e6ecb`, 28 octobre 2026.

La régression reproduit une divergence d'identité corporelle : BodyAudit accepte
une forme inconnue comme capsule alors que `actorCollisionShape` la refuse.
Le transform de cette identité n'applique pas non plus la rotation de capsule.
Une identité invalide ne doit pas obtenir un oracle physique par fallback.

La conversion Jolt consomme désormais le contrat natif partagé pour l'identité
et les dimensions. Les formes connues gardent leurs calculs : boîte, capsule,
sphère conservatrice lorsque la section cylindrique est nulle. Les dimensions
strictement positives restent requises, aucune tolérance ni configuration
utilisateur modifiée. BodyAudit demeure un oracle de formes rigides retenu,
sans nouvelle autorité, stratégie de navigation ou simulation de contact.
Aucune optimisation ou amélioration CPU/RSS n'est revendiquée.

## Cinq catégories de contrôle

- Identité : refus explicite des identités inconnues aux entrées terrain et aux
  deux positions d'une paire. La régression avant correctif reste conservée.
- Paroi fine : endpoints libres et chevauchement initial, deux sens, temps
  d'impact calculé indépendamment depuis la demi-largeur, normale opposée.
- Sol : tangence, départ séparant et réception exacte admis ; pénétration refusée
  avant l'endpoint. Il ne s'agit pas d'une réponse gravitationnelle ou d'impulsion.
- Mouvement relatif : échanges, inversion des corps, translation commune et
  transport du point de contact au temps d'impact. Aucun contact créé entre
  deux corps séparés qui gardent leur vitesse relative nulle.
- Représentation : deux corps, capsule compacte devenant sphère et capsule haute,
  trois échelles, deux orientations et deux origines. Les mélanges boîte/capsule
  sont contrôlés dans les deux ordres ; support retenu historique conservé.

Les invariants analytiques utilisent des marges de fixture explicites ; aucune
marge de production élargie. Ces requêtes ne prouvent pas la récupération après
mutation ni la réponse physique d'un hôte ou des collisions balistiques arbitraires.

Par OS : 48 variantes de géométrie, 96 paires relatives et trois refus de frontière ;
le support retenu conserve ses 72 variantes. Deux seuls CTests sont sélectionnés,
puis le seul test de contact après correction des imports/documentation. La revue
stricte et cognitive porte sur les deux unités. Le cast invalide de fixture garde
une annotation locale du checker EnumCastOutOfRange : enum scoped à représentation
int fixe, identité volontairement non admise, comme dans le [contrat conservé](../enum-contracts-20261025/README.md).
Les deux imports manquants sont ajoutés ; aucune politique globale Clang modifiée.

![Contrats ciblés par plateforme](metrics.png)

Les deux archives Native restent identiques à la référence conservée du lot
précédent. Les timings des builds ne sont pas des mesures de navigation : le
premier Linux inclut la régénération CMake lente sur le système partagé WSL.

## Refus historique retenu

Le consommateur direct `editor-reports` échoue sur `recast-1-0-0`, navigation
`incomplete`, avec son plafond de 1 800 pas inchangé. L'ancienne source BodyAudit
est restaurée puis **réellement reconstruite** : même refus, trente sorties
(22 rapports, huit scènes) identiques hors durées (`_ms`, `_ns`, `Ms`). Ce corpus
n'est pas déclaré passant.
La première tentative de référence ne reconstruisait rien parce que Copy-Item
conservait l'ancien timestamp ; elle est marquée inutilisable, puis remplacée
par le reçu avec compilation de `body_audit.cpp`. La source est ensuite restaurée
avec timestamp frais. Les tests positifs ciblés ne masquent pas cet échec.
Suite : isoler l'arrivée dans le suivi, sans relever le nombre de pas ni retirer
l'assertion. REG-002/KIN-001 et la case physique composite restent ouverts.
À la coupure, le corps progresse encore : 78,761 m parcourus sur une polyligne
de 82,683 m, 3,562 m du but et vitesse de dernière corde 2,072 m/s, sans première
erreur physique. Cela ne prouve ni une erreur de courbure terminale ni
l'impossibilité du plafond de 30 s ; la prochaine isolation doit les distinguer.

Les 57 fichiers Windows préexistants ont été déplacés sans copie puis restaurés
avec empreintes identiques. Les sorties des deux échecs sont archivées et vérifiées
avant retrait : 25 763 999 octets bruts et 4 402 610 octets de scratch retirés.
Les preuves finales occupent 721 140 octets d'archive ; seul NEXT reste dans le
scratch. Le reçu cleanup conserve les empreintes et portées de retrait. Ce sont
des octets logiques, sans revendication de contraction du VHD WSL.
Les builds configurés sont réutilisés ; aucun SDK dupliqué.
L'ancien problème LibVEX/Jolt n'est pas rejoué sous Memcheck. Le premier wrapper
Linux à fins CRLF s'arrête avant compilation : script LF corrigé, seuls ses
répertoires vides vérifiés sont retirés. Aucun résultat de ce lancement n'est admis.

Rejeu ciblé : scopes `studio-body-contact`, `studio-body-support` ; le scope
`studio-body-contact-consumers` conserve également le consommateur Recast en refus.
Aucun test Java, benchmark ou campagne Studio globale n'est sélectionné.
Compteur `remaining` inchangé : 128/222, 94 ouvertes.
