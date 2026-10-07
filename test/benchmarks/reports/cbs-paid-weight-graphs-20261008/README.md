# CBS exact : matrices payées et marge d’agrégation vérifiée

PLAN-001 / ARCH-001, 8 octobre 2026, produit `7ec5c7b8`.
Sur les **132 matrices sélectionnées capturées**, la borne native atteint
l’optimum entier vérifié avec les contraintes présentes. Leur réagrégation
seule ne peut donc relever cette borne. **Diagnostic privé, aucune activation.**
Le lot distingue aussi 226 identités complètes sans marque positive ; leur
existence ne constitue pas une preuve de coût, de conflit ou de NoPath.

## Cinq catégories

1. **Contrats et ownership.** Port emprunté readonly/noexcept pour copier les
   unités, poids et résultats déjà payés, séparé de la collecte et du noyau
   de matching unique. Le collecteur conserve ses appels/charges/retours ;
   composition privée, copies de contexte transmettant le port, Node88/104
   inchangés. La capacité de métadonnées `complete` est distincte de
   `retained` positif : aucun coût ni certificat de faisabilité ne s’échappe.
   Buffer possédé avant verrous, snapshots de valeurs, aucune vue empruntée
   retenue ; record sans allocation, I/O après libération des verrous.
   Capacité128 et 6375424 octets hors PMR : mémoire totale et CPU non qualifiés.
   Aucun mode public/ABI/Java ajouté ; aucune copie de solveur natif.
2. **Quatre builds et substitutions.** Clang22/GCC13 Linux, GCC13 Windows,
   ASan/UBSan NDEBUG. Par build :768 graphes historiques du domaine général,
   1536 recherches/393216 combinaisons indépendantes/384 identités exactes,
   distincts des288 optima du raffinement existant. Les9216 cas entiers sur64
   graphes indépendants, sept refus numériques, zéro signé et lectures
   unaires passent. Les288 comparaisons du port présent/nul, deux layouts,
   six exposants/24 permutations conservent borne/normalisation/travail/PMR
   et vérifient la matrice copiée. Ces fixtures ne prouvent pas à elles seules
   tous les retours interrompus ou l’exhaustivité des statuts de capture.
3. **Revue stricte et réparations.** Native/fixture passent au seuil17 inchangé,
   contrats/collecte/noyau/composition/I/O séparés. Le premier échec de fixture
   (déclaration mal placée et includes quote doublant le header) est conservé,
   corrigé avant quatre builds et replays. Une première receipt Windows
   héritait de compteurs de timing étrangers au driver : métadonnées corrigées,
   original retenu, binaire/log inchangés. La version finale de capacité
   complète a ses propres builds/stricts/replays ; aucun transfert par source
   seule et aucune qualification globale.
4. **Douze replays de diagnostic.** Six après réparation, puis six avec
   capacité complète distincte : tous les champs historiques hors temps
   identiques, options/objectifs/routes/travail/états/PMR/sécurité compris.
   Exact/facteur1 et caps1000000/4096/64MiB conservés. Deux12 arrivent,
   quatre24 au quota ; quatre autres grands cas non rejoués. Aucun gain CPU,
   nouveau test privé Recast/Java ou qualification actuelle globale.
5. **Certificats hors ligne.** SciPy1.11.4 propose une relaxation via HiGHS ;
   son statut flottant ne certifie rien. Le dual en demi-unités est vérifié
   avec des entiers (charges≤2) ; des couvertures primales entières réparées
   vérifient chaque contrainte et donnent une borne supérieure.128 graphes
   pondérés à quatre sommets utilisent un oracle énuméré indépendant ; neuf
   cliques3/4/5, poids1/2^31+1/2^45−1 utilisent une formule indépendante.
   Certains encadrements de frontière gardent un écart1 : aucun solveur entier
   exact universel revendiqué. Les132 matrices réelles ont une borne native
   admissible égale à la couverture entière réalisable, et le fold livré
   domine cet optimum. Conversion des unités dyadiques en rationnels exacts.

## Mesures et figures

![État des identités de paires](coverage.png)

Bleu :certificats effectivement payés par le raffinement ;or :identités
complètes sans marque positive ;gris :absentes ou incomplètes. Les totaux
portent sur des observations répétées dans les matrices sélectionnées,
pas sur des paires distinctes ni sur tous les nœuds CBS.

| Scène | Matrices | Observations | Certificats payés | Complètes non marquées | Absentes/incomplètes |
| --- | ---: | ---: | ---: | ---: | ---: |
| 12 aller | 58 | 3828 | 410 | 0 | 3418 |
| 12 retour | 0 | 0 | 0 | 0 | 0 |
| 24 aller | 22 | 6072 | 310 | 44 | 5718 |
| 24 retour | 16 | 4416 | 223 | 58 | 4135 |
| 24 ordre | 17 | 4692 | 240 | 60 | 4392 |
| 24 repère | 19 | 5244 | 274 | 64 | 4906 |

Total :24252 observations,1457 certificats payés,226 complètes non marquées,
22569 absentes/incomplètes et1073 arêtes de poids positif. Aucun statut
inconnu/unsupported/infeasible observé. Les132 folds capturés sont achevés,
sans matrice partielle/invalide ou perte de buffer dans ce scope. « Assemblé »
signifie que la boucle payée finit, pas que toutes les paires sont connues.
Le12 retour sans matrice ne prouve pas l’absence d’interactions.

![Encadrements exacts des matrices](brackets.png)

Les points natifs et croix de couvertures entières coïncident ;axes communs,
figures inspectées. L’agrégation est optimale **pour les contraintes capturées**,
pas pour tous les chemins, toutes les dépendances ou le problème physique CBS.

| Scène | Arrivées | Travail inchangé | États inchangés | PMR inchangé |
| --- | ---: | ---: | ---: | ---: |
| 12 aller | 12 | 690750 | 817 | 3035148 |
| 12 retour | 12 | 163975 | 53 | 2696156 |
| 24 aller | 0 | 1000000 | 369 | 5209040 |
| 24 retour | 0 | 1000000 | 191 | 5105224 |
| 24 ordre | 0 | 1000000 | 202 | 5117336 |
| 24 repère | 0 | 1000000 | 224 | 5130904 |

## Interprétation et prochaine action

Le collecteur utilise environ5% des observations des grands cas comme
certificats complets, mais le reste peut inclure une paire jamais sondée,
une éviction ou un arrêt anticipé suffisant pour décliner un gain positif.
On ne peut donc pas appeler ces entrées « conflits manquants ». Les226
identités complètes sans marque positive peuvent être NoPath ou à coût
présent non positif ; elles ne sont pas exploitées comme preuve ici.
Prochaine action :distinguer ces deux situations par une capacité de
métadonnées readonly séparée, sous contrats de clés/collisions/partiels et
lectures mathématiques payées. Mesurer avant de proposer une admission des
NoPath retenus. Ne pas remplacer la provenance positive par la simple
présence du cache, dont l’essai antérieur reste refusé.

[Li et al.,IJCAI2019](https://www.ijcai.org/proceedings/2019/0063.pdf)
motivent la distinction entre information des chemins futurs et agrégation.
[CCBS,SoCS2021](https://ojs.aaai.org/index.php/SOCS/article/download/18564/18353/22083)
étudie les bornes d’impact en temps continu. La
[documentation linprog](https://docs.scipy.org/doc/scipy/reference/generated/scipy.optimize.linprog.html)
décrit le solveur de propositions numériques ;les vérifications entières de
ce lot établissent les encadrements. Aucun gain de ces publications transféré.

Sources, commandes, refus et logs dans evidence.zip ;binaires exclus mais
SHA et copies build retenus. CRC/SHA Windows/Linux/objets Git vérifiés. Le premier garde des objets Git
refusait sept sources CRLF normalisées en LF par Git :refus conservé,
ledger des octets compilés et ledger des objets versionnés désormais séparés,
identité après normalisation exacte vérifiée. Sources et binaires inchangés.
Aucun solve gratuit en production, Node agrandi, crédit ou quota augmenté.
PLAN-001/ARCH-001 et les obligations restantes restent ouverts.
