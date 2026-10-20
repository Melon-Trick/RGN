# Préfixes physiques et sélection à la préparation

Diagnostic du 20 octobre 2026, référence livrée `3ce39f91`.
**Aucun des 23 prototypes n’est intégré.** Le code livré reste qualifié à
[47 suivis isolés sur 50](../ground-prediction-gate-20261020/README.md).
Les trois refus isolés et les neuf grands refus locaux restent ouverts.

## 1. Cadre figé

23 variantes exécutent chacune les mêmes 50 suivis isolés et l’ancienne descente
Recast : **1 150 suivis et 23 replays Recast**. Les propositions restent natives ;
aucune scène, aucun corps, aucun plafond ni seuil de collision n’est modifié.
Le SDK GCC13 Release complet de référence est identifié par SHA-256
`b7b7498550bbd05612d98f698e20051ffeaaaef0cf4b5e749f5027891583047c`.
Les variantes remplacent une ou deux unités natives avant le lien. Les essais
sur un header inline ne recompilent que les consommateurs du contrôleur ordinaire ;
ils ne qualifient pas le changement de tous ses consommateurs ni les modèles pilotés.
Les commandes, sources privées et sorties natives sont conservées intégralement.

Les variantes restent hors production. Un premier lancement de l’outillage avait
échoué sur une variable Python masquant le dictionnaire du lien ; l’alias a été
corrigé avant les campagnes terminées ci-dessous. Aucun passage natif n’est déduit
de cet échec d’outillage.

## 2. Freinage complet, préfixe fini et coût de progression

| Famille testée | Fins isolées | Recast à 1 800 pas | Observation |
| --- | ---: | --- | --- |
| Arrêt complet exigé dans l’horizon utilisateur | 50/50 | `incomplete` | Vitesse maximale observée 2,7573 m/s au lieu de 3 ; 75,326 m parcourus à 30 s contre 82,264 m pour la référence |
| Préfixe fini de freinage, sans exiger le repos au dernier pas prévu | 50/50 | `incomplete` | Vitesse maximale conservée ; 82,142 m parcourus à 30 s ; cela ne certifie pas un arrêt complet |
| Même préfixe avec l’ancien test d’arrêt terminal | 50/50 | `incomplete` | Aucun rattrapage de la régression Recast |
| Même préfixe avec courbure du suivi observé | 50/50 | `incomplete` | Le ralentissement global reste non livrable |
| Freinage exigé seulement après le refus prédit | 33/50 ou 43/50 | Arrivée conservée | Le contrôle ajouté tardivement perd d’anciennes arrivées |

Ces résultats séparent deux contrats : un horizon fixe de prévision n’est pas
une garantie d’arrêt complet ; imposer ce dernier sans mode explicite change la
progression. La configuration n’a pas été augmentée pour transformer un refus
en succès. La portée des cinquante diagnostics exclut les autres agents mobiles,
la publication propriétaire et la progression collective.

## 3. Autres ablations refusées

Les choix selon visibilité et décélération, le freinage dirigé sur la route,
la courbure réellement demandée, les estimations tenant compte du jerk et les
réserves discrètes donnent de 28 à 47 fins dans leurs configurations testées,
ou perdent Recast. Les essais de courbure réelle utilisent la construction du
cercle de poursuite à partir du vecteur vitesse et de la corde vers la cible ;
la formule planaire correspondante se trouve dans
[le code officiel Nav2](https://api.nav2.org/nav2-humble/html/regulated__pure__pursuit__controller_8cpp_source.html).
Cette correspondance géométrique ne transfère pas les garanties d’un robot
non holonome au modèle RGN. Ces essais ne fournissent aucun correctif qualifié.

Le graphe stationnaire augmenté, utilisé immédiatement au lieu de la première
phase, ne conserve que 32 fins : il ne résout pas les trois refus initiaux et
épuiserait les quotas de certaines anciennes propositions. Ajouter des sommets
ou un port d’acceptation sans consommateur utile ne résout donc pas ce diagnostic.
La matrice détaillée garde les gains **et** pertes individuelles, pas seulement
les totaux. [Matrice](campaign-summary.json).

## 4. Témoin de préparation explicite

Un témoin hors ligne sélectionne des **résultats natifs déjà exécutés** : d’abord
le suivi livré ; uniquement sur son `noPath`, le préfixe de freinage. Il ne
reclasse jamais un refus de quota, stale, annulation ou entrée invalide en succès.
Les deux essais partent des mêmes états et utilisent exactement les mêmes routes,
corps et paramètres ; seul le comportement de prévision change.

Le témoin obtient 47 sélections du suivi livré et trois sélections du préfixe de
freinage : 50 états terminaux au repos dans leurs régions. Le cumul des pas
physiques du premier essai refusé et de l’essai retenu reste sous le plafond
original de chaque diagnostic ; le maximum observé est 695 pas. Recast sélectionne
le premier comportement : arrivée au pas 1 799, sous les 1 800 pas inchangés.

Les **17 145 cordes** sélectionnées passent une vérification rationnelle exacte
de **842 170 paires** avec les sphères fixes capturées, sans epsilon ; le contact
exact autorisé suit le contrat natif. Les trajectoires ne sont pas reconstruites
ou modifiées. [Témoin et limites](preparation-witness.json).

![Trois exécutions natives isolées, sélection non intégrée](preparation-witness.png)

Orange : suivi livré arrêté sur refus ; bleu : préfixe de freinage du témoin ;
étoile : repos dans la région. Gris : sphères fixes dilatées, axes à même échelle.
Les positions et nombres de pas viennent des rapports natifs conservés. Recréer
avec `python3 test/benchmarks/reports/ground-stoppable-preview-20261020/render.py`.

Ce témoin **ne qualifie pas un nouveau solveur ni un sélecteur natif**. Les essais
ont été exécutés dans des processus distincts : le ledger partagé vivant, les
callbacks et échéances cumulatives, le transfert du contrôleur choisi et sa
publication atomique restent à implémenter et vérifier. Les budgets d’une
cohorte, la mémoire totale, C++/C/Java/Studio, les mondes édités et la GUI ne sont
pas qualifiés par cette sélection hors ligne. Aucun succès collectif n’est déduit.

## 5. Décision d’architecture et prochaine action

Ne pas remplacer globalement le comportement livré et ne pas généraliser le
ralentissement. Définir une préparation native explicite qui sélectionne une
exécution admissible avant publication, parmi les comportements autorisés par
la requête. Conserver le choix et son identité dans le contrôleur retourné : une
prévision avec un comportement et une exécution avec un autre sont interdites.

Les comportements doivent partager le kernel physique, les snapshots, budgets,
validation et publication ; chaque implémentation appartient à son unité sous
un contrat commun. La composition choisit les candidats. L’API doit exposer
modes et résultat choisi en C++, C et Java, puis Studio et sa persistance ; aucun
algorithme n’est recopié dans les bindings. Les anciens appels gardent leur
comportement, sans fallback silencieux. Aucun réglage numérique n’est relevé.

La préparation devra partager le quota total entre essais, conserver l’échéance
absolue et le ledger, libérer les essais refusés avant les suivants et refuser
sans publication partielle sur interruption/stale/quota. Le témoin ci-dessus
justifie l’implémentation ; il ne prouve aucune de ces obligations d’intégration.
Les trois refus ne seront déclarés corrigés qu’après cette intégration et les
régressions nécessaires. PLAN-001/ARCH-001/KIN-001 restent ouverts.

## Vérifier les preuves

[Manifest](qualification.json), [archive intégrale](evidence.tar.xz).
Le vérificateur contrôle chaque membre, les 23 campagnes terminées, les choix
et quotas du témoin. Son oracle exact relit les observations natives et les corps
capturés ; Python3 et NumPy sont nécessaires.

```sh
python3 test/benchmarks/reports/ground-stoppable-preview-20261020/verify.py
```

Les recettes archivées conservent les chemins du build et de leurs entrées datées ;
ce sont des preuves expérimentales, pas de nouveaux points d’entrée de production.
