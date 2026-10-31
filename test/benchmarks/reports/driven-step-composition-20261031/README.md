# Pas piloté partagé et admission de l'hôte

31 octobre 2026 — ARCH-001/KIN-001, référence `32a0817b`.
Le pas natif de suivi/support consomme maintenant `IMotionDriverRollout`, plutôt
que d'imposer un modèle stateless à sa préparation corporelle. L'entrée publique
compose `StatelessMotionDriverRollout` et conserve son anticipation et ses budgets.
Le Lab peut composer le même pas avec la branche physique possédée, sans recopier
le suivi, le contrôle de support ou la publication du curseur.

## Frontière et responsabilités

`motion/control/driven_step.h` décrit le point de composition privé existant dans
`navigation_driven_motion.cpp`. Il valide observation/réglages/contrôleur, prépare
l'intention et la réponse, vérifie le segment de support, enregistre le suivi
puis publie le résultat. La politique incompatible refuse avant backend ;
l'origine est vidée avant travail et renseignée seulement pour une proposition
complète. Pas d'inférence d'origine par compteur ou statut. Le helper corporel
garde les mêmes calculs et promesses de parking ; aucun modèle physique n'est
caché dans un `INavigationMotionModel` dont le contrat reste stateless.

Ce point d'entrée est **un pas**, sans anticipation récursive. Son appelant
possède ce preview et fournit `anticipate` explicitement. Le chemin public
conserve intégralement sa boucle historique sous adaptateur stateless, y compris
les crédits de ses previews. La branche physique fermée n'est pas annoncée
comme implémentation de cette anticipation publique multi-pas.

Le `ControllerStepTransaction` existant garde l'unique checkpoint du suivi,
sans copie de géométrie. Refus/exception du pas restaurent ce suivi. Quand
l'hôte a encore des admissions à effectuer, il entoure ce même pas d'une
transaction extérieure et la commit seulement après ses contrôles. Plan/mode/
contrôleur restent stables, non déplacés et non réentrants pendant ces scopes.
La sortie d'origine d'un candidat reste un fait privé de préparation, sans
autorité de publication supplémentaire.

Le Lab exige désormais l'offset fini **centre physique moins ancre de navigation**
dans le constructeur privé `PhysicsMotionDriverRollout`. L'appelant le choisit
explicitement à partir de son contrat corporel. Le modèle de translation vérifie
toujours sa capacité native ; position source et réponse sont converties par le
même offset, vitesses inchangées, reçus physiques d'échec conservés dans leur
repère réel. L'ancienne signature sans offset est retirée et tous les consommateurs
sont adaptés ; aucune valeur implicite de rayon/hauteur/origine ajoutée.

Intent reste chez le contrôleur/réglages/profil. Le Candidate corporel et le
résultat de suivi restent privés pendant l'admission. Le Certificate de support
reste celui du plan retenu ; le rollout décrit seulement sa source physique
fermée. L'Admission extérieure de l'hôte conserve ou publie le suivi. World
reste ExecutionAuthority du corps : après publication interne, appliquer une fois
les **contrôles sélectionnés**, jamais la vitesse prévue dans un second servo.
Cette publication interne n'est pas une transaction de physique externe.

SOLID : contrats de driver et de pas dans leurs propriétaires Motion ; suivi,
support et checkpoint partagés, adaptation de repère dans l'adaptateur Lab,
câblage explicite chez l'appelant. Modèle stateless et rollout physique sont
substitués au point consommateur existant. Pas de nouvel Engine, bus, registre
global, wrapper de World ou branche par scène. Le pas garde O(1) stockage propre
de valeurs/checkpoint ; les coûts du suivi/oracle/fit/backend, callbacks,
allocations, diagnostics et libérations restent exclus. Aucun gain CPU annoncé.

## Qualification ciblée

![Quatre catégories d'admission et parité stateless](outcomes.png)

Les six seuls CTests `driven-motion`, `driven-motion-api`, `engine-driven`,
`engine-driven-interruption`, `engine-composite-traffic`, `lab-physics-branch`
passent avant/après par OS. Aucun Python, Java, Studio, Recast ou benchmark
général ajouté. Les sorties historiques sont comparées exactement, sans exclure
de métrique ni réordonner de ligne ; seules les deux nouvelles lignes de contrat
sont séparées. Les 90 variantes et 15 fits physiques précédents restent actifs.

Six cas natifs, deux sens et trois positions latérales, comparent le pas privé
à l'entrée publique sous choix explicite d'anticipation nulle. Sélection, réponse,
travail, cible, index et origine correspondent. Six refus extérieurs restaurent
le suivi ; une tentative suivante explicitement autorisée retrouve le résultat
de référence. La politique non supportée refuse aussi directement par ce port
avant le backend qui lèverait, sans origine résiduelle. Les anciens parcours
publics et refus continuent à qualifier leur périmètre antérieur.

Le Lab compose 48 tentatives sur le vrai pas natif : trois échelles, deux sens,
corps libre ou réellement endormi, quatre issues. Le couloir retenu est un
**Volume libre**, distinct des contacts du terrain Jolt ; aucun passage Ground
baked ou certificat de collision général n'en est déduit. L'ancre au pied vient
du corps observé ; son accélération provient d'un vrai tick supplémentaire après
le sommeil, sans dérivée inventée au moment où le solveur s'endort.

Les douze admissions réussies publient le suivi, puis appliquent exactement une
fois les contrôles : position avec offset, vitesse et dérivée observée égalent
la réponse prévue. Douze refus de permission gardent monde et suivi antérieurs.
Douze autres cas font réellement avancer le World après préparation : le read-set
solveur de la fixture constate ce changement, le contrôle candidat n'est pas
appliqué, le suivi revient au checkpoint et le changement externe reste présent.
Douze épuisements du ledger parent lèvent le refus typé, sans origine résiduelle,
nouveau pas réel ou crédit remboursé. Les crédits restent consommés après le
rollback extérieur ; destruction du candidat ne renouvelle pas la tentative.

Dix régions de calcul/cycle de vie sont conservées par comparaison de code :
seuls blancs/commentaires, receivers modèle→rollout et composition stateless sont
normalisés. Les deux préconditions nouvelles du port privé sont isolées : reset
d'origine et refus de politique. Arithmétique, réglages, callbacks, limites, parking,
support, publication et somme de travail ne sont pas normalisés. Contrats publics,
checkpoint et ajusteur sont inchangés. Douze revues strictes/cognitives sur trois
références et trois candidats passent ; cinq sources ont leur format vérifié.

Le premier build Windows échoue parce que le nouveau consommateur privé de test
n'a pas son répertoire d'imports internes. La cible seule reçoit cet include ;
les headers publics ne changent pas de portée. Revue : include direct du profil
ajouté ; le premier harness de référence ne trouvait pas sa copie de fixture,
réparée depuis la cohorte originale retenue. Diagnostics conservés, sans nouvelle
suppression ni seuil relâché. Mêmes arbres/outils réutilisés après échec.

## Limites et prochaine action

Le read-set et le refus de permission ci-dessus appartiennent à l'hôte de fixture.
Ce lot ne crée pas un service de fraîcheur de production pour toutes les mutations
externes. La gestion d'un effet physique terminé en erreur après publication,
son acquittement et sa resynchronisation restent à composer avec l'hôte.
Les workers sont fournis séparément ; la réservation capture métadonnées/payload
ne borne pas leurs ressources Jolt, géométrie, RSS ou CPU. Traiter leurs limites
manuelles dans le propriétaire et l'admission de tentative avant multiplication
en production. La composition au niveau service/Engine et les parcours
individuels/denses/perturbés complets restent ouverts, avec parités nécessaires
avant exposition publique. Aucun mode, ABI, défaut ou budget public n'est modifié.

**128/222**, 94 ouverts, 11 tickets actifs. Pas de clôture composite ni de
qualification globale déduite. Sources pertinentes, commandes, résultats et
diagnostics sont archivés et vérifiés avant retrait des seuls scratchs possédés ;
builds configurés et références actives conservés. Voir `storage.json` pour le
bilan effectif, y compris l'état réel du scratch WSL.
