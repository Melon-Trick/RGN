# Plancher entier de cycles disjoints sous contrat

PLAN-001 / ARCH-001, 6 octobre 2026, référence `9cbf48b0`.
Le kernel partagé certifie une permutation de 0 à 64 sommets sur des poids
entiers immuables. Pour chaque cycle, les contraintes `x_i+x_j≥w_ij`
donnent `somme(x_i)≥ceil(somme(w_ij)/2)`. Les cycles sont disjoints ; leurs
planchers s'additionnent. La bijection est vérifiée avant toute lecture de poids.
Les boucles exigent un poids nul. Une capacité inconnue, un dépassement ou une
permutation invalide déclinent ; ce résultat n'est pas une preuve d'impossibilité.
Ce kernel ne résout pas exactement la couverture pondérée.

## Quatre catégories bornées

1. **Oracle indépendant** : 4 096 graphes à quatre sommets/poids 0..3 et
   1 024 graphes à cinq sommets/poids binaires. Toutes les permutations sont
   vérifiées contre une énumération indépendante des couvertures entières.
   Le matcher rectangulaire partagé retrouve le maximum de poids ; son résultat
   est certifié sur les poids entiers d'origine, sans utiliser ses potentiels.
2. **Capacités et arithmétique** : cinq refus explicites (65 sommets,
   indice hors plage, cible dupliquée, boucle positive, débordement), cas vide
   sans lecture, frontière 64 et deux composantes impaires/plancher 4.
   Aucune allocation, durée de vie prolongée ou dépendance de navigation.
3. **Portabilité et architecture** : Clang 22/GCC 13 produisent les mêmes
   résultats ; ASan/UBSan ciblés passent. Deux unités de revue strictes passent.
   Responsabilités : bijection 4, certification d'un cycle 5, orchestration 8
   après séparation du premier kernel à complexité 17. Contrats explicites des
   vues const/noexcept, entrée entière et ownership emprunté synchrone.
4. **Consommateur CI** : `framework-core` passe avec la régression conservée.
   La bibliothèque native reste byte-identique à la référence. Ce commit
   n'active pas le raffinement CBS ; aucun rejeu global ou gain CPU revendiqué.

La relaxation de couverture pondérée est documentée dans
[Li et al., IJCAI 2019](https://www.ijcai.org/proceedings/2019/63).
L'admissibilité dans RGN exige en plus une preuve du même objectif immuable
et des observations de paires complètes/payées ; elle ne découle pas directement
des résultats MAPF discrets de cet article.

Prochaine action : qualifier le consommateur CBS privé, son maximum avec la
borne complète existante, ses budgets/PMR et ses dix scénarios Studio, puis
les anciens consommateurs et les timings contrôlés. Les huit refus à 24 agents
et les onze tickets restent ouverts. CRC/SHA de chaque entrée vérifiés.
