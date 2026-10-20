# Propriétaire Java de la préparation — 20 octobre 2026

Le transport existant `NativeMovementPreparation` utilise les ports partagés
`execution` et `motion.constraints`. Ces deux arêtes manquaient dans la carte
de `motion.schedule` ; elles sont maintenant explicites. Le graphe reste acyclique,
les dépendances inverses sont refusées. Aucun code Java, algorithme natif, réglage
ou ABI changé ; le garde et ses règles ne sont pas assouplis.

Trois catégories : les deux refus sont reproduits avec la politique et le source
identiques à `edcee23a` ; les 14 contrats de frontières passent, dont le nouveau
cas positif et les deux inversions interdites ; l’audit du dépôt et le garde des
imports passent. La [preuve](qualification.json) conserve la politique complète,
les refus, commandes et empreintes des logs. Les campagnes natives en cours pour
l’extraction de recherche ne sont pas revendiquées pour ce correctif.

PLAN-001/ARCH-001 restent ouverts. Ce lot ne qualifie ni l’architecture entière
ni la progression des neuf grandes foules Ground.
