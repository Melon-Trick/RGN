# CBS exact : priorité aux partitions préparées refusée

PLAN-001 / ARCH-001,7 octobre2026,essai privé sur `18e608fb`.
Le contrôle historique reproduit les six replays hors temps. La stratégie
préparant des partitions alternatives perd l'arrivée du12 aller et ne résout
aucun des quatre grands cas exacts essayés :**refusée, aucune activation**.

## Quatre catégories

1. **Architecture et propriété.** Contrat statique d'expansion, politique
   historique et politique de premier relèvement dans leurs unités séparées.
   Kernel/frontier/domaines/objectifs/PMR partagés, préparation commune.
   Plan query-local possède les enfants et leur readiness typée ;admission
   réutilise les enfants admissibles sans seconde préparation. Node88/104
   inchangés, aucune nouvelle identité ABI/configuration publique/Java.
   Choix :première partition dont toutes les bornes survivantes dépassent le
   parent,sinon première partition préparée. Chaque oracle/préparation paie
   le travail original ;absence certifiée,restart et exceptions restent distincts.
2. **Contrats sur quatre builds.** Clang22/GCC13 Linux,GCC13 Windows,
   ASan/UBSan NDEBUG ;chaque build teste contrôle et essai.768 graphes
   appariés/1536 recherches/393216 combinaisons indépendantes par politique,
   trois échelles/exact/facteurs1/1,25/2 ;optimum,borne,feasibilité et libération
   mémoire passent.384 identités First/configuré **dans chaque moteur privé**,
   sans les présenter comme identités avec le produit historique en mode essai.
   Huit cas dédiés :réutilisation préparée,admission historique,deadEnd,
   absence,restart,interruption,refus allocation,objectif sans conflit.
   Compteur de préparation inchangé pendant l'admission des enfants prêts.
3. **Revue et contrôle historique.** Native et fixture stricts/seuil17
   inchangé. Deux findings d'imports de fixture conservés puis corrigés,
   quatre builds requalifiés ;sources natives identiques, revue native
   transférée par leur SHA. Le premier runner refusait un registre de sources
   antérieur aux gardes Studio :registre actuel vérifié, aucune modification
   produit pour contourner le garde. Six replays du moteur partagé avec
   politique historique gardent tous leurs champs hors temps,notamment
   options/objectifs/travail/états/PMR. Binaires complets ABI-compatible figés.
4. **Six contre-exemples physiques et décision.** Corps balayés/configuration
   exacte/facteur1 et caps1000000/4096/64MiB passent sur les douze replays
   contrôle/essai. Une seule arrivée côté essai :12 retour,avec plus de travail.
   Les quatre24 restent au quota,les quatre autres grands cas non rejoués.
   Aucun test relaxé ou scène spécifique en production,aucun verdict CPU ni
   reprise de Recast/Java/benchmarks privés après ce screen défavorable.

![Petit catalogue et aller](prepared-1.png)
![Grands retours](prepared-2.png)

Bleu :arrivée ;rouge :quota. Travail natif,axes communs ;figures inspectées.

| Catalogue | Arrivées livré→essai | Travail | États admis | PMR |
| --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 12→0 | 690750→1000000 | 817→708 | 3035148→2984484 |
| catalog-12-volume-True | 12→12 | 163975→192570 | 53→53 | 2696156→2696156 |
| catalog-24-volume-False | 0→0 | 1000000→1000000 | 369→59 | 5209040→4975264 |
| catalog-24-volume-True | 0→0 | 1000000→1000000 | 191→50 | 5105224→4991736 |
| catalog-24-volume-True-order | 0→0 | 1000000→1000000 | 202→50 | 5117336→4992744 |
| catalog-24-volume-True-transform | 0→0 | 1000000→1000000 | 224→65 | 5130904→5002056 |

La recherche reste optimale sur le domaine fini sous budget suffisant ;
cela ne prouve pas qu'elle atteint l'objectif avant le quota. Payer la borne
de chaque partition alternative coûte ici plus que le bénéfice du classement.
[f-Aware](https://ojs.aaai.org/index.php/AAAI/article/view/17453) motive le
classement par effet des contraintes, sans attribuer à cet essai RGN les gains
du papier ou une classification de cardinalité continue.

## Suite

Examiner la répétition de préparations de clés identiques dans les partitions
alternatives. Une réutilisation doit posséder la clé avant normalisation et le
résultat admissible, rester limitée au parent/query immutable,couvrir absence
et interruption et payer ses comparaisons. Ne pas déduire de l'identité d'une
paire que les sous-problèmes sont identiques. Tester avant toute activation.

Sources,commandes,contrats,revue rouge/verte,douze scènes/replays et producteurs
dans evidence.zip ;binaires exclus mais SHA/copies build conservés.
CRC/SHA Windows/Linux/objets Git committés vérifiés. Aucun ticket clos,
exact large et autres obligations remaining toujours ouverts.
