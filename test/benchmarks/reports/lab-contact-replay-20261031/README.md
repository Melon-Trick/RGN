# Prévoir les contacts dans un World isolé

31 octobre 2026 — ARCH-001/KIN-001, référence `aae11ad9`.
Deux probes expérimentaux Windows/Linux utilisent le World courant et ses
bibliothèques configurées. **Aucun code de production, défaut, budget ou ABI
n'est modifié.** Ce lot établit une possibilité de prévision physique et son
prochain propriétaire ; il ne livre pas encore un modèle Ground ou du parking.

## Résultat exécuté

![Prévisions comparées à l'exécution réelle](outcomes.png)

Chaque catégorie couvre 18 variantes : trois échelles, sphère/capsule et trois
intervalles1/128,1/64,1/32. Par OS, les 1 170 pas réellement exécutés ont exactement
les mêmes valeurs observées que leurs prévisions isolées : position, vitesse,
activité, obstacle, compteurs de contacts, phase, cause, durée et masque backend.
Les tests comparent les valeurs, sans tolérance ni comparaison des paddings.
Cela ne revendique pas l'identité binaire de tous les états entre plateformes.

Les 1 710 évaluations isolées par OS comprennent 1 080 évaluations répétées depuis
le même snapshot, 90 rollouts de six pas et 90 replays après destruction des
corps source. Chaque rollout entier est calculé avant les six vrais pas source.
La préparation laisse identiques les octets du solveur vivant et son observation
publiée ; le World vivant n'est jamais restauré. Les 18 sources endormies et les
18 sources ayant touché l'obstacle mobile sont réellement observées.

Sur les 540 propositions immédiates aussi comparées à la formule libre du servo,
432 réponses diffèrent de cette formule au-delà de la précision float explicite
du diagnostic. Le rejeu complet correspond néanmoins exactement à leur exécution.
La lecture géométrique seule et le modèle libre ne sont donc pas les prévisions
de contact utilisées par ce résultat.

## État, ressources et hypothèses

Le probe capture `PhysicsSystem::SaveState` avec toutes ses composantes et copie
séparément les compteurs/observations possédés par World. Il restaure uniquement
un worker indépendant, initialisé avec les mêmes identités de corps, géométrie
épinglée et propriétés de création. Ce worker est réutilisé pour les branches ;
aucun World ou SDK n'est reconstruit à chaque évaluation.

La [documentation primaire Jolt 5.5](https://jrouwe.github.io/JoltPhysicsDocs/5.5.0/index.html#rolling-back-a-simulation)
limite le snapshot à l'état modifié par la simulation. Topologie, corps,
propriétés externes et ordre des contraintes doivent rester compatibles ; un
changement de friction ou l'ajout d'un corps ne sont pas couverts par cette
preuve. L'implémentation 5.5 vendored confirme les composantes sérialisées.
L'horloge absolue, les commandes et les intervalles sont fournis explicitement
et identiquement aux deux Worlds ; ils ne sont pas reconstruits depuis la pose.
Le snapshot seul ne recrée donc pas un monde ou son contexte temporel.

Les captures mesurées font 334 à814 octets pour ces trois corps. Pour S octets
sérialisés, le buffer possédé et ses copies coûtent O(S), hors parcours/verrous
backend, allocations et destruction. Ce nombre exclut maillage, corps, jobs et
le buffer temporaire 16 Mio existant de chaque World. Aucun gain de mémoire
totale, CPU ou aptitude à une grande foule n'est revendiqué. Les temps imprimés
ne mesurent que les doubles replays immédiats, hors capture source,
initialisation, rollouts et replays détachés ; aucun garde de performance changé.

## Décision d'architecture

Le prochain travail est dans le propriétaire de l'ajusteur existant,
`motion/models/navigation_motion_driver.cpp` : isoler l'évaluation immédiate et
de l'horizon derrière un contrat de rollout, avec l'adaptateur stateless actuel.
Conserver appels, ordre, exceptions, crédits cumulés et résultats avant de
brancher un backend de contact. Aucun nouvel Engine ni bus n'est nécessaire.

`INavigationMotionModel::step` reste un contrat stateless sur un état cinématique.
Le driver chaîne ces états pendant son horizon. Un worker de contact doit aussi
porter son historique solveur et son horloge dans cette branche ; ce probe ne
justifie pas de cacher un World vivant ou un cache global dans `step`, ni de
coder ces informations dans les champs métier de l'état. La future tentative
doit posséder contexte, source/observation, fork/reprise et limites de ressources,
avec refus explicites hors capacités. Les budgets de calcul existants ne
couvrent pas implicitement les allocations d'une physique supplémentaire.

Intent garde les choix et observations ; Candidate possède la prévision isolée ;
Certificate limite ce qui a été vérifié aux entrées figées. Admission et
ExecutionAuthority du World vivant restent inchangées. Un succès de replay ne
réalise pas une capture de parking, un arrêt instantané ou un acquittement hôte.
La prochaine extraction conserve ces propriétaires et les modèles existants,
sans nouvelle famille publique ni algorithme pendant la restructuration.

## Qualification et conservation

Les commandes de compilation/lien proviennent des caches existants. Le probe
compile la source World inchangée en tête de son unité et utilise un seul
overlay de header avec accès de diagnostic ; l'API de production reste privée.
Cet accès et les binaires expérimentaux ne sont pas livrés comme nouveaux ports.
Les sources/flags/logs et identités d'inputs sont conservés pour reconstruction.

Windows/Linux passent leurs seuls probes finaux. Sous Linux, la revue stricte
et cognitive de l'unité complète passe ; le format du probe est vérifié par
égalité stdin avec clang-format 22, les chemins `build/` étant normalement exclus.
Les diagnostics initiaux sont conservés : inclusion de `.cpp` signalée par GCC,
puis includes/helpers/overlay repris sans suppression. Aucun échec physique
n'est transformé en réussite par changement de seuil.

Aucun CTest supplémentaire, parcours Ground, Engine, Java, Studio, benchmark ou
profil global n'est lancé. Le contrat agent/body garde sa qualification distincte
dans le lot précédent. Les refus Ground linéaires, le raccord libre expérimental,
le parking et la compatibilité de mutations restent ouverts. **128/222**, 94 ouverts,
11 tickets actifs. Archive vérifiée avant retrait des seuls scratchs ; références
et builds configurés conservés, sans copie SDK.
