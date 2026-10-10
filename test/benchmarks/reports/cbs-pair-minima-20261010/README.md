# CBS actuel : coût des minima et du raffinement

Lot PLAN-001 / ARCH-001 du **10 octobre 2026**, référence
`feda28149c04abc40e5f4edf02695d1d1e97e197`, Windows x86_64, GCC 13 Release,
CPU. Exact et borné 1,25 uniquement, ABI 1.124. **Aucun changement du CBS de
production ni gain de vitesse qualifié.** L'essai de borne partielle reste privé.

Les six observations conservent les rapports complets de la production,
en excluant uniquement les champs dont les noms finissent par `_ms` ou `_ns`.
Les trois bornés arrivent avec 24 agents chacun ; les trois exacts reproduisent
le refus `budgetExceeded`. Ce dernier signifie que la recherche n'a pas terminé
sous son quota, pas que le catalogue est impossible.

## Répartition mesurée

| Catalogue Volume 24 | Mode | Travail accepté | Minima scalaires | Raffinement retenu | États admis | Arrivées |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Aller standard | Exact | 1 000 000 | 357 606 (35,8 %) | 31 375 (3,1 %) | 396 | 0 |
| Aller standard | Borné 1,25 | 935 443 | 436 492 (46,7 %) | 0 | 226 | 24 |
| Retour mixte | Exact | 1 000 000 | 155 999 (15,6 %) | 351 470 (35,1 %) | 291 | 0 |
| Retour mixte | Borné 1,25 | 572 585 | 235 098 (41,1 %) | 0 | 115 | 24 |
| Retour standard | Exact | 1 000 000 | 578 107 (57,8 %) | 20 575 (2,1 %) | 210 | 0 |
| Retour standard | Borné 1,25 | 824 671 | 452 427 (54,9 %) | 0 | 147 | 24 |

![Travail des minima et du raffinement](pair-work.png)

Les couleurs répartissent chaque contrôle accepté une seule fois. Le bleu
mesure le calcul scalaire, le violet le raffinement hors calculs imbriqués,
le vert les sondes et l'ocre la réduction des routes hors calculs scalaires.
Le gris regroupe les autres contrôles. L'échelle est commune aux six cas.
Ces nombres mesurent le quota de travail ; ils ne mesurent pas le temps CPU.

Les évictions scalar/mask cumulées sont respectivement 37, 27, 22, 12, 38 et
14 dans cet ordre. Elles ne suffisent pas à justifier davantage de mémoire.
Un hit partiel peut être réutilisé ou recalculé : `scalar_partial_hits` ne compte
donc pas les reprises à lui seul. Les nombres de tentatives scalaires sont
321, 308, 202, 184, 418 et 275 ; une dernière tentative peut être interrompue.
Le raffinement améliore 22/24, 61/117 et 9/16 collections sur les trois exacts.
Son coût peut être important, mais ses améliorations interdisent de conclure
qu'il est inutile à partir de son seul pourcentage.

## Cinq catégories vérifiées

1. **Observateur** : sept cas répartis entre quatre catégories — scopes imbriqués
   et exceptions, cache scalaire, cache sur masque et projection du premier
   scalaire, refus avant admission. Strict GCC et ASan/UBSan Clang 22 passent.
   Supprimer la charge de l'observateur fait échouer le garde de conservation.
2. **Consommateur actuel** : six paires référence/observateur, rapports fonctionnels
   exactement conservés et attribution égale au compteur natif. Corps balayés,
   cinématique et places finales des trois bornés vérifiés par les helpers Studio.
3. **Borne privée** : douze cas de réutilisation et 8 736 contrôles de cutoff,
   oracle indépendant d'énumération des départs, trois échelles, ordre inversé,
   horizons et exclusions variés. Le garde de conservation de la borne échoue
   sur la référence et passe sur le candidat ; strict GCC et ASan/UBSan passent.
   Cette exigence expérimentale est plus forte que le contrat actuel : le rouge
   ne démontre pas une violation du CBS livré.
4. **Ancien corpus** : les 3 456 compositions physiques restent identiques dans
   les quinze colonnes CSV, y compris travail, nœuds, pic PMR, refus et objectif.
5. **Essai sur les grands cas** : six comparaisons supplémentaires conservent
   tous les champs non temporels et les matrices de travail exclusif. Le candidat
   évite une tentative partielle sur chacun des deux allers, sans économie de
   travail accepté ni de mémoire. Aucun gain CPU contrôlé n'a été mesuré.

L'outillage passe également son scope `tools` : **155 tests**. Un premier passage
échouait sur onze sous-cas d'architecture parce que Ninja était absent du PATH ;
le passage avec le Ninja existant de CLion est conservé avec cet échec initial.

## Contrats, décision et suite

La sonde privée observe les appels existants après leur admission, sans rejouer
un oracle, réordonner des consultations ou publier de valeur. Le registre fixe
`thread_local` ne possède aucune allocation ni référence vers les slots PMR.
Les scopes restaurent leur propriétaire précédent, y compris sous exception.
Le binaire diagnostique vise uniquement le parcours synchrone actuel ; il ne
constitue pas un contrat d'instrumentation générale, réentrante ou asynchrone.
L'I/O n'est appelée qu'à la sortie du service. L'auditeur d'archives compare les
payloads des **384 objets** : seul l'objet CBS change dans chaque binaire privé,
383 restent identiques. Archive et runner de production conservent leurs SHA-256.

Le candidat garde la borne finie déjà établie lors d'un cutoff unaire ou radial,
avec `exact=false` ; les coins inaccessibles gardent le cutoff fini. Il ne change
ni clé, capacité, ordre des oracles, admission, objectif, ni géométrie. Aucun
nouveau fichier de comportement ou mode CBS n'est intégré. Les snapshots privés
restent des preuves reproductibles, sans liaison au produit.

La séparation des minima scalaires, sondes, réduction des routes et raffinement
est désormais observée sous les modes livrés. La prochaine unité doit isoler
**collecte du graphe retenu / solveur d'affectation** dans le raffinement, puis
attribuer le travail des tentatives scalaires aux identités froides ou partielles.
Comparer ensuite une reprise certifiée, avec capacité actuelle et sans perdre
l'échauffement utile des caches. Les
[contre-exemples antérieurs](../cbs-dominated-selection-rejected-20261009/README.md)
restent obligatoires avant toute réduction de consultations.

Le principe des bornes de dépendance par paires est décrit dans
[Li et al., IJCAI 2019](https://jiaoyangli.me/files/2019-IJCAI.pdf), consulté le
10 octobre. Notre attribution et l'essai privé sont des résultats locaux ;
l'article ne valide ni ces caches ni les scènes physiques de RGN.

## Preuves et reproduction

`measurements.json` contient les matrices et événements nommés ;
`candidate-measurements.json` garde les différences d'événements du candidat.
`native-reports.zip` contient les 18 rapports complets, scènes éditables et logs,
avec SHA-256 par fichier dans `native-manifest.json`. `inputs.json`,
`archive-identity.json`, `stronger-floor/` et `sanitizers/` gardent les identités,
CSV, échecs privés initiaux et validations. `receipt.json` décrit le périmètre.

Restaurer les producteurs et snapshots de ce rapport sous
`build/cbs-pair-minima-20261010`, sur la référence indiquée. Avec les arbres
configurés `build/Windows/editor` et le PATH MinGW de CLion, exécuter
`build_probe.py`, `validate_observer.py`, `replay.py` pour le retour standard et
les deux variantes nommées dans ses mesures, `try_stronger_floor.py`,
`validate_floor.py`, `build_floor_probe.py`, puis `replay_floor.py` pour ces trois
entrées. Les scènes historiques viennent de `cbs-ees-20261009/history-inputs` :
seules les données sont reprises, leur mode est remplacé explicitement par
exact/1 ou bounded_arrival/1,25 ; aucun EES n'est compilé ni exécuté.
Renommer les snapshots `probe.h.txt`, `observer_tests.cpp.txt` et
`stronger_floor_tests.cpp.txt` en leurs noms sans `.txt`. Utiliser
`replay.py --names catalog-24-volume-True --destination first`, puis
`replay.py --names catalog-24-volume-False catalog-24-volume-True-mixed --destination variants`.
`verify_archives.py` vérifie les objets et `sanitize.sh` utilise Clang 22 WSL.
`finalize.py` assemble les deux groupes d'observation ; `audit_retained.py`
vérifie directement le ZIP et ses comparaisons sans reconstruire ni rejouer.
Le rejeu partagé reste à **1 800 pas / 120 secondes** ; travail 1 000 000,
nœuds 4 096 et scratch 64 Mio, sans relâchement. Le renderer existant accepte
`--pair-minima` avec une étiquette de configuration explicite et le fichier
`measurements.json` assemblé. Les échecs initiaux sont des pièces conservées,
pas des étapes à provoquer lors d'une reproduction fraîche.

Portée finie : trois scènes, six configurations, aucune qualification des cinq
autres grands exacts, de toutes les routes, délais continus ou modèles hôtes.
Les huit grands exacts historiquement au quota restent ouverts. Les dix grands
bornés conservent leur qualification datée, seuls trois sont rejoués ici.
Pas de nouveau rejeu Recast édité, C/Java, GUI interactive, GPU, ARM64 ou macOS :
les sources de comportement et ABI sont inchangées. Mémoire processus,
conformité globale d'architecture et PLAN-001 restent ouverts.
