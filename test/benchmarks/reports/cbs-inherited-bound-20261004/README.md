# Plancher admissible hérité dans CBS

PLAN-001 / ARCH-001, 4 octobre 2026. Référence `bd8b35dd`, Linux x86_64,
Clang 22 Release, CPU. Le moteur commun conserve la borne absolue admissible
du parent lorsque son enfant raffine le même ensemble de solutions.
Le calcul est dans `cbs/inherited_lower_bound.h`, sous contrat de valeur pur ;
l'orchestration l'applique avant admission dans la file. Aucune allocation,
taille de nœud, consultation géométrique, charge de probe ou mode ABI ajouté.

Si S(enfant)⊆S(parent), chaque solution de l'enfant respecte la borne du parent.
Le maximum de cette borne et de l'estimation locale reste admissible. Une feuille
sans conflit garde son objectif exact. Les estimations héritées peuvent varier
selon le chemin ; les contraintes/options canoniques décrivent toujours les mêmes
descendants, donc un représentant conserve leurs feuilles faisables. Les clés
insérées restent immuables. Un `restartGeneral` crée une recherche distincte ;
aucun plancher n'est transporté entre domaines. Ces préconditions appartiennent
au contrat des partitions, partagé par les domaines relatif et général.

Le diagnostic isolé reproduit exactement quatre originaux :

| Original | Estimations d'enfants | Baisses face au parent | Sous la borne racine | Baisse maximale (s) |
| --- | ---: | ---: | ---: | ---: |
| 12 aller | 906 | 75 | 181 | 0,350000018 |
| 12 retour | 53 | 2 | 3 | 0,433333356 |
| 24 aller | 332 | 24 | 0 | 0,300000016 |
| 24 retour | 185 | 7 | 0 | 0,083333338 |

Les compteurs diagnostiques ne constituent pas une mesure de coût d'un nouveau
mode ; tous les comptes fonctionnels et ressources de référence sont conservés.

Cinq catégories validées et archivées :

1. **Contrat et rouge/vert.** Ancien moteur : trois visites / quatre admissions ;
   moteur corrigé : deux / trois, optimum exact, trois échelles et deux ordres
   de branchement. Le cas décrit des ensembles de solutions imbriqués ; aucun
   identifiant de fixture n'intervient en production. 6 305 sous-ensembles,
   56 745 estimations admissibles et vérifications de feuilles exactes, valeurs
   voisines représentables, idempotence et valeurs finies extrêmes vérifiés.
   La régression et le helper pur restent dans les tests du dépôt.
2. **Oracles et corpus externe.** 512 catalogues physiques à trois/quatre routes,
   480 optima exacts / 32 `noPath`, 3 375/8 000 affectations par catalogue ; kernel
   physique et oracle partagés. `cbs-bounds` 11/11, `cbs-scale` 18/18, dont
   Dungeon/Undulating, mondes édités et deux directions. Les anciens tests et
   timeouts restent conservés ; aucun verdict global CTest.
3. **Consommateurs et parité.** Coordination 35/35, C ABI et Studio, Java
   `nativeTest`, Javadoc et publication locale passent par le scope documenté.
   Java utilise toujours le comportement natif ; aucune API publique ajoutée.
4. **Studio et variations.** Quatre originaux et six variations ordre/repère/
   corps/dynamique, puis dix replays finaux exactement conformes aux essais
   isolés. Deux arrivées à 12, huit refus à 24, audits continus et marges
   conservés. Les sorties indiquent `physics=not_simulated` ; elles ne
   certifient pas les contacts d'un hôte physique.
5. **Architecture, qualité et mesures.** Contrat de calcul séparé, partitions
   documentées, moteur commun, ownership et budgets inchangés. Complexité
   cognitive du moteur 22 et préparation 11 conservées ; le maximum pur
   n'ajoute aucune branche d'orchestration. Lint strict sur moteur/fixture,
   gardes RGN/imports Java/IDE/diff. Huit catalogues historiques à 2/16/64/128
   conservent 41 métriques exactes dans 26 sorties ; comparatif du binaire final
   à huit rounds, préchauffage et contrôles référence/candidat/référence,
   politique `native-common.json` inchangée. Aucun gain CPU annoncé.

| Original Studio | Contrôles avant → après | États avant → après | Mémoire recherche avant → après (octets) |
| --- | ---: | ---: | ---: |
| 12 aller | 739 510 → 739 524 | 907 → 907 | 3 751 936 → 3 751 936 |
| 12 retour | 183 261 → 172 570 | 54 → 53 | 2 990 056 → 2 988 384 |
| 24 aller | 1 000 000 → 1 000 000 | 333 → 333 | 5 929 672 → 5 929 672 |
| 24 retour | 1 000 000 → 1 000 000 | 186 → 186 | 5 641 688 → 5 641 688 |

Le retour économise 10 691 contrôles (5,83 %), l'aller en ajoute 14 (0,0019 %).
Routes choisies, coût d'arrivée et préparation des deux positifs restent exacts.
Ce compromis mesuré est conservé ; aucun contrôle n'est supprimé du compteur.
Les huit cas à 24 gardent leurs refus, états et ressources de référence.

![Comptes natifs à quotas conservés](comparison.png)

Bleu : arrivée vérifiée ; rouge : refus au quota ; échelle commune de contrôles
natifs. Les mesures de temps et dispersion se trouvent dans `summary.json`.
Médianes natives : 1 014,506 → 1 013,879 ms ; MAD 7,128/8,638 ms,
contrôles stables, limite inchangée 1 115,956 ms. Ce résultat est une passe
du garde ciblé, sans gain CPU établi.

`evidence.zip` conserve sources, producteurs, références, configuration, logs,
reçus et JSON natifs ; CRC et chaque entrée sont relus, SHA-256 dans
`manifest.json`.
Archive : 243 entrées, 2 876 293 octets,
SHA-256 `2a8daf32228b9e0553ae3ce46bbec37146686137aed3f9f73a8bef22a79792ce`.

Le premier producteur d'oracle s'arrête sur un chemin de bibliothèque obsolète
avant le lien/exécution ; son dossier est conservé,
le chemin corrigé et le reçu final décrit les deux largeurs effectivement
exécutées. Aucun seuil ou workload n'est modifié.

PLAN-001 reste partiel : aucun original à 24 résolu, aucun verdict
d'impossibilité ni de fluidité universelle. Prochaine action : mesurer les
minima de paires répétés par masques de routes, en distinguant résultats exacts
et témoins sous plafond, avant de sélectionner une réutilisation sous contrat.
ARCH-001 reste ouvert ; autres domaines, contacts hôtes, budgets transversaux,
horloges, GPU et plateformes gardent leurs limites dans le suivi actif.
