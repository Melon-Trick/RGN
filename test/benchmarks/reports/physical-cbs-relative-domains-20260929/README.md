# Domaines CBS physiques exacts

Le CBS conserve la somme des temps d’arrivée comme objectif et les plafonds existants. L’optimisation choisit un domaine interne équivalent quand chaque agent possède une seule route et que les dates appartiennent à une grille dyadique certifiée. Les catalogues et dates non admissibles restent dans le domaine général. Aucun mode public nouveau.

Les SHA256 de `sources.json` normalisent les fins de ligne en LF, pour rester stables après une restauration Git Windows.

## Contrat et responsabilités

`ReservationCbsDomain<State>` impose initialisation et séparation d’un conflit. `CbsSearchNode<State>` garde choix, coût et numéro d’admission communs ; chaque stratégie possède son état typé : égalités d’options, ou bornes de différences temporelles. La seule boucle best-first possède admission, déduplication, ordre coût/numéro et sélection du résultat. Les services empruntés partagent options, coût, oracle, contrôles et PMR. Les implémentations restent dans des fichiers distincts.

Le domaine relatif certifie une bande entière de différences interdites par l’oracle continu existant, avec travail décompté pour chaque tick interrogé. Les branches `tb−ta ≥ 1−lo` et `ta−tb ≥ hi+1` couvrent exactement son complément. Fermeture des différences puis relèvement aux prochains départs admissibles produisent le plus petit vecteur admissible, même si les contraintes tierces créent des trous. Ce raisonnement ne s’applique qu’à une route par agent.

Les dates et quantum sont des multiples d’une unité dyadique g. La garde 4M/g ≤ 2^52 rend décalages et différences exacts. Retirer le minimum des deux délais supprime seulement une attente commune aux positions initiales séparées. Garder l’horizon commun ajoute une queue où les deux agents étaient déjà au repos. La preuve porte sur l’existence d’un conflit ; elle ne prétend pas conserver bit pour bit son premier instant.

## Bornes et refus

Avec D ≤ INT64_MAX/4, toutes les bornes retenues appartiennent à [−D,D]. Une somme de fermeture appartient donc à [−2D,2D] ; toute borne >D ou cycle positif est refusé avant stockage. n² et ses octets sont contrôlés avant allocation. Chaque coût individuel et chaque somme partielle sont vérifiés finis avant admission.

Un invariant temporel inattendu demande explicitement une reprise dans le domaine général. La recherche détruit les scratch abandonnés, libère leurs octets vivants et conserve ledgers, pic mesuré, expansions et admissions. `Reclamation::forbidden` interdit les callbacks d’éviction sous verrou ; il n’interdit pas la désallocation normale. Aucun budget n’est réinitialisé.

## Validation conservée

- Différentiel temporel du reviewer conservé : 20 000 paires, 8 093 conflits, comparaison segments absolus/normalisés et index dans les deux cas. Échelles dyadiques 2^-30 à 2^30, origines 0/1024/2^40/2^49 unités, véritables attentes initiales/finales (`relative_time_differential.cpp`, résultat antérieur de revue conservé).
- Deux oracles exhaustifs indépendants : 256 problèmes à trois agents, 125 affectations par cas fixe et 1 000 par catalogue. Chacun retrouve exactement 240 optima et 16 impossibilités. Le test commun énumère les affectations et tous leurs segments ; il ne réutilise ni domaines, ni index, ni cache CBS.
- Gardes ciblées : coût infini par somme de coûts finis, dimension de matrice excessive, cycle positif, départs autorisés avec trous, partition exhaustive, choix dyadique et véritable attente finale.
- Contrats CBS antérieurs : trajectoires physiques dans les deux sens, quotas/contrôles et 11 refus d’allocation ; catalogues 2/16/64 agents dans les deux sens.
- Dungeon 8 et 16 agents, original/édité dans les deux sens : 8/8 arrivées collectives réussies. 10 à 27 admissions et 625 133 à 2 270 154 expansions, sous le plafond inchangé de 16 millions. Séparation minimale mesurée ≥0,421 m. Coûts inchangés par rapport au prototype monolithique vérifié.

Les sondes recompilent les unités concernées contre des archives natives cohérentes. Ce dossier précède le checkpoint partagé du coordinateur. Les autres tailles/cartes, dont les anciennes préparations Undulating refusées avant recherche, ne sont pas déclarées validées par ces résultats. Aucun gain de temps mural n’est revendiqué ici.

## Vues des replays

`dungeon-8.png` et `dungeon-16.png` proviennent exclusivement des CSV natifs conservés compressés. Une couleur par agent, carré au départ et cercle à l’arrivée ; projection xy à échelles communes, séparation mesurée en 3D. Les quatre variantes ont été inspectées sur chaque image. Régénération : `python tools/visualization/render_cbs_domains.py <trace.csv.gz> <journal.log> <image.png>`. Aucun mouvement n’est reconstruit ou simulé par le renderer.

## Extension aux catalogues

Le lot suivant étend les contraintes relatives aux chemins fixés par partitions et ajoute un minorant admissible de paires disjointes. Undulating 16 passe ses quatre variantes sous les mêmes plafonds ; [preuve détaillée et image](catalogs/README.md). Les résultats historiques ci-dessus décrivent la version à chemin unique.

## Validation commune supplémentaire

La campagne `build/plan-team/cbs-scale/20260929-115749-a2e8e2e0` passe **8/8** cibles :
Dungeon et Undulating, groupes de 2, 4, 8 et 16, avec chaque fixture originale/modifiée
et les deux sens de trajet. La durée totale de validation est **107,50 s** ; il ne s’agit
pas d’une mesure de benchmark. Les rapports natifs de cette campagne sont inclus dans
l’archive commune du dossier de preuves [`integrated-planning-20260929`](../integrated-planning-20260929/README.md).
