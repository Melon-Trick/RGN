# ARCH-001 / PLAN-001 — services de contact des paires CBS

La préparation compose des services privés distincts : géométrie empruntée,
premier contact avec cache, témoin réel, diagnostic consommateur et enrichissement
positif du cache relatif. `CbsPairContactOracle` garantit contact ou clairance
complète ; `CbsFirstContactOracle` exige en plus le premier contact. Le témoin
ne satisfait pas ce contrat renforcé. Les adaptateurs réutilisent les kernels
continus et la bande de contact existants, sans recopier les algorithmes.

Le snapshot, les catalogues, indices, cache et callbacks survivent aux services
synchrones sous le verrou existant. Aucun propriétaire, quota, charge, identité,
calcul de rayon, diagnostic sur exception ou publication ne change.
Complexité préparation **56 → 46**, diagnostic **1**, enrichissement **2** ;
moteur commun **22**. A11 reste ouvert sur l'admission de recherche.

## Cinq catégories validées — Linux x86_64 Clang 22 Release

1. **Contrats natifs : 10/10.** Deux ordres et alternatives, marges calculées en
   float avant conversion, zéro comme contact valide, clairance conservant le
   diagnostic précédent, annulation/refus d'allocation sans nouveau diagnostic.
   Témoin avec fallback continu, échelles 0,001/1/1 000 et transformations.
   Certificats positifs des deux blocs relatifs de 64 bits, plafond 8/67,
   deux signes de départ, oracle continu indépendant du consommateur, annulation
   à chaque charge et bloc connu sans travail. Aucune allocation des adaptateurs.
   Clang-tidy strict propre sur l'unité et les tests concernés. Le premier build
   refusé pour quatre promotions float/double dans le test et le premier lint
   refusé pour une condition avec compteur modifié sont retenus avant correction.
2. **Corpus externe et optimalité : 17/17.** Recast Dungeon/Undulating,
   routes fixes/catalogues, mondes édités et deux sens ; anciens contrats de
   partition, cache et optimalité, jusqu'à 128 participants.
3. **Consommateurs C++/C/Java : 35/35**, Java FFM, Spotless, Javadoc et vérification
   locale de publication dans un seul graphe Gradle. Imports Java, identité RGN,
   racines IDE et diff vérifiés. Aucune extension d'ABI ni nouvelle famille publique.
4. **Studio : 6/6**, douze scènes / 36 arrivées et huit refus fins au quota original
   de 65 536. Volume **121,594 s**, isolé, timeout original 240 s. En complément,
   les quatre catalogues historiques sont tous réexécutés : **12/12** dans les
   deux sens ; les deux catalogues à 24 restent refusés à **1 000 000** contrôles,
   zéro arrivée, aucune route publiée. Catalogues, compteurs, arrivées, codes et
   audits physiques sont exactement identiques aux receipts Linux sur b89937cf.
   Les écarts plus anciens avec Windows ARM64 ne sont pas résolus par ce lot.
5. **Comparatif contrôlé : passed**, 41 métriques exactes sur 26 logs, warmup puis
   huit alternances référence/candidat/contrôle, politique historique 10 % / 5 ms.
   Catalogues physiques 2/16/64/128 dans les deux sens. Processus
   **1 030,93 → 1 019,71 ms** ; natif avec lancement **989,16 → 979,69 ms**,
   MAD **10,93 / 9,51 ms**. Contrôles référence bidirectionnels conformes ;
   aucun gain général revendiqué.

Le dernier renforcement concerne seulement le test d'enrichissement. Les dix
contrats et le lint du test sont rejoués ; le binaire catalogue final a le même
hash que celui du comparatif. Les sources de production sont inchangées depuis
les campagnes étendues. Le rejeu global **400/400** du
[lot précédent](../historical-replay-20261003/README.md) précède cette extraction ;
il n'est pas présenté comme une qualification globale de ce candidat.

Référence **03c918b4**, sources, objet et binaires conservés avant modification.
Copie WSL sur c738208c avec sources synchronisées LF et hashées ; configuration,
producteurs, rapports natifs et diagnostics initiaux conservés. CPU ; aucune
qualification GPU ou Windows ARM64. Les critères de
[scalabilité CBS](../../../../docs/cbs_scalability.md) et l'audit global restent ouverts.

![Trajectoires mesurées des catalogues archivés](catalog-replay.png)

Échelles communes ; rond : départ, étoile : dernier point observé. Vert : arrivé,
orange : attente, rouge : échec signalé ; gris : terrain de la scène d'origine.
Image inspectée ; les refus à 24 ne constituent pas des réussites physiques.

`evidence.zip` : **218 entrées**, **5 753 712 octets**,
SHA-256 `3124550fcae7e3bc3ffebb5ba94b5a94f892fe5df2ecc2c00e8092a76eaa3845`.
CRC, tailles, hashes et contenu relus ; seul le périmètre décrit est qualifié.
