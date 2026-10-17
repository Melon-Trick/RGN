# Publication des intentions stationnaires — 17–18 octobre 2026

Campagne commencée le 17 et livrée le 18 octobre, heure de Paris.

Le contrat public `AvoidanceMotionIntent` déclare qu’un contrôleur nul promet
une occupation stationnaire. Une proposition réactive pouvait pourtant déplacer
ce participant : sa préférence nulle ne déclenchait aucune récupération, et
la publication commune ne vérifiait pas la vitesse proposée.

La sonde native a observé une vitesse `(3,40044e-5, -5,21822e-6, 0)` m/s et une
accélération non nulle sur un voisin déclaré stationnaire. Ce défaut est réel,
mais ne constitue pas l’explication des blocages de progression restants.

La détection demande maintenant une prévision certifiée pour cette proposition.
La frontière commune de publication revalide l’intention stationnaire et refuse
une commande non nulle, y compris après refus de prévision ou réutilisation.
Aucun écrêtage de vitesse, rayon réduit, seuil élargi, quota/défaut/ABI modifié.

![Observations natives avant/après, échelles identiques](terminals.png)

La figure montre les mêmes 38 événements et 58 fins observées au repos par rôle ;
les six autres acteurs restent non terminés sous 3 600 pas. Les traits sont
les trajectoires et les points les positions finales : turquoise sans alerte,
rouge avec alerte conservée, orange non terminé ; pointillés gris pour les régions
finales. Ce rejeu ne comprend pas la continuation privée de guidance.

Le helper réutilise la validation native ; les consommateurs ne sélectionnent
pas un nouvel algorithme. Coût local ajouté O(1) par source, O(n) sur les parcours
existants et O(1) mémoire auxiliaire, n étant le nombre de sources. Les callbacks,
le support, les allocations et les prévisions conservent leurs propres coûts.
Il s’agit d’un correctif de contrat, sans gain CPU revendiqué.

| Catégorie | Preuve et portée |
| --- | --- |
| Rouge/vert | 72 variantes permanentes : deux stratégies, trois échelles, trois axes, deux ordres, réussite/refus au quota ; deux contrôles directs de publication. Échec reproduit sur le SDK précédent. Contrats physiques complets GCC13/Clang22 passants après correction. |
| Revue | Quatre unités strictes qualifiées par les exécutions retenues ; publication cognitive 15, nouveau helper 3, détection 16, fixture 12/4/15. ASan/UBSan sur les deux unités modifiées et leurs fixtures ; le reste du SDK est non instrumenté. |
| Consommateurs | Campagne Windows 58/58 et FFM/publication avant extraction équivalente du helper ; quatre contrats Windows finaux et FFM/publication passants. Recast édité et deux sens inclus dans la campagne 58. Aucun lancement GUI interactif. |
| Historiques | 31 replays Linux passants : matrice 27 inchangée et quatre observations de 3 600 pas ; gardes individuels, audit balayé et égalité de tous les champs hors chronométrage. Les verdicts en échec restent conservés. |
| Ressources / sonde | 20 des 21 benchmarks byte-identiques : preuves précédentes réutilisées par identité et arguments ; avoidance seul remesuré : 70,089→73,806 ms, contrôle stable et non-régression ; aucun gain CPU. Refus streaming au plafond de 320 ms conservé. Sonde native finale rejouée avec le SDK livré : trois admissions supplémentaires seulement, continuation privée, sans intégration ni clôture du scénario original. |

Les cinq catégories sont bornées. Les corps mixtes/inclinés, les topologies à
huit C/Java et la physique hôte restent à qualifier. PLAN-001, ARCH-001 et REG-002
restent ouverts ; les huit grands optimums CBS exacts restent hors critères de
clôture selon la décision acceptée.

La prochaine action Ground est d’admettre une guidance spatiale collective sous
les contrats de route, de publication et de budget. Le graphe de candidats fini
ne prouve aucune impossibilité quand une route manque. Les trois contournements
privés réussis ne qualifient pas six arrivées, ni le scénario sous son horizon
historique : le verdict original reste `failed`.

[Qualification précédente et refus streaming](../controller-shared-snapshot-20261017/README.md).
Le premier scope final a été refusé car le préfixe des noms CTest était doublé
dans la politique locale ; ce refus reste archivé. La sélection corrigée
exécute les quatre contrats attendus, sans modification du catalogue natif.

Les sources, commandes et mesures sont conservées dans `evidence.tar.xz`, avec
empreintes par membre dans `evidence-index.json` ; les SDK gelés restent sous
Linux et sont identifiés dans `qualification.json`.
