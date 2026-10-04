# CBS : propagation fermée certifiée, essai rejeté

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `b03e6b5f`.
L’essai termine après une passe si les relèvements sont exacts sur une matrice
fermée ; les sauts conservent la boucle originale. Il économise43 200/864
contrôles sur12, avec routes/états/scratch exacts. À24, les nœuds admis passent
371→419 et198→217, scratch **+45 424/+16 760 octets**, toujours au million
sans arrivée. **Rejeté au garde mémoire**, aucun code intégré ou seuil assoupli.

## Cinq catégories

1. **Mathématiques/vues** : deux substitutions, chacune **540 cas**, minima
   simultanés indépendants pour les relèvements exacts ; matrice immuable,
   dispositions dense/diagonale implicite/int16, tailles1/2/3/8/24/64,
   caps7/32767/32768/INT64_MAX/4, trois parents et trois oracles physiques.
   Pour E_j=max_i(t_i+D_ij), fermeture D_ki+D_ij≤D_kj : les mises à jour
   séquentielles exactes ne dépassent pas E_j ; les ticks initiaux garantissent
   la borne inverse. Le vecteur obtenu satisfait déjà toutes les contraintes.
2. **Contrôles/fallback/PMR** : **7 332 préfixes** par substitution, budgets/
   annulation, callbacks et ticks partiels exacts face à la référence filtrée
   uniquement après sa dernière passe prouvée sans changement. Conservatrice
   et source native figée exactes sans filtrage ;35 grilles incompatibles gardent
   leur refus au quota explicite,4 745 appels de relèvement exacts par suite.
   Charges548 237→419 975,141 passes finales inutiles retirées par suite ;
   cela ne prédit pas un gain CPU. Vues readonly ; adaptateur de la référence
   trop large refuse toute tentative de set. Aucune allocation dans le kernel,
   leases de matrices libérés, aucune publication d’un transient refusé.
3. **Anciens consommateurs** : cinq tests CBS recompilés avec les interfaces
   candidates passent. Le générique reste conservateur, seul le domaine CBS
   certifié fermé sélectionne l’optimisation. Aucun algorithme Java ni identité
   ABI/mode public ajouté ; source de production conservée et .a/runner exacts.
   Recast18/coordination35/Java/CBS11 gardent leurs preuves datées par identité.
4. **Studio/ressources** : quatre originaux12/24 dans les deux sens ; métriques
   fonctionnelles, routes réussies et oracles corporels conservés. Deux12 arrivent,
   deux24 restent refusés au million, hôte `not_simulated`. Scratch24 augmente :
   arrêt avant variantes et campagne CPU/globale. Streaming en échec/inconclusif
   antérieur reste conservé ; aucun retry pour annoncer un passage.
5. **Architecture/conventions** : contrat ReservationDifferencePropagation,
   deux politiques propriétaires fixed_point/exact_closed, composition centrale
   et kernel de passes partagé. Vue immutable, callbacks empruntés, ownership
   de la matrice chez le domaine ; politique générique existante préservée.
   Kernel cognitif14, politiques6/7, testexecute11/sample14 ; lint strict2 propre,
   imports Java/RGN/IDE/diff passent, figure inspectée. Aucune source supprimée
   ou dossier/package vidé ; aucune conformité globale annoncée.

| Original | Contrôles avant→essai | États avant→essai | Delta scratch (octets) |
| --- | ---: | ---: | ---: |
| catalog-12-volume-False | 704224→661024 | 907→907 | 0 |
| catalog-12-volume-True | 163975→163111 | 53→53 | 0 |
| catalog-24-volume-False | 1000000→1000000 | 371→419 | 45424 |
| catalog-24-volume-True | 1000000→1000000 | 198→217 | 16760 |

![Pics mesurés, garde mémoire inchangé](resources.png)

Rouge : hausse refusée ; vert : baisse ou égalité. Axe commun en octets,
mêmes scènes et quotas Clang22 Release CPU. Les ticks et les calculs sont
corrects dans le contrat exercé, mais cela ne suffit pas à intégrer l’essai.

Prochaine action : comparer un porteur signé sur un octet pour les caps≤127,
avec fallback int16/int64 et kernel d’index/int64 commun, ordre exact et
plafonds PMR. La réduction de stockage ne justifie pas d’intégrer cette
propagation rejetée ni de relâcher un futur garde. PLAN-001/ARCH-001/REG-002
restent ouverts ; huit24 encore refusés dans la production courante.

`evidence.zip` : **91 entrées /647743 octets**,
SHA-256 `19d61ebaf63d9b19db086a0859b5185c3f9f77753d186b8e953da94268a2e178` ; CRC/hashes/contenu relus.
