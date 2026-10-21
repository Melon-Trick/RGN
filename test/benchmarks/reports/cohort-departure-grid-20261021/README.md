# Départs collectifs alignés sur le pas physique

PLAN-001 / KIN-001, parent `a04a4f47`, 21 octobre 2026.

Le prochain candidat sériel démarrait exactement à la fin complète du précédent.
Un hold de 1 s n'est pas un multiple du pas binary32 1/60 s : ce départ pouvait
tomber au milieu d'un pas physique. Le consommateur réservé refusait alors une
commande incompatible avec sa propre occupation. Le producteur choisit désormais
le premier tick de la grille commune qui ne précède pas cette fin. Le hold,
les corps, les crédits cumulatifs et les contrôles de collision sont conservés.

## Quatre catégories de vérification

1. **Contre-exemple rouge/vert.** Le nouveau contrat échoue avec l'ancien
   producteur, puis passe après correction. Dix-huit configurations couvrent
   trois pas, trois holds et deux origines. Elles vérifient le départ sur la
   grille, après le hold complet, avec moins d'un quantum d'attente ajouté.
   Les contrats antérieurs de croisements, occupations futures, quotas,
   annulation, révocation et exceptions restent exécutés dans la même cible.
2. **Consommateurs et parité.** Treize contrats ciblés Windows et treize Linux,
   ainsi que Java FFM/Spotless/Javadoc par plateforme. C11, ABI, exports,
   transports, packages et baseline numérique restent vérifiés. Aucune nouvelle
   campagne de publication Maven n'est revendiquée.
3. **Revue et mémoire.** Les deux unités natives passent Clang strict et tidy.
   La revue cognitive est retenue pour ces unités, sans qualification globale.
   Memcheck exécute la préparation sérielle complète, y compris les dix-huit
   nouvelles configurations : 17 942 allocations libérées, zéro erreur et zéro fuite.
4. **Non-régression mesurée.** Les 21 clients historiques sont recompilés avec
   leurs sources protégées et reliés aux SDK référence/candidat complets.
   Les 21 exécutables référence/candidat sont identiques octet par octet et
   leurs 21 contrats absolus passent des deux côtés. Aucun nouveau comparatif
   temporel n'est nécessaire pour ces exécutables inchangés ; aucun gain CPU
   n'est revendiqué. Les seuils, charges et baselines ne sont pas modifiés.

Le calcul d'alignement est O(1) en temps, mémoire auxiliaire et mémoire retenue :
un arrondi supérieur et au plus deux projections, sans allocation, callback ou
rejeu. Le coût libm reste distinct. C'est une correction temporelle, sans gain
CPU revendiqué. Les horloges non finies ou perdant la distinction entre ticks
successifs refusent ; l'hôte doit respecter la même horloge et les états certifiés.

## Preuve et limites

```sh
python test/benchmarks/reports/cohort-departure-grid-20261021/verify.py
python test/benchmarks/reports/cohort-departure-grid-20261021/verify.py --current
```

Le manifeste et `evidence.zip` retiennent les sources, le producteur du parent,
le refus rouge, les sélections/JUnit, les logs Java, les recettes de revue,
Memcheck et les contrats de benchmark. Les rapports Linux sont écrits sous
`/tmp`, puis copiés après achèvement. Le vérificateur contrôle les preuves
conservées ; `--current` ajoute l'identité des deux sources natives actuelles.

La transaction collective Studio reste un lot distinct en cours de qualification.
Le grant persisté et son contrôle utilisateur restent à raccorder. Les neuf
grands refus Ground et les 104 cases ouvertes restent ouverts ; aucune résolution
collective générale ni conformité globale d'architecture n'est revendiquée.
