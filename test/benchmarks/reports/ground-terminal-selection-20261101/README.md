# Conserver un arrêt entièrement certifié déjà observé

1er novembre 2026, ARCH-001/KIN-001 ; parent `4638ec161`.
Correctif du préparateur privé Lab, aucune nouvelle famille ou API physique.

Le sélecteur numérique minimise la distance finale parmi les commandes dont
la dynamique et le support sont admissibles. Son meilleur endpoint peut encore
avoir une vitesse résiduelle : il refuse alors le certificat terminal, même
si un autre échantillon a déjà satisfait le repos exact dans le rayon du but.
Le préparateur perdait cet échantillon et retournait un refus évitable.

Le propriétaire `prepareGroundTerminal` conserve maintenant le contrôle de
coût minimal parmi les échantillons entièrement certifiés, premier en cas
d’égalité. La recherche numérique et son ordre sont inchangés. Si le choix
historique passe son évaluation indépendante, il reste inchangé. Sinon, le
contrôle mémorisé est sélectionné et rejoué une fois sur la même capture :
seul ce nouveau certificat est retourné. Un refus ou une exception reste
factuel, sans résurrection de l’ancien certificat, renouvellement ou refund.

Il s’agit de sélection avant Admission, sans application physique ni retry
d’exécution. Le candidat possède ses commandes ; continuation, dynamique,
support, source, quotas, Admission et autorité World gardent leurs contrats.
Les consommateurs dépendent toujours des concepts de branche/séquence ; aucune
branche par identité de scène, nouvel owner global ou hiérarchie n’est ajoutée.
La revue SOLID porte sur ce préparateur, sa fixture substituable et ses tests.
Les cinq contrats et les parités publiques restent inchangés ; aucune capacité
publique de parking/contact n’est déduite de cette correction privée.

## Validation bornée

- Rouge Windows : compilation réussie, nouveau contrat en échec sur la perte
  de l’échantillon certifié. Un premier défaut de compilation de la fixture
  est conservé séparément ; il ne constitue pas la preuve rouge comportementale.
- Six variantes, trois échelles et deux sens, cinq catégories : préférence du
  certificat complet, choix historique déjà certifié, refus sans échantillon
  complet, épuisement des crédits et exception après premier candidat viable.
  Le dernier contrôle effectivement rejoué doit être celui du résultat ; les
  opérations de toutes les évaluations restent cumulées. Le backend scripté
  isole la sélection et ne prétend pas simuler la physique des contacts.
  La séquence opaque historique est maintenant non assignable, mais reste
  copiable et conforme au même concept : la sélection et son replay fonctionnent
  aussi avec cette implémentation, sans renforcer les préconditions du contrat.
- Un seul CTest `rgn.lab-physics-branch` par OS sur les sources finales ; toutes
  ses anciennes sorties sont exactes après retrait de la seule nouvelle ligne
  de compte rendu. Les parcours physiques et tests de substitution antérieurs
  qu’il contient restent actifs. Pas de campagne Engine/Java/Studio implicite.
- Quatre seuls parcours directs par OS : `barrier-linear-2`,
  `barrier-natural-9`, `flat-linear-0`, `barrier-linear-5`. Sorties métriques,
  prédictions, CSV et crédits sont identiques à la référence `ec5b8cb9c`.
  Les deux premiers refusent toujours en préparation terminale ; les deux
  autres terminent leurs allers-retours. Aucun progrès de48/48 revendiqué.
- Format et six revues stricte/cognitive des trois unités passent. Les erreurs
  initiales d’includes de fixture et leurs réparations restent conservées.

Pour N pas et E évaluations de recherche, O(E*N) orchestrations de replay,
plus au maximum deux évaluations finales complètes ; la seconde n’existe que
si le choix historique refuse et qu’un contrôle entièrement certifié a été
observé. D champs de contrôle : O(D) comparaison/copie par amélioration,
O(D) mémoire locale supplémentaire, aucune histoire ou allocation retenue.
Backend, callbacks de support, restauration, allocation, diagnostics et
destruction ont leurs coûts propres. Les budgets gardent leur plafond ; un
coût supplémentaire peut donc refuser explicitement. Ce correctif n’est pas
une optimisation et aucun gain CPU/asymptotique n’est annoncé.

## Essai de commande de repos écarté

La sonde initiale, ensuite entièrement retirée, compte les certificats complets
pendant les recherches. Dans les deux captures encore refusées, aucun de ces
certificats n’existait : cette correction ne les résout donc pas directement.

Une seconde sonde remplace temporairement la seule consigne de repos par
l’équilibre libre dérivé des masses, gravité et amortissement capturés, sans
changer les limites ni les72 pas. Elle révèle la perte d’échantillons certifiés,
mais régresse un parcours historique : essai non livré. La formule libre ne
certifie pas les contacts ou l’arrondi. De plus, l’adaptateur actuel réactive
sur une consigne non nulle ; la source Jolt livrée réinitialise alors le timer
de sommeil même pour un corps déjà actif. Aucun changement du sommeil ou de
l’actionnement n’est inclus ici. L’[ordre gravité/amortissement Jolt](https://jrouwe.github.io/JoltPhysicsDocs/5.6.0/_motion_properties_8inl_source.html)
corrobore le modèle libre ; les sources vendoriées utilisées restent la référence
pour le backend du test. Ces faits ne justifient pas d’assimiler une consigne
compensée à un arrêt réellement observé.

Les essais rejetés, leurs sources temporaires, commandes et sorties sont dans
l’archive ; aucun diagnostic temporaire ni commande de repos alternative ne
subsiste dans les sources. [Qualification](qualification.json),
[index vérifié](archive.json), [stockage](storage.json).
Arbres configurés réutilisés, aucune copie de SDK/binaire, scratch archivé et
vérifié avant retrait. Aucune clôture globale : compteur128/222 inchangé.
Suite : préparer un arrêt vérifiable depuis les deux sources restantes, sans
élargir les plafonds ni relâcher le repos exact ; dense, perturbations, autres
corps et composition physique publique restent ouverts.
