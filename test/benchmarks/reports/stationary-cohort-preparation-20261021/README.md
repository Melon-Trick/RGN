# Préparation collective stationnaire native

Qualification du 21 octobre 2026, parent `fa3eac0e`, PLAN-001 / ARCH-001.
Des prévisions qui terminent seules peuvent se croiser ; retarder les départs
ne suffit pas lorsque la fin du premier mouvement occupe la route du suivant.
Le producteur privé `StationarySerialPreparation` prépare maintenant chaque
route contre les positions initiales des membres encore en attente et les fins
réelles déjà prévues. Il compose le noyau d'ordres bornés et les contrôleurs
natifs existants, sans recopier recherche, fitting ou intégration physique.

**Le composant est privé : aucune nouvelle récupération collective Studio n'est
livrée. Les neuf grands refus Ground restent ouverts ; aucune case n'est close.**
Studio utilise la chaîne native partagée pour sa préparation individuelle
existante. Le certificat collectif, son admission mémoire complète, le
propriétaire public et le grant C++/C/Java/Studio restent à composer.

## Contrats et architecture

- `StationaryControllerRequest` et son staging décrivent une proposition
  indépendante, son support possédé et ses diagnostics. La chaîne native partage
  proposant, fitting et adaptation du contrôleur d'arrivée. L'ancien bloc Studio
  est retiré. Aucun réglage, défaut, mode public ou ABI n'est ajouté.
- `StationarySerialPreparation` satisfait `SerialCohortPreparation` ; le port
  `StationaryCohortCertificate` garde séparés sources, géométrie temporelle et
  publication. Le certificat doit couvrir tous les corps fixes, attentes initiales
  et occupations finales jusqu'au même horizon. Un ordre ne permet pas de déplacer
  les acteurs. Les contrôleurs et tables vivants restent intacts.
- Les entrées, profils, modes et contrôles empruntés restent figés et vivants.
  Les contrôles de chaque membre sont revérifiés après les callbacks : une
  annulation du premier membre pendant le certificat final refuse tout le groupe.
- La marge explicite vient du propriétaire de configuration. Elle élargit les
  copies spatiales des corps du groupe, sans modifier les observations physiques
  ni les corps fixes. Le certificat consomme la même valeur. Aucun repli vers zéro.
  Marges non finies/négatives et rayons physiques négatifs sont refusés.
- Les crédits physiques sont communs aux essais ; paires de proposition/fitting
  et expansions de routage restent cumulatives par membre. Un échec, retrait ou
  ordre différent ne rembourse aucun travail. Les dépenses d'un forecast qui lève une exception sont
  observées sans publier son propriétaire. Les exceptions étrangères de préparation
  ou certificat rendent le producteur inutilisable pour un nouvel essai.

Pour N membres, B corps fixes et L prédécesseurs conservés, un snapshot demande
O(B+N×L) temps et O(B+N) stockage admis ; les N snapshots peuvent retenir
O(N×(B+N)) corps. Chaque plan garde sa propre géométrie immuable. Le contrôle
des F signaux coûte O(N+F), sans allocation ; la comptabilité de sortie coûte O(1).
Les coûts de proposition, fitting, prévision, callbacks, allocations et réclamation
restent distincts. Les commentaires d'implémentation donnent ces hypothèses.
Aucun gain CPU n'est revendiqué.

La recherche est bornée par le grant explicite et reste incomplète : figer les
autres départs exclut certaines solutions conjointes. Le noyau énumère des ordres
finis ; ce n'est pas PBS. Les limites des priorités et la recherche de priorités
partielles sont étudiées dans [Ma et al., AAAI 2019](https://www.cs.sfu.ca/~hangma/pub/aaai19a.pdf) ;
leurs garanties de graphe ne sont pas transférées à nos corps continus.

## Cinq catégories retenues

| Catégorie | Périmètre |
| --- | --- |
| Géométrie et temps | 48 croisements indépendants refusés puis collectivement certifiés ; 48 occupations futures refusées malgré des départs sériels, puis contournées ; échelles, rotations, translations et ordre variés |
| Grants et refus | Quotas physiques 1/300, paire unique, capacité de corps, admission mémoire, source périmée, annulation tardive, exceptions et entrées invalides ; aucune sortie partielle ni crédit remboursé |
| Consommateurs et ports | 46 contrats Windows et 46 Linux, puis 13 contrôles finaux par OS et FFM/publication locale ; Recast édité aller/retour et desktop Windows inclus dans le périmètre initial, sans session GUI |
| Architecture et mémoire | Cinq unités Clang/tidy et complexités relevées ; Memcheck des deux exécutables configurés : 16 424 et 365 allocations libérées, zéro erreur/fuite |
| SDK et cas réel | Les 21 clients de benchmark sont identiques à la référence complète et leurs 21 contrats passent ; composition native du cas capturé ci-dessous, sous les mêmes crédits et plafond mémoire |

Trois défauts du lot préparé sont conservés en rouge/vert : annulation tardive
d'un membre, omission de la marge dans les indices spatiaux et réinitialisation
du quota d'expansions entre ordres. Ce sont des
contre-exemples avant intégration, pas des bugs attribués au parent livré.
Les premières erreurs de compilation de fixtures et d'includes restent dans les
preuves datées ; elles ne deviennent pas des passages.

## Cas capturé et limites

Le SDK final reprend trois membres exactement au repos avec 61 corps garés.
Sous le diagnostic explicite d'hôte cinématique exact à marge nulle, un ordre
termine trois prévisions : 369/340/319 commandes, 1 028 nouveaux crédits et
5 293/8 192 crédits cumulés avec les dépenses antérieures. Les débuts sont
0/6,1500003/11,8166673 s et la fin virtuelle 17,1333342 s. Le certificat natif
couvre les attentes et tous les corps fixes/futurs jusqu'à cet horizon.

Le ledger de candidats observe 60 844 octets retenus sous 2 Mio et revient à zéro.
Cela n'est ni un pic global ni une borne RSS : entrées préexistantes, JSON et
scratch/table du certificat diagnostique restent hors de cette admission.

La demande à marge 0,05 garde son refus initial : deux corps en attente ont
environ 0,00027 unité de séparation physique, donc leurs tubes demandés se
recouvrent déjà. Aucun ordre, budget ou délai ne sépare ces tubes au départ.
Cette observation concerne cet état capturé, pas une preuve d'impossibilité du
scénario depuis une autre décision antérieure. Le diagnostic à zéro ne remplace
jamais cette demande et ne clôt pas les neuf cas d'origine.

![Prévisions privées et refus conservé](conditional-cohort.png)

Axes identiques, projection XY. Gris : corps garés ; couleurs : trois membres ;
cercles : occupations ; lignes : prévisions ; étoiles : fins prévues. Aucun
mouvement Studio n'est appliqué par cette composition.

## Coût et observations conservées

Le commentaire d'optimisation décrit la retraite du lease temporaire du chemin
après son adoption admise par le plan, avant preview/prévision. Pour P points,
la comptabilité de libération coûte O(1), sans changer la borne O(P) ni le RSS.
Le comparateur strict a d'abord refusé la différence d'admission de 484 octets ;
cette sortie est conservée. La revue autorise uniquement une baisse de ce compteur
observé : trajectoires, physique, crédits, événements et refus restent comparés.
Les neuf replays finaux passent ce contrat de comparaison : quatre navigations
réussies, deux entrées de reprise refusées par le CLI et trois grands replays
toujours en échec, avec 61/23/25 états terminaux conservés. Seul le compteur
d'admission observée baisse de 484/160/160 octets dans ces trois derniers cas.
Ce passage de comparaison ne transforme aucun refus en navigation réussie.

Le profil porte sur 32 campagnes de contrats indépendantes, pas sur une exécution
collective Studio : **1 212 échantillons à 499 Hz**, aucune perte ni pile inconnue,
stdout ordinaire/profilé identiques. `MovementPreparationAccess` apparaît dans
90,26 % des piles pondérées, `makeIntent` dans 51,32 % ; ces parts inclusives se
recouvrent. En feuille : `Vec3::finite` 7,92 %, support géométrique 7,59 % et
certification du pas arrondi 6,77 %. Cette distribution décrit ce corpus fini et
ne démontre aucun gain CPU ni coût global des grandes foules.
[Flamme retenue](flamegraph.svg).

## Reprendre

Utiliser `tools/test/development.py --scope stationary-cohort-preparation`
ou `stationary-cohort-preparation-headless` avec l'arbre configuré et
`--publication`. Le scope vérifie les contrats internes et les anciens ports ;
il ne publie aucune nouvelle API collective C++/C/Java/Studio.

La suite doit fournir le certificat collectif commun sous admission, posséder
la capture entière avant callbacks, exposer le grant et raccorder la publication
avec l'exécution réservée. Préserver marges, budgets et refus ; reprendre ensuite
la récupération assez tôt pour éviter l'état dense capturé. PLAN-001, ARCH-001
et le budget transversal restent partiels.

Les sorties brutes, sources figées et contre-exemples sont conservés dans
`evidence.zip` ; `qualification.json` en donne les empreintes. Vérification :
`python -X utf8 test/benchmarks/reports/stationary-cohort-preparation-20261021/verify.py`.
Ajouter `--current` vérifie aussi les sources et exécutables locaux du lot.
