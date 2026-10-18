# Guidance stationnaire publique — 18 octobre 2026

Le proposant géométrique possède un seul contrat natif public :
`proposeNavigationStationaryGroundRoute`. C expose
`rgn_navigation_stationary_ground_propose` ; Java expose
`RGN.proposeStationaryGroundRoute`. Les deux transports délèguent au même noyau.
L’ancien header privé est retiré ; le souspackage privé porte désormais seulement
la validation d’exécution commune, utilisée avant staging et géométrie. Aucun algorithme
n’est copié dans les bindings. La composition de mouvement Studio reste ouverte.

## Contrats et architecture

Les observations de toutes les occupations fixes, le terrain et les contrôles
sont empruntés synchroniquement. Le corps mobile doit être à l’arrêt exact ;
une observation mobile/inconnue n’est pas assimilée à un obstacle stationnaire.
La sphère doit borner toutes les orientations. Le propriétaire reste responsable
des permissions, read-sets, fitting/dynamique, certification corporelle et installation
collective. Ni déplacement, ni arrivée, ni autorité sur un corps externe ne sont publiés.

Les calculs du moteur et les 216 variantes originales sont conservés après
promotion des noms/includes/namespace. Un seul changement de validation est ajouté :
le flag `fineGraph`, propre à une capture de provider/Engine absente de ce port,
est refusé explicitement. La preuve normalisée conserve cette exception nommée
et le test qui refusait avant le correctif. Les trois stratégies CPU existantes
restent partagées ; aucun nouveau mode ou réglage par défaut n’est ajouté.

Le contrat privé `guidance/execution_contract.h` partage la validation des
capacités et ledgers entre noyau et transport, avant toute allocation de staging.
Le transport C utilise les adaptateurs existants de terrain, exécution, routage
et tableaux à stride. Il capture les observations avant les callbacks, charge
ses buffers au ledger choisi, et distingue erreur de transport et refus de chemin.
Le compteur consommé est conservé même si le callback échoue ; aucun préfixe
n’est alors publié. Java restitue l’exception hôte originale : cette exception
termine la séquence, sans reprise implicite avec un ancien compteur. Les compteurs
Java conservent les bits unsigned64 ; dépassement natif refusé sans wrap/reset.

ABI1.130 : nouvelle entrée à4464, table4472 octets sur64bits. Body60, Query56,
Work32 et Info32. Query emprunte son mover par pointeur : étendre un corps ne
peut pas déplacer les autres champs de la requête. L’essai inline104 est un
prototype exclu de la livraison. Émetteur natif et table Java contrôlent chaque
champ ; ancien préfixe1.7 et registre560exports passent. Java requiert1.130.
Les règles et responsabilités sont dans [le contrat](../../../../docs/stationary_ground_guidance.md).

## Cinq catégories de preuves

1. Géométrie native :216 variantes et contrats de refus/contrôle/ownership passent
   sous Windows, GCC et Clang. Les sanitaires sont partiels : objets ciblés
   instrumentés, archives natives et dépendances existantes non instrumentées.
2. Bindings :72 cas partagés =trois échelles ×quatre rotations ×deux ordres ×trois
   stratégies. Décalages des centres non nuls. Les deux ports ont les mêmes
   compteurs/statuts et288points identiques bit à bit. Audit continu indépendant
   des segments/sphères dans le C11, sans réutiliser le certificat de production.
3. Refus et ressources :17 cas C11 couvrent notamment corps mobile, quotas, terrain
   périmé/refusant, mémoire, annulation, backend incompatible, callback échouant,
   records/stride erronés, sortie courte, compteur initial incohérent, NaN, mover
   nul, fineGraph non supporté et ledgers incompatibles avant staging. Sorties intactes sur refus ; ledger nul en fin.
   Java ajoute limites unsigned64, exception originale et source de liste copiée.
4. Frontières :layout ABI, imports, dépendances de transport, contrat configuration,
   parité et publication Java passent. Trois unités strictes ; nouveau transport
   cognitif23, capture7, noyau partagé au plus15. Aucun score global annoncé.
5. Consommateurs historiques :51 contrats Windows passent avant la correction du
   Javadoc Java ; le refus Javadoc est conservé. Cela inclut Dungeon/Undulating,
   incrémental/provider/Ground/Surface, corpus de formations et mouvements, anciens
   contrôleurs/intents, ownership et build desktop. La suite finale de dix contrats,
   toute la FFM et publication locale passent après les modifications comportementales
   de ce lot. Les campagnes précédentes ne sont pas renommées en passe globale.

Les includes seuls sont réparés ensuite, sans changement des corps, et le contrat
C est rejoué dans windows-release. Les trois compilateurs et la revue stricte
requalifient les sources finales. La validation C/Java complète est `windows-admission/20261018-063913-d15b59cd`.
Les trois compilations/contrats Linux courants sont `linux-*-release` et la revue
courante est `strict-release`. Chaque phase Linux a six reçus : noyau, fixture,
transport C, link,216variantes/contrats, compilation C11. **Le nouveau transport C
Linux et son consommateur C11 sont compilés seulement** ; pas de C ABI/FFM Linux
exécutée dans ce lot. Le noyau est lié au SDK gelé dont le SHA est vérifié ; ce
n’est pas une nouvelle publication complète du SDK Linux. Les arbres Ninja cités
sont des modèles de commandes, pas des références Git.

## Coûts et limites

Pour B obstacles, V≤4B+2 et E arcs admis : préparation dense O(V²B) visites de
bornes plus callbacks, stockage O(V+E), recherche du routeur partagée. Chord direct
O(B) visites/O(1) stockage local C++. Le C ajoute capture/staging O(B+K) en temps
et mémoire, K≤min(capacité,maxNodes,4B+2), au même ledger. Il peut donc refuser un
ledger vide là où le port C++ à spans n’alloue pas. Java borne également son
Arena par cette cardinalité ; elle reste hors du ledger natif. Allocateurs,
callbacks, recherche/tri et destructions ont leurs propres coûts. Pas de borne RSS.
Les commentaires propriétaires détaillent ces coûts ; aucun gain CPU revendiqué.

Le graphe fini n’est pas complet : noPath n’est pas une impossibilité géométrique.
Les quotas, contrôles et seuils sont conservés ; aucun repli CPU silencieux.
Ce lot ne modifie pas la recherche des consommateurs historiques : pas de nouvelle
qualification chronométrée des21benchmarks ni de flamme artificielle de l’API.
Les profils/limites précédents restent dans leurs rapports datés. Les tests Recast
existants font partie des51contrats ; aucune nouvelle campagne de corpus n’est
prétendue pour un déplacement d’interface et ses adaptateurs.

Les tentatives interrompues, diagnostics de compilation/includes, refus Javadoc,
record C mal formé initialement classé internalError, compteur C perdu sur exception,
fineGraph accepté, ledgers incompatibles masqués par un refus de staging
et constante Java STRUCT_SIZE erronée restent archivés. Ces essais
ne sont pas des validations finales. Les layouts inline104 sont des prototypes.
Les binaires finaux et JARs sont gelés hors Git avec SHA ; aucune archive brute
antérieure n’est remplacée et aucun worktree/VCSRoot n’est ajouté.

![Parité des observations natives](parity.png)

Bleu=C11, croix orange=Java FFM ; projection XY des ancres avec échelles identiques.
Le compteur d’expansions est mesuré ; il n’est pas un temps CPU. Inspection visuelle
réalisée. Les corps/physique hôte ne sont pas simulés par cette figure.

PLAN-001/ARCH-001/PUB-001 restent partiels. Prochaine action : qualification C ABI
Linux de cette entrée et composition Studio sous permission distincte, avec
freinage, observations immuables, fitting admis, sources/stamps et publication
collective. Ne pas détourner allowRestedRetarget, réservé aux membres déjà dans
leur région originale. Deux capsules lentes, autres blocages Ground, physique
hôte, incrémental/fields, formations et GPU restent ouverts. Les huit grands
optimums exacts CBS demeurent hors critères de clôture, selon le périmètre accepté.

Reproduction Windows : `python tools/test/development.py --scope stationary-guidance-public --build build/Windows/editor --configuration Release --publication`.
La boucle ciblée finale utilise la politique exacte conservée dans l’archive,
pas une sélection implicite. Linux : `qualify.py gcc|clang|sanitize -release`,
puis `strict_release.py` ; les commandes, versions/configurations et sources
sont conservées. `compare_bindings.py` capture le stdout natif complet parce
que le JUnit tronque les sorties passantes ; aucune observation n’est reconstruite
à partir d’un stdout tronqué. Renderer : `tools/visualization/render_stationary_guidance_parity.py`.

[Archive de validation](validation.zip) : 1236178 octets ; SHA-256 `62c021fa1f02fc14016d31d33c9e1ac19c3a71e2048e341704062d5fb67e2fab`. Chaque entrée est contrôlée par le manifeste. Les binaires hors Git sont identifiés par SHA, pas inclus dans cette archive.
