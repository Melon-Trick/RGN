# CBS : deux choix de témoins rejetés

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `b98ca228`.
Le premier essai sélectionne le segment réel à partir du premier contact des
cordes globales ; le second conserve le sondage canonique mais rend le point
de rapprochement maximal du segment réel au consommateur de témoins.
Chaque certificat provient toujours d’un vrai segment ; un sondage manqué
reprend la recherche complète du premier contact. Le cache de premiers
contacts ne reçoit jamais un témoin tardif. **Aucun candidat intégré.**

## Quatre catégories

1. **Contrats candidats** : 5 184 cas non uniformes chacun, deux politiques,
   échelles/horloges/tailles/délais/holds/ordre variés ; existence et premier
   contact comparés à toutes les paires de segments. 817 344 paires par essai
   conservent exactement les bits du premier contact après extraction du kernel
   commun. Huit préfixes de quotas par essai, refus propagés. Les visites isolées
   baissent dans 24 cas pour l’entrée, restent égales dans tous les cas centrés.
   Ces cas finis ne constituent pas une garantie universelle.
2. **Anciens consommateurs et tests retenus** : cinq consommateurs natifs par
   essai (optima fixes/catalogues/larges, Engine, huit catalogues physiques)
   passent. Sur main, les 5 184 cas communs vérifient désormais aussi les témoins,
   leur présence et l’absence de résultat avant le premier contact ; 144
   préfixes budget/annulation, trois échelles, deux horloges et deux ordres.
   CBS 11/11, sortie native complète retenue, lint strict d’une unité.
3. **Studio/ressources** : dix scènes par essai, routes/coûts/statuts/arrivées
   et audits de sécurité exactement conservés. Entrée : deux 12 **+139 805 /
   +133 163 contrôles**, environ **+19,85 % / +81,21 %**, dix gardes mémoire
   passent mais les huit 24 explorent moins d’états, toujours zéro arrivée.
   Centré : deux 12 **−318 / −205 contrôles** (−0,05 % / −0,13 %), états
   inchangés ; neuf gardes mémoire passent, retour transformé **+5 368 octets**
   (5 617 432 → 5 622 800), candidat rejeté. Tous les huit 24 restent refusés
   à 1 000 000 contrôles. La baisse du pic des cas bloqués ne prouve pas un progrès.
4. **Architecture/isolation/conventions** : contrats purs de sondage/feuille,
   implémentations distinctes, kernels de clipping/quadratique partagés,
   orchestration et budgets conservés, aucune nouvelle allocation ou identité
   publique. Objets CBS isolés dans des copies, production sources/lib/runner
   SHA inchangés. Le header partagé n’a pas fait l’objet d’une qualification
   complète de bibliothèque : candidats rejetés avant cette étape. Java/RGN/
   IDE/diff vérifiés ; aucun dossier source devenu vide, aucun source retiré.
   Pas de qualification CPU, C/Java/publication ou globale des candidats.

![Différences mesurées, deux essais rejetés](witness-deltas.png)

Orange : entrée ; bleu : centré. Axes communs aux deux politiques, contrôles
et mémoire distincts. Zéro = valeur de référence. Une sécurité d’agents
immobiles ne qualifie pas leurs arrivées. Physique hôte not_simulated.
Prochaine action : mesurer le bénéfice réel de l’enrichissement des délais
voisins avant de choisir une autre politique de témoin/contrainte, garder
le fallback complet, les quotas et les seuils. L’interaction supposée avec
le cache positif reste une hypothèse, pas une attribution mesurée.

## Sondage entrée

| Scène | Contrôles | États | Pic scratch (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 704224 → 844029 | 907 → 907 | 3588096 → 3588096 |
| catalog-12-volume-True | 163975 → 297138 | 53 → 53 | 2824544 → 2824544 |
| catalog-24-volume-False | 1000000 → 1000000 | 371 → 332 | 5861752 → 5773656 |
| catalog-24-volume-True | 1000000 → 1000000 | 198 → 157 | 5548912 → 5420144 |
| catalog-24-volume-False-mixed | 1000000 → 1000000 | 558 → 438 | 6630896 → 6396072 |
| catalog-24-volume-False-order | 1000000 → 1000000 | 369 → 309 | 5832064 → 5724168 |
| catalog-24-volume-False-transform | 1000000 → 1000000 | 361 → 303 | 5741000 → 5630736 |
| catalog-24-volume-True-mixed | 1000000 → 1000000 | 435 → 356 | 6469024 → 6314088 |
| catalog-24-volume-True-order | 1000000 → 1000000 | 214 → 170 | 5590264 → 5463568 |
| catalog-24-volume-True-transform | 1000000 → 1000000 | 234 → 196 | 5617432 → 5504808 |
## Témoin centré

| Scène | Contrôles | États | Pic scratch (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 704224 → 703906 | 907 → 907 | 3588096 → 3588096 |
| catalog-12-volume-True | 163975 → 163770 | 53 → 53 | 2824544 → 2824544 |
| catalog-24-volume-False | 1000000 → 1000000 | 371 → 371 | 5861752 → 5856384 |
| catalog-24-volume-True | 1000000 → 1000000 | 198 → 198 | 5548912 → 5548912 |
| catalog-24-volume-False-mixed | 1000000 → 1000000 | 558 → 558 | 6630896 → 6630896 |
| catalog-24-volume-False-order | 1000000 → 1000000 | 369 → 369 | 5832064 → 5832064 |
| catalog-24-volume-False-transform | 1000000 → 1000000 | 361 → 361 | 5741000 → 5740992 |
| catalog-24-volume-True-mixed | 1000000 → 1000000 | 435 → 435 | 6469024 → 6469024 |
| catalog-24-volume-True-order | 1000000 → 1000000 | 214 → 214 | 5590264 → 5590264 |
| catalog-24-volume-True-transform | 1000000 → 1000000 | 234 → 234 | 5617432 → 5622800 |

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1,
JDK25, CPU ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF.
WSL c738208ce6e18a2b83eb3d1b52e892d73479ad5f synchronisé. Producteurs,
overlays, scènes, logs et reçus dans [evidence.zip](evidence.zip) :
**188 entrées**, **2290155 octets**, SHA-256
`cf0a04dce38fe3d8afa916db1dbed1c74f47f561f39596094f6d6f8015cdd9e6` ; archive relue. [Manifest](manifest.json),
[mesures](summary.json), [gardes](guards.json).
Rejouer sur b98ca228 avec les chemins locaux adaptés, build réutilisé et
rapports vivants sous Linux /tmp. PLAN-001 et ARCH-001 restent ouverts.
