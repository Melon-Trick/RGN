# Approche retenue au passage du curseur — 27 octobre 2026

Sous KIN-001, ARCH-001 et REG-002, depuis `86f21f60`. **La paire Recast concernée
passe de 2/4 à 4/4 arrivées sur Windows et Linux**, dans les deux sens et avant/
après édition. Les parcours sans action restent à 832 pas ; les deux parcours
avec action arrivent en 5 082 pas, une exécution et un acquittement chacun.
Ce lot ne qualifie pas le corpus entier ni la physique d'une application hôte.

## Cause et propriétaires

Le contrôleur seul reproduit la pose bloquée avec la feuille retenue : 72 points,
sept cellules, vitesses/courbures/directions d'origine. Remplacer leurs vitesses
par 1 supprimait artificiellement la reproduction : cet essai est exclu.
Le blocage arrive plusieurs mètres après l'action ; le pas 2 958 sans commande
était son entrée normale, pas un refus. CBS et l'acquittement ne sont pas requis
pour reproduire cette défaillance locale.

Un virage nécessaire au support avait été retenu. Quand sa proximité avançait le
curseur, sa borne d'approche disparaissait alors que le corps approchait encore
sur la pente entrante. La cible éloignée réaccélérait vers la pente suivante ;
la prévision refusait la suite et freinait jusqu'à une immobilisation persistante.

Le follower conserve maintenant **un index de frontière privée**. L'enveloppe
persiste jusqu'au passage observé du plan entrant, la sortie du ralentissement
utilisateur ou l'incompatibilité d'espace. Le même checkpoint restaure cet index
lors d'une proposition rejetée ; copie, remplacement et clear ont leur contrat.
Aucune valeur de configuration, requête oracle, allocation, nouvelle stratégie
ou autorité de mouvement n'est ajoutée. Les essais géométriques régressifs et
l'essai qui supprimait seulement les sauts de visibilité restent exclus.

| Contrat | Propriétaire conservé |
| --- | --- |
| Intent / Candidate | `PathTrackingProducer` et noyau du follower, sur état privé |
| Certificate | Oracle retenu courant, pas arrondi et prévision physiques existants |
| Admission | Transaction du contrôleur, commit seulement après certification |
| ExecutionAuthority | Contrôleur existant ; l'hôte applique puis observe |

L'index est un fait de préparation, jamais une permission de visibilité ancienne.
Avec D knots confondus avant la frontière : O(D+1) temps, O(1) mémoire locale,
un index retenu. Certification, callbacks, prévision et destruction ont leurs
coûts séparés. Aucun gain CPU/asymptotique annoncé. Sur ces builds 64 bits, les
tailles follower/contrôleur passent **360/752→368/760** ; les consommateurs C++
doivent être reconstruits avec leurs headers correspondants. Structures de
transport C/Java, identités publiques et paramètres inchangés ; pas de nouvelle
campagne de ports ou Studio dans ce lot.

## Cinq catégories ciblées

1. **Contrat local.** 96 variantes par OS : trois échelles, quatre orientations,
   translation, doublons et source possédée/partagée. Avance de curseur, borne
   conservée/libérée, copie et remplacement contrôlés, appels bornés. Deux
   scénarios de rollback du contrôleur couvrent création et libération de la
   frontière. La régression permanente échoue avec l'ancienne implémentation du
   follower compilée contre le layout final compatible ; ce contre-factuel ne
   prétend pas être un SDK parent complet.
2. **Parcours et historique.** Quatre CTests directs par OS : path-following,
   movement-controller, controller-frontier et controller-lookahead linéaire.
   Ils conservent notamment 576 parcours d'approche et 96 anciens parcours avec
   192 arrêts/reprises par OS. Sur les 24 variantes Ground du nouveau contrat :
   **18 arrivées, six maintiens explicites** de `brakingPrefix`. Les douze variantes
   du suivi par défaut arrivent ; les six autres arrivées sont en préfixe de
   freinage après recentrage. Les six maintiens à coordonnées originales sont
   déjà présents dans le SDK de référence, dès le départ : 192 commandes Linux
   identiques avant/après. Un maintien n'est jamais compté comme une arrivée.
   Quatre parcours Engine Recast par OS confirment la correction des deux blocages
   ciblés avec action/acquittement, sans agrandir les horizons.
3. **Conservation observable.** Linux : 64 parcours complets, 12 142 commandes et
   512 observations publiques du follower restent bit à bit identiques, hormis
   les deux tailles en tête du flux. Aucun nouveau scan global déduit.
4. **Revue et mémoire.** Trois unités passent la configuration stricte du dépôt.
   Memcheck de la préparation/rollback : 880 allocations/libérations, 384 560 octets
   cumulés, zéro erreur/fuite ; ce n'est pas un Memcheck des 24 parcours complets.
   Le nouveau helper est sous le seuil cognitif 25 ; le noyau hérité passe de
   105 à **113**, dette ARCH-001 conservée. L'ancienne fixture à 59 reste ouverte.
   Le scan cognitif spécialisé de la nouvelle fixture est **incomplet**, avec six
   diagnostics d'élargissement float→double dans le header cinématique existant.
   L'essai avec configuration explicite les conserve aussi ; aucune suppression,
   correction hors périmètre ou conformité globale n'en est déduite.
5. **Coût.** Trois seuls consommateurs directs, huit triplets contrôlés chacun,
   politiques fonctionnelles/mémoire/temps et plafonds absolus inchangés :
   navigation-engine 30,951703→31,068871 ms sous 35,951703 ; avoidance
   56,770637→56,888120 sous 62,447701 ; path-following 83,459470→84,731455 sous
   91,805418. Références stables, trois passages. Les workloads sont inchangés ;
   leurs objets sont recompilés contre chaque layout C++ correspondant. Aucun
   objet d'ancien layout n'est lié au nouveau SDK. Pas de gain CPU global annoncé.

## Trace native et limites

![Vitesses observées sur la feuille capturée](speeds.png)

Orange pointillé : contre-factuel avec le seul follower parent dans le layout
final, interrompu après 32 commandes de maintien (670 commandes au total),
à 15,0156965 m du but. Bleu : follower corrigé, **1 997 commandes**, arrivée au repos
à 0,241749421 m, sous la tolérance 0,25. Chaque pas émis est vérifié contre le
support retenu et les limites cinématiques. La durée orange n'est pas un temps
d'arrivée. Ligne grise : recommandation maximale de la route, 1 m/s ; la limite
corporelle de l'agent est 4 m/s et les dérivées restent certifiées séparément.
Les périodes lentes restent visibles : ce lot ne prétend pas optimiser toute
la fluidité du chemin. Aucun profil CPU nouveau ni physique hôte simulée.

Prochaine action : réduire le premier préfixe de freinage à grandes coordonnées,
puis reprendre les autres limites d'enveloppes/actions/mutations/jerk. Le point
global reste ouvert : **125/222 cases cochées, 97 ouvertes, 11 tickets globaux**.
Les anciens refus et les erreurs d'outillage/fixtures sont conservés, notamment
le premier stamp invalide et la matrice qui demandait à tort 24 arrivées.

## Reproduction et stockage

`tools/test/development.py --scope discrete-frontier --scope path-tracking`
sélectionne le nouveau contrat et ses deux consommateurs historiques. La recette
archivée compose aussi le seul contrat linéaire controller-lookahead. La première
reconfiguration Linux prend 766,43 s ; ses quatre tests prennent 37,05 s.
Les arbres configurés sont réutilisés ; aucune nouvelle copie de SDK.

`evidence.zip` contient sources avant/après, entrées, recettes, sorties natives,
rapports, contrôles et essais exclus. Les exécutables diagnostiques et le bundle
binaire de la comparaison close ne sont pas conservés : leurs empreintes,
métadonnées, commandes et sorties le sont dans `retired-products.json` et
`reference-inputs/`. Un nouveau comparatif nécessite de reconstruire sa
référence depuis le commit et les headers correspondants. `qualification.json` fixe les identités et
le bilan de rétention. Vérifier sans rebuild ni nouvelle mesure :

```sh
python test/benchmarks/reports/retained-approach-frontier-20261027/verify.py
```

Les sources de cette qualification sont figées à `acfe04b3` ; `--check-source`
s'applique à ce commit. Le [garde des arrivées recentrées](../frontier-arrival-guard-20261027/README.md)
qualifie ensuite les assertions renforcées du seul nouveau contrat.

Le nettoyage retire uniquement le scratch propriétaire après vérification de
chaque entrée de l'archive. Les builds courants et les autres références restent
en place. Aucun writer de navigation ni cache persistant produit n'est ajouté.
