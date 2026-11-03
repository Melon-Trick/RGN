# Grands flux Ground et contre-exemple réduit à quatre agents

3 novembre 2026, PLAN-001/ARCH-001/KIN-001/REG-002. **18/27 scènes réussies
sur chaque OS ; les neuf refus locaux restent ouverts.** Le rejeu courant
préserve les 18 anciennes réussites. La réduction du flux opposé reproduit
maintenant le blocage avec quatre agents : elle devient le premier témoin de
travail, avant toute nouvelle campagne de foule. Aucun code de production changé.

## Cinq catégories vérifiées

1. **Entrées et provenance.** Les 27 `scene.json` de
   [l'archive originale](../ground-congestion-diagnosis-20261014/matrix.zip)
   sont exécutés octet pour octet, dans leurs trois ordres déjà sérialisés.
   SHA-256 `34f852c42675f1485bf83f16e6eee36b27deaf8ccc3eab99fe374d45ef111d57`.
   Deux seuls rapporteurs des arbres configurés sont reconstruits/reliés :
   Windows `17889f9904bcd5025de98531c62aaed9919ba94407e881a5c12275c3bc5f56c2`,
   Linux `983f5b8149a5242931e831d5fec4ddd734ad570af557173292ff868ba9d023f4`.
   Sources natives de `539cec682`, identiques après le seul correctif de test
   `dd24e3881`. Limites d'origine : 1 800 pas, 120 s/processus, premier échec
   conservé ; aucun `--observe-stalls`, override ou relèvement de quota.
2. **Anciens consommateurs.** Les six familles ellipse128, flight64, mixed128,
   ring64, translated96 et two-goals128 réussissent dans les trois ordres par
   OS. Les 18 témoins réussis du
   [lot du 19 octobre](../ground-historical-cooperation-20261019/README.md)
   sont conservés. Les neuf refus concernent counterflow64, doorway64 et
   island64. Les horloges historiques différentes ne qualifient aucune
   progression à temps égal ; aucun gain CPU ou de nombre d'arrivées annoncé.
3. **Sûreté et parité.** 54 sorties de la matrice et 14 sorties diagnostiques
   passent l'audit indépendant des sphères balayées, positions finies, support
   échantillonné, vitesse, accélération et jerk. Les 34 paires Windows/Linux
   ont exactement le même contenu normalisé par le consommateur de parité
   Studio, hors seuls temps CPU. Les scènes conservent réservations et trafic
   désactivés ; tous les premiers refus sont typés `stalled`. Les rapports
   restent `physics=not_simulated` : aucune qualification de contacts physiques.
4. **Réduction et variations.** On conserve la géométrie, les paramètres et
   les acteurs originaux d'une rangée opposée, en réduisant seulement leur
   liste. Deux acteurs terminent au pas864 ; quatre et huit restent bloqués
   au pas470, seize au pas446. À quatre : inversion et mélange19 restent au
   pas470 ; rotation90°/translation par le helper partagé, au pas466. Même
   résultat sur les deux OS, tous audits sûrs. Les trois acteurs ne sont pas
   testés ; quatre n'est pas une preuve de population minimale. Ces scènes
   réduites ne remplacent pas les entrées historiques de la matrice.
5. **Préparation et rétention.** Le contrat headless Linux passe ; sa première
   découverte Python trop large révèle l'ancien import Studio, corrigé et
   [qualifié séparément](../gui-parity-module-owner-20261103/README.md).
   Windows échoue d'abord sur le temporaire du sandbox, puis refuse justement
   le verrou interrompu. Après inspection de sa terminaison et du temporaire
   disparu, métadonnées archivées et seul claim retiré ; archive précédente
   inchangée pendant la récupération. La nouvelle invocation remplace ensuite
   le résultat courant selon le contrat de rétention. Relance ciblée : un CTest headless et deux tests Python exacts
   passent. Aucun retry natif masqué ou nouveau SDK. Les diagnostics initiaux
   restent dans les preuves et ne sont pas des passages de campagne générale.

## Refus actuels, communs aux deux OS

| Famille | Original : arrivés / arrêt | Inversé | Mélangé19 |
| --- | --- | --- | --- |
| Flux opposés64 | 0 / 449 | 0 / 449 | 0 / 449 |
| Passage64 | 17 / 718 | 5 / 658 | 16 / 730 |
| Îlot64 | 0 / 320 | 0 / 346 | 0 / 443 |

Les pas d'arrêt correspondent au premier échec natif. Les totaux du passage
ne sont pas un classement de progression à durée égale. Les indices de réduction
dans la recette identifient seulement des acteurs de fixture, jamais des règles
de production.

![Quatre populations, mêmes paramètres](population.png)

![Les neuf familles, ordre original](historical-forward.png)

Images produites avec le consommateur `tools/visualization/render_crowd_matrix.py`
et ses primitives, puis inspectées. Vert : arrivé ; rouge : alerte conservée ;
orange : non terminé ; pointillés : région d'arrivée. Échelles communes pour la
réduction et repères métriques explicites pour la matrice ; le vol est projeté XY.

## Attribution et prochaine action

Le contrat de prévision certifie un mouvement sûr et son freinage ; il ne
certifie pas l'arrivée. Le contrôleur de progression conserve son refus lorsque
le mouvement publié n'apporte plus le progrès demandé. Un résultat d'admission
`success` n'est donc pas une preuve de résolution de la congestion. Les compteurs
de refus de quota observés sont nuls, sans prouver qu'une exploration bornée
aurait épuisé toutes les alternatives ; les améliorations optionnelles peuvent
conserver un arrêt certifié. CBS n'est pas exécuté par ces réservations désactivées.

La lecture de `stopping_forecast.cpp` et `stopping_pair_improvement.cpp` situe
le prochain travail dans la sélection collective des candidats : possibilités
ordinaires, détours, puis remplacements de paires derrière les contrats existants.
**Prochaine action : ablation sur le témoin à quatre agents**, avec conservation
du témoin positif à deux et des variations de repère/ordre, pour identifier la
décision qui empêche une progression collective. Cette lecture ne démontre pas
encore la cause algorithmique des neuf refus. Garder certification, admission et
autorité uniques ; aucune relance cachée, activation de réservation, modification
du détecteur de stagnation ou exemption par scène ne sera assimilée à un correctif.

PLAN-001/ARCH-001/KIN-001 restent ouverts ; `remaining`128/222 inchangé. Ce lot
ne clôt aucune case composite. Les huit grands optimums exacts CBS gardent le
périmètre de livraison accepté, distinct de ces neuf refus locaux.

## Preuves et reproduction

`analysis.json` contient les 27 comparaisons à l'historique et les sept variantes
réduites, les compteurs, audits, identités et limites. `evidence.tar.xz` conserve
les 68 scènes réellement exécutées, rapports complets, logs et résumés, les
préparations, recettes et sources directement examinées ; aucune image binaire
ou copie SDK. `manifest.json` porte taille/SHA de chaque payload et de l'archive.
Le compteur de cause intermédiaire de la recette de capture visait `reason` ;
l'analyse utilise exclusivement le vrai `first_failure.code` des sorties natives.

Les recettes réutilisent les arbres configurés et les mêmes limites. La réduction
est reconstruite depuis l'archive originale avec les indices retenus, sans nouveau
catalogue produit. `python -B verify.py` vérifie les payloads, entrées, conclusions
et parité sans build ; `--audit` rejoue aussi les audits indépendants sur les
captures, sans exécuter le moteur. Les seuls journaux de la préparation Python
incidente ne constituent pas une qualification globale.

Depuis ce dossier, `python -B extract_scene.py population-4-counterflow scene.json`
restitue uniquement le témoin à quatre agents, avec contrôle SHA et refus d'écraser
un fichier existant. Le rapporteur courant peut ensuite exécuter
`rgn.editor-report scene.json report.json 1800`. Pour le témoin positif, choisir
`population-2-counterflow` ; les variantes de repère/ordre sont aussi proposées.

Stockage : deux pilotes par OS ont précédé les 54 cas. Leur empreinte compressée
justifie le plafond de scratch porté de32 à128 Mio **avant** la matrice, sans
changer les budgets de navigation ; un seul cas brut actif par OS, plafond128 Mio.
Les captures brutes closes sont retirées après vérification de leur archive.
Le bilan final est dans `storage.json` ; références et arbres réutilisés conservés.
89 973 029 octets de scratch clos sont retirés :59 614 846 Windows et30 358 183
Linux. Archive9 819 704 octets, payloads278 429 473 octets ; rapport d'environ
11,5 Mo avant ses inventaires de retrait. `retirement.py` conserve la recette
ponctuelle exécutée, pas un nettoyeur générique. Les octets archivés restent
authentifiés exactement ; le vérificateur compare les sources texte chargées
en tolérant seulement les fins de ligne CRLF/LF de Git.
