# CBS : borne de frontier après une expansion complète

PLAN-001 / ARCH-001, 10 octobre 2026, production `ca250a7e`.
**Expérience privée ; aucune intégration, aucun cas exact clos.** Les huit grands
exacts atteignent encore le million de contrôles, sans arrivée. Les dix grands
bornés et les scopes de production conservent la qualification datée du
[correctif de suivi des contacts](../cbs-contact-following-20261010/README.md).

## Cinq catégories de validation

1. **Piste mathématique et utilisation réelle.** Le modèle pondéré à quatre
   variables passe 15 625 oracles exhaustifs, 122 extrêmes uniformes, un cas
   hétérogène et le refus d'overflow. Il n'est pas composé : sur trois grands
   exacts actuels, le calcul de clique de quatre n'est jamais appelé. Les
   capacités numériques exactes sont pourtant présentes. Deux observateurs
   passifs rejouent chacun les trois cas ; tous les champs hors durées sont
   identiques à la production. Respectivement 454/337/324 appels de paires
   observés, sans perte de buffer. Aucun écart de départ strict positif n'est
   déduit des minima complets à masques entiers et des maxima intrinsèques
   capturés. Ce constat ne couvre pas les lectures servies avant le kernel par
   le cache ; il ne prouve aucune absence générale d'opportunité.
2. **Arrêt et oracle indépendant.** Le même kernel peut s'arrêter après la
   racine ou entre deux expansions intégralement terminées. Le minimum de la
   frontier exacte est alors une borne admissible, distincte d'un optimum et
   de NoPath. Deux politiques de rétention, 48 graines, 32 ensembles de buts,
   trois échelles et 17 limites : 156 672 contrôles de borne, ordre monotone,
   résultats complets contre énumération indépendante. Suspension sans plan
   ni coût de solution ; absence de frontière après épuisement distincte.
3. **Refus, ownership et cumul.** 60 interruptions et 48 allocations refusées
   ne deviennent jamais des bornes partielles ; zéro byte PMR vivant après
   retour/refus. Deux mutants compilés sont rouges : borne surestimée et
   suspension annoncée comme succès. Le cumul de groupes disjoints complets
   ou partiels et de paires extérieures déjà payées passe 768 domaines finis
   indépendants, 1 536 contrôles de borne et 1 536 refus de double cumul.
   Les hypothèses restent minima unaires, partitions exhaustives et même
   preuve de grille ; aucune somme de groupes chevauchants n'est admise.
4. **Studio réel sous les caps originaux.** Trois essais de premier groupe,
   puis huit essais d'un portefeuille de groupes disjoints : même scène,
   configuration, simulation et oracle physique. Limite locale privée : huit
   expansions complètes de sous-recherche. Tous les coûts de collecte,
   supports, sous-recherche et recherche principale restent dans le même
   budget global 1 000 000 contrôles / 4 096 admissions / 64 MiB ; 1 800 pas,
   timeout 120 s. Les onze essais refusent encore, zéro arrivée. Le premier
   groupe termine sur deux essais ; le retour à corps variés s'arrête avec
   une borne partielle. Les groupes/supports temporaires libèrent leur mémoire.
   Le diagnostic historique ne conserve qu'un groupe : cinq enregistrements
   supplémentaires sont explicitement perdus dans les essais à six groupes.
   Les rapports complets et cette limite sont retenus ; aucun gain global de
   borne, CPU, RSS ou mémoire totale n'est revendiqué.
5. **Revue et provenance.** Le checkpoint revu sépare l'expansion indivisible,
   le contrôle d'arrêt et la publication du résultat. Contrat synchrone,
   propriété locale, aucun rattrapage d'exception de quota. Clang22 strict,
   cognition ≤17 et ASan/UBSan passent ; GCC13 retrouve les mêmes 156 672
   contrôles et refus après cette séparation. Les refus initiaux d'imports
   et de formatage sont conservés. Les essais physiques utilisent la première
   version du checkpoint ; la version revue n'a pas de nouveau runner Studio.
   Les implémentations de sélection/cumul restent des prototypes, à revoir
   avant toute intégration. L'archive native et le runner de production sont
   inchangés. Pas de nouveau scope Java/Recast/desktop ou benchmark global.

| Exact 24 | Admissions production | Admissions portefeuille | Arrivées |
| --- | ---: | ---: | ---: |
| Aller | 521 | 432 | 0 |
| Aller, corps variés | 602 | 514 | 0 |
| Aller, ordre | 524 | 429 | 0 |
| Aller, repère | 539 | 430 | 0 |
| Retour | 416 | 337 | 0 |
| Retour, corps variés | 427 | 423 | 0 |
| Retour, ordre | 399 | 341 | 0 |
| Retour, repère | 411 | 363 | 0 |

Moins d'admissions sous un travail consommé identique ne démontre pas un gain :
la préparation supplémentaire laisse aussi moins de travail à la recherche.

![Admissions natives des huit refus](states.png)

Gris : production ; orange : prototype. Même axe et caps dans les deux rôles.
Le compte des admissions ne mesure ni le temps CPU ni un progrès universel.

[Mesures](measurements.json), [observations](analysis.json),
[provenance](receipt.json), [sorties et refus](evidence.zip),
[producteurs et deux versions privées](producers.zip).

## Preuve et suite

Le minimum exact des priorités admissibles de toutes les partitions ouvertes
borne toute solution restante. La partition extraite doit être entièrement
traitée : les deux enfants possibles sont préparés/admis et la rétention
termine avant le contrôle suivant. Une exception pendant cette phase ne fournit
aucun minimum de frontier complet. Une file focale ne possède pas automatiquement
la même propriété que la file exacte ; le wrapper partiel choisit explicitement
la file exacte. Le checkpoint fournit une valeur, pas une reprise persistante.

[Shen et al., ICAPS 2023](https://jiaoyangli.me/files/ShenICAPS23.pdf) décrivent
une sous-recherche limitée et une borne du minimum ouvert. Notre expérience
utilise le kernel et les trajectoires RGN ; elle n'importe ni MDD ni solveur.
Les [cliques CCBS de Walker et al., 2024](https://ojs.aaai.org/index.php/SOCS/article/view/31553)
traitent aussi les symétries de conflits entre actions. Leur résultat ne
qualifie pas nos catalogues finis, départs, contraintes ou budgets.

Le portefeuille est écarté de la production sur ces mesures. Prochaine action :
mesurer une préparation différée des bornes des fils, avec conservation des
minima de toutes les branches, normalisation avant admission canonique, clés
immuables et même comptabilité des états/mémoire. Comparer les petits domaines
exhaustifs puis les cas physiques avant tout choix de composition. Les huit
exacts, ARCH-001, PLAN-001 et les autres limitations restent ouverts.
