# PLAN-001 — relaxation fractionnaire rejetée

Essai isolé sur **`423e62c2`**, Linux x86_64, Clang 22 Release, CPU.
La relaxation conserve l’admissibilité sur les oracles finis, mais introduit
un refus à 12 au quota original ; **elle est rejetée**, sans intégration native.
Sources, bibliothèque et runner live vérifiés inchangés.

## Cinq catégories conservées

1. **Algèbre indépendante** : 729 graphes pondérés de quatre agents,
   17 496 permutations d’affectation contre l’optimum exact ; 59 049
   affectations de surcoûts dont 28 347 faisables, sans borne supérieure
   à l’optimum. Cycle impair à trois agents : certificat fractionnaire 1,5 ;
   contre-exemple de borne historique 3 amélioré sans dépasser 6.
2. **Contrats et ressources** : solver d’affectation partagé sous concept,
   adaptation des coûts physiques séparée et moteur/borne historique conservés.
   Tous les sondages, validations et augmentations sont chargés ; scratch PMR.
   Refus aux 94 admissions de travail et huit allocations observées, zéro fuite ;
   absence de paire faisable, NaN, infini, poids négatif et forme invalide refusés.
   L’erreur de promotion implicite initiale est conservée puis corrigée.
3. **Optimalité physique** : 256 catalogues à quatre routes / 8 000
   affectations chacun ; 240 faisables au coût exact, 16 `noPath`.
   Fixture et oracle continus existants réutilisés, sans copie du moteur.
4. **Quatre originaux Studio** : un seul replay arrive, le retour à 12 au
   coût exact `57.51666966639459`. L’aller à 12 et les deux 24 échouent
   au million de contrôles, zéro arrivée ; audits corporels conformes.
   L’absence de mouvement dans ces refus ne constitue pas une progression.
5. **Isolation/conventions** : hashes des sources et artefacts live relus,
   Java/RGN/IDE/diff conformes ; outillage 142 exécutés / trois ignorés Windows.
   Marges du renderer corrigées et figures à une/deux/trois lignes inspectées,
   CRC/contenus/tailles/hashes de l’archive vérifiés. Aucune répétition globale,
   Recast ou Java pour intégrer un essai déjà interdit par un contre-exemple.

| Original | Livré : contrôles / états | Essai : contrôles / états | Arrivées livrées / essai |
| --- | ---: | ---: | ---: |
| 12 aller | 740 652 / 907 | 1 000 000 / 232 | 12 / **0** |
| 12 retour | 184 081 / 54 | 317 545 / 51 | 12 / 12 |
| 24 aller | 1 000 000 / 333 | 1 000 000 / 47 | 0 / 0 |
| 24 retour | 1 000 000 / 183 | 1 000 000 / 42 | 0 / 0 |

![Borne fractionnaire : contrôles et arrivées](comparison.png)

Bleu : arrivée complète ; rouge : refus au quota. Entrées et échelles communes.
Le solver et les coûts de paires augmentent le travail ; moins d’états ne
mesure pas un gain de temps. Aucune politique temporelle ou quota modifié.

La [relaxation H1 de CCBS](https://arxiv.org/abs/2101.09723) impose un surcoût
minimal par paire. Notre essai utilise un certificat dual : une permutation
dirigée sur les participants, chaque arête pondérée à moitié. Chaque agent
supporte au plus une demi-arête entrante et une sortante, donc au plus une
unité. Le certificat reste admissible même si les comparaisons numériques
choisissent une permutation sous-optimale ; contributions/additions arrondies
vers le bas et borne historique maintenue comme plancher. Les hypothèses
de vitesse constante de CCBS ne remplacent pas les prévisions physiques RGN.
Cette validation finie n’est ni une qualification universelle ni un gain publié.

Suite : comparer un rejet géométrique conservateur utilisant conjointement
les projections déjà stockées. Les normes de transformation doivent majorer
la distance projetée, sans changer les feuilles exactes ni ajouter de stockage.
Les deux originaux et six variantes à 24 restent ouverts, sans preuve
d’impossibilité ni fermeture de PLAN-001/ARCH-001.

`evidence.zip` : **70 entrées**, **3 269 754 octets**,
SHA-256 `e86c117e8ec00b96ea1945e65d5369874261d53a80fd10c45dd43ec3b2d7f01c`.
