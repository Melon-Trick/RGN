# Perte globale d’un regroupement glouton CBS

PLAN-001 / ARCH-001, 6 octobre 2026, référence `2c63cb3b`.
Une amélioration locale ne garantit pas une meilleure somme de groupes disjoints.
Pour les demandes (01,02,03,12,13,23)=(2,2,0,2,0,10), les paires donnent une
borne globale18, égale à l’optimum indépendant. Le triangle012 améliore le gain
local2→3 mais consomme l’acteur2 : la borne globale tombe à9. Les deux bornes
restent admissibles. Ce défaut est établi dans le kernel partagé ; sa causalité
sur le dépassement Studio n’est pas encore établie. Aucun sélecteur privé activé.

## Quatre catégories bornées

1. **Mathématiques et régression** : oracle entier exhaustif indépendant,
   24 permutations et six exposants−1074/−1022/−17/0/40/900.144 comparaisons :
   36 pertes,60 gains,48 égalités ; la demande de dominance universelle retourne
   explicitement1. Coûts payés, bornes entre l’unary et l’optimum, normalisation
   et ownership vérifiés. La production ne contient aucune identité de fixture.
2. **Portabilité et mémoire** : mêmes144 résultats Clang22/Linux et GCC13/Windows,
   ASan/UBSan ciblés verts. L’hypothèse initiale bitmap=8 octets échoue sous GCC :
   refus conservé, test réparé par allocation indépendante d’un bitmap PMR identique
   en taille. Les deux folds doivent égaler exactement ce contrôle puis libérer
   leur mémoire :8 octets Linux,4 Windows. Aucun garde de production assoupli.
3. **Diagnostics natifs** : deux scènes réellement rejouées par stratégie,
   12 aller et24 aller transformé. Historique en mots :33/46 triangles ; cache
   positif privé :70/56. Aucun quatrième membre dans ces quatre exécutions.
   Tous les champs non temporels reproduisent exactement les binaires sans
   instrumentation. Les compteurs privés sont hors qualification mémoire process
   et temps ; ces nombres sont une corrélation, pas une preuve de causalité.
4. **Anciens contrats et architecture** : CBS11 passe avec la nouvelle fixture ;
   deux unités strictes, fonctions nouvelles≤17. Bibliothèque et headless main
   byte-identiques avant/après. Aucun comportement, ABI, Java ou pool de production
   modifié ; parité/Recast/Studio réel et contrôles de timing du lot2c63 restent
   leurs preuves datées, sans nouvelle campagne globale. Contrats/policies et
   composition restent séparés. Aucun dossier propriétaire devenu vide.

![Borne entière, permutations et comptages natifs](greedy-loss.png)

Prochaine action : comparer les bornes globales des mêmes états natifs, puis
protéger la borne complète avant toute extension de sélection ; une comparaison
locale seule ne suffit pas. Huit catalogues24 restent au million de contrôles,
onze tickets ouverts, Ground/GPU/streaming et ARCH-001 transversal non conclus.
Archive CRC/SHA par entrée vérifiée ; sources, commandes, scènes et refus retenus.
