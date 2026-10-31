# Continuation bornée au coin retenu

Référence comportementale `7719889d`, parent d’intégration `be79032c`.
Qualification ciblée du 31 octobre 2026 ; ARCH-001/KIN-001 restent ouverts.

## Défaut et correction

Une pose réellement observée peut rejoindre le coin de sa route, mais son
connecteur vers le point suivant coupe la bordure du support. Le suivi conserve
alors ce coin. Quand sa cible converge vers ce point stationnaire, le corps
physique peut rester bloqué sans jamais rendre le connecteur suivant visible.
Le [diagnostic précédent](../ground-progress-intent-20261031/README.md) isole
cette situation ; il ne prouve pas une erreur de collision ou une infaisabilité.

Le sampler de coin propose désormais une continuation de sa direction entrante,
dans le même volume/repère. Sa portée vient uniquement de `waypointTolerance`
et du look-ahead restant de l’utilisateur. Chaque corde utilise le même oracle,
le même rayon et la même allowance de raffinements ; le dernier essai reste le
coin original. Quota nul, frontière de source, géométrie refusée ou direction
absente conservent ce comportement original. Les distances de borne utilisent
des différences élargies ; un midpoint unique peut réparer un dépassement dû à
la représentation float, sans marge géométrique ajoutée.

La proposition ne consomme pas le coin. Seule une observation ultérieure et la
visibilité ordinaire permettent d’avancer le curseur. Aucun déplacement du corps,
retry implicite, changement de budget/défaut, projection ou nouvelle API/ABI.

## Composition et coût

`NavigationPathFollower` garde son ownership et compose trois étapes : observation
du curseur, sélection et préparation du mouvement. Les samplers ordinaire et de
coin respectent le contrat optionnel existant de `visibleSteeringTarget`.
Les calculs purs de jambes, distances et sommes vivent dans le helper existant
`following/steering_visibility.h`. L’ancien bloc monolithique est retiré, sans
fichier de production supplémentaire ni état retenu. L’en-tête public inclut
directement le propriétaire de `Vec3`.

- **Intent** : route empruntée, réglages publics et pose actuelle.
- **Candidate** : cible locale, sans mutation d’un état physique publié.
- **Certificate** : l’oracle certifie sa corde et son rayon, pas sa dynamique.
- **Admission** : les contrôles indépendants du contrôleur/driver restent actifs.
- **ExecutionAuthority** : World applique et acquitte seul les commandes physiques.

Pour K points entrants confondus et R raffinements : O(K+1) calculs de direction,
O(R+1) sondes de sélection, O(1) stockage local, aucune allocation ou donnée
retenue nouvelle. Le coût des oracles/callbacks, de l’admission physique et de la
réclamation reste extérieur à ces bornes. Les requêtes des points déjà consommés
gardent leur portée distincte ; libérer la mémoire ne rembourse aucun travail.

Le garde CMake réel refuse la première extraction de651 lignes ; la version
retenue fait592 lignes, sous600. L’ancien `prepareTracking` cognitif113 est
décomposé sous le seuil25 inchangé. Quatre unités passent chacune la revue
stricte et cognitive, avec logs distincts par suffixe de fichier.

## Preuves retenues

- Rouge sur les deux OS : la première nouvelle variante échoue avec l’ancien
  noyau, car la cible reste le coin stationnaire.
- Sept seuls CTests directs avant/après par OS : suivi/visibilité, contrôleur,
  Volume, trajectoire Ground, mouvement piloté, son API et branche physique Lab.
  Les deux cohortes finales `organized-*` passent. Aucun Java/Studio/CBS global.
- Cinq catégories,1 728 variantes par OS : continuation216, quota nul216,
  support bloqué216, frontières864 et exceptions216. Trois échelles, trois plans,
  réflexion, trois distances au coin, hauteur différente et points dupliqués.
- L’ancien test de trajectoire capturée reste certifié, mais utilise461 pas
  contre433. Les six autres sorties historiques sont identiques après retrait
  de la seule ligne des nouveaux contrats. Ce coût supplémentaire est conservé.
- Les premières cohortes candidates échouent sur le nouveau décompte de fixture :
  il omettait les sondes des points dupliqués. Le test est corrigé pour compter
  ces sondes existantes, sans modifier les budgets de production ou les anciens
  gardes. Le premier refus strict d’include direct est aussi conservé.

## Parcours physiques complets

Même matrice privée48 cas par OS, mêmes limites2048 pas par jambe, horizons CLI
`64 8` et travail cumulatif. Les refus restent des sorties non nulles attendues,
jamais des arrivées. Les sources, identités d’exécutables, commandes, CSV et logs
sont dans l’archive ; `comparison.json` décrit chaque trajectoire changée.

| Mesure par OS | Référence | Candidat |
| --- | ---: | ---: |
| Allers réellement terminés | 13/48 | 17/48 |
| Allers-retours réellement terminés | 9/48 | 11/48 |
| Plafonds de pas | 8 | 2 |
| CSV strictement identiques à la référence du même OS | — | 39/48 |
| Réussites antérieures perdues | — | 0 |

Les deux nouveaux allers-retours sont `barrier-linear-4` et `barrier-linear-11`.
Les deux arrivées de chacun sont observées avec vitesse exactement nulle, dans
le plafond original :1977 updates au total pour le premier ;3775 Windows/3778
Linux pour le second. Les neuf traces changées concernent uniquement des
parcours linéaires avec barrière ; les traces ne sont pas annoncées identiques
entre systèmes. Il reste26 refus de commande, sept de support, deux plafonds de
retour et deux certificats terminaux refusés par OS, soit37 parcours incomplets.
Le certificat refusé avec seulement16 pas restants reste refusé, sans pas offert.

![Parcours physiques et bilan Windows](journeys.png)

Figure issue des CSV natifs et des acquittements terminaux, inspectée : couleurs
par échelle ; positions/vitesses normalisées par cette échelle et axe commun de
frames réelles. Barres : aller-retour, aller seul, aucun aller. Aucun tracé prévu
n’est substitué au corps réellement observé.

## Recast et profils

Les deux contrats épinglés Dungeon/Walk Windows passent, avec64 arrivées depuis
leurs ancres, snapshots édités et deux sens ; les refus d’entrées brutes restent
conservés. L’ancien timeout600 s de Links Windows reste ouvert sous REG-002 et
n’est pas rejoué dans cette cohorte ciblée. Les trois contrats Linux passent aussi :96 arrivées depuis les ancres.
Les mêmes arrivées, refus bruts, routes épinglées et admissions restent vérifiés.
Seuls les coûts et nombres de pas d’exécution changent dans les sorties natives :
trois cas Dungeon (baisse de1 à18 pas), six Walk (−1 à+47 pas, hausse maximale
de coût1,43 %) et huit Links (−15 à+45 pas, hausse maximale1,27 %). Les mêmes
écarts Dungeon/Walk sont retrouvés sur les deux OS. Ces écarts viennent du suivi
modifié ; ils ne sont ni masqués ni assimilés à des sorties identiques. Les
contrats de collision, qualité et leurs plafonds restent inchangés. Commandes,
comparaison détaillée et logs retenus ; aucun gain CPU ou passage global déduit.

Callgrind3.22 des seuls anciens contrats de suivi :7 909 632→8 100 896 Ir,
soit+2,42 %. Sortie historique identique ; le nouveau bloc de1 728 variantes est
exclu par l’entrée explicite. Les identités et annotations sont retenues. Le
petit coût de validation des arguments est inclus côté candidat. Aucun gain CPU,
timing contrôlé ou performance globale déduit. Le premier profil du contrôleur
expire à180 s et reste inconclusif, sans relance avec plafond augmenté.

## Limites et suite

Cette campagne finie ne garantit ni progression universelle, ni réaction aux
contacts/mutations, ni foule dense, ni modèle physique public. Les deux retours
plafonnés et les refus de support restent à isoler sur leur source fermée ; la
sélection terminale avant le fit ordinaire reste à examiner sans retry implicite.
ARCH-001/KIN-001/PLAN-001 et REG-002 restent ouverts, compteur128/222 inchangé.

Le scratch possède une limite32 Mio et réutilise les deux builds configurés.
`archive.json` authentifie chaque entrée, `storage.json` décrit sa rétention ;
aucune copie SDK, référence active ou donnée utilisateur supprimée.
