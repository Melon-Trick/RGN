# Prévoir puis freiner un plan piloté discret

1er novembre 2026, ARCH-001/KIN-001, parent `5d6fb819e`.

| Mêmes48 parcours privés, par OS | Avant | Après |
| --- | ---: | ---: |
| Allers-retours réellement terminés | 41 | 42 |
| Allers réellement terminés | 44 | 45 |
| Anciennes réussites conservées | 41 | 41 |
| CSV entièrement identiques, travail compris | — | 36 |
| Refus support / natif / certificat terminal | 5 / 1 / 1 | 4 / 1 / 1 |

`barrier-linear-5` termine son aller-retour en1931 updates au lieu d’un refus
au retour après1259 updates. `barrier-linear-2` termine maintenant l’aller et
refuse au retour après859 updates, au lieu du refus initial après355 updates.
Les six refus restants sont conservés ; aucune arrivée fictive, relance ou
preuve générale d’infaisabilité n’est déduite de cette campagne finie.

## Cause partagée et contrat de composition

Le déclencheur piloté exigeait une trajectoire courbe. De plus, l’intention du
follower discret ignorait le booléen d’anticipation : retirer seulement le garde
aurait pu répéter une commande dont le préfixe venait d’être refusé.

Le même calcul de coasting est maintenant accessible aux plans pilotés discrets,
avec les validations et limites configurées existantes. Le contrôleur cinématique
conserve son anticipation réservée aux courbes et ses règles de récupération :
il ne répète pas un mouvement discret refusé sous une autre politique.

Après refus factuel du préfixe, la composition pilotée discrète sélectionne
l’intention `supportBrake` déjà possédée par le contrôleur. Le petit port
`ControllerIntentAccess::supportBrake` donne accès à cette phase existante ; aucun
algorithme de freinage concurrent n’est ajouté. La route, son ordre, la distance
restante et le mode utilisateur sont conservés. Ce freinage est transitoire,
sans déclaration d’arrivée. Les courbes gardent leur anticipation de courbure.

Le même fitter prépare la réponse originale ; limites natives, support balayé,
validation indépendante finale et reçu effectif restent obligatoires. Le modèle
peut rester mobile ou refuser : une demande d’arrêt n’autorise ni vitesse nulle
inventée ni nouvelle promesse de parking. Le sélecteur d’intention peut toujours
différer avant modèle ; un refus/exception restaure le suivi et vide l’origine.

Intent et ses phases restent chez le contrôleur, Candidate chez le préparateur,
Certificate chez les portes réellement exécutées. Admission de source/permission
et l’unique ExecutionAuthority World restent extérieures. Contrats statiques et
interface de rollout existants permettent la substitution ; aucun World vivant
dans le driver natif, bus global, nouveau mode ou autorité cachée. Les wrappers
privés ne changent pas la disposition des valeurs publiques ou l’ABI C.

Le chemin direct remplacé dans la composition ne reste pas en concurrence ;
les producteurs de courbe/discret et le noyau de freinage sont réutilisés.
Les includes directs manquants des en-têtes touchés sont explicités.

## Preuves ciblées

- Régression rouge Windows avant correction : le plan est explicitement discret,
  son coasting sort du support, mais le préflight ne demande aucune prévision.
  Le build passe et seul `driven-motion` échoue sur cette nouvelle assertion.
- Quatre seuls CTests directs par OS après correction : `driven-motion`,
  `driven-motion-api`, `movement-controller`, `lab-physics-branch`. Les anciennes
  sorties restent exactes hors la nouvelle ligne du contrat discret.
- Douze variantes (trois échelles, deux sens, deux orientations), cinq catégories :
  déclenchement discret, différé avant modèle, réponse physique passive sans arrêt
  fictif, refus de support, et préflight sûr/désactivé/invalide. Le mode persistant,
  le suivi, l’origine et le travail effectif sont contrôlés.
- Les48 parcours affectés par OS conservent les41 réussites précédentes. Les36 CSV
  plats/courbes sont identiques. Parmi les12 CSV linéaires avec obstacle modifiés,
  sept ne changent que le travail ; cinq ont aussi des différences hors travail.
- Sur trois meshes Recast, leurs versions éditées et les deux sens :60 requêtes
  par OS,48 candidats vérifiés et12 refus avant fit ; stdout exactement conservés.
  Aucune arrivée physique sur Recast n’est déduite de ces requêtes.
- Format et12 revues stricte/cognitive des six unités passent. Les premiers
  diagnostics d’includes restent archivés et exclus de la qualification finale.

Le déclencheur reste une heuristique directionnelle, pas un certificat de
distance d’arrêt. Les contacts peuvent invalider des réponses pourtant permises
par la pose géométrique et les contrôles disponibles ne prouvent pas la
contrôlabilité de chaque état. Les refus0/2/6 linéaires et6 spline restent
spatiaux ;3 linéaire reste natif et9 natural reste terminal. Suite : qualifier
les captures précédant ces contacts avant de modifier le déclenchement ou
l’admission ; conserver les limites et les refus effectivement observés.

Le choix de phase et son transport sont en O(1) propre, sans allocation ou état
retenu supplémentaire. Le calcul de coasting garde son coût de requête géométrique.
Un préfixe fait au plus N préparations configurées, en O(N) orchestration/O(1)
pile ; fitting, géométrie, backend, callbacks, allocation et destruction gardent
leurs coûts. Un worker,1376 octets de métadonnées,16384 de payload et plafonds
2048 pas/jambe,81920000 opérations/épisode restent inchangés. Ces bornes ne
représentent pas la RSS totale de Jolt. Aucun gain CPU n’est annoncé.

![Observations physiques et résultats](journeys.png)

Traces : `barrier-linear-5`,1932 frames réellement observées avec repos aux deux
arrivées. Barres : mêmes48 situations Windows ; vert aller-retour, orange aller
seul, gris aucun aller. Les totaux Linux sont vérifiés séparément.

## Un graphe de piles exploitable, sans prétendre mesurer le CPU

Le collecteur GDB lance le même binaire Release, sans rebuild/instrumentation.
Il utilise le [mode MI asynchrone](https://sourceware.org/gdb/current/onlinedocs/gdb.html/Asynchronous-and-non_002dstop-modes.html),
[interrompt/reprend l’enfant](https://sourceware.org/gdb/current/onlinedocs/gdb.html/GDB_002fMI-Program-Execution.html)
et lit sa [pile arrêtée](https://sourceware.org/gdb/current/onlinedocs/gdb.html/GDB_002fMI-Stack-Manipulation.html).
Une première collecte mélangeait des fragments de stdout natif aux réponses MI ;
ce diagnostic reste conservé, sans qualification. Le
[terminal enfant séparé](https://sourceware.org/gdb/current/onlinedocs/gdb.html/GDB_002fMI-Miscellaneous-Commands.html)
retire ce mélange. Aucun changement système, téléchargement de symboles ou
installation n’est nécessaire. Durée maximale45s,128 piles et logs bornés ;
intervalle demandé25ms, arrêt/reprise et unwind exclus de tout gain annoncé.

La collecte finale termine normalement avec108 piles du thread principal ;
CSV et stdout de `barrier-linear-5` sont exactement identiques au rejeu normal.
102 piles contiennent Jolt,51 l’application réelle et44 le fitter/replay privé.
Ce sont des comptes inclusifs. Les attentes/synchronisations du thread principal
ne décrivent pas le CPU des autres threads ; symboles optimisés/inlines et lignes
source peuvent manquer. Ces observations orientent l’examen des deux chemins
physiques sans démontrer un goulot CPU ou justifier une optimisation du solveur.

![Occurrences de piles interrompues](stacks.png)

Bleu : RGN ; orange : Jolt ; violet : bibliothèques/autres. Largeur : occurrences,
sans pourcentage CPU. [Version SVG avec symboles au survol](stacks.svg),
[faits du profil](profile.json), [qualification](qualification.json),
[preuves](archive.json), [stockage](storage.json). Arbres configurés réutilisés,
aucune copie de SDK/binaire ; scratch propre archivé puis retiré après
vérification. Compteur128/222 inchangé ; dense, perturbations, autres corps et
navigation physique publique généralisée restent ouverts.
