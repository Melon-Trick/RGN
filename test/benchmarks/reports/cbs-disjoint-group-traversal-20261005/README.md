# CBS : parcours partagé des groupes disjoints

PLAN-001 / ARCH-001, **5 octobre 2026**, référence `212050d33b1f0a6a9ef586fe0e1c17c452c34bdb`.
Extraction intégrée avec **la stratégie de paires d’origine toujours composée**.
Sélection, parcours et agrégation d’objectif ont des contrats distincts ; aucune
borne triangulaire branchée, identité ABI publique ou logique Java ajoutée.

## Cinq catégories

1. **Équivalence historique** : 3 456 comparaisons de traces avec la copie immuable
   de l’algorithme d’origine, conservée exclusivement dans les tests. Coûts,
   ordre des callbacks, travail, refus, normalisation et pic PMR identiques.
   Counts 0/1/2/3/8/24, quatre graines, six modes et six quotas, budget/annulation.
   La comparaison de deux façades modernes seule ne remplace pas cette référence.
2. **Substitution/composition** : 12 096 comparaisons de traces entre façades,
   sélecteurs et accumulateurs substituables. Six décisions : paire, groupe avec
   membre supplémentaire, normalisation, infeasible, infeasible+normalized,
   absent. Une décision absente poursuit le parcours. Les deux normalisations
   ne sont pas confondues. 864 cas finis/8 640 préfixes payés vérifient aussi
   l’enveloppe indépendante de matching ; le groupe test ne revendique aucun
   certificat triangulaire : son gain reste uniquement celui de sa paire.
3. **Admission/ownership** : 24 seuils PMR historiques et 144 seuils des groupes,
   comparés entre deux compositions. Quota insuffisant refusé avant tout rappel
   hôte/travail ; aucun byte vivant après retour/refus. 32 membres invalides
   (hors extent, premier/deuxième membre, déjà consommé) refusés invalidRequest,
   sans accès hors limites ; exception hôte supplémentaire libérant le scratch.
   Les débordements d’objectif et préfixes budget/cancel restent ceux d’origine.
4. **Consommateurs/Studio** : cinq anciens consommateurs recompilés contre les
   headers candidats, scope development `cbs-bounds` **11/11** sur build réutilisé.
   Quatre originaux Studio : tous les champs hors temps d’exécution exacts.
   12 aller : 704 224 unités/907 états/3 203 476 octets ; retour :
   163 975/53/2 811 540. 24 aller : 1 000 000/371/5 339 568 ; retour :
   1 000 000/198/5 230 200. Deux 12 arrivent, les deux 24 conservent leur
   refus au quota et zéro arrivée. Aucun gain CPU, nouvelle campagne Recast,
   Java/publication ou qualification globale annoncé pour cette extraction.
5. **Architecture/conventions** : contrats explicites `CbsDisjointGroupSelection`,
   `CbsDisjointGroupObjective`, `CbsDisjointGroupTraversal`. Parcours commun dans
   `coupling_bounds/first_positive_disjoint_groups.h`, sélection paire dans
   `pair_matching/positive_pair_group.h`, somme native dans
   `coupling_bounds/native_objective_sum.h` ; wrapper/choix central inchangés.
   Ports statiques synchrones, aucun singleton/callback alloué/géométrie copiée.
   Complexité d’origine 22 (référence de test), sélection du premier groupe16,
   orchestration12, validation3, agrégation1, composition sans branche. Lint
   strict deux unités propre ; inventaire cognition distinct du garde strict.
   Java/RGN/IDE/diff passent. Aucun dossier/package possédé n’est devenu vide.

![Travail et scratch mesurés](resources.png)

Axes communs par unité ; gris = référence, vert = extraction, valeurs mesurées
identiques. Même Linux x86_64, Clang22 Release, CPU, catalogues et quotas. Le
temps mesuré reste exclu du verdict d’équivalence et ne prouve aucune performance.
Figure inspectée. L’arbre Linux privé a été avancé à la référence 212050d3 avant
le scope de développement ; ses documents/rapports absents ou anciens ne décrivent
pas l’état Git du checkout principal. Les neuf sources modifiées et leur consommateur CPP inchangé sont vérifiés
par hash entre main, candidat et arbre de validation ; le rapport development
ne constitue pas une qualification globale de cet arbre privé.

Prochaine action : brancher la politique triangulaire isolée sur ce parcours,
avec accumulation conservatrice distincte, puis qualifier admissibilité,
normalisations et quatre originaux sous les gardes inchangés avant variantes/CPU.
Ne pas muter une clé admise ou réimplémenter un oracle. PLAN-001/ARCH-001 restent
ouverts ; les huit catalogues 24 de production et streaming échec/inconclusif
restent ouverts. Les preuves larges précédentes sont datées.

Rejeu intégré : `python tools/test/development.py --scope cbs-bounds --build
build/Linux/clang-dev --jobs 2`. Les producteurs et traces détaillés sont
conservés dans l’archive, avec leurs références/configurations expérimentales.

`evidence.zip` : **97 entrées /646724 octets**,
SHA-256 `ba028669f7be409eabfe9a9417b0575be8482973eb0c60dc67d9da3ff7467629` ; CRC, hashes et contenu relus.
