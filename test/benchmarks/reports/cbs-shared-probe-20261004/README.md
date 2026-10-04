# CBS — réutilisation des minima avec première lecture partagée

4 octobre 2026, référence `26a35568`, Linux x86_64 / Clang 22 Release, CPU.
La composition réutilise les minima de masques sans ajouter de lecture froide
ni perdre le premier certificat scalaire. Sur les deux originaux Studio à 12,
les contrôles passent de 739 524 à **719 643** et de 172 570 à **169 163**
(−2,69 % / −1,97 %), avec mêmes routes, coûts et mémoire de recherche.
Les cas à 24 restent refusés ; PLAN-001 et ARCH-001 restent ouverts.

Le [premier cache rejeté](../cbs-mask-cache-experiment-20261004/README.md)
ajoutait une lecture à froid. Partager cette lecture seul ne suffit pas :
l'agrégat remplace encore une valeur scalaire utile, et le catalogue physique
à deux agents demande 327 contrôles au lieu de 251. Ce deuxième refus et ses
quatre replays sont conservés. La version retenue garde le premier scalaire dans
le même slot ; le budget original de **251** réussit à nouveau dans les deux sens.

## Contrats et architecture

Le contrat de certificat distingue minimum complet, coupure supérieure du
minimum et borne scalaire inférieure. « Complet » qualifie le noyau de
relaxation, pas l'optimum physiquement réalisable. Les deux certificats gardent
chacun leur propre complétude. Une coupure du minimum n'est réutilisée que si
sa valeur est au plus le coût courant ; une coupure scalaire suit sa règle
inverse, au moins le plafond demandé. `noPath` reste distinct d'un cache absent.

Le noyau fini reste dans `cbs/route_pair_minimum.h`, sous contrat d'oracle.
La stratégie dans `cbs/shared_probe_route_pair_minimum.h` compose les oracles
ordinaires et après sondage. Le domaine consomme le contrat de stratégie et
sélectionne ce concret à la composition. Stockage PMR, identité et encodage ont
leurs propres unités. Aucun algorithme, mode ou dispatch n'est ajouté en Java,
C ou Studio ; leurs consommateurs gardent les réglages et résultats publics.

Le pool conserve `min(4096, maximumNodes)` slots de **72 octets**, sous le
resource PMR existant. Une lecture physique peut retourner le minimum et son
premier scalaire ; chaque lecture est chargée avant admission/allocation.
Le calcul primé consomme ce résultat sans relire le slot. Les remplacements
imbriqués publient seulement des calculs terminés ; les résultats sont des
copies, aucune référence ou callback ne survit au sondage. Le propriétaire
est non copiable/non mobile, avec destruction RAII explicite.

Au moins un masque mémorisé est ambigu et a un tick zéro : cinq mots conservent
toute l'identité, le sixième les bits du premier coût. Un tag distinct porte
présence et complétude ; aucun tick, bit de masque ou valeur n'est tronqué,
aucun sentinel numérique ne représente noPath. Le hash scalaire historique
reste partagé. Snapshot et capacités sont immuables durant le domaine.

Complexité cognitive mesurée : composition du domaine **4**, stratégie **8**,
noyau **16**, lecture **2**, lookup **3**, décodage scalaire **8** ; moteur **22**,
préparation **11** conservés. Le calcul de relaxation préexistant (**33**) et
le kernel de départ (**38**) restent des constats ARCH-001/PLAN-001 à revoir.
Ce relevé ciblé n'établit pas une conformité architecturale globale.

## Cinq catégories de validation

| Catégorie | Preuve retenue |
| --- | --- |
| Certificats / ressources | 13 500 minima finis, 491 520 identités et 2 457 600 lectures facturées ; bit 63, ticks complets, zéro signé, noPath, coupures, collisions, annulation, allocation et libération ; régression froide dans la suite CBS |
| CBS / corpus externes | 11/11 finaux, 18/18 étendus ; deux corpus Recast, éditions et deux sens ; oracle de 512 catalogues trois/quatre routes, 480 optima exacts / 32 noPath |
| Engine / transports | 35/35 contrats de coordination, suite Java FFM/Javadoc et publication locale avec Gradle nativeTest |
| Studio varié | Quatre originaux et six variantes : ordre, transformation, corps/vitesses mixtes ; deux réussites à 12, huit refus explicites à 24, audits continus verts |
| Benchmarks / revue | 21 contrats historiques et 21 comparaisons contrôlées, huit paires chacune, 546 logs de mesures ; lint strict propre sur deux unités, sept gardes de dépendances, conventions RGN/Java/IDE |

Les 21 entrées gardent leurs workloads, baselines, métriques non temporelles,
gardes de ressources et seuils `native-common` (10 % ou 5 ms, contrôles de
référence stables). Bibliothèques de référence/candidate relinkées avec les mêmes
objets et options ; la bibliothèque finale est **exactement celle mesurée**,
SHA-256 `594fd77ff267ede29d93d867ea396fdd7ce4cbe14c4c7fcbcb3681b7491db789`.
Ce comparatif des benchmarks ne se présente pas comme une campagne native-all
complète ni comme un gain CPU démontré du CBS.

Le précédent garde ad hoc d'égalité des 41 métriques stdout des huit catalogues
est conservé **en échec** : `case_2_expansions 5645 → 5617`. Six comptes de travail
et leur digest changent ; statuts, admissions et octets restent identiques.
Ils ne sont pas rebaptisés en télémétrie temporelle. Le gain de travail est
examiné ici avec les routes/coûts, refus et budgets ; les 21 benchmarks existants
emploient leur politique inchangée. Aucune mesure ne transforme l'ancien refus
en une passe.

![Contrôles et arrivées des originaux](comparison.png)

Bleu : arrivées vérifiées ; rouge : refus au quota, échelle commune.
Studio garde quatre routes, 4 096 nœuds, un million de contrôles et 64 MiB.
Les 24 admettent maintenant 360/200 états contre 333/186, mais zéro arrivée.
Les six variantes restent aussi refusées ; leur mémoire de recherche peut
augmenter avec davantage d'états, sous les mêmes plafonds. `physics=not_simulated`
ne qualifie pas les contacts hôte. Aucun résultat fini ne garantit toute scène,
tout préfixe de budget ni une impossibilité des cas refusés.

Les premiers diagnostics lint (membres spéciaux et visibilité PMR), le refus de
compilation Release (variable utilisée seulement dans assert) et le premier
garde de sources CRLF/LF restent conservés. Le dernier comparait à tort un texte
normalisé à des octets CRLF ; seuls les modes de comparaison changent, jamais
les valeurs, workloads ou seuils. Les fixes d'ownership conservent le binaire.

Suite : rafraîchir le diagnostic des caches de contacts sur cette composition.
Distinguer premier contact absolu et témoin déplacé avant toute réutilisation
par translation ; conserver holds, horizon, marges, annulation et budgets.

[Résumé](summary.json), [manifest](manifest.json), [preuves et producteurs](evidence.zip).
981 entrées, 2 769 282 octets, SHA-256
`2cda28814c9a34fd828d2023dce4921e1856fc38a075bcc2354eb5599db04010`.
Sources, configurations, commandes, logs, refus et métriques sont retenus ;
bibliothèques et exécutables lourds sont exclus.
