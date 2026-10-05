# Studio : comparaison portable des clés CBS

EDIT-001 / PLAN-001 / ARCH-001 / REG-002, **6 octobre 2026**.
Référence `ca84d493`. La compilation de l'unité CBS de main avec les options
Release du Studio Windows GCC13.1 échouait : le chemin `memcmp` de la
comparaison lexicographique standard sur les vecteurs uint8 produisait un
diagnostic `stringop-overread`, bloquant le lanceur qui reconstruit Studio.
Le refus existe aussi sans l'essai privé de conservation des clés canoniques.

Un helper technique partagé compare maintenant les valeurs intégrales avec
le kernel standard et un comparateur scalaire explicite. Les clés bool/masques
et matrices CBS utilisent ce même calcul pur : signedness, préfixes et ordre
des valeurs complets conservés, aucun hash substitué à l'identité. Spans
readonly empruntés pour l'appel, aucun stockage/allocation/callback hôte ou
charge de travail. Les comparateurs de domaines sont noexcept ; ni ABI public,
ni mode Java, ni politique de rétention ou groupe expérimental ajouté.

## Cinq catégories

1. **Kernel** : 960 048 comparaisons sur six types int8/uint8/int16/uint16/int64/
   uint64 ; palette min/max/0/1/2/négatifs ou bits hauts, toutes les paires de
   séquences de longueur0..3, oracle indépendant indexé, ordre standard,
   renversement et égalité exacts. Prefixes/self de0..256 ; Clang22 et GCC13
   produisent les mêmes résultats. Régression persistante dans le kernel isolé.
2. **Compilation/architecture** : refus du main inchangé retenu ; unité native
   du vrai Studio GCC13 Release compilée après correction avec les mêmes
   warnings/O3/NDEBUG, aucune suppression. Deux unités clang-tidy strictes
   passent, fixture≤8, comparaison scalaire sans branche, comparaison relative2.
   Kernels et orchestration séparés ; les findings ARCH-001 antérieurs restent
   ouverts, aucune conformité globale annoncée.
3. **Consommateurs** : kernel1, CBS11, Recast18 avec mondes édités et deux sens,
   coordination35, Gradle nativeTest/Javadoc et publication passent avec la
   bibliothèque qualifiée. Source native tracked1 075 contrôlée, sans sélection
   de la politique privée de rétention ni des groupes refusés.
4. **Studio** : dix catalogues historiques, corps mixtes, ordre inversé et
   rotation/translation, gardent tous leurs champs non temporels, scratch
   compris. Deux12 arrivent ; huit24 restent au quota d'un million, aucun
   nouveau succès à24. Lanceur réel tools/editor/run.ps1 : reconstruction,
   skip-build/import avec chemins contenant des espaces, refus du build absent
   passent3/3. Capture d'import inspectée : interface, terrain et acteur visibles.
5. **Régression/performance** : 19 benchmarks relinkés identiques ; seul
   navigation-engine change, contrat absolu et huit rounds contrôlés passent.
   Huit catalogues2/16/64/128 dans les deux sens passent les champs fonctionnels,
   ressources brutes, timings natifs/process et contrôles de référence. Le digest
   protège tous les champs non temporels, octets compris. Aucun gain CPU promis.

Les scopes sont bornés. GPU/autres matériels, ARM64 et qualification GUI globale
restent hors campagne ; les limites à24, Ground et fluidité restent dans leurs
tickets. La conservation des clés canoniques et les groupes sont des lots
suivants, exclus de ce correctif. Aucun ticket clos.

Logs, sources, scènes, commandes, producteurs et receipts dans evidence.zip ;
CRC et SHA de chaque entrée vérifiés. Référence Linux conservée avec son SHA,
bibliothèques et exécutables exclus du ZIP. Reproduire avec DEVELOPMENT.md et
NATIVE_REGRESSION.md, et le smoke du lanceur fourni par le projet.

![Ressources natives](resources.png)
Gris : référence ; vert : ordre scalaire ; bleu : travail. Même échelle et
configuration réelle ; les huit refus restent des refus dans les receipts.

![Studio ouvert avec scène importée](studio-import.png)
