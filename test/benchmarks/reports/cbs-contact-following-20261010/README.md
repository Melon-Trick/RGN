# Contacts CBS suivis entre segments

10 octobre 2026 ; référence `018cd888eaa82f5a4df9ed15e84ee330a7563d80`.
Windows x86_64, GCC13 Release, CPU, Ground/avoidance activés, Vulkan désactivé,
ABI1.124. Ce lot réduit les recherches répétées de contact sans modifier les
algorithmes publics exact/boundedArrival. **Les huit grands exacts restent
refusés au million ; PLAN-001 n’est pas clos.**

## Changement et architecture

L’ancien certificat conservait le segment fixe du premier témoin. Sur des
trajectoires denses, le contact réel passe dans un autre segment quand le départ
change. La nouvelle sonde garde ce contrôle comme première tentative, puis
estime le temps du contact à partir des deux dernières vitesses observées.
Cette estimation sélectionne des segments existants et leurs voisins. Chaque
bit ajouté est ensuite certifié par `firstConflict`, avec admission du travail.
Une absence arrête cette tentative ; elle ne certifie jamais une route libre.
Une prédiction située dans les deux segments déjà vérifiés décline immédiatement.

Le souspackage privé `planning/coordination/contact_bands` possède le contrat
sonde/factory, le curseur commun, les implémentations fixe/suivi et le parcours
positif commun. `reservation_contact_band.h` reste la composition centrale vivante.
La sonde fixe sert aussi de première tentative du suivi : aucune copie du kernel
de parcours, de la géométrie continue, des budgets ou des caches. Les vues et
callbacks sont empruntés synchrones ; état local copiable, aucun rappel conservé.
Les indices sont immuables. Les invariants temporels et le domaine relatif sont
admis en amont ; le parcours respecte les limites de mot et les bits connus.
Pas de nouvelle allocation de requête, de mode/identité C++/C/Java ou de code Java.

Le profil privé sur trois exacts attribue 79–89 % de la géométrie froide à des
contacts positifs. Il ne rejoue aucun oracle et ne double pas le registre de
travail. Les essais privés de classification anticipée par fenêtres64/8 passent
leurs contrôles géométriques mais consomment trop de travail sur les catalogues :
trois exacts par essai restent au million. **Ils ne sont pas activés.**
L’essai de suivi sans admission locale augmentait de 10 % le travail cumulé des
petites compositions ; sa variante retenue ramène ce surcoût à 2,93 %.

La séparation de la vérification géométrique et des annotations temporelles est
aussi présente dans le [projet des auteurs PSIPP-CTC](https://github.com/omron-sinicx/PSIPP-CTC),
qui distingue des problèmes géométriques et des conflits préannotés sur des
roadmaps2D. C’est une piste de conception ; aucune bibliothèque ni algorithme
de ce dépôt n’est intégré, et cette référence ne prouve pas le résultat RGN.

## Cinq catégories de validation

| Catégorie | Preuve retenue et portée |
| --- | --- |
| Contrats et géométrie | 36 croisements denses, trois échelles, deux repères, deux ordres, trois densités ; 2 268 bits comparés à l’énumération indépendante des segments. Le garde renforcé échoue sur l’ancien certificat. 8 640 vues non uniformes/3D, deux rayons, deux holds, cinq origines, trois quantums : 1 554 témoins et 14 415 bits ; masks et travail historiques de la sonde fixe identiques, aucun certificat historique perdu |
| Cache, interruption, ressources | 19 683 états de composante par sonde, 8 286 admissions bloquées chacune ; 14 interruptions, reprise déterministe, zéro allocation de requête et libération des indices. État de sonde fixe88/suivi280 octets : coût local plus élevé, aucune affirmation de pic mémoire processus |
| Composition et consommateurs | 3 456 compositions face à l’oracle physique exhaustif : neuf champs fonctionnels identiques, mêmes nœuds/PMR. CBS/Recast22/22 ; coordination38 et Java FFM/Javadoc/publication locale ; cartes historiques6/6 (Volume166,43 s sous240), nouvelles cartes8/8, anciens bornés2/2, routage/formation4/4, build Studio6/6, retours bornés3/3 |
| Catalogues originaux | 18 configurations/36 rapports complets référence-candidat, caps1 M/4 096/64 MiB, 1 800 pas et timeout120 inchangés. Les dix bornés arrivent, 216 agents par rôle ; seuls travail/conflits diffèrent hors durées. Les huit exacts restent au quota, zéro arrivée ; leurs fronts et pics PMR augmentent |
| Revue et performance | Trois unités strictes Clang22, nouveau périmètre sous complexité17, GCC strict et ASan/UBSan. Sur384 objets natifs, seul CBS change ; les19 autres payloads de benchmark sont identiques. Benchmark modifié : plafonds absolus, huit triplets et contrôles référence/référence passent, médianes36,98975/37,12255/37,26065 ms, limite41,98975. Aucun gain CPU ou nouveau verdict global annoncé |

La fixture de géométrie/index historique reste exécutée. `constrainedPairBounds`
préexistant à22 demeure suivi sous ARCH-001/PLAN-001 ; ce lot ne ferme pas l’audit
transversal. Le renderer reconnaît le souspackage des certificats, y compris les
chemins Windows ; son garde passe sous le runtime Python Linux avec Matplotlib.

## Mesures des grands bornés

| 24 agents | Référence | Livré | Baisse du travail |
| --- | ---: | ---: | ---: |
| Aller standard | 935 443 | 720 758 | 22,95 % |
| Aller corps variés | 373 683 | 338 552 | 9,40 % |
| Aller ordre | 675 510 | 471 184 | 30,25 % |
| Aller repère | 690 528 | 481 549 | 30,26 % |
| Retour standard | 824 671 | 568 965 | 31,01 % |
| Retour corps variés | 572 585 | 440 132 | 23,13 % |
| Retour ordre | 908 022 | 663 051 | 26,98 % |
| Retour repère | 908 595 | 662 111 | 27,13 % |

Les deux bornés à12 passent de218 255 à211 132 et de228 417 à185 330 contrôles.
Pour les3 456 petites compositions, le travail optimisé cumulé passe de1 124 315
à1 157 308 : 1 895 lignes changent, dont1 878 augmentations. Nœuds et PMR restent
identiques. Ces augmentations sont conservées ; elles ne deviennent pas un gain
par changement de seuil. Le comparatif CPU respecte la politique existante.

![Bornés, travail natif et arrivées](bounded_arrival.png)
![Exacts, huit refus au même quota](exact.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Échelle commune dans chaque
figure, métriques issues des rapports natifs, sans verdict de vitesse.

## Reproduction, preuves et limites

[Mesures](measurements.json), [receipt](receipt.json), [manifest SHA256](manifest.json),
[rapports/CSV/logs/scopes](evidence.zip), [producteurs et snapshots](producers.zip),
[audit sans solveur](audit_retained.py). Les producers conservent les essais
rejetés, le profil diagnostique et les gardes corrigés. Les anciens rapports
et références de benchmark restent liés à leur commit ; le refus streaming
historique est conservé, aucun nouveau20/21 ou400/400 annoncé.

Le feedback utilise `tools/test/development.py` dans l’arbre Windows configuré.
Les rapports référence018 sont gelés avant édition, archives contrôlées par SHA256
et par objet. Le gate de timing utilise le framework partagé et la politique
inchangée. Les figures sont produites depuis les JSON natifs avec
`tools/visualization`, puis inspectées. Les logs ASan et figures WSL sont produits
sous `/tmp` avant copie dans le workspace.

Prochaine action : mesurer la borne collective et ce que perd le minimum uniforme
des cliques locales, puis vérifier une preuve plus forte sans nouvelles recherches
géométriques. Ce gain de cache ne démontre ni progrès exact sous ces caps, ni
optimalité hors catalogue fourni, ni mémoire processus/GPU/macOS ou comportement
universel. Les hypothèses géométriques, d’attente et de budget restent nécessaires.
