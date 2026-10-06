# PLAN-001 — filtre de couverture et diagnostic CBS courant

Le filtre est correct dans ses contrats, mais **l'historique PMR16 avec filtre
reste refusé** : plus de contrôles sur les12 et hausse du scratch au retour.
Aucun comportement natif, quota, ABI, Java ou Studio n'est modifié dans main.
Le lot conserve les prototypes, leurs réparations, les tests et une attribution
actuelle des coûts pour choisir la prochaine expérience.

[Diagnostic et références primaires](../../../../docs/cbs_research_diagnosis.md)
· [résultats complets](summary.json) · [manifest](manifest.json).
Sources natives `ac8a0b86` / implémentation `35cd5573`, Linux x86_64 Clang22
Release, GCC13 et Windows GCC13 pour les contrats purs. Référence WSL vérifiée
à `2c63cb3b8df26c6cb58b41d19d792d3b6e17cabe`, métadonnée de validation
intentionnellement distincte des1 494 sources natives vérifiées par SHA.

## Cinq catégories retenues

1. **Preuve et calcul pur** :17 496 graphes pondérés,729 graphes étiquetés
   sur quatre sommets ×24 permutations ; optimum entier énuméré indépendamment.
   Les419 904 permutations cycliques ont un plancher inférieur au majorant
   réalisable. Le filtre ne publie jamais ce majorant comme borne de navigation.
   9 216 cas binaires/permutations/six exposants−1074/−1022/−17/0/40/900
   vérifient l'égalité et la priorité inférieure d'une unité. Dix refus de
   forme/nombre et un refus supplémentaire de somme en overflow, vide/zéro/64,
   cover possédé non copiable ; Clang/GCC,
   ASan/UBSan et Windows, assertions actives avec `NDEBUG`.
2. **Ownership et ressources** : kernel sur stack, aucun heap ou accès physique
   au cache/oracle ; objective proof et cover possédés/injectés. Les anciens
   contrats d'historique PMR passent : capacités0/1/2/16,19 préfixes de travail,
   sept seuils PMR, deux annulations préallocation et deux refus owner/root.
   Publication atomique et lectures payées conservées. Le filtre utilise la
   priorité réellement acquise, incluant le parent ; un résultat absent ou
   faux continue le raffinement original, jamais `noPath`.
3. **Architecture et réparations** : framework math, contrat de dominance,
   stratégie et orchestration séparés, aucun dispatch de scène. Quatre unités
   strictes finales : consommateur/fixture filtre, consommateur/fixture observer.
   Complexités≤17, seuil inchangé ; cover admission10/calcul9. Refus initiaux
   de format, imports directs et special members conservés. Le contrôle
   `optional<bool>` utilise `value_or(false)`, jamais la simple présence du
   résultat. Son objet final diffère : nouvelle archive, cinq replays et21
   consommateurs relancés, aucune qualification par identité supposée.
4. **Consommateurs et replays** :21 anciens contrats CBS/Recast passent dans
   les12 exécutables reliés au prototype final, mêmes objets/flags/commandes
   Release, corpus externe et mondes édités, catalogues2/4/8/16 et deux sens.
   Deux campagnes de cinq scènes du filtre ont tous leurs champs non temporels
   identiques. Les deux12 arrivent, les trois24 restent au million. Routes,
   coûts et mouvement des12 conservés ; changements de travail/admission et
   mémoire explicitement retenus, donc pas de qualification de performance.
5. **Causes et sources actuelles** : observer allocation-free sous contrat,
   report I/O après libération du verrou,24 cas d'admission/120 paires exactes,
   ownership de deux sinks et refus de débordement. Deux campagnes de cinq
   scènes conservent exactement tous les champs non temporels de production
   et toutes les charges par source ; somme égale au quota natif, zéro site
   perdu. WDG, CBSH2-RTC, CCBS+DK, EECBS et CBS-AA consultés : garanties,
   mouvements et objectifs distingués. Aucun solver externe benchmarké,
   aucune mesure CPU extraite de l'instrumentation.

## Prototype avec filtre, comparé à la production

| Catalogue | Arrivées | Contrôles référence → prototype | États référence → prototype | Scratch PMR : écart en octets | Raffinements évités / contrôlés |
| --- | ---: | ---: | ---: | ---: | ---: |
| 12 aller | 12 | 690 750 →825 410 | 817 →688 | −56 376 | 389 /687 |
| 12 retour | 12 | 163 975 →165 967 | 53 →51 | +3 752 | 48 /50 |
| 24 aller | 0 | 1 000 000 →1 000 000 | 369 →235 | −90 304 | 56 /235 |
| 24 retour | 0 | 1 000 000 →1 000 000 | 191 →163 | −17 824 | 76 /162 |
| 24 aller, repère | 0 | 1 000 000 →1 000 000 | 339 →218 | −84 792 | 54 /218 |

Total :623/1 352 raffinements évités,207 priorités réelles renforcées. Le
scénario12 aller qui échouait avec l'historique sans filtre arrive à nouveau,
mais ajoute134 660 contrôles à la production. Au retour,+1 992 contrôles et
+3 752 octets PMR restent refusés. Les comparaisons au prototype sans filtre
ne prouvent pas un gain CPU. Les baisses de scratch des24 accompagnent moins
d'états admis au même quota, sans progression finale.

Le champ diagnostique `graph_solves` compte les **appels de stratégie graphe**,
pas nécessairement un solve d'affectation ; `allocations` compte les resizes
des deux buffers propriétaires, pas les allocations totales du preview. Les
snapshots et matrices restent des allocations PMR séparément admises.

![Écarts mesurés face à la production](resources.png)

Vert : baisse ou égalité ; rouge : hausse qui refuse le candidat. Mêmes scènes,
quotas et unités ; aucune réduction de budget pour rendre le test vert.

## Attribution du comportement livré

L'index de trajectoires consomme259 978 et352 766 contrôles sur les24
aller/retour ; le cache relatif118 853/69 129, les bandes temporelles
166 849/111 419. Les autres contacts, intersections temporelles, bornes et
sélections figurent par fichier/site dans `summary.json`. Ce sont des
contrôles, pas un profil du temps CPU.

![Charges actuelles, tous sites attribués](work-charges.png)

Bleu : index/contact/cache géométrique ; violet : bandes/propagation ; orange :
cache relatif ; gris : domaine/coûts de paires ; vert supérieur : autres sites,
y compris les helpers extraits de bornes et les intersections temporelles.
Barres inférieures : vert pour les arrivées, rouge pour le refus au quota.
Cette taxonomie du renderer historique ne prétend pas agréger tous les
kernels physiques ou toutes les bornes sous une seule couleur.

La prochaine action réutilise les minima du stockage canonique déjà admis pour
supprimer les nouveaux buffers sous lectures payées. Ensuite, mesurer les
groupes de routes réellement incompatibles avec leurs intervalles certifiés
avant des partitions inspirées de CCBS+DK. Une famille inspirée d'EECBS aura
une sous-optimalité bornée explicite et sa propre parité ; elle ne change pas
silencieusement le CBS exact. Les huit grands cas suivis, Placement.validate35,
PLAN-001 et ARCH-001 restent ouverts.

`evidence.zip` :379 entrées,8 985 785 octets, CRC et chaque SHA vérifiés.
Les binaires restent dans les arbres de validation ; leurs hashes, commandes,
sources, logs, refus, commandes réutilisant les objets de consommateurs et propriétés CTest sont retenus
dans l'archive. Les contrats du filtre sont reproductibles depuis
`producers/cbs_cover_filter.py` / `cbs_cover_filter_fixture.h` et leurs commandes
enregistrées ; campagnes WSL sous `/tmp`, copies terminées dans ce rapport.
Le premier refus de lien WSL et le refus Windows sans PATH du compilateur ont
été réparés avant les campagnes retenues ; aucun catalogue vide n'est accepté.
