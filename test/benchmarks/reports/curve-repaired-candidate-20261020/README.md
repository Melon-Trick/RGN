# Candidats de courbe non certifiés — diagnostic et ablations

20 octobre 2026, PLAN-001 / KIN-001 / ARCH-001. Base livrée `f42a2b43`.
**Expériences privées, aucune modification native intégrée par ce rapport.**
Les neuf grands refus Ground restent ouverts ; aucune case de `remaining` close.

## 1. Observation transparente de la limite courante

Le témoin sériel emploie le SDK corrigé et le noyau LPA*/D* Lite partagé,
avec une vue implicite privée. Un premier membre termine, le suivant atteint
le plafond cumulé de 8 192 pas. L'observateur délègue chaque requête de fitting
exactement une fois au support initial ; aucune géométrie, permission ou quota
n'est changé. Après retrait des quatre champs diagnostiques, **tout le résultat
est identique**, préfixes, compteurs et refus compris.

Le second fit renvoie `noCollisionFreeCurve` : 413 requêtes typées, 363 permissions
et 50 refus géométriques, sans refus de ressource/exécution/inconnu. Son passage
final sur la proposition initiale rencontre onze sondes ponctuelles, dont trois
refusées au rayon d'inflation nul. Ce sont des refus du support conservateur,
pas une preuve indépendante de pénétration physique. Le budget de prévision est
ensuite dépensé par le suivi de la route discrète conservée après l'échec du fit.

## 2. Dernier candidat réparé : témoin positif et régression

Une substitution isolée du propriétaire de trajectoire certifie le **dernier
état déjà réparé**, après épuisement des mêmes réparations et absence de courbe
admise. Tout le reste du SDK reste identique ; aucun nouveau moteur n'est copié.
L'ordre diagnostique 42 → 55 → 58 termine les trois prévisions : 5 293/8 192 pas
cumulés, fin virtuelle 54,383336 s sous l'horizon initial de 60 s. Ces indices
identifient la fixture ; aucune branche de production ne les consulte.

L'audit natif exact vérifie 2 016 paires initiales au repos et **64 764 intervalles
mobile/attente**, chacun contre les 63 autres corps. Les traces préparées et
rejouées sont strictement identiques ; rayons physiques, repos initial/final et
positions des corps garés sont conservés. Il n'y a aucune publication collective.

Cette substitution seule est **rejetée** : l'ancien contrat analytique échoue
sur 4 464 observations. Elle change la proposition initiale que le lot précédent
certifiait déjà. Le premier lancement du contrôle ne trouvait plus un objet
temporaire : son erreur de lien est conservée, puis la fixture est recompilée
avant la vraie régression fonctionnelle (sortie 1).

## 3. Conserver les deux états sans rejouer les réparations

Une seconde ablation conserve d'abord tous les incumbents historiques, puis
certifie la proposition initiale ; seulement après son échec géométrique, elle
certifie le dernier état déjà réparé. Une capture unique des positions/facteurs
de tangente est admise au ledger existant, sans lissage ou réparation réarmé,
ni remboursement de crédit. Pour N nœuds : capture/restauration O(N), mémoire
auxiliaire O(N), libérée avant retour. Le coût des certificats reste celui du
noyau partagé, séparé des oracles/allocations/destructions. Pas de gain CPU annoncé.

Cette ablation conserve les **72 courbes initiales et 72 incumbents** du contrat
existant, ainsi que ses 3 120 propriétés linéaires et refus historiques. Elle
termine aussi les trois prévisions, avec les mêmes 5 293 crédits et 64 764 audits
exacts. Cela établit une piste de correction commune ; aucun passage global
Studio, C/Java, mémoire, performance ou architecture n'est déduit de ce test ciblé.

La prochaine intégration doit porter un contrat de capture/restauration explicite,
une régression transformée où seule la courbe réparée est certifiable, les refus
de ledger/source/exécution, puis les consommateurs et benchmarks historiques.
Après cela restent la sélection générique d'ordre/dépendances, les alternatives
spatiales et la transaction de continuation/publication sous permissions explicites.
Les 55 504 octets retenus du témoin excluent le ledger vivant initial, les JSON
d'audit et les pics temporaires : aucune admission globale n'est qualifiée.

```sh
python test/benchmarks/reports/curve-repaired-candidate-20261020/verify.py
```

Le vérificateur contrôle les sources/recettes gelées, résultats, refus et identités
retenus ; il ne réexécute pas les SDK ni l'audit natif. L'archive conserve les
producteurs et commandes locales, les clients/vues privés, les entrées projetées
exactes consommées par le client et leurs empreintes brutes. Les sources de
production sont celles de `f42a2b43`, inchangées par ces expériences. Les passes
76/OS, Java/publication, benchmarks et profils du [lot livré](../curve-incumbent-certificate-20261020/README.md)
ne qualifient pas les deux ablations.
