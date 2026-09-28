# PLAN-001 — reprise des champs Studio, 28 septembre 2026

La reconstruction Studio conserve les coûts/frontières réparables dans une copie
indépendante créée par le worker. Elle remplace la capture de terrain, puis
contrôle les nouveaux chemins. Les agents compatibles partagent un contexte ;
les anciens calculs restent intacts. La copie est exposée en C++, C et Java,
avec les origines exactes des directions du champ (ABI 1.112, 515 fonctions).
[Contrat et utilisation](../../../../docs/incremental_routes.md).

## Validation

| Contrôle | Résultat |
| --- | --- |
| Windows natif | 239/239, anciens contrats et corpus Recast inclus ; compilation 71 s, tests 366 s |
| Python | 62/62 tests des outils ; deux régressions du renderer passent séparément |
| Java/publication | Une erreur de nom de constante Vec3 a arrêté la première campagne Java ; corrigée, puis cinq contrôles ABI et la suite Java/publication passent en 33 s |
| Studio | 40 replays physiques Ground/Volume, deux sens, terrains originaux/modifiés et deux algorithmes avec/sans champ ; arrivée sans collision |
| Reprise | Copie indépendante, coûts réutilisés, partage entre deux agents, quotas modifiés respectés et source intacte après refus |
| Consommateurs | 34/34 tests Studio après ajout de la densité ; dernier contrôle incrémental passe après raccourcissement du libellé |
| GUI/headless | Deux captures natives à t=0 ; rapports exactement identiques hors temps de calcul, champs partagés exportés une seule fois |
| Minimal | 2/2 contrats de copie Volume et Surface, Ground désactivé |
| Qualité | 16 unités clang-tidy propres ; trois mêmes clones d'imports Java que le lot précédent, aucun nouveau clone ; le seuil zéro reste refusé |
| Performance | Advanced-runtime, runtime-scalability et navigation-engine : huit alternances contre `209a4af3`, trois passages aux seuils inchangés |

Le premier rapport global reste marqué en échec à cause de la compilation Java.
Les résultats natifs sont complets ; la validation Java corrigée est conservée
séparément. Les comparatifs historiques ne mesurent pas un gain de la nouvelle
copie et ne résolvent pas la dette d'horloge REG-002.

Les contrôles de copie conservent aussi une frontière interrompue par le quota
d'expansions : achever ou vider sa copie ne fait pas avancer l'original. Les
captures immuables restent partagées ; le graphe mutable et le solveur sont copiés.
Les handles Java restent propriétaires indépendants. Le layout C `BtsFlowEntry`
reste inchangé ; les positions utilisent une lecture séparée et bornée.

## Rendu vérifié

Le calque **Champ** affiche les directions natives déjà calculées. La densité est
réglable et sauvegardée, avec un filtre d'agent et le budget global de rendu.
Les premières flèches en vol masquaient le terrain : la capture avant réduction
est conservée dans l'archive. Les champs ne sont pas des commandes physiques.

![Champ Ground dans Studio](gui-ground.png)
![Champ de vol dans Studio](gui-flight.png)
![Coûts Ground du champ natif](field-ground.png)

## Limites et suites

PLAN-001 reste ouvert. La copie prend O(V+E) et ajoute temporairement une seconde
représentation mutable. Le ledger mémoire global, les volumes fins massifs et les
mesures de foule restent à compléter. Surface conserve son contrat de point ;
ce lot ne fournit pas de locomotion corporelle Surface dans Studio. Le calque
affiche le champ courant, pas une reconstruction historique dans la timeline.

Les formations maintenues en mouvement, les alternatives après conflit, CBS sur
trajectoires physiques, les limites des actions réservées et le backend GPU
profilé restent suivis dans remaining.md. Aucun ticket global n'est clos.

`evidence.tar.xz` contient les rapports, logs, scripts, scènes, captures et sources
du lot. `manifest.json` retient leurs SHA-256 ; le fichier utilisateur
`port-montagne-2.json` n'est ni modifié ni inclus.
