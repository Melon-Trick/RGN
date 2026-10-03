# ARCH-001 / PLAN-001 — admission des départs CBS

`CbsEarliestDeparture` compose une acceptation injectée et le kernel paresseux
existant. Les contrats statiques distinguent départ ordinaire et restriction
à une route ; le contexte commun exige le premier, le domaine relatif exige
la capacité renforcée. Aucun algorithme de recherche ou de géométrie n'est copié.
Le diagnostic reste chez le consommateur d'occupation. Préparation **46 → 32**,
service **10**, moteur commun **22** ; kernel paresseux **39 → 38**.

Le minimum inclusif est testé une fois avant l'énumération ; un refus devient
une exclusion stricte. Ordre, charges et arrêt sur exception restent inchangés.
Catalogues, récupération et callbacks sont empruntés sous le verrou existant.
La capacité physique de repos est partagée avec le mode prioritaire ; ses
conditions d'admission collective restent distinctes. Pas d'allocation,
de nouveau mode public ou d'extension d'ABI.

## Cinq catégories — Linux x86_64 Clang 22 Release

1. **Contrats natifs : 10/10.** Deux oracles substituables, dont une énumération
   indépendante sans helper d'ordre, règle de repos ou raccourci de production :
   **36 864** comparaisons exactes. Deux agents, trois alternatives, horloges
   0/10¹⁰, quantums 0,001/0,125/1 000, plafonds 0/3/7, minima/exclusions,
   sélection de route, trous d'occupation, délai/freinage. Les restrictions
   gardent leur adresse. 32 combinaisons de capacités, zéro signé et non-zéro
   minuscule sur les trois axes ; minimum sans charge supplémentaire, exclusion
   chargée, annulation à chaque charge et refus du service d'acceptation.
   Clang-tidy strict propre sur CBS et ses tests. L'extension au consommateur
   prioritaire conserve **un diagnostic optional antérieur**, reproduit sur
   05b049fa ; il reste sous LINT-002 pour un commit distinct, sans suppression.
2. **Corpus externe et optimalité : 17/17.** Recast Dungeon/Undulating,
   routes fixes/catalogues, mondes édités, deux sens et jusqu'à 128 participants.
3. **Consommateurs C++/C/Java : 35/35**, Java FFM/Spotless/Javadoc/publication
   locale dans un seul graphe Gradle ; imports Java, identité RGN, IDE et diff
   vérifiés. La publication distante et les autres plateformes ne sont pas qualifiées.
4. **Studio : 6/6**, douze scènes / 36 arrivées et huit refus fins au quota
   original de 65 536. Volume **177,356 s**, isolé, timeout inchangé 240 s.
   Les quatre catalogues archivés sont tous réexécutés : **12/12** dans les
   deux sens ; les deux cas à 24 restent refusés à **1 000 000** contrôles,
   zéro arrivée. Catalogues, compteurs, codes et audits physiques sont exactement
   identiques aux receipts Linux précédents ; aucune exception liée aux fixtures.
5. **Comparatif contrôlé : passed**, 41 métriques exactes sur 26 logs,
   warmup puis huit alternances référence/candidat/contrôle, politique historique
   10 % / 5 ms. Catalogues 2/16/64/128 dans les deux sens. Processus
   **1 353,67 → 1 353,76 ms** ; natif avec lancement **1 292,46 → 1 297,07 ms**
   (+0,36 %), MAD **17,30 / 24,97 ms**. Contrôles référence bidirectionnels
   conformes ; aucune amélioration temporelle générale revendiquée.

Les campagnes étendues précèdent le partage final du prédicat physique.
Après reconstruction, objet prioritaire, binaire catalogue, runner Studio et
bibliothèque C/Java sont identiques octet par octet. Les dix tests sont rejoués
avec les sources finales et les deux capacités physiques ; preuve retenue.
L'inventaire initial de complexité utilisait un header de départ courant pour
la référence ; il est conservé, puis corrigé avec les deux headers historiques.
Les chiffres ci-dessus viennent de cet inventaire corrigé.

Référence **05b049fa**, sources/objet/binaires conservés avant modification.
Copie WSL sur c738208c ; dix sources LF hashées, configuration, producteurs,
logs, rapports natifs et diagnostics relus. Le rejeu global
[400/400 sur b89937cf](../historical-replay-20261003/README.md) précède ce lot.
A11 reste ouvert sur travail, objectif, nœuds et composition mémoire ;
[catalogues à 24](../../../../docs/cbs_scalability.md), audit global, GPU et
écarts antérieurs avec Windows ARM64 restent ouverts.

![Trajectoires natives des catalogues archivés](catalog-replay.png)

Image inspectée, échelles communes. Rond : départ, étoile : dernier point.
Vert : arrivé, orange : attente, rouge : échec ; gris : terrain d'origine.
Les refus à 24 ne constituent pas des réussites physiques.

`evidence.zip` : **243 entrées**, **5 804 806 octets**,
SHA-256 `1c9b55dcfcc3779d24fcd4d601a9e0cabaf0984cc5fc2d84e3a45dc835758c7c`.
CRC, tailles, hashes et contenu relus ; qualification bornée au périmètre décrit.
