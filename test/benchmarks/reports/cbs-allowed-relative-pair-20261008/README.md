# CBS : preuve de paire sur les départs relatifs autorisés

PLAN-001 / ARCH-001, 8 octobre 2026, parent `b039fe0d1be8206c1a908fa768ce8cd97ea8cc0c`.
Prototype privé conservé dans les preuves ; aucune source native livrée activée.

## Résultat

717 preuves commencées, 717 terminées,
28787 admissions supplémentaires de départs relatifs,
0 préparations renforcées au-dessus de la borne de matching initiale,
64 paires vides et 0 résultats non classés.
Les compteurs portent sur les paires sélectionnées par le matching existant,
avec routes fixées et intervalle DBM resserré ; aucune extrapolation aux autres paires.
Les valeurs started−finished couvrent les interruptions, sans publication.
Deux catalogues12 et huit24 par variante sont rejoués sous les caps originaux
1000000 contrôles / 4096 nœuds / 64MiB, exact/facteur1 et sécurité conservés.
Les contrôles sont identiques aux historiques hors temps. Arrivées du prototype :
petits [12, 12], grands [0, 0, 0, 0, 0, 0, 0, 0].
Conserver la régression et la preuve locale ; ne pas annoncer une résolution globale.
Le prototype reste exclu de main :les64 refus locaux ne compensent pas ses
probes supplémentaires et aucun des huit grands catalogues n'arrive au quota.
Suite :faire consommer au matching une borne de paire contrainte locale,après
la publication inchangée du minimum non contraint. Distinguer l'objectif de
paire de l'objectif complet sous contrats ;laisser l'agrégation existante
exacte/conservatrice certifier les groupes disjoints. Les bandes physiques
déjà certifiées peuvent éviter des scans redondants,sous admission payée et
sans combler une composante claire entre deux bandes de collision.

## Cinq catégories

1. Contrats et architecture : requête portant un certificat d'admission relatif
   emprunté, routes fixes, floors certifiés du nœud, fenêtre et intervalle L≤x−y≤U.
   Pour chaque différence d, le kernel donne x=max(A,B+d),y=max(B,A−d), le corner
   minimal composante par composante. Deux bras monotones sont fusionnés selon
   l'objectif complet ; le premier contact clair fournit le minimum de cette
   relaxation, même avec plusieurs bandes de collision séparées. Aucun postulat
   de contact contigu. Contrat stratégie/ports partagés, kernel de valeur,
   orchestration des bras, adaptateur de nœud, composition centrale et I/O séparés.
   Contrat du nœud,projection de l'objectif et implémentations activée/désactivée
   ont chacun leur fichier ; aucun mode copié par cas Studio.
   Une vue d'options empruntée réutilise context.assignCost : aucun second fold
   natif ni gain de paire additionné. L'ancien minimum scalaire et les publications
   agrégées restent intacts ; la nouvelle preuve est uniquement réduite par max
   dans la préparation du même nœud, sans cache ni Node/ABI supplémentaire.
   Le propriétaire expérimental porte une identité C++ distincte de celle des
   objets historiques. Les copies sous build/ sont des inputs de validation,
   pas des algorithmes copiés dans main ou de nouveaux modes publics.
2. Oracles indépendants :1913574 optima par build, fenêtres0..4,floors/intervalles,
   tous les masques de contact relatif avec bandes arbitrairement disjointes,
   trois objectifs canoniques à échelles/pondérations/arrondis différents.
   Dix-huit contre-exemples du vrai kernel radial :5 ticks reste sa borne sûre,
   et la nouvelle preuve trouve7 sous contrainte ou5 en fenêtre libre ; fenêtres
   8/12/24,échelles.125/1/16 et orientation inversée. Quatre vrais layouts DBM,
   masque non fixé/fenêtre pleine sans probe,réduction locale,mesures de requête,
   neuf points d'annulation,absence d'admission/dépassements signed/floors/coût
   invalides. Le vrai SearchContext vérifie l'ordre du fold et sa vue empruntée ;
   ports/report désactivés sans effet. Quatre builds NDEBUG/Werror :GCC13 Windows,
   Clang22/GCC13 Linux,ASan/UBSan.
3. Revue stricte native et fixtures≤17, sans nouveau suppressor. Trois mutants
   compilables rouges :intervalle ignoré,bras non fusionnés,interruption publiée.
   Les includes directs et les cinq membres spéciaux du propriétaire I/O ont été
   réparés après refus strict ; les receipts refusés restent distincts des verts.
   Sources finales figées et identiques au build actif, quatre contrats et mutants.
   L'extraction des rôles conserve bibliothèque et Studio identiques octet par
   octet ; les replays et les21 consommateurs déjà exécutés gardent cette identité,
   et les cinq contrats sont recompilés avec les fichiers finaux.
   Contrôle compilé avant les suppressions purement mécaniques d'include/moves et
   les extensions de fixtures ; ses sources et binaires sont conservés séparément.
4. Anciens consommateurs :21 CTest CBS/Recast relinkés ; cinq contrats recompilés
   contre le propriétaire expérimental par renommage de type dans le test uniquement,
   preuve désactivée par défaut. Leurs appels réels à la bibliothèque native utilisent
   le build actif ; la fixture dédiée qualifie l'adaptateur activé. Dix CSV externes
   Dungeon/Undulating,ordinaires et groupes2/4/8/16 :mondes originaux/édités et
   directions aller/retour vérifiés sur chaque fichier. Objets relinkés et sources
   recompilées ne constituent pas une qualification universelle des templates.
5. Studio :20 replays exacts,catalogues12/24,corps mixtes,ordre et transformations,
   aller/retour. Sécurité,facteur/caps/configuration consommés vérifiés ; figures
   natives du renderer partagé,bleu=arrivée/rouge=quota,axes communs par figure.
   Ce lot ne qualifie ni CPU,mémoire totale,Java,desktopGUI ni toutes topologies.

| Cas | Commencées / terminées | Probes admis | Bornes renforcées | Arrivées | Contrôles |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 155 / 155 | 3056 | 0 | 12 | 699742 |
| catalog-12-volume-True | 1 / 1 | 11 | 0 | 12 | 163997 |
| catalog-24-volume-False | 94 / 94 | 2965 | 0 | 0 | 1000000 |
| catalog-24-volume-True | 53 / 53 | 3066 | 0 | 0 | 1000000 |
| catalog-24-volume-True-order | 61 / 61 | 3465 | 0 | 0 | 1000000 |
| catalog-24-volume-True-transform | 59 / 59 | 3353 | 0 | 0 | 1000000 |
| catalog-24-volume-False-mixed | 73 / 73 | 3344 | 0 | 0 | 1000000 |
| catalog-24-volume-False-order | 90 / 90 | 3055 | 0 | 0 | 1000000 |
| catalog-24-volume-False-transform | 82 / 82 | 3872 | 0 | 0 | 1000000 |
| catalog-24-volume-True-mixed | 49 / 49 | 2600 | 0 | 0 | 1000000 |

## Domaine et limites

L'oracle physique est celui de la requête native, avec son cache relatif et ses
charges propres ; une admission explicite est ajoutée par corner sondé. Les
autres contraintes et trous unary restent relaxés. Une paire claire ne garantit
pas une solution de foule. Les résultats dépendent du nœud : aucune écriture
dans une clé scalaire/agrégée sans ses contraintes,snapshot,routes,floors et cap.
Le max conserve une borne sûre sans combiner des gains de paires chevauchantes.
Une interruption reste un refus, pas un optimum ni une paire vide. Les compteurs
privés sont hors PMR ; aucun accroissement de quota,exception de fixture ni
relâchement de seuil. Aucun ticket clos et aucune conformité globale démontrée.

[CBSH2-RTC des auteurs](https://github.com/Jiaoyang-Li/CBSH2-RTC/blob/main/src/CBSHeuristic.cpp)
reconstruit les contraintes du nœud dans solve2Agents et les inclut dans la clé.
[WDG §5–6](https://www.ijcai.org/proceedings/2019/0063.pdf) motive les preuves de
dépendance pondérées ; ces garanties sur grilles ne sont pas transférées aux
catalogues finis et corps continus RGN. Aucun code externe copié.
