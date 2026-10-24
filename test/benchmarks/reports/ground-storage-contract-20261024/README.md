# Ground : contrat de stockage transactionnel — 24 octobre 2026

Tickets LINT-002 / ARCH-001. Référence complète `e34ddf6467438595266558b8fc576a1b0f52ed70`,
Windows MinGW et Linux GCC13 x86_64 Release ; ABI1.139 et baseline164 conservées.

Le conteneur privé poursuivait resize/push/constructeurs après allocation nulle ;
assign pouvait publier size>capacity et écrire hors bloc. Les cinq sondes de la
référence sont conservées : quatre crashs par OS et une violation taille/capacité.
Le contrat partagé possède désormais le stockage candidat et ses éléments construits.
reserve retourne false ; les mutateurs void/constructeurs signalent un fait privé,
intercepté aux cinq frontières bool existantes des régions, contours et détail.
Les exceptions étrangères restent étrangères. Aucune exception de stockage ne
franchit le provider dans le périmètre injecté. Les destructeurs doivent être
non levants ; l’alignement et la compatibilité des callbacks restent à leur propriétaire.

Intention, contrôles géométriques, admission du provider et exécution sont conservés.
Le stockage ne publie rien. Une sortie géométrique privée peut rester partielle sur
false ; le provider libère ce candidat et garde le maillage admis. Le helper local
ensureRowWorkspace est retiré après découverte ; croissance et initialisation sont
partagées, sans seconde politique régionale. Aucun défaut/quota/mode public relevé.

Cinq catégories du contrat permanent `rgn.ground-storage` :

| Catégorie | Vérifications |
| --- | --- |
| Ordre et propriété | croissance/doublement, scalaires initialisés, alias push/resize/assign, copie indépendante, hints, clear/swap/pop |
| Allocation refusée | reserve, resize, push, deux assign, copie et construction ; adresse/size/capacité/valeurs conservées |
| Éléments non triviaux | chaque copie levante dans croissance et queue préallouée ; enfants imbriqués et destructeurs équilibrés |
| Domaine de tailles | vide/null, négatif, limite intptr/octet ; pas de callback sur compte invalide |
| Admission complète | 3 partitions ×2 échelles/translations ×2 réglages de détail ;775 allocations injectées,739 refus et36 réservations facultatives acceptées, route publiée encore utilisable |

Les complexités, pics ancien+nouveau bloc et coûts exclus sont commentés au kernel.
assign non vide prépare un bloc même à capacité suffisante pour garantir rollback
et alias sans imposer une affectation non levante à T. Les consommateurs actuels
emploient assign via leurs constructeurs de copie ; aucun gain CPU revendiqué.
Les réservations facultatives historiques restent facultatives ; pas de retry ajouté.

Validation retenue :17 contrats natifs et5 contrats de ports par OS, puis
Gradle check/nativeTest/build/verifyPublication dans un seul graphe par OS.
Revue Linux stricte :cinq sources de production, fixture et header direct propres.
Le premier essai non configuré et les trois constats de fixture corrigés sont conservés.
ASan/UBSan/float-cast instrumente les27 unités adaptées de build,le provider et la
fixture ;le reste du SDK n’est pas instrumenté. Memcheck du SDK lié :56169 allocations/
libérations,67555413octets alloués au total,zéro erreur/fuite. Le premier lancement
Memcheck a précédé l’existence de son exécutable ;le refus d’infrastructure et sa
continuation sont explicites,sans prétendre à un premier passage intégral.
Douze tailles privées et24 identités de timers conservées par OS ;193 headers publics
et schéma inchangés. Trois cartes Recast Dungeon/nav_test/undulating,mondes édités
et deux sens :208 paires concordantes après retrait des quatre seules durées et
bijection contrôlée des identités de source propres à chaque processus.
21 contrats absolus de benchmark Linux passent ;18 binaires identiques et trois
comparatifs contrôlés passent leurs seuils originaux,sans inconclusif ni réglage modifié.

| Processus (médiane ms,8 échantillons/rôle) | Référence | Candidat |
| --- | ---: | ---: |
| ground-navigation | 223.807 | 226.578 |
| ground-streaming | 384.933 | 385.748 |
| ground-scenarios | 16.681 | 16.838 |

Il s’agit de durées du processus,distinctes des métriques internes du solveur ;aucun gain CPU revendiqué.


Les images `reference.png` et `candidate.png` viennent de la sortie native Dungeon,
phase0/query13. Orange=monolithique,bleu=streaming,gris=géométrie ;mêmes axes/relief×4.
Trajets/corridors conservés ; durées affichées descriptives de ces captures, sans
verdict de performance. Deux images inspectées.

Limites : cette campagne finie ne qualifie pas tout épuisement mémoire système,
les callbacks/destructeurs non conformes, tous les champs compacts, les coordonnées
mesh, les identités régionales restantes, la parité de configuration Java, le
scan statique global, toute la GUI ou les neuf grands refus Ground. Pas de clôture
ARCH-001/LINT-002/PLAN-001. Le relevé initial8fea4def demeure daté, sans recomptage.

Preuves : `qualification.json`, `evidence.zip`, `manifest.json` et `verify.py`.
Les scripts conservent leurs paramètres/recettes, sources ciblées et SHA des deux
SDK complets. Rejouer les scripts depuis la racine avec les SDK figés du commit
référence sous build/ground-storage-contract-20261024/reference ; les rapports
WSL sont produits dans /tmp avant copie finale. Aucun assemblage partiel d’objets
pour les corpus/benchmarks ; seul le passage instrumenté décrit sa couverture.
