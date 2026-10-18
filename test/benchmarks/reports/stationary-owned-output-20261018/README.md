# Sortie stationnaire admise et indépendante du graphe

ARCH-001 / PLAN-001, 18 octobre 2026. Studio réservait un tableau de Vec3 selon
la borne structurelle des seeds du proposant natif, puis recopiait sa sortie en
PathPoint. Ce dimensionnement couplait le consommateur à la représentation du
graphe. Le même noyau fournit désormais un Path admis contenant seulement les
P points réellement retournés. La sortie publique vers un span conserve son
protocole, ses routes et ses compteurs.

Ce lot prépare l'amélioration des passages étroits ; il ne modifie pas encore
la génération des seeds, les objectifs, les permissions ou les limites de
reprise. Les alertes et verdicts natifs restent inchangés. PLAN-001 et ARCH-001
restent partiels.

## Contrat et architecture

`StationaryRouteOutput` impose admission privée puis publication non levante.
Les adaptateurs span et Path partagent validation, séparation, contrôle, recherche
et dernière garde de publication. Ils convertissent des données ; ils ne sont
pas deux algorithmes de navigation. Les vues directes ou indexées restent
empruntées pendant la résolution. Aucun callback étranger ne suit la dernière
garde avant les écritures ou transferts de propriétaires.

Le graphe et le routeur sont libérés avant l'admission du résultat possédé.
Les nœuds/identifiants restent vivants pendant la copie. Le propriétaire de
source est déplaçable par construction et non assignable : une affectation
membre à membre pourrait rendre son ancien crédit avant de libérer son Path.
La destruction libère le payload avant le lease. Studio conserve ce lease
pendant l'adoption du Path par MotionPlan, dont la génération possède sa propre
admission ; leur chevauchement est intentionnel et reste soumis au ledger.

Le helper est privé à Motion ; aucun algorithme n'est recopié dans Studio,
C ou Java. ABI1.130/560 exports, configuration et baseline numérique inchangés.

## Coûts et mémoire mesurée

Pour B corps garés, V nœuds, E arcs et P points de sortie : le consommateur
réservait O(B) Vec3 en plus du Path O(P), et copiait deux fois les coordonnées.
La sortie possédée construit directement les P PathPoint, O(P) temps/payload ;
la publication déplace O(1) propriétaires. O(V) nœuds/identifiants sont encore
empruntés pendant la copie, mais le stockage du graphe/recherche est déjà retiré.
Le retrait conserve ses coûts O(V+E) et d'allocateur. Géométrie, recherche,
callbacks, fitting et adoption gardent leurs coûts propres. Aucun gain CPU
global ni plafond RSS n'est revendiqué.

| Lissage / entrée, 64 sphères | Checkpoint avant | Après | Différence |
| --- | ---: | ---: | ---: |
| 1 / original | 171128 | 169280 | −1848 octets |
| 1 / rotation | 252068 | 250844 | −1224 octets |
| 1 / ordre inversé | 207616 | 206008 | −1608 octets |
| 9 / original | 164356 | 162412 | −1944 octets |
| 9 / rotation | 100884 | 99612 | −1272 octets |
| 9 / ordre inversé | 80768 | 78248 | −2520 octets |

Il s'agit du maximum échantillonné aux checkpoints du coordinateur, pas du pic
transitoire complet. Les plafonds de préparation sont ceux des scènes,3Mio
explicitement choisis ; ils ne sont pas relevés. Les corps/contrôles retenus,
les charges de fitting et les anciennes/nouvelles générations gardent leur
contrat. Les données brutes et comparaisons distinguent ce seul champ ressource
des autres faits natifs.

## Cinq catégories de qualification

1. **Contrat commun de sortie** :216 variantes natives de trois stratégies,
   trois échelles, quatre rotations, deux ordres et trois différences de hauteur
   comparent points exacts, expansions et travail entre span et Path possédé.
   L'oracle long-double indépendant vérifie les chords. Les charges survivent
   au graphe et se libèrent avec le résultat.
2. **Admission et publication** : quatre cas directs à un/deux points, budget
   exact ou un octet insuffisant ; construction par déplacement et interdictions
   statiques de copie/affectation. Deux callbacks après admission du staging
   déclenchent annulation ou révision ; aucune sortie/charge ne subsiste sur refus.
   Les refus historiques du proposant et les gardes Studio restent conservés.
3. **Consommateurs et ports** :15 contrats finaux Windows et15 Linux via
   development.py, dont corpus Recast édité aller/retour, contrôleur, C11,
   transactions Studio et gardes de frontières/configuration. Desktop Windows
   compilé. Gradle nativeTest/FFM/publication passent ; Windows réutilise cette
   qualification après la seule restriction de déplacement du propriétaire privé,
   puis capture le C courant. Les72 cas/288 points et compteurs sont identiques
   en C/Java et aux références, sur chaque plateforme. Aucun Java recompilé par
   un runner autonome après Gradle.
4. **Replays et ressources** : six grandes variantes par plateforme utilisent
   leurs scènes précédemment retenues, graphe grossier, grants,3Mio et observation
   après stall jusqu'à3600pas. Tous les faits natifs hors six chemins CPU et le
   checkpoint mémoire ci-dessus restent identiques à leur référence de plateforme.
   Ce champ mémoire est comparé séparément, toujours en baisse ; audits balayés
   et gardes individuels passent. Les écarts flottants interplateformes déjà
   mesurés≤1,91µm ne sont pas effacés par une comparaison à une autre plateforme.
5. **Portabilité, revue et anciennes charges** :Clang et ASan/UBSan partiels ont
   chacun dix reçus passants (quatre unités, deux archives copiées, deux liens,
   deux contrats). Objets inchangés non instrumentés ; aucun sanitaire global
   revendiqué. Deux unités de production passent le lint strict, diagnostics
   cognitifs retenus. Les21 benchmarks historiques relient les mêmes objets,
   arguments et baselines protégés ; leurs exécutables sont identiques au parent.
   Leurs21 contrats absolus passants sont réutilisés par cette identité, sans
   attribuer de vitesse à ce lot ni transformer les anciens refus datés en passes.

Les chemins/positions étant identiques, les
[visuels natifs précédents](../studio-stationary-guidance-20261018/README.md)
restent applicables. Leurs figures distinguent fins observées et événements
d'arrivée ; les alertes et verdicts failed des grands cas sont conservés.

## États intermédiaires conservés

Le premier lancement Linux expire après600s pendant la régénération CMake,
avant compilation/tests. Ce rapport reste en échec. La reprise dispose de1800s
pour le **lanceur de build**, et aboutit à un build de844,24s, puis15 tests et
FFM/publication. Aucun délai CTest, seuil de performance ou budget produit n'est
augmenté. Le processus et ses enfants sont vérifiés terminaux avant modification.

La première version du propriétaire permettait implicitement l'affectation par
déplacement ; elle est remplacée par le contrat non assignable et la construction
directe du consommateur. Son passage Windows et son snapshot ne qualifient que
cet état intermédiaire ; les15 tests finaux et compilateurs portent sur le code
verrouillé. Une ancre de recette formatée a échoué pendant cette migration : le
test est réparé explicitement, sans relancer le script partiellement appliqué.

Une recette de copie Clang omettait les logs commençant par rgn. Les originaux
/tmp et reçus étaient intacts ; tous les logs sont récupérés, puis la recette est
corrigée pour les sanitaires. Les sources de benchmarks sont des snapshots
exportés sans .git, pas des worktrees. La révision du Git producteur et les deux
archives d'export sont vérifiées, ainsi que chaque objet et fichier protégé.

## Limites et suite

Cette extraction ne résout pas le manque de seeds du graphe ni les reprises
après changement d'occupation. Le prochain lot possède déjà un témoin géométrique
certifié et un prototype isolé ; il doit être intégré sous contrats de génération,
avec noyau partagé et travail cumulatif, puis requalifié séparément. Ne pas
réinitialiser les quotas, forcer un repos approximatif ou déplacer un voisin garé.

Le dossier `diagnostic/` de l'archive conserve ces entrées privées : six sondes
gardent les faits de simulation, puis un témoin à cinq points passe le certificat
natif, le terrain, le fitter et le contrôleur,10653/100000 checks cumulés. Le
prototype de cols inter-obstacles passe26→40 fins observées sur la rotation du
mode9 ; les cinq autres cas conservent leurs faits hors CPU. Son cas changé est
retenu avec sa trace complète, son audit et sa scène ; les autres traces se
réutilisent seulement par égalité aux faits déjà archivés. Ces sources sont des
entrées de validation, **aucune génération de cols n'est livrée par ce commit**.
La tentative de barrière n'établit aucune impossibilité ; le premier raster à
réserve uniforme trop conservative et les recettes intermédiaires sont conservés.

Restent les refus/cas de congestion décrits dans remaining, les coûts/directions
source non représentés, les capsules lentes historiques, grandes réservations,
parité physique C/Java à huit, corps mixtes/inclinés et physique hôte. Ce rapport
ne qualifie pas toutes les scènes Studio, une session GUI interactive, les autres
domaines ni la totalité de l'architecture.

Archive vérifiée :[validation.tar.xz](validation.tar.xz), 13401804octets ;SHA-256 `20fdd44ad9d033f0549213f983de17930217b62b580b0b941f2e734f8816b682`. 225entrées relues contre le manifeste. Exécutables/objets exclus de Git.
