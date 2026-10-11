# Ancrage au minimum de séparation : essai rejeté

**11 octobre 2026 — PLAN-001 / ARCH-001.** Référence acceptée `fca2599c`.
Le minimum de séparation déjà calculé dans la feuille CCD remplace l’entrée
du contact comme ancrage des prédictions suivantes. Les certifications et
premières entrées restent identiques ; la graine initiale conserve son entrée
historique. Ce prototype reste **exclu de main** : deux des trois bornés coûtent
plus de travail et les deux grands exacts restent au million, sans arrivée.

Quatre catégories vérifiées dans ce périmètre :

1. **Kernel de collision.** 131072 comparaisons bit à bit de première entrée
   contre le helper historique figé ;16 centres analytiques de croisements.
   Calcul partagé, aucun nouvel oracle ni charge de feuille supprimée.
2. **Propositions et ressources.**36 contacts historiques et2268 hits comparés
   à l’énumération des segments ;14 préfixes d’annulation,aucune allocation de
   requête et scratch libéré. Objet fixe88→96 octets,suivi280→288 :surcoût de
   stack explicite,aucun gain mémoire revendiqué.
3. **Revue et portée native.** Clang22 ASan/UBSan NDEBUG/leaks,strict et
   complexité≤17 des nouveaux helpers/fixtures et unité CBS. GCC13 reconstruit
   les **six** consommateurs du helper selon les dépendances Ninja,avec leurs
   flags CMake inchangés. L’isolation binaire ci-dessous contrôle les384 membres.
   Les cinq premiers rejeux ne reconstruisaient que CBS :archive de kernels
   mélangés,conservée en `preliminary`, **hors qualification**. Les cinq rejeux
   finaux suivent la reconstruction complète. Refus initiaux d’imports,
   sélection de commandes et runtime incomplet conservés,puis corrigés.
4. **Rapports Studio natifs complets.** Caps originaux1M/4096/64MiB,1800 pas,
   timeout120s ;trois bornés,48 arrivées vérifiées,corps balayés/cinématique
   audités. Rapports complets identiques hors travail/conflits/durées ;deux
   exacts refusés au quota. Retour3 volontaire pour les bornés réussis,1 pour
   les exacts. `physics=not_simulated` :aucune qualification GUI/physique hôte.

| Catalogue | Travail livré | Essai | États essai | Pic PMR octets | Arrivées |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False-bounded_arrival | 145610 | 145406 | 67 | 2705012 | 12 |
| catalog-12-volume-True-bounded_arrival | 154086 | 154146 | 69 | 2702984 | 12 |
| catalog-24-volume-False-bounded_arrival | 634525 | 638655 | 226 | 5100928 | 24 |
| catalog-24-volume-False-exact | 1000000 | 1000000 | 583 | 5370628 | 0 |
| catalog-24-volume-True-exact | 1000000 | 1000000 | 539 | 5374408 | 0 |

![Travail et arrivées natifs](work.png)

Bleu :arrivée vérifiée ;rouge :refus au quota. Échelle commune,sélection4/5 ;
le travail ne mesure pas le temps CPU. Aucun timing contrôlé,Java/Recast/RSS,
autre plateforme ou qualification globale dans cet essai rejeté. Archive et
exécutable livrés inchangés ;les SHA de sources/commandes/résultats et les
CRC/SHA des ZIP sont vérifiés. Aucun code mort du prototype intégré.

Prochaine action :mesurer la composition directe des partitions de routes avec
la première exclusion temporelle,derrière un contrat de domaine explicite,
sans admettre les étapes intermédiaires. Préserver les feuilles faisables,
l’objectif,les certifications et les caps. La [méthode CCBS](https://ojs.aaai.org/index.php/AAAI/article/view/17338)
utilise d’autres contraintes/actions ;aucune garantie publiée transférée.
Les huit grands exacts et PLAN-001/ARCH-001 restent ouverts.
