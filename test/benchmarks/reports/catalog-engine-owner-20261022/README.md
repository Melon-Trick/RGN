# Propriétaire privé de préparation du catalogue Engine

Qualification bornée du **22 octobre 2026**, ARCH-001/PLAN-001. Extraction depuis
`f75ce487`, ABI **1.138** conservée. Ce lot ne clôture aucun ticket.

La méthode `ServicePlanning::replanReservationCatalog` possédait simultanément
les ressources, captures, candidats, callbacks de revalidation et installation.
Son propriétaire privé `ReservationCatalogPreparation`, dans le même fichier,
possède maintenant ces éléments pendant l'appel synchrone sous le verrou existant.
Il est non copiable/non déplaçable ; les vues et callbacks empruntent un propriétaire
stable. Une seule déclaration opaque est ajoutée au header interne, aucun type
public ni nouveau fichier de production. L'ancien corps concurrent est remplacé.

La composition suit les propriétaires existants :

| Contrat | Frontière conservée |
| --- | --- |
| Intent | Requêtes, observations, configuration et permissions empruntées à l'appel Engine. |
| Candidate | Capture des occupants, producteur substituable `CatalogRouteProducer`, remplacements et prévisions privés ; aucun contrôleur installé. |
| Certificate | Prévisions, sources et garanties natives existantes ; aucune nouvelle propriété collective annoncée. |
| Admission | `publishCbsCatalogChecked`, revalidation après callbacks et publication atomique de la table. |
| ExecutionAuthority | Installation seulement après succès ; refus conservant les anciens plans et requêtes. |

Le propriétaire réserve les mêmes capacités, conserve l'ordre membre/alternative,
les quotas, statuts, contrôles d'interruption et l'ordre de destruction des données
avant leurs leases et ressources. La capacité technique de quatre leases par
route est nommée et justifiée : deux payloads, chacun avec crédit local/partagé.
Les événements sont les transitions synchrones existantes ; aucun bus ni retry.

## Cinq catégories validées

| Catégorie | Preuve retenue |
| --- | --- |
| Architecture et substituabilité | Douze étapes Clang22/clang-tidy avant/après sur production et tests passent. Complexité cognitive de l'entrée Engine **110 → 7** ; unités de production extraites **≤24**. Le producteur concret satisfait le concept partagé ; les deux formes de producteurs et leurs contrats restent testées. L'ancien `execute` du fixture reste à32, sans nouvelle branche. |
| Refus, durée de vie et autorité | **16 refus mémoire** : deux directions, quatre caps dérivés du pic observé, avec/sans ledger partagé. Refus après préparation partielle inclus ; mêmes métadonnées de table, requêtes, contraintes de plans et tous les échantillons aux nœuds des anciens horaires. Aucun horaire partiel retourné ; crédits partagés libérés. L'exécution ultérieure atteint les buts. Le test enrichi passe aussi contre le **SDK complet figé1.138** (`9dcbaaa3`), sans échange d'objets dans son archive. |
| Sources, contrôles et parcours | **38 contrats par OS** via `development.py`, scopes `arrival-subregions`, `coordination-variants`, `cbs-bounds`. Sources périmées, annulation, quotas, trajectoires et contrôleurs existants conservés. Replays directs des croisements Volume et des **dix configurations Ground** identiques aux sorties du SDK figé sur Windows/Linux. |
| Consommateurs historiques | **50 rapports Studio par OS** : cas ordinaires, murs, occupations physiques variées et grands catalogues. Tous les faits JSON hors neuf champs CPU restent identiques au corpus précédent. Les deux grands catalogues restent des refus de budget, pas des succès nouvellement obtenus. |
| Ports et publication | Gradle check/nativeTest/build/verifyPublication passe par plateforme, dont bindings FFM, layout ABI, style, documentation et publication locale. Aucun transport, identité, schéma ni défaut public modifié. |

## Vérification et conservation

```text
python test/benchmarks/reports/catalog-engine-owner-20261022/verify.py --current
```

`qualification.json` indexe les 61 artefacts de `evidence.zip` avec SHA-256 :
rapports officiels, logs, XML CTest, revue appariée, client figé, sorties complètes,
scripts et trois sources maintenues. Les scripts conservent les chemins et outils
de la machine de validation ; leur réexécution suppose ces dépendances locales.

Pour éviter de recopier le corpus de rapports volumineux, les comparaisons Studio
référencent l'[archive précédente](../catalog-member-contract-20261022/README.md)
par empreinte et entrée. Chaque rapport actuel est reconstructible **sans perte
de contenu JSON** depuis ses faits précédents et la totalité de sa télémétrie CPU
actuelle. Le vérificateur contrôle les empreintes canoniques des objets complets.
L'empreinte du rapport brut actuel est aussi conservée ; son formatage textuel
n'est pas reconstructible par ces overlays. Seuls les neuf noms CPU documentés
dans les comparaisons sont exclus de la comparaison fonctionnelle.

## Limites et prochaine action

Extraction d'ownership, aucune amélioration de CPU/RSS ni nouvelle optimisation
algorithmique revendiquée. Les callbacks capturent désormais le propriétaire
par pointeur ; la taille du wrapper `std::function` peut changer ses allocations
hors ledger selon son stockage interne. Les traces d'allocations globales ne sont
donc pas déclarées identiques. Les capacités budgétées et résultats sont conservés.
Pas de nouveau passage sanitaire/Memcheck ni GUI interactif annoncé pour ce lot.

**Studio reste à décomposer** en contexte possédé, capture/préparation et admission
derrière le contrat partagé. Le grant global de travail entre opérations, les
parcours individuel/dense/perturbé généralisés et l'acquittement physique externe
restent à qualifier. Les neuf grands refus Ground restent ouverts. Le lot
fonctionnel ABI1.139 demeure séparé ; aucune fonctionnalité livrée ici.
