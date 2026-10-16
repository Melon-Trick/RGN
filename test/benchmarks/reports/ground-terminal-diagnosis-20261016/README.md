# Ground : isoler le placement terminal

16 octobre 2026 — PLAN-001 / ARCH-001. **Diagnostic, aucun correctif natif livré
par ce lot.** Le recul supplémentaire est abandonné. La prochaine intégration
doit partager le placement terminal existant, puis le rendre explicitement
utilisable avant le routage réactif. Aucun succès global de Ground n'est annoncé.

## 1. Une capacité locale ne résout pas le groupe

Le prototype conserve les six directions historiques et ajoute trois propositions
arrière dans le repère avant/verticale. Le recul est finalement réservé au repos
exact, vitesse et accélération nulles ; les budgets et certificats restent communs.
La fixture rouge/verte couvre 36 coins occupés, trois axes, deux signes, trois
échelles et deux ordres. Les 36 anciens contournements d'un corps restent présents.
Le certificat couvre la prévision d'arrêt, pas un trajet persistant vers le but.

![Prévision locale du prototype abandonné](rejected-retreat.png)

Bleu : corps mobile ; rouge : voisins fixes ; pointillés : exclusion de son centre.
Les deux vues géométriques partagent leurs échelles. La troisième agrandit les
positions émises par le natif en millimètres. Le déplacement sûr reste minuscule ;
la figure ne démontre pas une arrivée. Le renderer est un outil facultatif sous
`tools/visualization`, dépendant des requirements de ce répertoire.

## 2. Anciennes régressions et rejet

Le recul sans arrêt préalable perd six cas de capsules et trois variantes lentes
du lissage9 : **65/67 CTest**, échecs conservés. La condition de repos restaure
**67/67 Windows**, puis Gradle `check nativeTest` et publication locale ; 590,22 s
de CTest et 21,58 s pour la phase Java. Cela qualifie ce prototype dans ce scope,
pas la source livrée ni toute l'application.

Le rejeu Linux des 72 scènes porte/flux opposés avec lissage3 donne **48/72**, comme
la référence : aucun succès perdu et **aucun succès gagné**. Les 72 audits de corps
balayés passent. À huit, 36/36 ; à seize, 12/36. Le prototype est retiré des sources
de production malgré son test local vert. Aucun benchmark ou nouveau profil CPU
n'est revendiqué pour cet essai abandonné. Les quatre profils de référence restent
dans la [qualification des topologies](../ground-topologies-20261016/README.md).

## 3. Contrôle causal avec la bibliothèque précédente

La bibliothèque utilisée est celle de `9f0a4e7a` : son arbre natif est identique
à `3fe96be0` (`198b42fe02729f7ffb0e5389d8bd831367131380`). Le hash du reporter Linux
et les sources du prototype sont conservés dans [source-identity.json](source-identity.json).
**Ce contrôle n'utilise pas le recul ajouté.**

Les fixtures demandent explicitement des cibles distinctes dans les régions
initiales. La maille vient du rayon, de la marge et de la précision de waypoint ;
le rayon d'exécution demandé devient cette précision. Ce sont donc des requêtes
modifiées pour isoler une cause, pas un allocateur natif déjà intégré. Les régions
originales restent sauvegardées et toutes les positions finales y sont vérifiées.

| Seize agents, ordre initial | Avant : arrivées / pas | Cibles distinctes : arrivées / pas |
| --- | --- | --- |
| Porte, lissage2 | 15 / 807, échec | 16 / 790, succès |
| Porte, lissage3 | 16 / 756, succès | 16 / 791, succès |
| Flux opposés, lissage3 | 16 / 787, succès | 16 / 953, succès |
| Flux opposés tournés, lissage3 | 0 / 478, échec | 16 / 971, succès |

**2/4 → 4/4**, soit 64 arrivées après modification des requêtes. Les quatre audits
balayés passent ; séparation minimale mesurée de 0,0106 mm à 462,516 mm selon le
cas. Les deux succès antérieurs restent des contrôles positifs, pas deux nouveaux
blocages corrigés. Le nombre de pas peut augmenter ; aucun gain CPU n'est déduit.
[Mesures exactes et hashes](terminal-probe.json).

Le seuil de stagnation reste 1,25 s, le plafond d'observation 1800 pas, les prévisions
8192 pas / 100000 contrôles / 2 Mio, avec 128 participants au maximum et pacing60.
Les réservations restent désactivées ; ces replays ne font pas exécuter CBS.
Ils vérifient l'oracle de navigation/corps du runner, sans simulation physique hôte.

## 4. Décision d'architecture et limites

Un agent garé est un obstacle immobile. Les contrôleurs réactifs poursuivent leur
route vers une région commune et ne disposent pas d'une affectation persistante
des places. La prévision d'arrêt certifie une continuation sûre ; elle ne choisit
pas un nouveau trajet autour de tous les corps. Ces responsabilités doivent rester
distinctes. Le placement existe dans le mode réservé `arrivalSubregions` ; partager
son calcul géométrique évite une nouvelle implémentation dans Studio ou Java.

La prochaine étape est l'extraction de ce service sans changement de comportement
réservé, puis son exposition explicite avec recherche fine, maintien des régions
publiques et certification physique. Ne pas activer CBS silencieusement, modifier
les tolérances utilisateur ni inventer de provenance pour un ancien corridor.
Les quatre essais ne qualifient ni toutes les poses/ordres/dynamiques ni la
progression universelle ; les 24 échecs de la matrice à seize restent ouverts.

La séparation entre évitement local et planification est aussi explicite dans
l'[article ORCA des auteurs](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf).
Le préprint [C-ORCA*, juin2026](https://arxiv.org/abs/2606.22757) étudie une guidance
et des dépendances de trajet pour prévenir les impasses ; ses hypothèses sur les
disques 2D ne qualifient pas nos dynamiques. Aucun de ces algorithmes n'est intégré
ou revendiqué par le présent lot.

[Archive des sorties natives, sources rejetées et recettes](evidence.zip) ·
[Manifeste d'intégrité](archive-manifest.json) ·
[Verdicts du prototype abandonné](rejected-rest-verdicts.json).
