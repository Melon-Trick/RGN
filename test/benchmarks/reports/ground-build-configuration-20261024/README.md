# Préparation Ground contrôlée et intention figée

Qualification ciblée du24octobre2026,référence `bd81b9f5`. ABI publique1.139,
schéma et baseline164 conservés. ARCH-001/LINT-002/PLAN-001 restent ouverts ;
120 cases cochées/102 ouvertes,11 tickets actifs.

## Problème et résultat

Les valeurs finies des réglages ne suffisaient pas à rendre leurs calculs valides :
le témoin UBSan retrouve cinq conversions float→int hors représentation et deux
carrés signés débordants dans le builder original. Les refus d’allocation masquaient
ces causes sous allocationFailure. Une grille dont le produit dépasse les indices
natifs pouvait également atteindre l’allocation lorsque l’utilisateur accordait
un quota supérieur. Enfin,un callback de géométrie pouvait modifier les réglages
par un alias entre validation et construction,et mélanger les paramètres dérivés,
la grille et la politique de requête publiée.

Le propriétaire privé `ground_build_configuration.h` partage maintenant la
validation scalaire entre `GroundBuildSettings::valid()` et le build. Il prépare
les valeurs avant toute conversion risquée,sans clamp ni rayon de remplacement.
Les quotients et produits flottants ordinaires gardent exactement leurs opérations
binary32,ordre et arrondis précédents. La primitive lround de grille est conservée ;
quota utilisateur et capacité d’index/octet native produisent des refus distincts.
Une grande valeur de quota reste autorisée pour une petite grille représentable.

Le schéma autorise un milliard de cellules de côté pour les seuils de région :
rejeter les valeurs au-delà de46340 aurait réduit ce domaine. Les carrés sont donc
calculés exactement en int64 après élargissement,puis transmis sur64 bits jusqu’aux
filtres des trois partitions. Toute la plage non négative int32 publique est
conservée,jusqu’à INT_MAX. Les stratégies qui fusionnent comparent ce seuil élargi ;
`layers` conserve son comportement existant sans fusion. Aucun tableau ou compteur
par région/span n’est élargi. Seuls les seuils et valeurs transitoires changent de type.

Le build possède une copie complète des réglages avant la capture géométrique.
Cet **Intent** figé produit les paramètres du **Candidate**,la grille et la politique
publiée. Les calculs garantis et les limites représentables appartiennent au
**Certificate** de préparation ;ils ne prouvent pas toute la faisabilité géométrique.
L’**Admission** atomique existante reste seule propriétaire de la publication ;
aucune **ExecutionAuthority** de mouvement n’est ajoutée ou transférée. Le callback
peut modifier l’objet de l’application pour une prochaine demande,sans modifier
la demande déjà capturée. Tout refus conserve la génération admise et ses routes.

Les anciens helpers de validation/grille concurrents sont retirés du builder.
Son corps après création du contexte reste intégralement identique. Dans sept
fichiers de protocole/kernel région,seuls types de seuils et dépendances directes
changent ;les corps d’algorithmes restent exacts après normalisation de ces types.
Le protocole privé est élargi ;les comparaisons au SDK figé passent exclusivement
par les types publics inchangés. Aucun mode public,défaut,budget ou contrôle de
collision/qualité n’est modifié pour obtenir un passage.

## Cinq catégories

| Catégorie | Preuves et portée |
| --- | --- |
| Calculs et frontières |100 combinaisons ordinaires de taille,hauteur et échantillonnage conservent huit résultats précédents. Quatre frontières flottantes admises,11 configurations dérivées non représentables refusées,quatre tailles de région dont46341,un milliard et INT_MAX gardent leur carré exact.63 grilles avec échelles/origines/seuils d’arrondi reproduisent la primitive historique ;quota élevé,quota dépassé et produit non représentable sont distincts. |
| Publication et ports |Par OS,trois partitions couvrent33 refus de réglages avant capture/allocation native,six refus de grille avec ordre de capture conservé,trois snapshots adversariaux de callback et18 builds de grands seuils minimum/fusion. Neuf grands minimums donnent emptySurface,neuf grands seuils de fusion restent navigables. Les trois contrôles et les trois snapshots publient ;les requêtes trop larges restent refusées. Java/FFM :six admissions,24 INVALID_ARGUMENT et trois BUILD_FAILED par OS. Quinze contrats natifs et cinq contrats de ports par OS,suite Gradle/FFM/publication locale par OS,Studio navigation-build inclus ;aucune qualification GUI globale. |
| Mémoire et revue |Sept UB originales reproduites avec les sources et déclarations privées figées. Le test permanent et les cinq implémentations modifiées sont instrumentés ASan/UBSan/float-cast-overflow ;reste du SDK non instrumenté par sanitizers. Memcheck voit tout le SDK :2854 allocations/libérations,zéro erreur/fuite. Dix recettes C++ courantes et le nouveau header passent Clang22 strict. Aucun scan global propre déduit. |
| Replays externes |Dungeon,nav_test et undulating en marche,mondes édités et deux directions :208 paires référence/candidat sur les deux OS. Géométrie/payload/résultats conservés ;quatre champs CPU et identités de source locales sont explicitement distingués,avec bijections injectives et différences brutes retenues. Le timeout historique undulating-links600s n’est pas requalifié par ce lot. |
| Régression de performance |21 entrées Linux protégées passent,18 binaires identiques. Trois clients Ground modifiés utilisent huit triplets après chauffe et contrôles de référence,sans autre campagne/analyse pendant la mesure,sous les seuils originaux. Médianes processus référence/candidat :Ground192,102/196,614ms,streaming342,918/346,262ms,scénarios15,044/15,271ms. L’augmentation mesurée est conservée ;aucun gain CPU ni absence absolue de surcoût revendiqué. |

La préparation et la copie de réglages prennent O(1) temps/espace auxiliaire pour
le format courant,sans allocation,callback,horloge ni rétention. Chaque carré exact
est une opération sur un mot64 bits. Coûts des kernels,allocateurs et callbacks de
construction exclus de ces bornes ;les tableaux et leur complexité restent ceux
des contrats existants. Ce lot corrige sécurité et ownership,ce n’est pas une optimisation.
Les flamegraphs récents du [lot précédent](../ground-erosion-width-20261024/README.md)
restent un diagnostic daté du noyau d’érosion,pas un profil de ce nouveau lot.

[Visuel SDK figé](reference.png) · [visuel candidat](candidate.png),issus des captures
natives Dungeon complètes et inspectés. Chaque image compare ses consommateurs
monolithique/streaming :orange/bleu=routes,turquoise=corridors,gris=terrain/maillage,
tirets=frontières de tuiles. Axes identiques et relief×4 explicite ;durées locales
mesurées dans cette capture,seulement illustratives. Les parcours monolithique et
streaming peuvent différer entre eux ;chacun est conservé entre les deux SDK.

## Limites et suite

Restent à auditer les autres conversions des kernels adaptés et les capacités
encodées des spans/coordonnées ;ce lot garantit les paramètres traités et les
indices/octets de grille,pas toutes les représentations internes. Les unités
déclarées de l’échantillonnage restent à réconcilier :le facteur avant cellSize et
le seuil d’activation existants sont conservés. Le retrait des helpers/pipelines
adaptés sans consommateur reste la prochaine action. La partition publique layers
reste active. Les neuf grands refus locaux Ground et les autres dettes globales
restent ouverts ;aucune progression collective universelle ni sûreté physique hôte
ne découle de cette campagne finie.

Les expériences intermédiaires refusant les grands seuils de région sont écartées
car contraires au domaine du schéma. Un essai mélangeant les layouts privés avant/
après élargissement est aussi écarté :les véritables références finales utilisent
les parcours publics extraits du test permanent et le SDK figé complet,avec headers
publics inchangés. Les témoins sanitaires finaux utilisent les déclarations privées
figées. Ces essais sont conservés et marqués hors qualification,avec les erreurs
préparatoires d’include et de citation entre shells ;aucun échec n’est reclassé en succès.

[Qualification](qualification.json),[preuves et commandes](evidence.zip),
[vérificateur](verify.py). `python verify.py --check-source` contrôle empreintes,
faits et sources du lot. Les SDK de référence restent privés sous
`build/ground-build-configuration-20261024/reference`,reconstructibles depuis Git.
Aucune dépendance du runtime aux outils de preuve ;aucune archive de tickets clos.
