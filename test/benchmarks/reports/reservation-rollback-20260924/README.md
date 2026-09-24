# Refus transactionnel d’un pas réservé — PLAN-001

24 septembre 2026, Windows ARM64, Release LLVM/MinGW 20260826.
Base : `cf62872a`, après le lot d’horaires physiques ABI 1.80.

Un pas non appliqué pouvait malgré tout consommer des waypoints, avancer le
curseur de trajectoire ou modifier le diagnostic de progression. La nouvelle
régression échoue avant correction sur `rejected reservation step must not
advance controller progress` ; `validation.zip` conserve ce résultat.

Une transaction privée restaure uniquement cet état mutable après refus ou
exception. Elle ne copie ni chemin ni géométrie et n’alloue pas. La réussite
confirme le nouvel état. L’ABI et la configuration publique restent inchangées.

La régression vérifie trois refus successifs, la prévision strictement identique
avant/après, puis l’admission d’un horaire compatible depuis un corps en
mouvement. La première commande reprise correspond au prochain point prévu,
sans remise à zéro de la vitesse observée.

Validation : **11/11 contrats** mouvement/Engine/Studio, dont les deux replays
Recast initial/édité et aller/retour ; suite Java FFM complète acceptée ;
clang-tidy accepté sur les deux unités modifiées. La reconstruction complète
passe. Le premier diagnostic lint sur les opérations de déplacement RAII a été
corrigé par leur suppression explicite et reste conservé.

Les trois comparaisons bornées `navigation-engine`, `path-following`,
`trajectory` passent avec les contrôles référence du framework, huit paires,
aux seuils inchangés. Ce diagnostic ne relance ni ne remplace la campagne
globale interrompue du lot précédent. Ces anciens benchmarks n’isolent pas le
coût du rollback lui-même.

`execution.png`, inspectée, vient des 152 commandes natives conservées dans le
CSV : commandes acceptées identiques à la référence jusqu’au repos. Le temps
affiché est celui de cette exécution, sans revendication de gain.

**Limite :** ce correctif rend le pas local transactionnel. Engine garde son
échec explicite suivi d’une nouvelle navigation. La récupération automatique
du groupe, le freinage d’urgence, les actions et modèles dynamiques ne sont pas
livrés ici et restent dans `remaining.md`.
