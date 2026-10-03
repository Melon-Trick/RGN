# ARCH-001 / PLAN-001 — admission de sortie CBS

Le contrat de valeur privé `cbs/output_admission.h` sépare l'étendue vérifiée
du payload et ses leases synchrones de la construction des schedules.
Préparation **111 → 102** ; calcul d'étendue et admission : complexités **5/5**.
A11 reste ouvert. Les [C++ Core Guidelines I.1/R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
appuient contrats explicites et ownership RAII ; un calcul pur ne demande pas
une nouvelle hiérarchie virtuelle.

Le scheduler garde l'ordre scratch PMR, admission locale puis partagée,
allocation des vecteurs standard, dernier contrôle et résultat. Les leases
restent vivantes jusqu'à ce contrôle et libèrent partagé puis local. `tryReserve`
ne rappelle pas l'hôte sous verrou. Refus `budgetExceeded`, rollback et pic
conservés ; les vecteurs retournés possèdent le payload après l'appel.

## Validation Linux Clang 22 Release

- **10/10** CBS avant/après. Nouveaux contrats : étendues de 0/1/24/128 agents,
  débordements des produits/sommes et identités de route, refus des deux budgets,
  rollback, annulation avec scratch vivant et absence de récupération hôte.
- **17/17** CBS/Recast Dungeon/Undulating, routes fixes/catalogues, éditions et
  deux sens ; **35/35** coordination avec Java FFM, Spotless, Javadoc et
  publication Maven locale.
- **6/6** cartes Studio à deux workers ; Volume isolé **135,538 s**, timeout
  240 s inchangé. Douze scènes / 36 arrivées et huit refus distincts de graphe
  fin au plafond 65 536. Rapports et scènes conservés ; cette extraction ne
  change pas les trajectoires de la [preuve visuelle des cartes](../studio-coordination-maps-20261003/README.md).
- Clang-tidy strict propre sur les deux unités. Inventaire AST au seuil zéro,
  pas un nouveau seuil accepté. Gardes produit, imports Java, IDE et diff propres.
- Équivalence lexicale des calculs/gardes après adaptation ; préfixe capture/
  mémoire/validation/géométrie/search/scratch et queue matérialisation/contrôle/
  résultat inchangés. Revue séparée du scope et de l'ordre des leases.

## Comparatif contrôlé

Référence `6eec8576169e0c4ea460f8b11e3b02b3734d151d`, binaire conservé avant
édition. La copie de validation est sur `c738208c` : sources natives identiques
à la référence (commit suivant documentaire). Quatre sources candidates LF
hashées séparément ; référence, configuration et producteurs dans l'archive.

Huit alternances référence/candidat/contrôle, un warmup, profil historique
10 % / 5 ms : **41 métriques exactes sur 26 logs**, catalogues physiques
2/16/64/128 dans les deux sens. Processus **1 236,20 → 1 235,61 ms** ;
natif avec lancement **1 171,96 → 1 186,50 ms (+1,24 %)**, MAD
**77,31 / 93,45 ms**. Gardes et contrôles référence bidirectionnels **passed**.
Aucun gain universel de vitesse revendiqué.

Capture, services géométriques et matérialisation restent à séparer. Les deux
catalogues Volume 24 restent refusés au million de contrôles ; aucune conformité
globale ni clôture. [Sources et prochaines expériences](../../../../docs/cbs_scalability.md).

`evidence.zip` : 173 entrées, 2 109 243 octets,
SHA-256 `3bd46db9e673f45bdbf0845ecd3f3f3be3a175268e457a3ee590ec0985314ca2`.
`manifest.json` conserve chaque taille/hash et les quatre sources candidates.
