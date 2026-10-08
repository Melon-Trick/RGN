# Projection CBS de deux dépendances complètes

8 octobre 2026 · PLAN-001 / ARCH-001 · prototype privé, non activé.

La sélection garde les quatre membres de deux paires disjointes déjà payées,
reliées par un contact courant. Le contact choisit le groupe ; seul le solve
conjoint certifie son coût. Le kernel relatif et les services de remapping,
objectif, géométrie, PMR et admission restent partagés. Le mode privé est
enregistré à la composition, sans branche métier ajoutée aux consommateurs.

La projection complète produit une marge positive sur quatre des six cas
observés, mais les quatre grands cas restent au quota. Les deux petits arrivent
avec davantage de travail que le livré. Ce lot ne justifie pas l'activation.

## Cinq catégories de validation

1. **Sélection et anciens lots.** 294 912 combinaisons indépendantes de paires
   payées/contact, permutations et trois échelles ; 49 152 parcours sur cinq/six
   participants, avec une base de six arêtes, six rotations et oracle indépendant.
   Ce dernier ensemble ne couvre pas tous les graphes à quinze arêtes.
   Les anciens 18 432 optima par domaine, 18 432 nouveaux par domaine sur les
   étendues2/4, 86 016 compositions, 144 preuves connues, 4 608 captures,
   294 912 sélections de triplets, 768 graphes, 288 optima et 393 216 identités
   restent verts. Deux configurations sur Clang22/GCC13/Linux,
   ASan+UBSan/NDEBUG et GCC13/Windows : huit builds.
2. **Contrats, ownership et refus.** Quatre combinaisons des capacités
   d'observation/gaphe, douze frontières de snapshot, huit métadonnées
   absentes/non positives et sept refus/interruption. Port diagnostic neutre
   en étendue, copie possédée de vues empruntées, sortie après locks ; aucune
   allocation ou résolution dans le callback. L'orchestration unique consomme
   les contrats indépendants de sélection/oracle/borne/record. Strict≤17 sur
   deux compositions et revue native, sans suppression nouvelle.
   Les deux mutants compilent puis échouent : seconde paire non payée et
   admission copiée. Ce dernier reproduit une faiblesse du prototype générique,
   pas un défaut établi du contrôleur natif livré : son callback capturait déjà
   le compteur partagé. Le contexte emprunte maintenant le service parent via
   une closure, également vérifiée avec une admission non copiable.
3. **Scènes physiques historiques.** Dix-huit replays : six contrôles identiques
   hors temps, six observations historiques identiques hors temps, six nouveaux
   essais. Corps balayés et sécurité indépendants, configuration exact/facteur1,
   quotas originaux1 000 000 contrôles/4 096 nœuds/64MiB conservés.
   Les deux petits arrivent, les quatre grands restent au million ; leurs refus
   sont conservés. Il s'agit de trajectoires certifiées, sans simulation physique.
4. **Marge et coût à la même racine.** Six groupes complets joints aux six graphes
   payés, douze certificats primaux/duaux entiers du modèle connu. Conversion
   dyadique depuis le double native round-trip, pas depuis un décimal arrondi.
   HiGHS propose les valeurs ; les inégalités primales/duales sont revérifiées
   exactement. 640 nouveaux modèles à quatre membres/72 permutations-échelles
   contre énumération indépendante, anciens512/90 et frontières conservés.
   L'encadrement est exact pour ces modèles auxiliaires ; son primal ne prouve
   ni un chemin physique ni l'optimum global CBS. Capture146/578 contrôles,
   paquet de valeurs50 320 octets ; observation du groupe1 664 octets supplémentaires,
   alloués avant locks, sans perte. Ces diagnostics externes ne mesurent pas toute
   la mémoire du processus. Aucun solve gratuit, quota augmenté ou crédit de travail.
5. **Provenance et image.** 62 sources finales privées, sources/mathématiques,
   scènes, traces, refus initiaux, commandes et empreintes conservés dans
   `evidence.zip`. Les sources utilisées par le natif sont identiques à la copie
   de build. Seule la fixture reçoit ensuite trois déclarations explicites de
   membres spéciaux, vérifiées par les huit builds finaux ; le ledger conserve
   cette différence au lieu de réattribuer le build antérieur.
   Image du framework générée depuis les comptes natifs et inspectée.

## Résultats mesurés

| Cas | Contrôles livrés / essai | Arrivées | Travail / admissions de la tentative | Marge certifiée en secondes |
| --- | --- | --- | --- | --- |
| 12 aller | 690750 / 696984 | 12 | 62328 / 34 | 0.083333338 |
| 12 retour | 163975 / 168160 | 12 | 24713 / 17 | 0.000000000 |
| 24 aller | 1000000 / 1000000 | 0 | 24291 / 3 | 0.000000000 |
| 24 retour | 1000000 / 1000000 | 0 | 43108 / 5 | 0.066666670 |
| 24 ordre | 1000000 / 1000000 | 0 | 42896 / 5 | 0.066666670 |
| 24 repère | 1000000 / 1000000 | 0 | 42896 / 5 | 0.066666670 |

La tentative inclut la sélection, le solve, la capture payée et la composition
des contraintes extérieures. Les admissions locales restent payées, même
libérées avant le solve parent. La marge du retour24 reste environ0,06666667 s,
insuffisante ici pour permettre l'arrivée au quota ; aucun gain CPU certifié.

![Contrôles et arrivées](closed-group-comparison.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Échelle commune aux six cas.

## Suite et limites

Comparer une sélection parmi les groupes de même étendue à partir de leur
couplage observé, derrière le contrat existant, avant d'élargir les groupes.
Le [travail sur les politiques de fusion](https://cdn.aaai.org/ojs/21747/21747-77-25790-1-2-20220717.pdf)
étudie ce compromis dans des solveurs MAPF discrets. C'est une piste de recherche
pour RGN, pas une preuve de vitesse ni une implémentation de MA-CBS.

Les quatre autres grands catalogues, Recast, Java, GUI et timings contrôlés ne
sont pas rejoués dans ce lot privé. Aucune identité publique ou ABI ajoutée,
aucune activation produit, aucun ticket clos ni qualification globale.
