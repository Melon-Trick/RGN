# CBS exact : couverture mesurée, déplacement du raffinement refusé

PLAN-001 / ARCH-001,8 octobre2026,produit `1e9db2b9`.
Le certificat numérique est disponible sur les1861 passages originaux stables
observés ;le raffinement relève déjà105 bornes. L’éligibilité avant le calcul
manque cinq opportunités dans ces six scènes,mais les quatre opportunités
nouvelles des grands cas n’améliorent pas leur borne. Le déplacement après
calcul ne résout aucun grand cas et ajoute442 contrôles au12 aller.
**Essai privé refusé,aucune activation.**

## Quatre catégories

1. **Contrats et composition.** Deux politiques stateless possédées avant/après,
   unités séparées et contrat commun de timing ;fold et raffinement restent
   uniques,la composition privée choisit la politique. Port readonly/noexcept
   copiant uniquement les résultats déjà calculés ;callback d’éligibilité pur,
   aucune géométrie repassée ou crédit de travail. Propagation du port dans les
   copies du contexte,Node88/104 inchangés,aucun mode public/ABI/Java ajouté.
   Buffer privé1048576 octets avant verrous,record sans allocation et I/O après
   libération des verrous ;16384 entrées,aucune perte dans les douze replays.
   Scratch du diagnostic hors PMR :pas de qualification mémoire totale ou CPU.
2. **Quatre builds et frontières.** Clang22/GCC13 Linux,GCC13 Windows et
   ASan/UBSan NDEBUG,toutes deux politiques compilées. Suite historique768
   graphes appariés/1536 recherches/393216 combinaisons indépendantes par build
   et politique,exact/facteurs1/1,25/2 et trois échelles :ces graphes utilisent
   le domaine général et ne qualifient pas à eux seuls le timing relatif.
   Les288 contrats existants de raffinement avec oracle indépendant,deux
   layouts/six exposants/24 permutations passent.64 frontières de timing
   vérifient before/after,absence,normalisation,observateur présent/nul et
   une seule invocation du fold/refinement ;deux interruptions ne publient
   aucun résultat incomplet. Les résultats attendus ne dépendent pas du port.
3. **Revue et sources finales.** Deux unités strictes au seuil17 inchangé,
   contrats/algorithmes/orchestration/I/O séparés,kernels partagés. Les premiers
   refus include-cleaner et catch vide sont conservés ;headers directs et
   garde d’interruption réparés,quatre builds relancés. La réparation native
   n’ajoute qu’un include ;les deux binaires finaux sont reconstruits et
   identiques octet pour octet :transfert des replays qualifié par identité.
   Le produit et ses binaires restent inchangés ;aucune campagne globale.
4. **Diagnostic et douze replays.** Six contrôles observent aussi l’éligibilité
   après le calcul,avec tous les champs historiques hors temps identiques.
   Six essais la choisissent après calcul :exact/facteur1 consommé,caps
  1000000/4096/64MiB et corps balayés conservés,deux12 arrivent et quatre24
   restent au quota. Quatre autres grands cas non rejoués ;pas de nouvelle
   campagne privée Recast/Java/timing après ce refus de promotion.

![Couverture actuelle](coverage.png)

Bleu :relèvement réel ;gris :sélection sans relèvement ;or :opportunité
nouvelle après calcul. Les nombres indiquent les passages originaux stables.
Le total n’inclut ni normalisations,ni absences,ni passages propagés ;une
interruption n’émet pas d’événement de fold achevé. Les scopes interrompus
restent donc non classés,et ces observations ne certifient pas la cardinalité.

| Contrôle livré | Stables | Raffinement choisi | Borne relevée | Nouveau après |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 817 | 58 | 51 | 1 |
| catalog-12-volume-True | 53 | 0 | 0 | 0 |
| catalog-24-volume-False | 370 | 22 | 21 | 1 |
| catalog-24-volume-True | 192 | 16 | 9 | 1 |
| catalog-24-volume-True-order | 203 | 17 | 10 | 1 |
| catalog-24-volume-True-transform | 226 | 19 | 14 | 1 |

L’essai après calcul relève52 au lieu de51 bornes sur12 aller,mais conserve
les817 admissions et coûte691192 au lieu de690750 contrôles. Sur les quatre
grands cas,les nouvelles opportunités n’apportent aucun relèvement ;la
transformation s’arrête plus tôt dans son dernier passage au quota. Ne pas
confondre ces changements de préfixe avec une meilleure progression.

![Petits cas et aller](timing-1.png)
![Grands retours](timing-2.png)

Bleu :arrivée ;rouge :quota. Travail natif,axes communs ;figures inspectées.

| Catalogue | Arrivées | Travail livré→après | États | PMR |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 12 | 690750→691192 | 817→817 | 3035148→3035148 |
| catalog-12-volume-True | 12 | 163975→163975 | 53→53 | 2696156→2696156 |
| catalog-24-volume-False | 0 | 1000000→1000000 | 369→368 | 5209040→5207880 |
| catalog-24-volume-True | 0 | 1000000→1000000 | 191→190 | 5105224→5105224 |
| catalog-24-volume-True-order | 0 | 1000000→1000000 | 202→202 | 5117336→5117336 |
| catalog-24-volume-True-transform | 0 | 1000000→1000000 | 224→223 | 5130904→5130904 |

## Interprétation et suite

La capacité de preuve manquante n’explique pas ces préfixes :elle est disponible
sur tous les passages achevés observés,même propagés. Le timing manque peu
d’opportunités,et son déplacement ne suffit pas à lever les refus. Les bornes
retenues sont actives ;cela ne prouve ni leur force optimale,ni une complétude
du graphe de dépendances,ni l’absence de couplages entre trois agents ou plus.
Ne pas généraliser ces observations à d’autres domaines ou modes numériques.

[Li et al.,IJCAI2019](https://www.ijcai.org/proceedings/2019/0063.pdf)
étudient des dépendances entre chemins futurs et leur coût d’évaluation.
[CCBS,SoCS2021](https://ojs.aaai.org/index.php/SOCS/article/download/18564/18353/22083)
compare agrégations de bornes d’impact en temps continu. Ces résultats motivent
la distinction couverture/force/coût ;ils ne prouvent aucun gain dans RGN.

Prochaine action :capturer sous port readonly les matrices pondérées déjà
assemblées et payées par le raffinement retenu,avec résultat et capacité de
preuve,afin de mesurer le manque d’information et la marge d’agrégation hors
ligne avant une nouvelle modification de borne. Aucun solve/oracle gratuit,
Node agrandi ou quota augmenté ;contrôle nul,optima et replays identiques.
Une relaxation hors ligne sans certificat exact reste diagnostique.

Sources/logs/commandes/refus dans evidence.zip ;binaires exclus mais SHA/copies
build retenus. CRC/SHA Windows/Linux/objets Git committés vérifiés.
PLAN-001/ARCH-001 et les autres obligations remaining restent ouverts.
