# CBS : diagnostic et choix des prochaines expériences

État du **6 octobre 2026**, PLAN-001 / ARCH-001. Sources consultées le même
jour ; mesures sur les sources natives de `bdb0791c`, identiques au lot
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

Le [domaine relatif](../native/internal/rgn/motion/control/reservation_cbs_relative_domain.h)
partitionne d'abord les routes encore ouvertes d'une paire en conflit. Il
introduit les contraintes de différence temporelle lorsque les deux routes
sont fixées. Préparation, normalisation des supports, minima de paires,
propagation et certification physique ont chacun un coût. Le
[moteur commun](../native/internal/rgn/motion/control/reservation_cbs_search.h)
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
| [EECBS, AAAI2021](https://arxiv.org/abs/2010.01367), [implémentation des auteurs](https://github.com/Jiaoyang-Li/EECBS) | Estimations apprises, sélection par plusieurs files et sous-optimalité bornée explicite | Candidat pour une famille séparée avec facteur public et certificat final physique ; ne pas substituer silencieusement cette garantie à celle du mode exact. Aucun gain RGN ni parité C/Java/Studio démontré. |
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

Les prochaines expériences sont ordonnées ainsi :

1. Mesurer une politique de frontier bornée sous contrat séparé, sans changer
   le mode exact. Le facteur, le traitement numérique conservateur et la
   garantie sur l'objectif doivent être prouvés indépendamment de l'oracle.
   Un simple focal search ne constitue pas EECBS : celui-ci compose estimations
   apprises et plusieurs files. Toute famille publique exige parité et capacités
   C++/C/Java/Studio avant activation, puis budgets/PMR et anciens consommateurs.
2. Certifier les bandes communes aux groupes de routes dont le coût justifie
   une partition. Une bande valable pour toutes les routes doit accompagner
   une propagation conservant leurs choix et toutes les feuilles faisables.
   Les paires non observées restent inconnues ; mesurer le coût supplémentaire.
3. Comparer une famille EECBS distincte si les estimations apprises deviennent
   pertinentes pour RGN, avec facteur public et certificat final physique.
   Aucune vitesse publiée transférée au modèle et aux catalogues RGN.

Les références WDG et EECBS ont été relues le6 octobre : le coût de leurs
heuristiques doit être amorti et le choix de file EECBS change la garantie
publique. Les trajectoires physiques, catalogues et budgets RGN conservent
leurs contrats. Aucun solver externe ni CPU du prototype deux slots mesuré.
Les huit refus24, Ground/modèles mixtes, GPU et la revue architecturale globale
restent ouverts. Les campagnes finies conservent leurs configurations et limites.
