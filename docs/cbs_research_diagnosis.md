# CBS : diagnostic et choix des prochaines expériences

État courant du **11 octobre 2026**, PLAN-001 / ARCH-001 : EES retiré sur
demande après le comparatif7/10 contre borné10/10 aux mêmes quotas. Exact et
borné restent disponibles, identité2 refusée sans fallback (ABI1.124).
[Retrait et validation](../test/benchmarks/reports/cbs-ees-removal-20261009/README.md).
Les profils EES, ablations et trois refus restent des preuves historiques,
pas des capacités actuelles. Aucun prototype rejeté n’est activé.
CBS au 11 octobre, ABI1.124 : propositions locales de témoin certifiées intégrées sous contrat, certification réelle et repli complet partagés, politique possédée. Dix bornés arrivent (216 arrivées), rapports complets identiques hors charges/conflits et durées ; travail réduit sur les dix, dont aller12 210116→146691 (−30,19 %). Les huit grands exacts restent au million, zéro arrivée : aucun progrès universel établi. Cinq catégories : 9216 modèles, 24 contacts courbes, faux contact et deux mutants refusés, deux injections non copiables, 27 interruptions sans allocation, traces historiques exactes, Clang22 ASan/UBSan/strict≤17, bounds20/scale23/coordination39, Recast/C/Java FFM/publication et timing navigation-engine contrôlé passent. Surcoût des raffinements déclinés conservé (186072→225144 contrôles synthétiques) ; aucun gain CPU déclaré. [Preuves et limites](../test/benchmarks/reports/cbs-local-witness-20261011/README.md). La marge discrète payée de8,333 ms et le dernier-contact rejeté restent dans leurs rapports. Union temporelle privée refusée : premier contact indépendant9216 modèles, 38 interruptions sans allocation et ASan/UBSan passent ; grand exact encore au million, 430 états contre607, trois bornés plus coûteux (24 :637713→893732), 48 arrivées conservées. [Quatre catégories et limites](../test/benchmarks/reports/cbs-window-bounds-rejected-20261011/README.md). Aucun changement de production. Raffinement privé sous plafond certifié également rejeté : oracle indépendant9216 modèles et huit frontières, 27/35 interruptions sans allocation, GCC strict et ASan/UBSan passent ; grand exact encore au million, 590 états, zéro arrivée ; trois bornés plus coûteux (24 :637713→654779), 48 arrivées conservées. [Quatre catégories et refus retenus](../test/benchmarks/reports/cbs-certified-upper-rejected-20261011/README.md). Aucun comportement intégré. Choix du participant à moins de routes rejeté :260100 comparaisons indépendantes,18 partitions du vrai domaine et ASan/UBSan passent ; deux grands exacts au quota, deux bornés inchangés, retour12 +142 contrôles/+356 octets PMR, 48 arrivées conservées. [Quatre catégories](../test/benchmarks/reports/cbs-route-participant-rejected-20261011/README.md). Aucun comportement intégré. Prochaine action : preuve et mesure de la jointure des six projections spatiales déjà stockées, avec arrondis conservateurs et payload inchangé. Port physique parent, projections/observateurs privés et constrainedPairBounds préexistant à22 restent sous ARCH-001/PLAN-001 ; GUI/physique hôte, RSS, autres plateformes et audit global non qualifiés. Aucun ticket clos ni qualification globale ou progrès universel.

Les mesures de la section suivante datent du **6 octobre 2026**, sources
consultées ce jour ; sources natives de `bdb0791c`, identiques au lot
`35cd5573`. Les cinq scènes ci-dessous ne remplacent pas les huit grands cas
suivis ni une campagne globale. [Preuves et replays](../test/benchmarks/reports/cbs-cover-diagnosis-20261006/README.md).

## Ce qui coûte réellement dans RGN

Le refus à un million est un refus de travail, pas un million de nœuds ni une
preuve d'impossibilité. L'observateur privé attribue chaque contrôle accepté,
sans allocation dans sa notification et sans facturer une nouvelle unité.
Les cinq replays conservent exactement tous les champs non temporels de la
production ; attribution complète, aucun débordement des 128 sites.

| Catalogue Volume | États admis | Index de trajectoires | Cache relatif | Bandes / fermeture / propagation | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| 12 aller | 817 | 151 843 | 128 548 | 111 860 | 690 750 |
| 12 retour | 53 | 73 857 | 7 668 | 2 604 | 163 975 |
| 24 aller | 369 | 259 978 | 118 853 | 166 849 | 1 000 000 |
| 24 retour | 191 | 352 766 | 69 129 | 111 419 | 1 000 000 |
| 24 aller, repère transformé | 339 | 276 941 | 104 675 | 153 958 | 1 000 000 |

Chaque colonne agrège tous les sites du fichier propriétaire, et non son seul
appel le plus fréquent. Les contacts, intersections temporelles et bornes sont
dans les autres postes détaillés du rapport. Ces comptes ne mesurent pas le
temps CPU. Une baisse du nombre de nœuds ne démontre donc pas une baisse du
coût : notre prototype hérité avec filtre admet 688 états à l'aller12 au lieu
de817, mais consomme825 410 contrôles au lieu de690 750.

Le [domaine relatif](../native/internal/rgn/motion/control/cbs/domains/relative.h)
partitionne d'abord les routes encore ouvertes d'une paire en conflit. Il
introduit les contraintes de différence temporelle lorsque les deux routes
sont fixées. Préparation, normalisation des supports, minima de paires,
propagation et certification physique ont chacun un coût. Le
[moteur commun](../native/internal/rgn/motion/control/cbs/search/kernel.h)
conserve une priorité admissible et l'objectif exact. L'explosion des
combinaisons et le coût des consultations sont deux causes distinctes à traiter.

## Ce que proposent les références

Il n'existe pas un meilleur CBS indépendamment de l'objectif, de la géométrie,
des mouvements autorisés et des ressources. Les comparaisons ci-dessous
identifient des mécanismes ; aucun solver externe n'a été benchmarké contre
RGN dans ce lot.

| Référence primaire | Mécanisme pertinent | Adaptation et limite RGN |
| --- | --- | --- |
| [WDG, IJCAI2019, §5–6](https://www.ijcai.org/proceedings/2019/0063.pdf) | Dépendances pondérées, composantes, mémorisation et évaluation différée pour amortir les heuristiques coûteuses | Une bonne borne doit économiser plus de travail qu'elle n'en ajoute. Les essais différés et les lectures supplémentaires déjà refusés restent des contre-exemples RGN. |
| [CBSH2-RTC, dépôt des auteurs](https://github.com/Jiaoyang-Li/CBSH2-RTC) | Priorisation, bypass, bornes CG/DG/WDG, raisonnement de symétrie et partitions disjointes | Référence de composition pour MAPF sur grille ; les rectangles et corridors ne constituent pas des certificats pour nos corps et prévisions génériques. RGN possède déjà des partitions disjointes et des bornes ; il faut mesurer leur coût et leur couverture. |
| [CCBS+DK, SOCS2024](https://ojs.aaai.org/index.php/SOCS/article/view/31553), [détails des auteurs](https://arxiv.org/pdf/2312.16106) | Bypass de coût égal, bicliques dont les intervalles dangereux contiennent celui du conflit central, puis regroupement de plusieurs agents | Piste structurelle pour éviter de redécouvrir les mêmes conflits. Un contact à un instant ne certifie pas une incompatibilité entre catalogues. Le profil RGN de coût égal n'a trouvé aucun enfant à options modifiées de même coût dans ses préfixes observés ; cela ne prouve pas l'absence universelle de bypass. |
| [EECBS, AAAI2021](https://arxiv.org/abs/2010.01367), [implémentation des auteurs](https://github.com/Jiaoyang-Li/EECBS) | Estimations apprises, sélection par plusieurs files et sous-optimalité bornée explicite | [Guidage EES natif évalué puis retiré](../test/benchmarks/reports/cbs-ees-removal-20261009/README.md) ; les mesures du lot ABI1.123 restent historiques. Ce n'est pas le solver grille complet. [Ablations actuelles](../test/benchmarks/reports/cbs-relative-ablations-20261009/README.md) : trois retours24 toujours refusés ; aucun gain CPU ou progrès des huit grands exacts établi. |
| [CBS-AA, AAMAS2026, §2–4](https://arxiv.org/html/2603.18866v1) | Contraintes sur les occupations et plusieurs actions ; discussion de complétude des attentes continues dans CCBS | Son modèle occupe les deux sommets d'une arête pendant une action. Ses garanties ne se transfèrent pas automatiquement aux corps balayés de RGN. Notre catalogue et nos départs quantifiés sont finis ; les attentes au milieu d'un trajet restent une capacité distincte non implémentée. |

Le modèle RGN conserve départs quantifiés, catalogue fourni, fenêtre bornée,
corps/dynamique/tiers et occupation terminale. L'objectif est la somme des
arrivées au repos. Un SIPP qui permet l'attente à chaque sommet ne remplace
pas notre prévision physique. Une conclusion publiée dans un autre modèle
doit être adaptée et prouvée sous nos contrats.

## Résultat du filtre et décisions

Pour les demandes entières `x[a]+x[b]>=w[a,b]`, une couverture réalisable
donne un **majorant** de l'optimum de ce graphe. Tout plancher admissible du
graphe est inférieur à ce majorant. Le filtre saute donc l'affectation
uniquement lorsque `majorant <= priorité_existante - coût_unaire`, exprimés
dans le même objectif dyadique exact. Ce majorant n'est jamais utilisé comme
plancher de navigation. Formes/nombres non supportés reprennent le calcul
original ; une absence ne signifie jamais `noPath`.

Le kernel pur possède son fichier, le filtre sa stratégie et son contrat ;
aucune lecture physique, heap, modification de cache ou branche de scène.
623 des1 352 raffinements sont évités dans le prototype privé. Les deux12
arrivent à nouveau, mais restent plus coûteux que la production (+134 660 et
+1 992 contrôles), avec+3 752 octets PMR au retour. Les trois24 restent au
quota. **Le prototype reste refusé et hors du comportement de main.**

Le [réemploi canonique et le profil des intervalles](../test/benchmarks/reports/cbs-canonical-reuse-20261006/README.md)
ont maintenant été mesurés. Les deux buffers et le snapshot privés sont
supprimés, mais l'essai reste plus coûteux : +140499 contrôles à l'aller12,
+2281 au retour12 et +296 octets PMR au retour. Les trois24 restent au quota.
Les21 anciens consommateurs passent ; aucun changement comportemental activé.

Le profil des bandes conserve exactement tous les champs non temporels de
production. Il observe279/23/140/68/129 partitions ambiguës sur ces cinq scènes.
Les bandes déjà calculées couvrent intégralement seulement deux partitions,
dans le repère transformé, même avec tout l'historique conservé hors moteur.
Ce nombre est une possibilité diagnostique optimiste, pas un gain exploitable
dans un cache borné. Les bandes observées viennent des splits temporels ;
les certificats radiaux du matcher ne sont pas assimilés à ces intervalles.

Le [contrat de sélection relative](../test/benchmarks/reports/cbs-relative-slot-contract-20261006/README.md)
est qualifié et intégré avec la stratégie directe d'origine. Le prototype à
deux slots fait progresser les préfixes24 (+45/+21/+54 états) sans les résoudre,
et économise2726/71 contrôles sur les12 ; son pic PMR augmente de37008/17704/
35504 octets. Le pool est constant, mais le frontier retient plus d'états.
Ce prototype reste refusé. Les champs de production directe sont exacts,
les anciens consommateurs, C/Java/Studio et comparatifs contrôlés passent.

Le [compactage relatif sans perte](../test/benchmarks/reports/cbs-relative-key-layout-20261006/README.md)
est intégré :56→32 octets par slot, capacité constante et98304 octets PMR
économisés dans chacun des cinq replays. Routes, états, travail et autres champs
non temporels sont conservés ; hash complet et fallback physique payé. Le
prototype compact à deux slots conserve ses hausses37008/17704/35504 octets
contre cette nouvelle référence et reste privé refusé. Ses contrats corrigés
passent sous Linux Clang/GCC/ASan ; pas de timing, Windows ou revue stricte
fraîche de ce dernier harness. La première qualification de substitution erronée
reste conservée comme supersédée, sans preuve héritée de cette fixture.

Le [profil focal privé](../test/benchmarks/reports/cbs-focal-probes-20261007/README.md)
qualifie la borne et la sépare de la priorité ordinale. Coût1,25 produit quatre
arrivées sur cinq, dont24 aller/transformé sous le million et sûrs. Retour24
reste au quota et retour12 coûte109714 contrôles/7072 octets PMR supplémentaires.
La priorité par écart économise davantage sur les12 mais aucun24 n'arrive.
Élargir à1,5 donne exactement les mêmes champs non temporels que1,25 sur ces
cinq scènes :aucun gain observé ne justifie cette relaxation supplémentaire.

Les21 anciens consommateurs donnent18/21 avec la variante bornée, les trois
minimums exacts refusant comme requis ;facteur1 redonne21/21. Les contrats
bornés utilisent384 recherches comparées à49152 combinaisons exhaustives,
refus PMR et4096 plafonds par fractions exactes.1626 dépassements du produit
arrondi naïf sont conservés puis corrigés. Clang/GCC/Windows/ASan et deux unités
strictes passent pour coût1,25. Ces résultats ne publient aucun mode ni ABI.
Le premier replay chevauché par une reconstruction reste supersédé ;seuls les
binaires figés ensuite et leurs snapshots/SHA soutiennent les mesures retenues.

La [matrice ordinale élargie](../test/benchmarks/reports/cbs-focal-ordinal-20261007/README.md)
réutilise désormais Open possédé et sépare chaque préférence de la borne. Le
serial inversé sur égalité ne change aucun champ non temporel sur cinq scènes.
Le serial principal perd24 aller ;coût guidé reste préférable sur ce périmètre.
Sur les huit grands cas historiques, coût1,25 arrive5/8 :quatre allers et retour
mixte. Retours standard/ordre/repère restent au million. Avec les deux12,7/10
cas arrivent contre2/10 exact. Aucun de ces objectifs différents du minimum
exact n'est activé silencieusement ;les trois anciens minimums refusent toujours.
Quatre cartes Studio donnent12/12 exact puis12/12 borné privé, avec budgets et
oracle inchangés. Le mode Volume ordinaire est explicite, sans relaxation des
quotas de graphes fins. Les corps restent des sphères dans cette matrice ;elle
ne qualifie pas les dynamiques générales, API publique ou temps CPU du focal.

État et prochaines expériences :

1. Le [propriétaire Open exact](../test/benchmarks/reports/cbs-open-contract-20261007/README.md)
   est intégré sous contrats Queue/Order/Factory ;CBS physique et MAPF gardent
   le heap, l'admission canonique et la rétention partagée.48 traces/33952
   opérations et allocations identiques,23 anciens consommateurs, cinq replays
   exacts et gardes contrôlés. Les anciennes fonctions MAPF path29/conflicts21/
   run67 restent sous ARCH-001/PLAN-001 ;aucune conformité globale. La
   [composition de recherche](../test/benchmarks/reports/cbs-search-composition-20261007/README.md)
   lie la factory par valeur possédée ;ordre exact dans son fichier, préparation
   racine4/admission enfant2 et moteur22→11. Deux factories exactes/deux sélecteurs,
   256 recherches/32768 combinaisons,ownership et quatre configurations passent.
   Revue stricte deux unités intégrées≤15 ;fixture historique68 séparée, refus
   conservé,21 anciens consommateurs/cinq replays exacts et gardes inchangés.
2. La famille bornée est publique :contrat explicite, facteur/garantie,
   C++/C ABI1.122/Java/Studio et schéma commun ;préfixes40/48/64,
   constructeurs4/5 et anciens documents conservés. Varier maintenant
   corps/dynamique hors sphères, avec les trois retours24 refusés conservés.
3. L'[observation courante payée](../test/benchmarks/reports/cbs-paid-current-observation-20261007/README.md)
   est qualifiée :aucun relevé complet sur154/192/192 préparations présentes des
   trois retours ;paires connues moyennes68,81%/62,40%/62,40%. Les autres requêtes
   du matcher ne sont pas les conflits du nœud. Toute option normalisée invalide
   la capture ;préfixes interrompus/noPath distincts. Dix champs non temporels
   égaux, quatre builds,384 graphes appariés et strict11 ;production inchangée.
   Les [préférences privées](../test/benchmarks/reports/cbs-paid-guidance-20261007/README.md)
   basse/haute/milieu et le nombre complet payé ne débloquent aucun retour24 :
   20 replays1,25 et six retours1,5/2 sûrs, mêmes quotas. Le complet réduit le
   travail12, sans verdict CPU ;certaines préférences augmentent PMR et le
   prototype ajoute8 octets par nœud, même exact :aucune intégration.
   Les [transitions privées](../test/benchmarks/reports/cbs-search-transitions-20261007/README.md)
   sont qualifiées sous port copiant les valeurs :quatre builds,768 graphes
   appariés par build, revue13/seuil17 et cinq replays égaux hors temps. Retours :
   107/142/142 parents sélectionnés,132/164/164 enfants préparés ;conflits réduits
   30,3%/26,8%/26,8%, routes encore ouvertes. Leur million compte surtout le
   travail des oracles, pas les seuls pops. Les
   [scopes du produit](../test/benchmarks/reports/cbs-work-scopes-20261007/README.md)
   mesurent maintenant691603/645078/645469 unités de préparation et
   162789/209309/208950 de partition sur les retours, y compris absence/interruption.
   Quatre builds et768 graphes appariés par build égaux, revue13, cinq replays
   exacts hors temps, scopes sans double compte. Buffer privé327680 octets hors
   PMR, aucun Node agrandi ni géométrie supplémentaire ;premier refus de cycle
   de vie corrigé et binaires finaux identiques. Les
   [trois priorités ordinales](../test/benchmarks/reports/cbs-progress-preferences-20261007/README.md)
   réduisent le travail12 mais refusent toujours les retours24, avec PMR augmenté.
   Ordres/optimum/refus/facteur1 qualifiés sur quatre builds, quinze scènes sûres,
   aucune activation ni distance admissible démontrée. Les
   [bornes affaiblies](../test/benchmarks/reports/cbs-bound-effort-refused-20261007/README.md)
   abaissent le travail12 mais refusent encore les retours24 avec PMR augmenté.
   Quatre builds de contrats de politique/revue, dix replays par identité finale,
   sans optimum fini élargi ni activation. La sélection du conflit aux arrivées
   cumulées maximales est maintenant intégrée dans la famille bornée ;elle reste
   un rang ordinal, pas la classification f-aware des coûts/planchers des enfants
   d'ICBS. Les choix d'enfant hors ligne ne sont pas
   les meilleurs enfants EECBS ;moyennes conditionnées aux préparations réussies.
   Report2752512 octets heap hors PMR, aucune mémoire totale ni CPU qualifiés.
   Même complet, ce compte n'est pas une distance de recherche fiable observée,
   ni un coût futur ;aucune lecture gratuite ou règle de scène.
   Le focal actuel n'est pas EECBS :ce dernier compose apprentissage et files EES.
   Les groupes de routes restent pertinents si leurs preuves s'amortissent.

La [sélection bornée intégrée](../test/benchmarks/reports/cbs-arrival-conflicts-20261007/README.md)
passe cinq catégories :contrats/optima/quatre builds, ablations/revue11,
55 replays physiques, CBS16/Recast19/coordination36/Java/publication et Studio,
benchmarks exacts contrôlés. Les huit24 bornés1,25 arrivent, ainsi que les six
retours1,5/2 ;exact/facteur1 gardent leurs champs non temporels. Le scan complet
choisit une partition certifiée selon les arrivées cumulées, sans changer les
preuves ni ajouter du travail gratuit. Il ne s'agit pas d'une classification
cardinale ou f-aware ;aucun gain CPU du borné qualifié.

Les huit refus24 exacts restent ouverts. Le
[rang ordinal exact privé](../test/benchmarks/reports/cbs-exact-arrival-refused-20261007/README.md)
réduit le travail du12 aller mais ne résout aucun des quatre grands cas essayés.
Quatre builds/optima/revue et six replays sûrs ;aucune promotion ni CPU qualifié.
Les [bornes déjà préparées](../test/benchmarks/reports/cbs-exact-floor-plateaus-20261007/README.md)
sont maintenant observées sous le port de transitions :quatre builds/768
identités métriques par build, revue stricte et six replays identiques hors temps.
La [priorité aux partitions préparées](../test/benchmarks/reports/cbs-prepared-floor-refused-20261007/README.md)
est essayée et refusée :architecture/contrats/quatre builds/huit refus et
substitutions passent,mais le paiement des alternatives perd l’arrivée12 aller
et ne résout aucun des quatre grands cas essayés. Six contrôles historiques
gardent toutes leurs métriques hors temps ;aucune activation. La suite essaie
une réutilisation sous clé canonique complète avant normalisation et ownership
query-local,sans présumer que deux conflits ont le même sous-problème.
La [réutilisation complète](../test/benchmarks/reports/cbs-preparation-reuse-refused-20261007/README.md)
et l'admission de partitions identiques sont depuis refusées :quatre builds/
contrats/optima/revue et douze replays sûrs,petits cas plus chers que le livré,
aucun grand cas résolu. Le helper de choix est partagé avec le split ;binaire
final différent,six replays frais et métriques hors temps identiques au premier
unique. La piste suivante diffère la préparation derrière son contrat de
cycle de vie ;clés gelées,bornes admissibles,requeue et admissions payées sont
vérifiés dans [l’essai différé](../test/benchmarks/reports/cbs-deferred-preparation-refused-20261008/README.md).
Quatre builds/optima/domaines State-only et normalisation/revue passent.
Les petits cas baissent en travail,mais les six pics PMR montent et les quatre
grands cas essayés restent au quota :pas de promotion ni CPU qualifié.
Les [matrices payées](../test/benchmarks/reports/cbs-paid-weight-graphs-20261008/README.md)
sont capturées en cinq catégories :contrats/ownership,quatre builds de
substitution/optima,strict2,douze replays identiques hors temps et certificats
hors ligne exacts. Sur132 matrices sélectionnées,la borne native atteint
l’optimum entier vérifié avec ces contraintes ;leur seule réagrégation ne
renforcerait pas le fold livré. Cela ne prouve ni la complétude des dépendances,
ni un optimum CBS global. Sur24252 observations,1457 certificats sont payés,
226 identités sont complètes sans marque positive et22569 absentes/incomplètes.
Ces dernières peuvent résulter d’évictions,d’absence de sonde ou d’un cutoff
suffisant pour décliner un gain ;ne pas les appeler conflits manquants.
Les [publications payées](../test/benchmarks/reports/cbs-paid-publications-20261008/README.md)
qualifient quatre catégories :contrats/512 substitutions/quatre builds,strict2
explicite et binaires finaux identiques,six replays identiques hors temps,
jointures exactes/figure inspectée.2361 publications/1683 sélections complètes ;
1457 marquées reproduisent les poids,226 non marquées sans gain courant.
Dix observations suivent une invalidation de marque positive,également sans
gain. Aucun NoPath complet ni borne positive retenue perdue dans ces132 matrices ;
absentes/incomplètes et autres nœuds indéterminés. Aucune activation ou CPU/global.
La [projection privée](../test/benchmarks/reports/cbs-projected-group-contract-20261008/README.md)
qualifie cinq catégories :quatre builds avec les sources courantes/18432 optima
indépendants par build (18234 faisables/198 impossibles),11 refus/sept
interruptions/substitutions/bit63,strict et complexité≤17,anciens768 graphes/
288 optima/393216 identités,couplage conjoint plus fort que la couverture optimale
des paires à trois échelles et figure inspectée. Contrat payé distinct,mapping
des indices et occupations,PMR/compteurs parents,moteur CBS partagé. Capacité
routeMasks seulement ;différences temporelles parentes explicitement non
supportées. Aucun gain sur les catalogues physiques,activation ou CPU démontré.
La [sélection physique de groupe](../test/benchmarks/reports/cbs-current-physical-group-20261008/README.md)
trouve un groupe sur les quatre grands cas rejoués,mais le solve fini consomme
le budget restant avant de fournir sa borne :803072–810908 contrôles de
tentative et31/35/37/37 admissions. Les deux12 arrivent,sans triangle
sélectionné,scan1397 et surcoût final328/689. Cinq catégories :deux politiques
sur quatre builds,anciens optima/identités,strict/ownership,dix-huit replays,
mesures/provenance/figure du framework. Six contrôles identiques hors temps ;
les certificats reproduisent l’essai précédent. Aucun quota augmenté,aucune
borne calculée sur les groupes physiques,aucun NoPath ou gain CPU certifié.
La composition reste privée et refusée. L’[oracle est maintenant injecté](../test/benchmarks/reports/cbs-projected-oracle-injection-20261008/README.md)
via son contrat :quatre catégories,deux politiques/quatre builds,neuf
frontières et anciens lots,strict/ownership,garde de couverture rouge/verte
et provenance. La [projection relative](../test/benchmarks/reports/cbs-relative-projected-group-20261008/README.md)
qualifie cinq catégories :deux configurations/quatre builds,18432 optima
relatifs indépendants en plus des ordinaires et anciens lots,seize frontières,
route63,cinq configurations et deux factories ;strict/ownership communs.
Douze replays :six contrôles identiques hors temps,deux12 sans groupe arrivés,
quatre24 avec borne complète en71721–105208 contrôles de tentative/sept
admissions chacune,mais refus au million inchangé. La composition avec seules
unaires extérieures reste dominée par la borne livrée :zéro gain,aucune activation.
Contexte/remapping/classification partagés,moteur relatif sans copie sous sa
preuve temporelle du même snapshot et validation de l’objectif d’arrivée.
La [composition extérieure](../test/benchmarks/reports/cbs-relative-outside-groups-20261008/README.md)
qualifie cinq catégories :deux configurations/quatre builds,86016 compositions
contre optima indépendants,21 frontières et anciens lots,six configurations/
trois factories,strict/ownership et double comptage rouge/vert.
Dix-huit replays :six contrôles et six relatifs identiques hors temps,deux12
arrivés sans groupe,quatre24 avec borne complète mais refus au million.
Surcoût201 par tentative ;117,66667280346155/118,76667286083102 restent sous
117,73333947360516/119,00000620633364/119,13333954662085 (repère) livrés. Le parcours commun est réutilisé
sous un contrat de borne distinct du solve et de la sélection ;aucun certificat
absent inventé,aucune activation ou CPU/global revendiqué. L’agrégation
extérieure first-positive n’est pas certifiée optimale.
Le [graphe payé à la même racine](../test/benchmarks/reports/cbs-root-paid-graph-20261008/README.md)
qualifie cinq catégories :4608 graphes/29 frontières,deux configurations/quatre
builds et anciens lots,contrats/PMR/capacités indépendantes,strict≤17 et mutant
inconnu rouge/vert,18 replays et provenance/figure,512 modèles entiers/90
variations et frontières. Six contrôles et six sélections historiques identiques
hors temps. Deux12 arrivent,quatre24 au million. Capture146/578 contrôles,
50320 octets de valeurs avant locks,sans perte,53 sources finales.
Six graphes joints à leur groupe exact :6/12 paires positives disjointes.
Douze certificats primaux/duaux entiers,paires seules et paires plus triplet,
égaux à la borne livrée :marge minimale/maximale zéro. À l'aller24,les gains
des paires(0,2)/(1,3)125269886/214748376 totalisent340018262,exactement le
gain conjoint de(0,1,2). Le primal répartit ces gains sur0/1,satisfaisant aussi
le triplet. Conserver les liens croisés ne résout donc pas ce déficit ;aucun
agrégateur coûteux ajouté. Optimum du modèle connu,pas faisabilité physique.
Le [kernel à étendue explicite](../test/benchmarks/reports/cbs-projected-extent-20261008/README.md)
qualifie quatre catégories sur2/3/4 :18432 nouveaux cas indépendants par
domaine ordinaire/relatif,deux configurations/quatre builds et anciens lots,
24 frontières/route63,strict≤17/revue native/mutant du quatrième participant
rouge/vert,54 sources/provenance. Mapping/objectif/budgets/recherche partagés,
sous-projections sans instrumentation récursive ;aucun solveur à quatre copié.
La [sélection différée](../test/benchmarks/reports/cbs-lazy-support-selection-20261009/README.md) et la [sélection privée](../test/benchmarks/reports/cbs-support-selection-20261008/README.md) mesure les [supports sur ports natifs](../test/benchmarks/reports/cbs-native-pair-support-20261008/README.md) prolongent les [unions et supports optimaux](../test/benchmarks/reports/cbs-pair-union-survey-20261008/README.md)
Reprise CBS sur une base commune au 9 octobre 2026 ([preuve du lot](../test/benchmarks/reports/cbs-clean-foundation-20261009/README.md)) : contrats natifs regroupés dans cbs/search/contract.h, cinq anciens headers retirés ; domaines et service de départ ne dépendent plus du moteur. Transport Java NativeCbsQuery indépendant des buffers de récupération, neuf appels de huit consommateurs migrés, ABI/API publiques inchangées. Quatre catégories ciblées : contrat/adaptateurs isolés GCC13 et Clang22, revue stricte au seuil17, CBS16 et corpus élargi/Recast19, consommateurs natifs36 et Java FFM/Javadoc/publication locale. Définitions de contrats et corps du moteur identiques à la référence ; aucune optimisation privée activée ni gain de ressources annoncé. Rangement propriétaire effectué : 158 headers privés déplacés, racine motion/control de 78 à6 headers ; CBS/domaines, paires, bornes et rétention séparés des réservations communes, formations, trafic et plannings. Aucun wrapper aux anciens chemins. Garde des dépendances/cycles et cinq injections de fautes ; quatre catégories passées : CBS17, corpus/Recast20, coordination37 avec Java/publication, Studio formation-routing4 ([preuve](../test/benchmarks/reports/cbs-packages-20261009/README.md)). Prochaine action : isoler la composition des domaines et ressources du scheduler, comparer la référence minimale aux domaines optimisés avant tout nouveau guidage. Les huit grands exacts historiquement refusés restent ouverts ; quotas, mémoire transversale, GUI desktop, autres plateformes et architecture globale ne sont pas qualifiés par ce lot. Aucun ticket clos ni qualification globale.

Aucune activation ni gain CPU,aucun ticket clos.
Les [heuristiques WDG](https://www.ijcai.org/proceedings/2019/0063.pdf)
distinguent les conflits actuels des dépendances entre alternatives,avec un
coût de calcul. Le [MA-CBS original](https://ojs.aaai.org/index.php/SOCS/article/view/18244)
utilise des solves conjoints ;le prototype vise une relaxation de borne,
il n’implémente pas MA-CBS et ne transfère pas ses gains à RGN.
Aucun Node agrandi ou quota augmenté ;aucun progrès universel acquis.
Seules les partitions choisies sont observées ;absence/interruption restent
non classées, pas de certificat de cardinalité ou gain CPU qualifié.
Les durées ordinales seules ne fournissent pas cette classification.
Ground/modèles mixtes hors corpus, mémoire transversale, GPU et revue globale
ARCH-001 restent ouverts. Aucun ticket clos ;une campagne finie garde ses limites.
