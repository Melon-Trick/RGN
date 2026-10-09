# CBS : admissions et terrains supplémentaires

9 octobre 2026, référence `88876f4409267b8246a9b09f621678fced9853f8`.
Windows/GCC13 Release, Ground/avoidance activés, Vulkan désactivé ; ABI1.124.
Les sources des algorithmes, les capacités et les valeurs par défaut restent
inchangées. Ce lot ajoute des gardes de robustesse ; il ne prétend pas corriger
les huit grands refus exacts ni améliorer la vitesse CPU.

## Quatre catégories qualifiées

1. **Admissions des caches** :160 cas sur deux layouts, capacités0/1/7/
   2047/2048/2049/4096/65536, ordre inverse, mémoire juste insuffisante,
   allocation refusée, annulation et capacité figée. Douze reprises qualifient
   l'allocation après échec, la conservation du certificat, la priorité de
   l'annulation sur la capacité nulle et la libération PMR. GCC13 strict et
   Clang22 ASan/UBSan avec détection de fuite passent. Une mutation privée
   supprimant le contrôle de capacité nulle à chaud est refusée par le nouveau
   garde ; le code livré passe. Ce rouge est une injection, pas un bug initial
   prétendument corrigé. [GCC et mutation](cache-probe-receipt.json),
   [sanitaires](sanitizers/run.log).
2. **Contrats et anciennes données natives** :CBS/Recast22/22, complément7/7,
   dont les facteurs1/1,25/2, Engine, occupation et anciens consommateurs Studio.
   Mondes Dungeon/Undulating, éditions, deux directions et catalogues2/4/8/16
   restent couverts. Le garde de packages conserve ses sept injections.
   [CBS/Recast](cbs-scale/regression.json), [complément](cbs-complement/regression.json).
3. **Nouveaux terrains Studio** :huit CTest passent ;24 scènes/72 agents arrivent
   sur serpentine, slalom, immeubles en retour et astéroïdes, exact/borné1,25,
   LPA*/D* Lite Ground et Volume ordinaire. Le terrain source n'est pas modifié.
   Corps balayés, dynamique, configuration consommée, places finales et caps
   sont contrôlés par les helpers existants. Quatre demandes d'immeubles en
   aller exigent un refus de formation :les places2/3 recouvrent les boîtes avec
   leur clearance, vérifié indépendamment en géométrie cercle/boîte ;aucune
   affectation, route ou charge CBS n'est publiée. Ce sont quatre refus, pas
   quatre arrivées. Le garde de composition comporte cinq tests étendus aux
   huit terrains. [Scope](cbs-generalization/regression.json), [mesures](maps.json).
4. **Conservation et consommateurs** :le premier scope historique est1/2 :
   Ground passe, Volume dépasse240,04s après trois scènes arrivées (neuf agents). Le seul
   groupe Volume dépasse à nouveau240,02s dans la reprise isolée. Le dernier
   trajet passe ensuite seul au délai original120 ;douze cartes/36 arrivées et
   leurs120 champs de catalogue conservés, garde temporelle refusée. Les24 nouvelles scènes
   enregistrées reproduisent240 champs de catalogue exacts de l'exploration.
   Archive native, DLL C et runner sont identiques à la qualification du retrait
   EES. Les preuves C/Java,3456 paires exhaustives et dix grands bornés restent
   datées de ce lot :pas de nouveau rejeu Java ou des grands cas inchangés.
   Exécution de test partagée entre arrivées et refus ;oracle négatif séparé,
   aucune branche par carte dans les algorithmes. Six tests du sélecteur de
   développement passent ;sources et sorties générées restent distinctes.
   [Refus historique](cbs-bounded-maps-initial/tests.log),
   [second refus isolé](cbs-historical-volume/regression.json),
   [identité](binary-identity.json), [receipt](receipt.json). Les393 anciens tests
   gardent leurs propriétés,127 commandes disponibles sont exactes ;266 restent
   non résolues et non qualifiées ici. Sept nouveaux gardes sont enregistrés,
   sans annonce de400 passes globales. [Discovery](catalog-preservation.json).

## Ce que ces résultats permettent de décider

Les caches sont bornés à l'admission ; une consultation retenue conserve son
contrôle d'exécution. Aucun accroissement à chaud ou fuite n'est observé dans
ces gardes. Le pool de paires conserve2048 slots maximum,64 octets complets ou
56 avec acteurs32 :131072/114688 octets de payload. Le cache relatif garde
la même admission de slots,56/32 octets par entrée, contrôlée dans la suite
native. Ces tailles ne mesurent ni toute la requête ni la mémoire du processus.
Les nouveaux cas arrivés atteignent au plus3363249 octets de recherche PMR,
49 admissions et670106 contrôles, sous64MiB/4096/1M inchangés.

Les douze paires exact/borné ont les mêmes entrées hors mode/facteur ;leur coût
catalogue respecte1,25, maximum observé1,01942. Le borné demande moins de travail
sur les astéroïdes, mais davantage sur certains petits terrains :

| Trajet, algorithme0 | Exact | Borné1,25 |
| --- | ---: | ---: |
| Serpentine retour | 172987 | 178507 |
| Slalom retour | 38320 | 43159 |
| Astéroïdes aller | 670106 | 375122 |
| Astéroïdes retour | 630681 | 493417 |

Ces contrôles sont du travail natif payé, pas des temps CPU. Le défaut exact
reste inchangé ;aucune règle spéciale ne sélectionne un mode selon la carte.
Le compromis coût/exploration est cohérent avec la définition de recherche
bornée de [Li, Ruml et Koenig](https://jiaoyangli.me/files/2021-AAAI-1.pdf),
consultée avec le [dépôt officiel EECBS](https://github.com/Jiaoyang-Li/EECBS).
Cette consultation ne réintroduit ni EES ni une bibliothèque externe.

![Contrôles natifs par mode](mode-work.png)

Bleu :trois arrivées vérifiées par trajet ;axes communs. Figure issue des sorties
natives avec le renderer existant `tools/visualization`, inspectée. Les deux
rapports positifs conservés dans `native-reports/` contiennent leurs trajectoires.

## Refus conservés et portée

Les deux timeouts de groupe historiques restent des échecs après la reprise isolée.
Les binaires sont identiques et les comptes natifs sont conservés ;ce résultat
ne qualifie ni une vitesse CPU ni la fiabilité temporelle du groupe.

L'exploration initiale, qui exigeait toutes les arrivées, termine à24/28 et reste
explicitement échouée dans `exploration.json`/`exploration-receipt.json`. Les quatre
refus sont caractérisés par le garde négatif, sans changer les cibles, les corps,
le terrain, les quotas ou la tolérance. Le rapport natif original de ce refus
est conservé. Une première invocation locale sans environnement de runtime
ne produit aucun rapport natif ;ses28 diagnostics restent dans
`launch-failure.json`, hors qualification comportementale.

Tous les timeouts historiques restent inchangés :120 par replay,240 par groupe
de cartes ;les groupes natifs Studio sont exécutés en série. Le nouveau test
négatif conserve le même helper et son timeout120. Aucun seuil n'est relâché.

Prochaine action :attribuer le délai du groupe Volume entre construction,
requêtes et exécution, puis les misses et recalculs de minima/raffinement sous
exact et borné avant toute modification de politique de cache. Les précédentes
hausses après pruning restent des contre-exemples. La capacité et l'ownership
vérifiés ici ne prouvent pas qu'un autre remplacement réduirait le travail.

PLAN-001 et ARCH-001 restent ouverts. Ce lot ne qualifie pas un progrès universel,
la résolution exacte des huit grands cas au quota, les capacités hôtes inconnues,
les obstacles non enregistrés, toute la mémoire, le CPU ou une session GUI longue.

## Reproduction

Le scope public `cbs-generalization` de `tools/test/development.py` réutilise
l'arbre configuré ;`cbs-scale`, le complément privé de sept tests et
`cbs-bounded-maps` sont exécutés séquentiellement par `feedback.py`.
Restaurer les producteurs privés de ce rapport sous
`build/cbs-generalization-20261009` avant emploi ;ne pas lancer deux builds
sur le même arbre. Le producteur conserve un timeout historique, puis reprend
uniquement Volume sous `cbs-historical-volume`, sans augmenter le délai. Si le
groupe échoue encore, isoler le dernier trajet avec `coordination_maps.py`,
`--case flight-shaft --direction return --ordinary-volume --cbs-search bounded_arrival
--objective-factor 1.25`, dans `build/cbs-generalization-20261009/historical-shaft-return`.
Ajouter le runtime MinGW au PATH et un TEMP/TMP du workspace.
`replay.py` reproduit l'exploration24/28 ;`audit.py` vérifie ses douze bornes.
`cache_probe.py` reproduit GCC et le mutant privé ;`sanitize.sh` utilise Linux
`/tmp`, puis copie les logs terminés dans le workspace. `render.py` utilise
les mesures natives et le renderer partagé. Les scènes retenues sont ouvrables
dans Studio ;les empreintes lient les sources et binaires au lot.
