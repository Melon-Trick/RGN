# CBS : borne de paire contrainte consommée par le matching

PLAN-001 / ARCH-001, 8 octobre 2026, parent `f3c87652f7792a758a72eb49ea21aaf4c4490e44`.
Prototype privé conservé dans les preuves, sans activation native livrée.

## Résultat

717 preuves commencées, 717 terminées,
64 paires localement vides, 0 minima de paire
renforcés au-dessus du minimum original, 0 résultats non classés
et 28787 admissions supplémentaires de corners relatifs.
Ce compteur de gain concerne la PAIRE, contrairement au compteur de préparation
globale du lot précédent. Started−finished expose les interruptions non publiées.
Arrivées : deux12 [12, 12], huit24 [0, 0, 0, 0, 0, 0, 0, 0].
Les huit grands exacts restent ouverts ; aucun ticket clos.
Identité non temporelle avec la preuve globale privée précédente :
10/10 cas. Les témoins reproduisent tous les résultats
historiques hors temps. Les quotas restent 1000000 contrôles/4096 nœuds/64MiB,
exact et facteur1 ; sécurité et configuration consommée vérifiées.
Ce lot établit un contrat de coût de paire sûr et réellement agrégé, sans
annoncer un progrès sur les grands catalogues. Le prototype reste exclu de main.

## Cinq catégories de validation

1. Contrats et modularité. Valeurs fortement distinctes pour objectif de paire
   et objectif complet ; un seul kernel de corners et parcours ordonné des bras.
   Chaque implémentation activée/désactivée, adaptateur de coût, contrat, mesures,
   composition centrale et I/O garde sa responsabilité/fichier. Les ports physiques,
   objectif unaire, budget et matching existants sont réutilisés. Propriétaire
   expérimental distinct des objets historiques ; aucune copie d'algorithme par
   scène, aucun Node, ABI ou mode Java ajouté. Revue stricte native et fixtures,
   seuil17 inchangé, sans suppression. Le header privé hérité devenu inutilisé
   et invalide a été retiré après découverte de ses consommateurs.
2. Optima et agrégation. Par build :1913574 optima indépendants de paire et
   1913574 optima complets, fenêtres0..4/floors/intervalles/masques arbitraires de
   bandes disjointes, trois échelles/pondérations/arrondis. Dix-huit écarts physiques
   du vrai kernel radial5→7 contre5 libre, fenêtres8/12/24 et orientations inverses.
   72 variantes réelles de deux paires disjointes : ancien matching exact10,
   nouveau14, conservateur≤14 et>10 ; quatre layouts, caps/échelles/orientations.
   Les optima de paire utilisent exactement l'addition arrondie de deux ports
   unaires ; aucun coût global soustrait pour fabriquer un gain.
3. Numérique, ownership et interruptions. Quatre builds NDEBUG/Werror : GCC13
   Windows, Clang22/GCC13 Linux, ASan/UBSan. Vrais SearchContext et layouts DBM,
   neuf points d'annulation du parcours, refus/incomplet/noPath/fenêtre pleine,
   routes ambiguës, borne originale plus forte et mode désactivé.
   Régression dans le VRAI domaine :floor original1e16+2, contraint1e16+4,
   coût unaire inchangé, cache scalaire original conservé et zéro historique
   positif induit par le nouveau certificat. La publication cache ET historique
   précède la preuve locale, qui ne retourne son résultat qu'au matching.
   Quatre mutants compilés rouges :intervalle ignoré,bras non fusionnés,
   interruption publiée,historique contraint pollué. Les motifs réels de refus
   sont retenus ; les premiers refus de compilation/test restent dans l'archive.
   Les assertions de travail/cache sont des extensions de fixtures après build :
   tous les inputs natifs des binaires restent identiques et leurs hashes conservés.
4. Anciens consommateurs. 21 CTest CBS/Recast relinkés, cinq contrats recompilés
   contre le propriétaire privé (renommage de type dans le test uniquement).
   Preuve désactivée par défaut pour ces templates directs ; appels natifs liés
   au build activé, adaptateur activé qualifié par la fixture dédiée. Dix CSV
   Dungeon/Undulating ordinaires et groupes2/4/8/16, chaque phase0/1 et direction0/1.
   Cela ne remplace pas une qualification universelle des templates et plateformes.
5. Studio. 20 replays exacts sous les caps originaux, catalogues12/24,corps mixtes,
   ordre, transformation et aller/retour. Figures issues des mesures natives via
   le renderer partagé :bleu=arrivée vérifiée,rouge=refus au quota,échelle commune
   par figure. Temps non qualifiés et compteurs diagnostiques privés hors PMR.

| Cas | Commencées/terminées | Vides | Paires renforcées | Probes | Arrivées | Contrôles |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 155/155 | 0 | 0 | 3056 | 12 | 699742 |
| catalog-12-volume-True | 1/1 | 0 | 0 | 11 | 12 | 163997 |
| catalog-24-volume-False | 94/94 | 3 | 0 | 2965 | 0 | 1000000 |
| catalog-24-volume-True | 53/53 | 17 | 0 | 3066 | 0 | 1000000 |
| catalog-24-volume-True-order | 61/61 | 20 | 0 | 3465 | 0 | 1000000 |
| catalog-24-volume-True-transform | 59/59 | 17 | 0 | 3353 | 0 | 1000000 |
| catalog-24-volume-False-mixed | 73/73 | 0 | 0 | 3344 | 0 | 1000000 |
| catalog-24-volume-False-order | 90/90 | 5 | 0 | 3055 | 0 | 1000000 |
| catalog-24-volume-False-transform | 82/82 | 2 | 0 | 3872 | 0 | 1000000 |
| catalog-24-volume-True-mixed | 49/49 | 0 | 0 | 2600 | 0 | 1000000 |

Scope development.py docs :diff/revision passent ;ce scope ne qualifie aucun comportement.
IDE VCS :seul le dépôt principal,aucune référence détachée ajoutée.

## Limites et suite

Les routes fixées, snapshot immuable, admission relative, floors certifiés,
fenêtre finie et objectif monotone fini non négatif sont requis. Les trous unaires
et autres paires restent relaxés ; une paire claire n'est pas une solution de foule.
Le matching existant certifie les groupes disjoints sous preuve dyadique complète
ou encadrement flottant conservateur ; les autres arêtes retenues restent des
bornes non contraintes sûres mais potentiellement faibles. Aucune clé originale
n'est enrichie implicitement par un résultat dépendant du nœud.
La suite doit mesurer la réutilisation PAYÉE des bandes physiques déjà certifiées,
plutôt que présumer qu'un scan de toutes les bandes est gratuit ou bénéfique.
Identités de paire/routes/snapshot, composantes disjointes, annulation, PMR et
ports partagés restent obligatoires. Aucun gain CPU/mémoire totale ni qualification
Java/desktopGUI/global/architecture transversale dans ce lot.

[CBSH2-RTC des auteurs](https://github.com/Jiaoyang-Li/CBSH2-RTC/blob/main/src/CBSHeuristic.cpp)
construit solve2Agents avec les contraintes du nœud et les prend en compte dans
DoubleConstraintsHasher. [WDG §5–6](https://www.ijcai.org/proceedings/2019/0063.pdf)
motive des bornes pondérées coûteuses ; leurs garanties de grille ne sont pas
transférées aux prévisions et corps génériques RGN. Aucun code externe copié.
