# CBS : agrégation des bornes au temps commun, essai rejeté

PLAN-001 / ARCH-001, **11 octobre 2026**, référence `4c246ff3`.
Le prototype ne résout pas le grand aller exact et ajoute du travail aux trois
bornés. **Aucun changement de production intégré.** Les quatre sorties
conservent réglages/caps, et les trois rapports bornés tous leurs champs
fonctionnels hors travail/conflits et durées.

## Quatre catégories

1. **Contrat et géométrie.** Port statique emprunté readonly : agréger seulement
   les nœuds stockés dont l’intervalle a une intersection positive avec le temps
   commun. Jointure spatiale et feuilles continues partagées. Le payload reste
   72 octets, sans nouvelle projection/interpolation ni état retenu. 9 216
   modèles face à l’énumération indépendante du premier contact exact, plus
   propositions globales/locales, 24 courbes, faux contact et deux injections
   possédées ; échelles/horloges/quanta/délais/holds et repères variés.
2. **Contrôle et mémoire.** 38 préfixes interrompus, scratch libéré, aucune
   allocation de requête. GCC13 strict et Clang22 ASan/UBSan/NDEBUG/leak detection
   de fixture passent. Surcoût synthétique conservé : global186072→377964,
   local225144→417036. Le wrapper de revue initial écrit en CRLF n’a pas atteint
   le compilateur WSL ; générateur corrigé, test mémoire séparé exécuté sans
   modifier/reformatter les sources natives mesurées. Pas de qualification de
   revue native stricte/cognitive ni de conformité architecturale globale.
3. **Consommateurs et trajectoires.** Quatre scènes historiques CPU Windows,
   1M/4096/64MiB, 1800 pas/120 s. Grand exact au quota, 430 états contre607,
   zéro arrivée. Bornés24 et deux12 arrivent (48), audit des corps balayés et
   cinématique conservé. `physics=not_simulated` ; sortie3 volontaire sur succès,
   aucune qualification de physique hôte ou de GUI. Source de référence et
   archive livrées inchangées. Sept autres exacts, Recast/C/Java et benchmarks
   non rejoués pour cet essai inactif, aucune qualification temporelle ou RSS.
4. **Coût et isolation.** Seul l’objet CBS diffère sur384 membres. Le rejet
   temporel construit récursivement une union avant de comparer les paires ;
   le coût additionnel dépasse les économies dans ces trois bornés. Cela ne
   prouve pas toute borne temporelle inutile. Commandes/sources/sorties dans
   les ZIP, CRC et SHA de chaque entrée contrôlés, image native inspectée.

| Catalogue | Travail livré | Travail essai | États livré / essai | Arrivées |
| --- | ---: | ---: | ---: | ---: |
| catalog-24-volume-False-exact | 1000000 | 1000000 | 607 / 430 | 0 |
| catalog-24-volume-False-bounded_arrival | 637713 | 893732 | 226 / 226 | 24 |
| catalog-12-volume-False-bounded_arrival | 146691 | 247326 | 67 / 67 | 12 |
| catalog-12-volume-True-bounded_arrival | 154861 | 258059 | 69 / 69 | 12 |

![Travail et arrivées](work.png)

Bleu : arrivée vérifiée ; rouge : refus au quota. Échelle commune, sans verdict
temporel. Les bornés restent plus coûteux ; la baisse de PMR du grand exact à
moins d’états n’établit aucun progrès. Le contrôle fort de premier contact est
indépendant de l’ordre de parcours, mais partage le kernel géométrique exact.

Prochaine action : mesurer le raffinement du premier contact sous un plafond
fourni par un témoin réellement certifié, avec kernel, vues et quotas communs.
Un temps seulement proposé ne peut pas couper la recherche. La distinction
entre temps inconnu, clearance prouvée et contact doit rester explicite.
Cette piste reste non qualifiée ; aucun retour EES ni hausse des caps.

[Mesures](measurements.json), [différences](comparison.json), [reçu](receipt.json),
[preuves](evidence.zip), [producteurs](producers.zip), [SHA](manifest.json).
Les scripts privés nécessitent les références et arbres Windows datés.
PLAN-001 / ARCH-001 restent ouverts, aucun ticket clos.
