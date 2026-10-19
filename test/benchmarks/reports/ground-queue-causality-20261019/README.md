# Congestion locale et domaine CBS fini — 19 octobre 2026

Lot de diagnostic PLAN-001/KIN-001/ARCH-001, noyau livré `9b229bc9`.
**Aucun changement de comportement intégré par ce rapport.** Les résultats
coopératifs sont des prototypes Linux, pas une qualification Windows/C/Java.
Défauts, budgets, seuils de progression, corps et scènes historiques conservés.
Les quatre échecs du noyau livré restent ouverts dans `remaining.md`.

## Cause observée

Les quatre identités lentes ont les réservations désactivées : leur alerte au
pas 554 ne traverse pas CBS. La sélection locale améliore les acteurs un par un
contre les trajectoires déjà choisies. Elle ne réexamine pas conjointement un
acteur bloqué et le voisin qui le contraint, même si ce voisin a déjà une
commande ordinaire admise. Le raffinement secondaire existant exige le repos
exact du groupe ; cette condition n'est pas satisfaite dans les files observées.

Sur `slower-0.8-identity-candidate`, les 3 752 premiers pas sélectionnés sont
retrouvés bit à bit dans les observations natives suivantes. À la dernière
préparation, les acteurs 28/37/46 ont leurs cibles courantes à
441,565/511,792/0,162 mm, pour des vitesses choisies
0,006821/0,006110/0,003745 m/s. Le dernier a déjà sa commande ordinaire admise ;
son ralentissement vient du suivi d'une cible de coin, pas d'un plafond de
vitesse utilisateur épuisé. Le premier reste trop loin de sa cible pour la
réduction de checkpoint prévue à proximité d'un waypoint. L'alerte est conservée.
Les observations tardives livrées dans le rapport parent atteignent les buts
après l'alerte ; ceci ne démontre pas un blocage permanent.

![Commandes natives et distances aux cibles courantes](queue.png)

La figure n'interprète que les acteurs 28/37/46 : les onze ambiguïtés de jointure
des métadonnées sur deux autres acteurs sont conservées, marquées et exclues de
la figure. Les 3 752 identités de pas sont toutes vérifiées. Le statut brut d'un
essai optionnel avant `completeIntentForecast` n'est pas le verdict final du
groupe ; ne pas interpréter ses anciens IDs de conflit comme un échec publié.

## Cinq catégories de preuves

1. **Observation native sans changement des faits.** Quatre traces de choix,
   deux traces du follower, deux traces de préfixe et deux captures de catalogue
   conservent tous les faits hors temps des exécutables non instrumentés. Le
   lien non modifié doit retrouver le SHA-256 du rapporteur livré avant
   instrumentation. Les traces n'ajoutent pas de requête terrain/callback.
   Les 201 sondes de coin de l'identité lente n'admettent aucun préfixe sortant
   visible ; le correctif de préfixe isolé n'améliore donc pas ce cas.
2. **Contrôle des routes individuelles.** Les huit routes initiales de
   l'identité lente 0,8 m sont conservées à l'identique et exécutées sans pairs
   jusqu'à leur région attribuée : 24/24 succès, avec stopping, destination et
   réservations prioritaires. Placement et retarget sont désactivés explicitement
   dans ces fixtures isolées ; ce ne sont pas 24 nouveaux succès collectifs.
   Les capsules, vitesses/accélérations/jerks et échantillons corporels passent
   l'audit historique partagé. Les huit contrôles isolés 1,2 m ne sont pas exécutés.
3. **Politiques publiques, entrées diagnostiques explicites.** Le mode destination
   des deux identités lentes refuse au pas 499 ; la priorité refuse au démarrage.
   CBS sans permission de différer les départs conserve un freinage sûr et reste
   incomplet à 1 800 pas. Avec cette permission, les routes directes refusent ;
   les deux catalogues de 32 routes refusent `PathStatus::noPath` (valeur 2).
   Ils consomment 226 792/244 265 expansions et trois nœuds, sous les limites
   1M/4 096/64 Mio. Le mode de budget est `fixed` : le champ 1 s n'applique pas
   une échéance dans ce mode. Une trace de `__cxa_throw` ne voit aucune exception.
   Un premier essai incomplet du harnais oubliait `search_algorithm` ; ses deux
   erreurs de parsing sont conservées, puis les deux entrées corrigées sont rejouées.
4. **Preuve indépendante du refus fini.** Les points réellement préparés sont
   capturés avant publication du catalogue. Chaque acteur a quatre identités de
   route, mais seulement deux géométries temporelles distinctes, vérifiées par
   égalité complète des octets après le hash. Les 101 départs autorisés couvrent
   0 à 1,666666753590107 s. Un programme Python indépendant construit un problème
   de contraintes de paires plus permissif : rayons diminués d'un ULP binaire32,
   contraintes unaires/objectifs ignorés, arêtes retirées uniquement sur témoin
   de collision strictement certifié par `Fraction`. Les deux modèles sont
   insatisfaisables. Les 9 012/9 970 témoins sont relus et recalculés exactement ;
   une seconde propagation avec domaines en ensembles, indépendante du solveur
   à bitsets, retrouve les huit contradictions par catalogue. Les huit ancres de
   départ possibles sont examinées, jamais un acteur arbitraire imposé à zéro.
   Les décalages de temps natifs sont vérifiés exacts pour chaque sommet et les
   101 délais ; les offsets corporels sont communs dans chaque capture.
   Le solveur est aussi comparé à l'énumération cartésienne sur 288 graphes et
   six contrôles géométriques. Une limite de diagnostic serait inconclusive,
   jamais une preuve `noPath` ; elle n'est pas atteinte ici.
5. **Ablations historiques et coopération.** Chaque variante ci-dessous rejoue
   les 24 mêmes scènes octet pour octet, au plafond initial de 1 800 pas.
   L'audit partagé conserve terrain échantillonné, dynamique mesurée et paires
   continues de capsules verticales égales sur sol plat. Ce n'est pas une preuve
   pour les corps inclinés, mixtes ou une physique hôte externe.

| Variante privée | Navigations | Audits sûrs | Arrivées historiques perdues |
| --- | ---: | ---: | ---: |
| Noyau livré, preuve du rapport parent | 20/24 | 24/24 | — |
| Raffinement autour de l'ancre mobile | 20/24 | 24/24 | 0 |
| Préfixe sortant visible | 20/24 | 24/24 | 0 |
| Directions alternées gauche/droite | 18/24 | 24/24 | 16 |
| Septième direction avant seule | 20/24 | 24/24 | 0 |
| Capture stable seule, six directions | 20/24 | 24/24 | 0 |
| Coopération par paire, six directions | **24/24** | **24/24** | **0** |
| Coopération par paire, sept directions | **24/24** | **24/24** | **0** |

La coopération essaie la commande ordinaire du bloqué et un détour du voisin
identifié par le conflit natif. Les deux premiers pas doivent préserver leur
projection sur leur préférence respective, avec au moins une amélioration
stricte. Ce critère local ne démontre pas une optimalité d'arrivée globale.
Leurs deux freinages complets, leur paire et toutes les autres paires sont
certifiés avant remplacement atomique. Captures, prévisions et certificats
réutilisent les admissions mémoire et quotas partagés, sans seuil supplémentaire.
Les quatre identités lentes arrivent aux pas 1381/1487/1380/1474 avec six
directions, 1359/1498/1362/1497 avec sept. Les 192 arrivées de chaque campagne
conservent leurs régions initiales et aucune première alerte n'est enregistrée.
Le code de sortie 3 du rapporteur signifie absence d'échec natif, sans promesse
de simulation physique ; les audits séparés ci-dessus restent nécessaires.

## Décision et architecture restant à vérifier

Retenir **six directions** pour le prochain lot d'intégration : la septième
n'est pas nécessaire aux 24 passages. Les autres prototypes restent exclus du
produit, avec leurs contre-exemples archivés. La coopération est prometteuse,
**elle n'est pas encore intégrée** : le prototype possède des contrôleurs stables
via des owners `IntentForecast` détournés pour cette expérience. Il faut un contrat
étroit de capture immuable, sans perte de l'admission ordinaire aux petits budgets,
et une opération de certification/publication de groupe partagée. Garder le
choix de stratégie distinct du stockage, de la construction des propositions et
des certificats ; ne pas ajouter un orchestrateur monolithique.

Cette extension ajoute du travail optionnel, pas une optimisation CPU démontrée.
Pour N acteurs, E≤N conflits ordinaires retenus et D directions, le coût des
essais est O(E·D·(F+N·C)), avec F le rollout complet et C un certificat de paire,
incluant leurs requêtes/callbacks. Le prototype ajoute O(N) métadonnées et des
copies de captures, puis deux buffers de trajectoire ; leur admission et leur
coût d'allocation/destruction doivent rester explicitement comptés. L'actuel
pic mesuré de 55 440 octets dans les quatre cas coopératifs à sept directions
ne qualifie pas les petites capacités ni toutes les tailles de cohortes.

Avant livraison : régression native rouge/verte, variations géométrie/ordre/
dynamique, refus de mémoire/annulation et publication atomique ; puis anciens
contrats, Recast édité dans les deux sens, Ground, CBS borné, C/Java/Studio,
comparatifs protégés et profils. Les 109 contrats par plateforme, FFM/publication,
21 benchmarks et quatre profils du rapport d'arrondi sont des preuves **du lot
parent** ; ils ne sont pas relancés ici et ne qualifient pas la coopération.

La preuve indépendante concerne uniquement les deux catalogues capturés et leur
fenêtre temporelle ; elle ne prouve pas l'impossibilité de toute trajectoire.
Augmenter le calcul ne suffit pas pour rendre ce domaine fini satisfaisable.
Les refus à seize/64 et les autres obligations PLAN-001/ARCH-001 restent ouverts ;
les huit grands optimums CBS exacts restent hors clôture selon le périmètre accepté.

## Reproduction et conservation

`evidence.tar.xz` conserve entrées, rapports, traces, prototypes positifs/négatifs,
sources privées, recettes et témoins rationnels. Chaque membre est relu par taille
et SHA-256. Les exécutables/objets sont exclus, leurs identités sont retenues.
Extraire dans `build/ground-intent-progress-20261019` depuis la racine du dépôt.
Les deux scripts `independent_catalogue_oracle.py` et `check_independent_oracle.py`
se rejouent directement sous Python avec NumPy, sans le solveur natif.
`support-inputs` garde les dépendances diagnostiques principales à leur chemin
relatif ; les recettes de reconstruction demandent les arbres configurés et les
rapports parents historiques. Les chemins `/tmp` et `/home/riege` sont ceux de
cette machine et ne constituent pas des dépendances publiées du produit.

Figure produite et inspectée avec `tools/visualization/render_ground_queue.py`
depuis `queue-observations/native-observations.csv` et `qualification.json` ;
la configuration figure dans la commande archivée. Aucun verdict n'est recalculé
par le rendu. Le suivi conserve 108 cases validées sur 212, sans nouvelle clôture.
