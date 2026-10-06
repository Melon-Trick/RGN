# CBS : diagnostic et choix des prochaines expériences

État du **6 octobre 2026**, PLAN-001 / ARCH-001. Sources consultées le même
jour ; mesures sur les sources natives de `ac8a0b86`, identiques au lot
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

Les prochaines expériences sont ordonnées ainsi :

1. Réutiliser les minima du stockage canonique déjà admis, sous lectures payées,
   pour supprimer les deux buffers privés et comparer le coût froid et retenu.
   Garder le filtre comme stratégie indépendante seulement s'il reste utile.
2. Mesurer les incompatibilités récurrentes entre ensembles de routes et leurs
   bandes temporelles. Avant tout regroupement inspiré de CCBS+DK, prouver un
   intervalle commun certifié et une partition exhaustive ; utiliser les
   oracles/kernels existants, jamais un second moteur physique.
3. Évaluer séparément une recherche à sous-optimalité bornée inspirée d'EECBS,
   avec contrat d'objectif, identité/configuration publique, ordonnancement,
   contrôle des ressources et parité. Comparer à garantie égale, sans relâcher
   les quotas du CBS exact pour annoncer une réussite.

Chaque changement conserve les anciens contrats CBS/Recast, mondes édités,
deux sens, variantes de corps/ordre/repère, budgets et métriques. Les campagnes
de timing restent distinctes de cette observation instrumentée. ARCH-001 et
PLAN-001 restent ouverts ; aucune conformité ou progression universelle.
