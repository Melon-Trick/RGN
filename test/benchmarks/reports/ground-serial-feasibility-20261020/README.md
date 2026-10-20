# Continuation sérielle Ground — faisabilité conditionnelle et refus d'ordre

20 octobre 2026, PLAN-001 / ARCH-001 / KIN-001. **Prototype privé non livré**,
aucune case de `remaining` close. Il emploie le SDK expérimental gelé du
[certificat adaptatif rejeté](../curve-adaptive-certificate-20261020/README.md),
pas le HEAD restauré. Aucun agent déjà garé n'est déplacé. Les six permutations
sont des variations d'un seul état capturé, pas six mondes indépendants.

## 1. Entrées et composition

Le snapshot natif vient du premier blocage commun, après freinage réel : 61 corps
terminaux et trois corps en attente, tous à vitesse/accélération exactement
nulles. Le terrain et les sous-régions assignées restent inchangés. Les crédits
antérieurs de chaque propriétaire sont repris. Le ledger privé neuf exclut les
générations originales : ses 57 552 octets retenus ne prouvent pas une admission
mémoire de scène entière. Les JSON et tableaux d'audit sont hors de ce ledger.

La proposition spatiale privée emploie une vue de graphe implicite et le noyau
LPA*/D* Lite de production partagé, sans copie de moteur. Les arêtes candidates
sont vérifiées avant publication privée du chemin. Le prototype ne couvre ni
la politique batch/Bellman-Ford ni GPU. Il ne remplace pas le proposant livré.

## 2. Prévision native et géométrie de tous les corps

Un seul agent avance à la fois ; les autres corps restent à leur position
observée ou à la fin prédite d'un déplacement antérieur. Chaque contrôleur
préparé est rejoué par le kernel natif : les centres/temps exportés sont
strictement identiques aux points publics. Les anchors physiques sont capturés
directement, sans soustraire un offset d'un centre déjà arrondi.

L'audit natif exact vérifie 2 016 paires au repos initial et, pour chaque
intervalle mobile, les 63 autres corps tenus fixes. Il utilise les rayons
physiques et centres enveloppants natifs, pas les tubes CBS élargis. Chaque
paire doit être strictement séparée ; aucun epsilon ne transforme un contact
en passage. La vérification supplémentaire est du travail d'audit, distinct des
crédits de décision annoncés ci-dessous ; elle n'est pas une nouvelle exécution
collective dans Studio.

## 3. Témoin fini sous les budgets existants

L'ordre diagnostique initial termine les trois prévisions en 362/328/323 pas,
soit 1 013 intervalles mobiles et **63 819 comparaisons exactes mobile/attente**.
Fin virtuelle : 54,133336 s, sous l'horizon original de 60 s. Les crédits de
prévision restent cumulatifs : 4 265 avant ces routes, 5 278/8 192 après, dont
36 commandes de freinage réelles débitées conservativement par l'expérience.
Les compteurs géométriques initiaux ne sont pas réinitialisés non plus.

Il s'agit d'un témoin conditionnel sur un instantané reconstruit. Ce n'est ni
une arrivée supplémentaire observée, ni une publication atomique, ni une preuve
du respect d'une échéance murale coopérative ou d'une physique hôte externe.

## 4. Six ordres et contrôle sans relance

Le premier essai termine dans les six ordres, mais trois ordres réessaient un
participant après le mouvement d'un autre : deux à trois propositions pour ce
propriétaire. Leurs crédits sont cumulés ; cela ne rend pas ces relances
conformes à la permission actuelle d'une tentative par propriétaire.

Le contrôle final impose donc une seule tentative pour chaque membre :

| Ordre des indices de fixture | Résultat conditionnel | Crédits de prévision |
| --- | --- | --- |
| 42 → 55 → 58 | 3 fins | 5 278/8 192 |
| 42 → 58 → 55 | 3 fins | 5 278/8 192 |
| 55 → 42 → 58 | 3 fins | 5 278/8 192 |
| 55 → 58 → 42 | un refus conservé | 4 955/8 192 |
| 58 → 42 → 55 | un refus conservé | 4 955/8 192 |
| 58 → 55 → 42 | un refus conservé | 4 955/8 192 |

Le proposant refuse une route du participant 58 quand le participant 42 occupe
encore sa position initiale ; cela décrit ce graphe fini et ce snapshot, pas
une impossibilité géométrique universelle. Aucun indice ne sera une règle de
production. Ce résultat motive un contrat générique de sélection d'ordre et de
dépendances, avec refus explicites ; trier ces trois identités serait un patch
de fixture interdit. Les traces partielles d'audit ne sont pas un résultat
partiel publiable en cas de refus de la transaction entière.

## 5. Portée architecturale et suite

Avant intégration, distinguer les contrats de proposition spatiale, prévision
individuelle, sélection d'ordre, attente physique et publication/exécution de
la cohorte. Le noyau partagé et le terrain retenu restent des services communs.
Capturer les permissions, observations et générations avant préparation ;
revalider après le dernier callback. Tout crédit, délai et lease reste cumulatif,
ancien/nouveau compris ; refus, exception, annulation et révocation ne doivent
publier aucun membre. Un corps garé et une sous-région assignée restent immuables.

La continuation ne doit pas réarmer implicitement la guidance initiale. Son
autorisation et son cycle de vie restent à définir, ainsi que la parité
C++/C/Java/Studio, les corps/domaines/modes non couverts, la mémoire transversale
et l'exécution physique avec observations réelles. Les neuf grands refus Ground
restent ouverts. Les anciens 76 contrats/OS et 21 benchmarks portent sur
l'expérience de courbe, pas une qualification nouvelle de ce prototype.

Après retrait du fitter expérimental, Studio Windows et son rapporteur sont
reconstruits depuis les sources livrées. Six contrats ciblés et Java
FFM/publication passent ; le rejeu avant rétablit les 61 états terminaux et
26 événements d'arrivée, avec faits natifs identiques hors temps muraux et
audit physique passant. Son verdict de navigation reste échoué : cela retire
la régression expérimentale, sans résoudre ses trois membres encore bloqués.
Le desktop est compilé ; aucune session GUI interactive n'est qualifiée.

```sh
python test/benchmarks/reports/ground-serial-feasibility-20261020/verify.py
```

Le vérificateur contrôle les artefacts retenus et les six résultats ; il ne
réexécute pas l'audit natif. Les recettes, client C++, vues privées, entrées utiles,
commandes, logs, anchors et centres natifs sont conservés dans l'archive.
