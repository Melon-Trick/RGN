# CBS exact : préparation différée refusée

PLAN-001 / ARCH-001,8 octobre2026,essais commencés le7 sur le produit
`a3ed784e` inchangé. Deux petits catalogues arrivent avec moins de travail,
mais les quatre grands cas exacts essayés restent au quota et les six pics
PMR montent. Aucun gain CPU qualifié :**candidat privé non intégré**.

## Quatre catégories

1. **Contrat de cycle de vie.** Préparation immédiate/différée dans leurs
   unités,contrat statique commun et factory possédée query-local. Un seul
   kernel/frontier/domaines/objectifs/compteurs. Avant insertion,placeholder
   admissible max(coût courant,borne ancêtre) ;au pop,clone possédé préparé
   puis requeue avant géométrie/objectif. Clés admises jamais mutées ;clé
   égale conserve son admission,clé normalisée paie une nouvelle admission.
   Marqueurs de readiness externes à Node,PMR sous caps,tailles88/104
   inchangées. Exceptions abortent la requête ;le lifecycle n'est pas repris
   après interruption. Aucun mode public/ABI/Java ajouté.
2. **Quatre builds et optima.** Clang22/GCC13 Linux,GCC13 Windows,
   ASan/UBSan NDEBUG ;contrôle et différé testés sur chacun.768 graphes
   appariés/1536 recherches/393216 combinaisons indépendantes par politique,
   trois échelles/exact/facteurs1/1,25/2. Feasibilité,borne,optimum et
   libération mémoire passent ;384 identités First/configuré dans chaque
   moteur privé,sans identité de métriques différé/livré revendiquée.
  384 recherches supplémentaires par politique testent deux adapters State-only
   sans Domain::Node et normalisation de flags booléens2→1 :mêmes feuilles,
   oracle indépendant,clés raw/préparées différentes et mémoire libérée.
3. **Revue et contrôle historique.** Deux unités avec headers réels strictes
   au seuil17 inchangé. Orchestration de ready-node séparée du cycle de vie,
   admission/retention communes,pas de moteur copié. Sources des fixtures
   élargies figées ;sources natives identiques aux binaires des replays.
   Six contrôles du moteur avec politique immédiate gardent tous les champs
   hors temps du produit :options/objectifs/travail/états/PMR inclus.
4. **Douze replays et décision.** Six contrôles +six différés,exact/facteur1
   consommé,caps1000000/4096/64MiB et corps balayés passent. Deux12 arrivent,
   quatre24 aller/retour/ordre/repère refusent toujours ;les quatre autres
   grands cas non rejoués. Pics PMR plus hauts partout,admissions raw+
   normalisées plus nombreuses sur cinq cas. Aucun seuil relaxé/règle de
   fixture,nouveau replay Recast/Java/timing global revendiqué.

![Petits cas et aller](deferred-1.png)
![Grands retours](deferred-2.png)

Bleu :arrivée ;rouge :quota. Travail natif,axes communs ;figures inspectées.

| Catalogue | Arrivées | Travail livré→différé | États | PMR |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 12 | 690750→668592 | 817→831 | 3035148→3119228 |
| catalog-12-volume-True | 12 | 163975→156951 | 53→53 | 2696156→2700600 |
| catalog-24-volume-False | 0 | 1000000→1000000 | 369→391 | 5209040→5289040 |
| catalog-24-volume-True | 0 | 1000000→1000000 | 191→211 | 5105224→5147320 |
| catalog-24-volume-True-order | 0 | 1000000→1000000 | 202→220 | 5117336→5159768 |
| catalog-24-volume-True-transform | 0 | 1000000→1000000 | 224→243 | 5130904→5179016 |

Les baisses668592 contre690750 et156951 contre163975 concernent le travail
admis,pas une mesure de vitesse. Le compromis mémoire/admission et l'absence
de grande arrivée ne qualifient pas la promotion recherchée.

## Recherche et suite

[Li et al.,IJCAI2019](https://www.ijcai.org/proceedings/2019/0063.pdf),section6,
décrivent le calcul différé d'heuristiques admissibles puis réinsertion.
L'essai applique cette idée de cycle de vie à RGN,avec ses clés mutables avant
normalisation ;aucun gain du papier transféré. [CCBS,SoCS2021](https://ojs.aaai.org/index.php/SOCS/article/download/18564/18353/22083)
compare des bornes par coûts d'impact et agrégations ;leur efficacité dans RGN
reste à mesurer,avec ses certificats et corps propres.

Prochaine action :observer la couverture et les relèvements effectifs du
raffinement retenu sur l'algorithme livré,avant une nouvelle modification de
borne. Exposer par port readonly les résultats déjà calculés,opportunité,
capacité de preuve et normalisation/refus ;aucun oracle repassé ou Node agrandi.
Une preuve indisponible ou une agrégation faible est une hypothèse à mesurer,
pas un diagnostic déduit de ces refus. Garder paiement/exceptions/contrôle nul
et vérifier optima indépendants/replays identiques hors temps.

Sources/logs/commandes/contrats/replays dans evidence.zip ;binaires exclus mais
SHA/copies build retenus. CRC/SHA Windows/Linux/objets Git committés vérifiés.
PLAN-001/ARCH-001,exact large et autres obligations remaining restent ouverts.
