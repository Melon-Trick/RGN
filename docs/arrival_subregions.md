# Sous-régions d’arrivée Ground

`NavigationReservationRouteAlgorithm::arrivalSubregions` (C :
`RGN_RESERVATION_ROUTE_ARRIVAL_SUBREGIONS`, Java : `ARRIVAL_SUBREGIONS`, JSON Studio :
`arrival_subregions`) est une famille native de propositions, distincte de CBS.
L’ABI additive est 1.126 ; les structures de transport gardent leur disposition.
Le mode historique `spatialExclusion` reste le défaut du schéma.

Le calcul de grille et la contenance des régions sont partagés sous le
[contrat géométrique de coordination](../modules/rgn-engine/internal/rgn/planning/coordination/arrival/arrival_layout.h).
L'adaptateur réservé conserve les contrôles de domaine et de repère, les requêtes
fines et l'admission physique. Cette séparation ne change pas la sélection
publique ni l'exécution et n'active pas de placement pour les routes réactives.

Le service géométrique est également public en ABI **1.127** :
`proposeNavigationArrivalRegion`, `rgn_navigation_arrival_layout_propose` et
`RGN.proposeArrivalRegion`. Son identité `tangentGrid` est enregistrée dans une
table immuable ; une identité inconnue renvoie `unsupportedAlgorithm`, sans
fallback. Les ports empruntent les mêmes observations et exécutent l'unique
kernel natif. C++ accepte une vue de lecture immuable ou un span ; C accepte
des préfixes versionnés et un stride explicite, y compris des records étendus.
Java ne fait que transporter les valeurs dans une arène locale à l'appel.
L'indice du participant, l'option, le nombre d'options et la marge sont requis :
aucun réglage ni défaut implicite n'est ajouté.

Ce service retourne une proposition contenue ou un refus ; il ne choisit pas
collectivement des routes, ne vérifie pas le terrain, les collisions ou la
progression et ne publie aucun contrôleur. Les observations doivent rester
lisibles et immuables pendant l'appel ; elles ne sont jamais retenues. Son
coût est O(n) lectures et O(1) espace natif. L'appelant conserve les contrôles
de projection et de faisabilité, ainsi que les budgets de ses requêtes.
L'exposition publique seule n'active pas de placement réactif Studio. L'adaptateur
[Places d'arrivée réactives](reactive_arrival_placement.md) peut explicitement
consommer ce service avant les requêtes et l'évitement. Son choix est indépendant
des réservations ; il ne constitue pas un catalogue CBS.

## Contrat

Une transaction emprunte les observations des corps, leurs buts demandés,
leur verticale, leurs tolérances d’arrivée et de waypoint, la marge de suivi et
les plafonds publics du catalogue. Les participants partageant exactement le
même but et la même verticale normalisée reçoivent une affectation géométrique
déterministe ; inverser leur ordre d’entrée ne change pas cette affectation.

La grille tangente utilise une maille issue des rayons corporels, de la marge
et des précisions utilisateur. Le rayon de chaque sous-région est la tolérance
de waypoint de son propriétaire. Ce rayon est une borne d’exécution interne au
plan proposé : le réglage public et le but demandé ne sont pas modifiés. La
sous-région doit tenir dans la région demandée avant la recherche fine, puis
dans celle du contrôleur original capturée après projection, conformément au
contrat existant du catalogue. Une proposition qui ne tient pas est
indisponible ; le rayon d’arrivée original n’est jamais élargi.

Le slot zéro conserve la requête originale. Les slots positifs proposent des
orientations de grille suivant leur indice et `maximumRoutes`, puis relancent
la recherche fine. Les chemins, corridors, révisions, contraintes et contrôleurs
proviennent de cette recherche ; aucun waypoint n’est ajouté dans un ancien
corridor et aucune provenance n’est inventée. `maximumRoutes` doit être au
moins deux dans ce mode. `exclusionRadius` concerne le mode spatial seulement.

Les propositions ne constituent pas un certificat de capacité, de collision ou
de progression. Chaque trajectoire complète, y compris le freinage et le repos,
reste prévue par les services communs puis admise par CBS et publiée atomiquement.
Les combinaisons de slots peuvent employer des orientations différentes ; seul
ce contrôle physique commun certifie leur compatibilité. Un catalogue fini peut
refuser une demande pourtant réalisable avec d’autres places ou approches.

## Capacités et ressources

Le mode accepte les plans Ground continus à un seul span, sans départ d’action,
dans un repère fixe, avec verticale commune au groupe de même but. Volume,
Surface, plans composés/actions et repères mobiles sont explicitement refusés
par `invalidRequest`, sans substitution silencieuse de stratégie. Studio refuse
aussi les exécuteurs de modèles/actions et les affectations de formation dont
ce mode ne capture pas le contrat.
Les refus de requête, prévision, budget, échéance et publication restent distincts.
Une cible hors navmesh conserve la sémantique de projection du catalogue ;
ce mode ne promet pas une région physique centrée sur une position non navigable.

L’affectation utilise O(1) de stockage supplémentaire par proposition et un
parcours des observations empruntées. Les requêtes, prévisions et publications
restent soumises à leurs ledgers et contrôles existants. Aucun nouveau réglage,
seuil, défaut numérique ou algorithme Java n’est ajouté. Le centre demandé reste
celui des frames et des reprises Engine ; le contrôleur retenu exécute la
sous-région sélectionnée. Studio conserve les cibles originales du document.

## Fenêtre, calcul et durée d’observation

Ces trois durées répondent à des contraintes différentes :

| Durée | Réglage Studio/headless | Effet |
| --- | --- | --- |
| Fenêtre de départ | `reservations.maximum_delay_steps × delay_step_seconds` | Départs disponibles dans le catalogue ; une fenêtre courte peut rendre ce catalogue incompatible |
| Recherche | `reservations.cbs.maximum_seconds` | Temps de calcul disponible ; il ne crée pas des départs hors fenêtre |
| Observation | Nombre de pas rejoués × `time_step` | Durée simulée observée ; un plan valide peut encore être en cours à son terme |

Les réservations conservent leurs sphères enveloppant les corps. Une capsule
haute peut ainsi demander davantage d’espace ou de décalage qu’un disque de
même rayon horizontal. Le budget de calcul reste indépendant de cette géométrie.

Le scope `editor-capsule-reservations` qualifie les capsules verticales égales
sur Ground plat : deux hauteurs, trois dynamiques, transformations et ordres,
avec fenêtres explicitement choisies de 10/20 s, recherche de 1 s/64 Mio et
observation jusqu’à 60 s. Il conserve les buts et tolérances demandés. Cette
qualification n’étend pas l’oracle aux corps inclinés, mixtes ou aux axes
verticalement disjoints ; la congestion réactive reste un chantier distinct.

## Composition et vérification

Le port interne `ReservationRouteCandidateContext` / `ReservationRouteCandidateResult`
sépare les observations, la sélection et les effets de préparation. Une table
immuable enregistre les deux familles ; chaque implémentation possède son source.
Engine et Studio consomment ce port. La fabrique native commune de contrôleur
adapte la précision du sous-plan ; aucun consommateur ne réécrit le réglage
public emprunté. L’API publique de biais de requête seule
reste disponible pour `spatialExclusion` et refuse le nouveau mode incomplet.

`tools/test/development.py --scope arrival-subregions` vérifie les invariants
spatiaux, l’exécution Engine, les capacités refusées, la persistance et les
consommateurs Studio/C/Java. Les campagnes élargies et limites mesurées sont
conservées dans le rapport propriétaire de PLAN-001 ; cette fonctionnalité ne
clôt pas la congestion Ground ni l’audit transversal ARCH-001.
