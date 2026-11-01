# Propositions d’actionnement sous les portes communes

1er novembre 2026, ARCH-001/KIN-001 ; parent `5c347dda1`.

Le driver peut recevoir une proposition facultative de son fournisseur de rollout
quand sa recherche contrainte a échoué. Le fournisseur calcule depuis la même
source immuable ; il ne fait ni intégration cachée ni application. Les résultats
typés distinguent capacité absente, proposition indisponible et contrôle proposé.
L’adaptateur historique de modèle conserve la capacité absente par défaut.

Une proposition disponible repasse par l’objectif, les limites natives et la
contrainte additionnelle existants. Seule une évaluation admissible peut remplacer
la sélection refusée ; la dernière évaluation immédiate reste indépendante.
Les fits déjà acceptés ne sollicitent jamais ce port. Les erreurs originales
propagent sans relance ; aucun budget, horizon, réglage ou ABI public ne change.

Le contrat reste possédé par Motion : Intent est la cible ; Candidate le contrôle
privé ; Certificate les vérifications réelles. Admission et ExecutionAuthority
restent chez leurs propriétaires. Le calcul facultatif constitue une capacité du
fournisseur existant, sans registre global, autorité supplémentaire ni dépendance
du moteur vers Lab. Il ne promet aucune arrivée ou capacité physique publique.

Sur Windows et Linux, les quatre seuls contrats directs `motion-model-api`, `driven-motion`,
`driven-motion-api` et `movement-controller` passent. Leurs anciennes sorties sont
exactes face aux preuves conservées dans `control-objective-20261101`, en retirant
seulement la nouvelle ligne de test. Six variantes (trois échelles, deux sens),
cinq catégories : capacité, proposition évaluée, portes natives/additionnelles,
erreurs/travail et ownership/préservation des succès. Huit revues stricte/cognitive
sur les quatre fichiers natifs passent ; leurs hashes correspondent aux inputs
compilés et testés. Voir [la qualification](qualification.json) et les sorties
retenues ici. L’implémentation physique Lab et ses parcours restent séparés.

Coût propre ajouté borné : O(1) en temps de composition et stockage local,
au plus un calcul facultatif et une évaluation supplémentaire après refus.
Les intégrations gardent leurs crédits cumulatifs ; arithmétique, callbacks,
allocation, verrouillage et destruction des fournisseurs gardent leurs coûts.
Aucun gain CPU, totalité de projet ou fermeture de ticket n’est déduit.
