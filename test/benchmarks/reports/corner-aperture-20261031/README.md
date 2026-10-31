# Continuation extérieure au coin retenu

Parent d’intégration `e81226a4`,31 octobre2026, ARCH-001/KIN-001.

## Cause et correction

La prolongation du seul segment entrant peut sortir du support après un coin.
Lorsque ses essais reviennent tous au coin original, le corps peut converger
vers une cible stationnaire sans rendre la suite visible. Les deux derniers
retours plafonnés du corpus physique présentent cette situation.

Le calcul pur utilise maintenant les deux jambes ordonnées : différence de leurs
directions unitaires, normalisée vers l’extérieur du virage. Une sortie absente,
confondue ou sans progrès positif conserve la direction entrante. Les différences
et normes sont élargies avant conversion float ; le demi-espace entrant est
contrôlé après conversion. Aucune hypothèse d’axe vertical ou projection du corps.

Le follower garde le même sampler, rayon, oracle et allowance de raffinements.
La cible reste dans `waypointTolerance` et le look-ahead de l’utilisateur ; le
dernier essai reste le coin original. Quota nul ou frontière volume/repère :
comportement original conservé. Le curseur n’avance qu’après observation et
visibilité ordinaires. Aucune modification des défauts, budgets, ABI ou modes.

La source primaire [DetourCrowd1.6.0, `calcSmoothSteerDirection`](https://github.com/recastnavigation/recastnavigation/blob/v1.6.0/DetourCrowd/Source/DetourCrowd.cpp#L97-L124)
confirme l’intérêt de considérer deux coins pour préparer un virage. Notre
proposition est une bissectrice3D certifiée par nos oracles ; aucun réglage ou
code de mouvement Detour n’est importé et World garde l’autorité physique.

## Contrats et architecture

Les deux fonctions mathématiques vivent dans le helper partagé existant
`following/steering_visibility.h`. L’ancienne normalisation manuelle dans le
follower est remplacée ; aucun nouveau fichier de production, owner ou cache.
Contrat de calcul : deux jambes finies, zéro admis, résultat local sans autorité.
O(1) temps/valeurs auxiliaires, aucune allocation, rétention ou requête. Avec K
points entrants confondus, le propriétaire conserve O(K+1) calculs et les bornes
de sélection existantes ; oracle/callback, fitting, backend et réclamation sont
hors de ces coûts. Aucun gain asymptotique ou progrès universel revendiqué.

Intent et Candidate restent chez le follower/contrôleur. L’oracle certifie la
corde entière, pas la dynamique. Driver, admission et World gardent leurs
certificats, source fermée, publication et acquittement uniques. Une proposition
géométrique ne déplace pas le corps et ne confère aucune permission future.

## Régressions ciblées

- Rouge sur Windows/Linux : un obstacle analytique coupe la prolongation
  entrante mais laisse les arêtes de la route et la continuation extérieure
  admissibles. Avec un seul raffinement, l’ancien suivi retourne le coin ; le
  nouveau donne une cible soutenue puis consomme le coin à l’observation suivante.
- Les cinq catégories existantes sont conservées et doublées avec/sans cet
  obstacle :3 456 variantes par OS, trois échelles, trois plans, réflexion,
  trois distances au coin, hauteur différente et points dupliqués. Continuation,
  budget nul, extension bloquée, frontières de source et exception d’oracle.
- Sept seuls contrats par OS avant/après : visibilité, contrôleur, Volume,
  trajectoire Ground, mouvement piloté, API pilotée et branche physique Lab.
  Les cohortes `resumed-*` passent ; les six autres sorties historiques restent
  identiques hors ligne des nouveaux contrats. La trajectoire capturée passe
  de461 à398 pas, en conservant chaque certificat de mouvement/support.
- Quatre unités strictes/cognitives qualifiées, seuil25 inchangé. Premier refus
  d’include et matrice de fixture cognitive28 corrigés, avec échecs conservés.
  Garde CMake réel passant : source natif588 lignes, limite600.

Les premières compilations `green-*` ont perdu leurs handles sans rapport
terminal ; aucun processus correspondant ne restait actif. Elles sont retenues
comme inconclusives. Reprise dans les mêmes arbres/cache/outils, sans copie SDK
ni effacement des objets ; seule la cohorte terminale qualifie le résultat.

## Exécution physique

Même matrice48 situations par OS et mêmes bornes2048 pas par jambe :

| Mesure par OS | Référence | Candidat |
| --- | ---: | ---: |
| Allers observés | 17/48 | 17/48 |
| Allers-retours observés | 11/48 | 13/48 |
| Plafonds de pas | 2 | 0 |
| Réussites antérieures perdues | — | 0 |
| CSV identiques au parent du même OS | — | 38/48 |

Les dix traces changées sont linéaires avec barrière. Les deux anciens plafonds
`barrier-linear-8/9` terminent aux deux buts résolus avec vitesse observée nulle :
3 939 et3 740 updates au total sur chaque OS. Les deux jambes restent sous2048.
La comparaison détaillée conserve toutes les métriques et les causes finales :
28 refus de commande, six de support et un certificat terminal refusé par OS.
Un changement de cause de refus n’est pas une résolution :35 parcours restent
incomplets. La campagne finie ne prouve aucune progression universelle.

![Parcours réellement observés](journeys.png)

Figure issue des CSV et acquittements natifs, inspectée. Couleurs par échelle ;
positions/vitesses normalisées par cette échelle, axes communs en frames réelles.
Barres : aller-retour, aller seul, aucun aller. Aucun tracé prédit substitué.

## Recast et profil

Deux contrats épinglés Windows et trois Linux passent, mêmes arrivées depuis les
ancres64/96 et mêmes refus bruts. Les tests conservent snapshots édités et deux
sens. Référence comportementale : lot `retained-corner-continuation-20261031`.
Seuls coûts et nombres de pas changent dans leurs sorties : quatre parcours
Dungeon (−9 à−185 pas), six Walk (−8 à−128), huit Links Linux (−3 à−61).
Tous les coûts changés diminuent, avec baisses maximales4,35/3,85/1,71 %.
L’ancien timeout600 s de Links Windows n’est pas rejoué ou clos sous REG-002.

Callgrind des seuls anciens contrats de suivi :8 100 896→8 094 108 Ir
(−0,084 %), même stdout. Les nouvelles variantes sont exclues du profil.
Les temps de campagne sous validations concurrentes ne constituent pas un gate
CPU contrôlé ; aucun gain CPU ou passage de performance global annoncé.

## Limites et suite

Poursuivre la faisabilité couplée du fitter et les refus de support depuis leurs
sources fermées, sans exception de scène, relance implicite ou hausse de budget.
Contacts publics, autres corps, mutations, dense et ports restent ouverts.
ARCH-001/KIN-001/PLAN-001 et REG-002 ne sont pas clos ; compteur128/222 inchangé.
`qualification.json` détaille les mesures ; archive vérifiée avant retrait du
seul scratch32 Mio. Builds configurés et références historiques conservés.
