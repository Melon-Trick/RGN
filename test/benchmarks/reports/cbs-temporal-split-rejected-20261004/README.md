# CBS : subdivision temporelle rejetée

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `eb6c19a3`.
La politique divise le plus grand intervalle temporel au lieu du plus grand
nombre de segments ; égalités/non-finis gardent le choix canonique. Contrat
pur explicite, politiques séparées, composition et kernel récursif commun.
Elle ne certifie aucun contact/rejet : oracle continu, bounds, waits/holds,
charges et pool restent partagés. Candidat dans un seul objet isolé.
**Aucune politique candidate intégrée**, aucun quota/seuil relâché.

## Quatre catégories

1. **Contrat et oracle** : 5 184 cas non uniformes, les deux politiques
   comparées entre elles et à l’énumération indépendante de toutes les paires
   de segments. Trois tailles/échelles, temps translatés, seeds, deux sens,
   attentes/départs/holds ; premier contact exact entre politiques et conforme
   à l’oracle. Contrats historiques d’index/projections/cache/enrichissement
   passent. Visites en baisse dans 1 794 cas, hausse dans 804, égales dans 2 586.
2. **Anciens consommateurs et corpus retenu** : cinq consommateurs natifs,
   optima fixes/catalogues/larges, Engine et huit catalogues physiques passent.
   Le corpus commun permanent ajoute 5 184 cas avec un autre ordre de génération
   des points, les mêmes axes et l’oracle quadratique ; 11/11 contrats CBS
   courants passent, pas de copie du parcours candidat dans la production.
3. **Studio/ressources** : dix replays ; champs fonctionnels/routes/coûts/
   arrivées exacts, dix gardes scratch passent, sept pics baissent et trois égaux.
   Mais contrôles des deux 12 **718 765 → 730 781**, **169 027 → 174 213**,
   +12 016/+5 186 (**1,67 %/3,07 %**). Aucun des huit 24 ne sort du million,
   zéro arrivée, originaux 354/187 → 345/184 admissions. Le pic plus faible
   accompagne moins d’états explorés : ce compromis est rejeté.
4. **Architecture/isolation/conventions** : contrat de sélection par valeur,
   stratégies dans leurs propres unités, oracle/stockage/budgets communs ;
   sources/runner/lib production SHA inchangés, main/WSL vérifiés. Test retenu
   dans sa fixture propre, lint strict du consommateur, gardes Java/RGN/IDE/diff.
   Les erreurs initiales de cible, cardinalité et lecteur sont retenues puis
   corrigées sans changement de workload/seuil. Pas de comparatif CPU ni
   qualification C/Java/publication du candidat refusé ; aucune conformité globale.

| Scène | Contrôles | Admissions | Pic scratch (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 718765 → 730781 | 907 → 907 | 3719168 → 3719168 |
| catalog-12-volume-True | 169027 → 174213 | 53 → 53 | 2955616 → 2955616 |
| catalog-24-volume-False | 1000000 → 1000000 | 354 → 345 | 5962496 → 5936320 |
| catalog-24-volume-True | 1000000 → 1000000 | 187 → 184 | 5643024 → 5632144 |
| catalog-24-volume-False-mixed | 1000000 → 1000000 | 546 → 540 | 6744328 → 6734448 |
| catalog-24-volume-False-order | 1000000 → 1000000 | 355 → 340 | 5941136 → 5917368 |
| catalog-24-volume-False-transform | 1000000 → 1000000 | 350 → 343 | 5847752 → 5823128 |
| catalog-24-volume-True-mixed | 1000000 → 1000000 | 424 → 424 | 6576320 → 6576320 |
| catalog-24-volume-True-order | 1000000 → 1000000 | 201 → 194 | 5687216 → 5673320 |
| catalog-24-volume-True-transform | 1000000 → 1000000 | 216 → 212 | 5702976 → 5700720 |

![Mémoire mesurée, essai rejeté pour travail supplémentaire](resource-deltas.png)

Vert : baisse ou égalité du pic scratch, axe commun. Ce graphe ne qualifie
ni la progression des 24 ni un gain CPU. Physique hôte not_simulated.
Prochaine expérience : réduire conservativement les plages à leur fenêtre
temporelle commune sous contrat, choix par nombre de segments, oracle exact
et budgets inchangés. PLAN-001/ARCH-001 restent ouverts.

Linux x86_64 Clang22.1.8 Release/libstdc++13, CPU, JDK25 ; WSL
c738208ce6e18a2b83eb3d1b52e892d73479ad5f. Rapports Linux puis copie terminée.
[evidence.zip](evidence.zip) : **115 entrées**, **1364615
octets**, SHA-256 `3bfc47636233b7943db5bf8796bbf1d78fcd78b67e5493b72fb2df480671a754` ; ZIP relu. [Manifest](manifest.json),
[mesures](summary.json), [gardes](guards.json). Producteurs/sources/scènes/logs
retenus ; extraire sur eb6c19a3 et adapter les chemins, réutiliser le build.
