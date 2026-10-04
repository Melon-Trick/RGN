# CBS : contrats de valeur pour une borne triangulaire fractionnaire

PLAN-001 / ARCH-001, **5 octobre 2026**, référence
`21c186fdb4d641f489fd80edb095e5dbf0eb755f`. Primitives isolées, **aucune connexion au
solveur CBS ni intégration dans main**. Le triangle unitaire donne une borne
5,249999999999992 contre 4,75 pour une paire disjointe ; optimum indépendant 5,75.
Cela démontre un gain de borne dans ce contrat, aucun gain CPU/Studio.

## Cinq catégories

1. **Catalogues indépendants** : deux substitutions, chacune 1 680 cas, 26 208
   comparaisons avec les objectifs canoniques de feuilles réalisables énumérées.
   Tailles 3/4/8/12/24/64/128, cinq topologies, trois placements/ordres, huit
   exposants −1074 à 1000, coûts homogènes ou séparés de 50 exposants.
   Chaque composante future est au moins son minimum unaire ; les certificats
   de paires proviennent de la même table finie. 1 344 cas ont une solution,
   336 n’en ont pas : un nombre de borne ne conclut jamais noPath ou succès.
2. **Admissibilité fractionnaire** : 1 680 références rationnelles exactes
   énumèrent les poids 0/½/1 avec somme incidente≤1. Sur un triangle,
   la demi-somme des trois gains est admissible ; garder aussi le meilleur
   bord. Aucun cumul non justifié de groupes se chevauchant. Les trois cas
   unitaires permutés donnent gain 1,499999999999998, borne 5,249999999999992,
   toujours sous l’objectif optimal 5,75. Il reste à sélectionner les groupes
   de manière bornée et à vérifier les oracles réels/normalisations.
3. **Numérique/refus** : 22 refus runtime : négatif/NaN/infinity, arrondis
   upward/downward/toward-zero, FTZ/DAZ et étendues de somme 0/SIZE_MAX.
   La fixture restaure ses modes ; les primitives ne changent aucun mode
   d’arrondi, leurs opérations peuvent lever des flags flottants. Le build
   Clang22 fast-math est refusé par les diagnostics stricts de nombres
   infinis : refus conservé, aucun test runtime fast-math annoncé. L’algorithme
   exige IEEE binary64 nearest, calculs stricts et subnormaux graduels.
4. **Fondation isolée** : helper d’encadrement compilé sans include/link de
   navigation, 847 cas et 3 388 contrôles rationnels exacts : sommes bas/haut,
   différence positive basse et gamma majorant, overflow, subnormaux,
   nombres adjacents et amplitudes mélangées. Deux consommateurs distincts
   sont le gain triangulaire et l’admission numérique de l’objectif global ;
   ownership valeur/stack, pas d’allocation, callback, horloge ou état retenu.
5. **Architecture/conventions** : contrat de gain explicite, stratégie dans
   `coupling_bounds/fractional_triangle_cost.h`, plancher d’objectif séparé,
   arrondis techniques dans `framework/math/nonnegative_float_bounds.h`.
   La couverture fractionnaire reste distincte du matching disjoint existant.
   Lint strict 2 propre, cognition stratégie 3/plancher 3/gamma 6 ; tests/math et
   leurs conversions CLI séparés de tout moteur. Java/RGN/IDE/diff passent,
   figure inspectée, sources/binaires de production exacts. Les preuves
   CBS/Recast/Java et le profil Studio restent datées par identité ; aucune
   nouvelle campagne globale ni clôture de comportement/performance.

![Amélioration de borne sur trois permutations](bounds.png)

Axe commun : variation de borne, unités de coût du contrat. Les valeurs
restent sous l’optimum énuméré ; ce graphique représente les données du test
numérique natif, pas le temps ou la mémoire d’un solveur.

## Hypothèses et calcul

Le travail sur les [dépendances pondérées CBS](https://www.ijcai.org/proceedings/2019/0063.pdf)
motive une borne de coût issue des paires. Nous ne transposons pas un MVC
entier à des temps physiques continus : le certificat local utilise une
couverture duale fractionnaire. Si Δᵢ+Δⱼ≥wᵢⱼ et Δᵢ≥0, sommer les trois
inégalités avec coefficient½ donne ΣΔ≥Σw/2 ; un seul bord reste admissible.
Les poids incidents doivent rester≤1 ; plusieurs triangles ne s’additionnent
que sur des groupes disjoints dans la future politique.

L’encadrement de somme suit le modèle de
[Higham, 1993](https://nhigham.com/wp-content/uploads/2023/10/high93s.pdf).
Avec γ majorant γₙ₋₁ et coûts non négatifs, C₀≤(1+γ)Σu ; une future somme
canonique C≥(1−γ)Σf. Pour un gain réel admissible G, donc
C≥(1−γ)(C₀/(1+γ)+G). Chaque opération est encadrée vers l’extérieur ;
garder max(C₀, plancher) utilise aussi l’admissibilité initiale de C₀.
Les paires natives sont d’abord abaissées d’un voisin flottant avant
soustraction d’une somme unaire majorée. Les additions non négatives
subnormales sont exactes avec gradual underflow ; les cas FTZ sont refusés.
Ni epsilon de coupe ni tolérance corporelle modifiée. Cette preuve dépend
des minima unaires, des certificats de paires et du modèle numérique déclarés ;
les vérifier chez les consommateurs reste obligatoire.

Prochaine action : composer une politique de groupes triangulaires disjoints
avec un parcours partagé conservant la stratégie de paires originale, puis
qualifier contrôles/normalisations/PMR et les quatre originaux Studio sous
les gardes de travail/scratch courants. Ne pas recopier les oracles ou
modifier une clé admise. PLAN-001/ARCH-001/REG-002 restent ouverts ; les
huit 24 de production restent refusés au million, streaming échec/inconclusif.

`evidence.zip` : **40 entrées /105550 octets**,
SHA-256 `23a4cd74251e0f2c6be47fea0001768b91ab42dad6a43d0e48fc42fea23ea9d6` ; CRC, hashes et contenu relus.
