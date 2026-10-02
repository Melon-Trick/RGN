# PLAN-001 — Réutiliser les destinations pendant l’affectation

Base `8f60c4de`, Windows ARM64 Release. L’évaluation des coûts est extraite dans
`runner_formation_costs.cpp`. Elle traite chaque place avant de changer de destination :
un seul contexte retenu temporaire, avec compatibilité native de profil, politiques,
algorithme et budget ; aucun partage des prévisions physiques entre agents.
Les terrains Ground distincts restent séparés. Les résultats gardent leur indexation
agent/place. Pas de nouvelle option publique ni modification du noyau ou des bindings.

Six membres et six places compatibles utilisent six contextes puis trente requêtes
réutilisées, au lieu de trente-six initialisations indépendantes. Les profils de
vitesse alternés refusent le partage et conservent trente-six contextes distincts.
Le JSON expose `routing_cold_queries` / `routing_warm_queries` pour cette évaluation.

## Preuves

- Huit scènes : Ground/Volume, LPA*, D* Lite et champ partagé, capacités mixtes et retour.
  Les 48 acteurs arrivent ; oracle indépendant de corps balayés et contrôles natifs.
  Les matrices de coûts, affectations et toutes les positions sont identiques à la référence.
- Les nouveaux groupes Ground de 12 et 24 arrivent aussi, sans dépasser leurs budgets.
- Le scope `formation-routing` conserve les nouveaux replays et les anciens contrats
  de formations/CBS ; les consommateurs `editor-actors` passent également.
- Trois unités clang-tidy vérifiées ; zéro nouveau groupe de duplication substantiel,
  zéro nouveau fichier en erreur de parsing. Les 213 erreurs antérieures restent visibles.

Comparatif par le framework de régression, huit alternances et contrôle de référence,
politique historique inchangée (10 %, 5 ms). Empreinte fonctionnelle identique :

| Préparation de la formation Volume à six membres | Médiane |
| --- | ---: |
| Référence | 3 208,63 ms |
| Candidat | 1 450,26 ms |
| Contrôle de référence | 3 160,34 ms |

Réduction mesurée **54,8 %**, spécifique à cette charge. Le temps global du runner et
le timer interne passent leurs contrôles. Le premier lancement du protocole avait
un format de métrique invalide ; son journal est conservé, sans résultat temporel utilisé.

## Limites révélées

Les nouvelles formations Volume à 12 et 24 sont refusées **avant CBS** : la publication
des routes finales dépasse le budget original de 128 Mio au septième membre. Chaque
nouvelle destination recapture le graphe du même monde ; la copie native à topologie
partagée existe mais ce consommateur ne la réutilise pas encore. Les variantes avec
catalogues de routes échouent au même endroit. Elles ne prouvent aucune limite du
solveur CBS lui-même. Corriger ce raccord est la prochaine tranche.

Les trois anciennes foules de 64 membres restent refusées avec CBS ; l’affectation
de places les fait avancer jusqu’à l’admission des horaires sans les résoudre.
Ces variantes ne remplacent pas les neuf échecs historiques d’évitement seul.
Les quatre lots PLAN-001 restent ouverts. `physics=not_simulated` distingue les
contrôles natifs d’une simulation physique hôte externe.

## Rejouer

```sh
python tools/test/development.py --scope formation-routing
```

`validation.zip` conserve les replays, références, comparatifs, refus et journaux.
Les scripts de mesure et leurs commandes sont inclus. Aucun délai, budget,
seuil de collision ni critère d’arrivée historique n’a été augmenté.
