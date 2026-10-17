# Guidance spatiale et dépendances de parking — 18 octobre 2026

Une même composition native **privée** termine les trois continuations testées.
Elle n’est pas intégrée au SDK public, à Studio, à C ou Java. Les trois rapports
Studio initiaux, observés pendant 60 s, conservent leur verdict `failed`.
Cette preuve ne clôt ni PLAN-001 ni ARCH-001.

| Entrée réellement capturée | Fins à la capture | Fins après continuation | Pas supplémentaires | Temps simulé supplémentaire |
| --- | ---: | ---: | ---: | ---: |
| Originale | 58/64 | 64/64 | 691 | 11,52 s |
| Ordre inversé | 60/64 | 64/64 | 634 | 10,57 s |
| Rotation de 90° et translation (48, −24, 0) | 26/64 | 64/64 | 2 786 | 46,43 s |

Le plafond supplémentaire commun reste **3 600 pas**, explicitement distinct
des 3 600 pas du rapport initial. Aucun de ces succès ne transforme le scénario
initial en réussite à 60 s. Les scènes, captures, états physiques et sources sont
retenus dans l’archive, avec leur empreinte.

![Trajectoires natives des trois continuations](continuations.png)

Traits turquoise : mouvements natifs ; croix orange : départ de continuation ;
disques verts : positions finales au repos. Axes en mètres, mêmes échelles,
origine recentrée par scène. Seule la continuation est représentée.

## Composition et cause des blocages

Le routeur existant `NavigationIncrementalRoutes` traite un graphe géométrique
de propositions. `MotionPlan`, les snapshots de contrôleurs, les prévisions et
`LocalAvoidanceSystem::stepWithIntents` certifient ensuite les mouvements.
Le graphe fini ne démontre aucune impossibilité lorsqu’il refuse une route.

Sur l’originale, un cycle de quatre corps garés sépare les positions de trois
agents de leurs sous-régions assignées. Le témoin utilise des prédicats rationnels
exacts et une borne inférieure de l’enveloppe numérique native : il prouve une
séparation **conditionnelle**, sur ce plan fixe et ces corps immobiles, pas une
impossibilité physique générale. Une réactivation explicite de parking, contenue
dans la région originale du propriétaire, ouvre un passage. La marge publique,
la précision de 25 cm et la région demandée de 5 m restent inchangées.

Après une stagnation collective, la composition freine sous certification,
capture les nouvelles occupations et prépare de nouvelles routes. Si aucun
participant n’a terminé pendant cette phase, elle essaie une route contre tous
les autres corps immobiles. La scène transformée débloque ainsi un participant,
puis le groupe termine ; ce choix ne dépend ni de son identité ni de la scène.
Les sorties réellement publiées restent continues en position, vitesse et
accélération, et tout participant sans contrôleur garde son occupation fixe.

## Quatre catégories de preuve

1. **Géométrie** : quatre contrôles positifs/négatifs et 48 variantes exactes
   de rotation, translation, échelle et ordre pour les témoins de séparation.
   Un ensemble vide de témoins ne prouve rien.
2. **Exécution native** : un même exécutable et un SDK gelé sur les trois captures,
   192 positions finales au repos, dans les régions originales. Aucun algorithme
   recopié en Java, aucun solveur géométrique privé substitué au routeur natif.
3. **Audit indépendant** : chronologie complète des 64 corps, continuité des
   phases, intégration binaire32 et dérivée d’accélération exactes ; zéro écart.
   Vitesse ≤3 m/s, accélération/décélération ≤8 m/s² et jerk ≤64 m/s³, sans tolérance
   ajoutée. Les minima de séparation après les deux réserves numériques natives
   sont respectivement 2,334·10⁻⁸, 2,833·10⁻⁸ et 1,582·10⁻⁸ m. Ces faibles marges
   sont des mesures, pas de nouveaux seuils.
4. **Diagnostic et profil** : instrumentation de refus identique sans changement
   des faits ; flamme complète de la continuation transformée, 499 Hz/DWARF,
   aucun échantillon perdu signalé, 0 % de symboles inconnus, mêmes faits et
   compteurs que l’exécution non profilée. Aucun gain CPU revendiqué.

[Flamme interactive de la composition privée](flamegraph.svg).
Les pourcentages inclusifs se recouvrent ; les frames observées attribuent
25,92 % à `forecastIntentActor` et 33,01 % à `improveStops`. Un symbole absent
peut être inliné. Le mot `json` dans les signatures n’est pas une attribution
de sérialisation : cette mesure ambiguë a été exclue.

## Refus conservés et coûts

La première composition collective termine seulement 47/64 dans la scène
transformée, puis répète des phases sans arrivée. Son audit physique passe,
son audit de terminaison échoue. Les 1 000 premiers refus d’intervalles capturés
concernent tous des agents actifs ; 995 ne franchissent que la réserve numérique,
cinq franchissent aussi le rayon nominal. Ce sous-ensemble ne décrit pas toutes
les tentatives. Les 1 000 débuts d’intervalles comparables sont séparés : il ne
s’agit pas d’un chevauchement initial avéré.

Doubler la marge des propositions ORCA ne débloque pas le front capturé et
régresse de 26 à 25 fins depuis le départ : essai écarté. Sept propositions
simultanées communes restent refusées, sans arrivée supplémentaire : essai
écarté. Une reprise depuis le front tardif termine 63/64 ; les trois
orientations de grille restent refusées. Un acquittement natif privé du dernier
corps déjà au repos dans sa région originale passe après réaffectation explicite
d’une sous-région contenue ; il n’est pas nécessaire à la campagne finale et
n’est pas utilisé pour présenter celle-ci comme réussie.

Les commentaires des noyaux expérimentaux précisent leurs variables et coûts.
Pour B corps et V≤4B+2 sommets, le catalogue dense visite O(V²B) paires de bornes,
avec des appels terrain supplémentaires, et conserve O(V+E) données de graphe.
La recherche est celle du service incrémental existant. L’audit physique parcourt
O(A·B) paires par pas pour A corps actifs, avec O(1) scratch local ; la trace
conserve O(A·T) observations sur T pas. Une passe de sortie séquentielle tente
au plus A préparations/rollouts avant une admission ou un refus ; leurs coûts
ne deviennent pas O(1). Allocations, captures, destruction et callbacks restent
à comptabiliser séparément de l’arithmétique locale.

Le plafond de graphe/préparation explicite de 3 Mio, les quotas par opération
de 100 000 contrôles et 8 192 prévisions, et le scratch d’intentions de 2 Mio
restent inchangés. Cela **ne borne pas le processus entier** : les plans, readsets
et traces JSON de la sonde ne sont pas tous admis à un ledger commun.

## Limites et suite

Il reste à construire le contrat natif propriétaire de guidance : autorité
explicite sur les participants, régions demandées distinctes des sous-régions,
observations immuables/stamps, budgets cumulés, annulation, certificats et
publication atomique. Les corps externes inconnus ne deviennent jamais
contrôlables par déduction. Puis intégrer C++/C/Java/Studio et étendre les
variantes, historiques et mesures avant une qualification produit.

La preuve couvre des sphères sur sol plan à repère fixe. Corps mixtes/inclinés,
physique hôte/Jolt, changements de terrain et garantie universelle de progression
ne sont pas qualifiés. Le SDK produit est inchangé depuis `e97cc405` ; ses anciens
benchmarks ne sont pas présentés comme une nouvelle campagne dans ce rapport.

La séparation entre évitement réactif et coordination locale est aussi étudiée
par [Dergachev et Yakovlev](https://arxiv.org/abs/2107.00246). Les dépendances de
routes sont une piste de prévention dans [C-ORCA*](https://arxiv.org/html/2606.22757v1).
Leurs hypothèses ne qualifient pas nos contraintes de jerk et de corps ; aucune
bibliothèque ou implémentation de ces travaux n’est intégrée ici.

[Qualification structurée](qualification.json), [archive](evidence.tar.xz),
[index SHA256](evidence-index.json).
