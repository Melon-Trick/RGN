# CBS : conserver la clé complète après développement

PLAN-001 / ARCH-001 / REG-002, **6 octobre 2026**. Référence `e572d791`.
La déduplication conservait les nœuds développés entiers, avec leurs coûts,
planchers et numéro de priorité devenus inutiles. La recherche sépare maintenant
la clé canonique possédée et le nœud de travail. Après préparation et admission
des enfants, une politique statique peut transférer toutes les contraintes et
options dans une clé immutable, puis libérer le nœud développé.

Le contrat de données conserve l'identité complète, comparaisons de valeurs et
ordre inclus. Aucun hash, suppression de contrainte ou approximation d'objectif.
Le moteur consomme le contrat de rétention ; la composition choisit la politique.
Les implémentations « nœud entier » et « clé canonique » ont leurs propres fichiers.
La frontière partage la transition de propriété : extraction avant déplacement,
réinsertion du même node handle, aucune réadmission ni allocation d'entrée de set.
MAPF topologique reste consommateur de la frontière commune, sans adopter la
sémantique de stockage physique.

L'allocation de la clé utilise le même propriétaire PMR que la requête. Elle peut
recouvrir temporairement l'ancien contrôle partagé : ce chevauchement est payé
et mesuré. Refus d'allocation, alias forts supplémentaires et déplacement pouvant
lever une exception gardent le nœud entier. Comparateurs purs/nonthrowing,
équivalence de la clé transférée, absence de réentrance et d'alias faibles/raw
sur le nœud sont des préconditions explicites de cette transition interne série.
Les enfants peuvent partager la matrice de contraintes, pas le nœud développé.
Une frontière ouverte vide conserve le nœud sans allocation inutile. Aucun
callback hôte, travail de recherche, mode public ou identité ABI ajouté.

## Cinq catégories retenues

1. **Ownership/refus** : 56 combinaisons de longueur/valeurs/refus et 60 cas
   relatifs sur six dispositions matrices/masques. Clés vides, bits hauts,
   valeurs complètes, matrices distinctes égales et matrices partagées ; coûts,
   planchers et serials ne changent pas la déduplication. Contrainte/option/route/
   matrice différente reste distincte. Destruction réelle du nœud dérivé,
   rollback, absence de clé, alias fort, mouvement throwing et terminal sans
   allocation contrôlés. Une allocation de contrôle, aucun buffer/set node
   supplémentaire ; libération au terme de la requête. ASan/UBSan ciblés passent.
   Les clés numériques extrêmes ne prétendent pas être des plans DBM réalisables.
2. **Substitution/architecture** : référence antérieure, nœud entier et clé
   canonique produisent les mêmes 128 traces de graphes/sélecteurs et six buts
   avec borne héritée ; 16 384 affectations indépendamment énumérées. Options,
   optimum, travail et admissions exacts sous Clang22/Linux et GCC13/Windows.
   L'unité native CBS compile avec les vrais flags Release du Studio GCC13.
   Quatre unités clang-tidy strictes passent, fixture persistante réellement
   analysée ; nouveau transfert4/rebind2/fixtures≤7, moteur existant22 inchangé.
   La régression du terminal de la première politique est conservée dans les
   preuves antérieures ; aucune conformité SRP globale annoncée.
3. **Consommateurs** : framework-core1, CBS11, Recast18 édité dans les deux
   sens, coordination35, Gradle nativeTest/Javadoc/publication passent avec la
   bibliothèque finale. 1 076 sources natives tracked comparées à la référence,
   seuls les fichiers possédés diffèrent ; aucune copie d'algorithme dans Java.
4. **Studio** : quatre originaux passent d'abord les garde-fous, puis dix
   catalogues historiques avec corps mixtes, ordre inversé, rotation/translation.
   Tous les champs non temporels restent exacts sauf scratch en baisse. Les deux
   cas à12 arrivent ; les huit cas à24 restent au million de contrôles. Les
   mesures et gains par scène sont dans summary.json et la figure. Le vrai
   lanceur Windows est vérifié après intégration, capture import inspectée.
5. **Performance** : 20 benchmarks relinkés sur les mêmes objets, 19 identiques ;
   seul navigation-engine change. Contrat absolu et huit rounds contrôlés passent.
   Les huit catalogues2/16/64/128, deux sens, passent les champs fonctionnels,
   ressources brutes et timings natifs/process avec contrôles de référence.
   Les octets de chaque cas sont gardés séparément du digest d'identité ; aucun
   champ de travail/statut/ordre masqué. Seuils et workloads inchangés.

Le gain revendiqué porte sur le scratch PMR de ces dix scènes. Ni gain CPU,
mémoire totale processus, progression universelle ni nouveaux succès à24 promis.
Le chevauchement optionnel peut augmenter un pic dans d'autres distributions ;
le quota et le fallback restent obligatoires. GPU, ARM64/autres matériels,
qualification globale, foules Ground et fluidité restent dans les tickets.
Les groupes expérimentaux refusés restent exclus : leur nouvel essai devra
respecter la référence obtenue ici sans compenser une hausse par d'anciens gains.

Commandes, sources, scènes, logs et receipts sont dans evidence.zip ; CRC et
SHA par entrée vérifiés. Bibliothèques/exécutables conservés localement hors ZIP.
Rejouer avec DEVELOPMENT.md/NATIVE_REGRESSION.md et les producteurs archivés.
Aucun ticket clos par ce lot.

![Scratch et travail mesurés](resources.png)
Gris : référence ; vert : clés conservées ; bleu : travail inchangé.
Même échelle et mêmes scènes/quotas. Les huit refus restent des refus.

![Import dans Studio après reconstruction](studio-import.png)
