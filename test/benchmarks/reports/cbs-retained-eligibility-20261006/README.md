# Éligibilité CBS et topologie des identités courantes

PLAN-001 / ARCH-001, 6 octobre 2026, référence `0b38e36b`.
Diagnostic privé sous contrat const/noexcept, politiques possédées/injectées ;
le décorateur retourne exactement la décision de la politique historique.
Identités complètes positives actuelles et sous-ensemble de l'historique en mots
copiés uniquement comme métadonnées :aucun coût, oracle, crédit, admission,
allocation PMR ou état modifié. Le sink possède8 192 lignes préallouées avant le
verrou ; reporter séparé après verrou/scratch. Capacité/troncature explicites.
Ce stockage hors PMR ne qualifie ni mémoire totale ni CPU.

## Quatre catégories bornées

1. **Ports et ownership** :quatre catégories de contrat, deux layouts56/64,
   source non copiable empruntée, décisions true/false et snapshots exacts,
   travail payé6/pool unique2 048 inchangés, mémoire libérée,0/64/65 et trois
   refus structurels/saturation. Clang22/GCC13 mêmes résultats et ASan/UBSan.
   Deux unités strictes passent ; premier refus d'includes et réserve du test
   conservé, code natif diagnostic et binaires n'ont pas changé après replays.
2. **Topologie indépendante** :1 024 graphes finis à cinq acteurs comparés à
   fermeture transitive, coloration exhaustive et triangles indépendants ;
   120 permutations, bords0/1/64. Cycle carré bipartite et cycle impair sans
   triangle distingués ; aucune conclusion numérique tirée de ces propriétés.
3. **Replays historiques** :cinq scènes12/24 dans les deux sens et24 aller
   transformé, tous les champs non temporels/travail/scratch identiques.
   1 840 décisions817/53/392/213/365, aucune troncature/identité invalide ;
   les107 graphes payés sont exactement ceux du diagnostic précédent.
   Bibliothèque/headless de production SHA inchangés ; deux12 arrivent,
   trois24 restent au million. Aucun nouveau scope Java/ABI/route nécessaire.
4. **Décisions observées** :113 sélections et1 727 déclins ;1 176 déclins ont
   au moins une identité positive courante absente de l'historique en mots.
   Onze déclins comportent une composante cyclique sans triangle :cinq24 aller,
   six24 aller transformé ; aucune sur les deux12 ou24 retour. Ces composantes
   observées sont bipartites. Les autres graphes comportent aussi des forêts et
   triangles :ce rapport ne qualifie aucun déclenchement plus large.

![Ressources natives inchangées](resources.png)

Vert=égalité/baisse, rouge=hausse ; les cinq écarts sont zéro, axes/quotas communs.
Le statut au quota ne représente ni faisabilité ni arrivée. Les métadonnées
positives seules ne donnent pas les demandes entières actuelles :un éventuel
raffinement devra refaire les observations payées et certifier son objectif.

Prochaine action :essai privé d'une opportunité de composante cyclique sans
triangle, kernel partagé/contrat readonly et choix central, maximum des bornes
complètes conservé. Vérifier d'abord les cinq replays et refuser toute hausse de
travail/scratch avant intégration ; élargir contrats, anciens consommateurs,
parité et timings seulement si le screening passe. Pas d'exception de scène,
de quota augmenté, de mode/ABI/Java ni de ticket clos.
