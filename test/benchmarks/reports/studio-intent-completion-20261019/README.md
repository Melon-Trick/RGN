# Studio — attente de complétion des intentions

Qualification du **19 octobre 2026**, PLAN-001/KIN-001/REG-002 ; référence `01e01a95`.
Le replay `stopping` Windows passe sous son timeout original de180s après
remplacement du polling temporisé par une attente explicite de complétion.
Le noyau de navigation, les prévisions, les budgets et les défauts sont inchangés.

## Cause et mesure

Le test dormait1ms avant chaque sondage du worker. Sur cette machine Windows,
64 observations de `std::this_thread::sleep_for(1ms)` donnent une médiane de
**15,57ms**, minimum12,23ms et maximum16,44ms. Le client original, instrumenté
uniquement pour rendre ses phases visibles, atteint **180,20s** et son huitième
scénario reste incomplet ; CPU du processus : **51,75s** (user42,22/kernel9,53).
Sept scénarios terminent avec toutes leurs assertions d'équivalence physique.
Leurs attentes cumulées valent environ24,4s pour1600 prévisions courtes par
scénario Ground. Les refus CTest antérieurs à180s restent conservés.

Après correction, le contrat CTest complet Windows passe en **62,70s**, sans
changer son timeout180s, ses huit scènes, les corps, la navigation ou les
assertions physiques. Pour le premier scénario, les1602 admissions différées
restent identiques ; attente cumulée **24415,3→750,982ms**. Cette mesure de
latence de test sur la machine ne constitue ni un gain CPU natif global ni un
pourcentage de vitesse déduit d'une exécution incomplète.

## Contrat et architecture

`RunnerIntentStep::waitUntilReady` attend le future déjà possédé avec une
échéance `steady_clock` choisie par l'appelant. `Runner::waitForIntentStepUntil`
expose cette opération au propriétaire Studio. Aucune durée par défaut ajoutée,
aucun réglage de scène ou configuration native modifié. Le propriétaire doit
sérialiser attente, publication et destruction. L'attente ne consomme pas le
ticket, ne déplace pas les pins et ne publie aucune frame : `step(document)`
effectue toujours les contrôles de révision, contrôle d'exécution et certificat
final. Pas de ticket renvoie false ; une complétion déjà prête peut gagner à
une échéance passée. L'expiration n'annule pas le travail.

La GUI conserve son polling non bloquant ; un consommateur qui choisit d'attendre
utilise le même travail, le même future et les mêmes propriétaires. Aucun pool,
algorithme, cache concurrent ou transport SDK ajouté. Le contrat et ses
consommateurs sont cartographiés dans `docs/frameworks.md`.

Par attente, le wrapper effectue O(1) opérations sur le future et utilise O(1)
mémoire auxiliaire ; aucune allocation ou copie de payload propre au wrapper.
J tâches requièrent J attentes propriétaires plutôt que R sondages. Le coût
d'ordonnancement, les primitives système, les réveils, le calcul du worker et
les réclamations restent distincts. La complexité de prévision native est
inchangée ; aucune garantie temps réel ni d'ordonnancement à l'échéance.

## Cinq catégories de preuve

1. **Cause et référence rouge.** Client original avec sorties de phase, toutes
   assertions conservées ; timeout180s, sept scénarios complets et un incomplet.
   Mesure indépendante de granularité du timer. Une correction de métadonnée
   est explicite : l'ancien script avait haché le checkout à la fin ; l'entrée
   instrumentée conservée a été comparée exactement à `01e01a95` avec seulement
   les substitutions de sorties de phase. Métadonnée initiale gardée séparément.
2. **Cycle de vie et non-publication.** Deux replays destination/stopping,
   chacun huit scénarios (Ground/Volume, monde édité et sens inversé), gardent
   corps/événements exacts à chaque frame par rapport au runner synchrone.
   Attente normale, échéance expirée, absence de ticket, reset, monde périmé,
   annulation et destruction restent contrôlés. Le délai de chaque prévision
   reste30s ; le timeout du contrat reste180s. Une attente prête ne publie ni
   corps, arrivée, événement, ni frame de timeline.
3. **Consommateurs maintenus.** Neuf contrats passent sur Windows et Linux :
   pas différés destination/stopping, prime Studio, préparation native/API,
   intentions, captures, remplacements et packages. Les quatre replays de prime
   et leurs refus d'allocation/annulations restent conservés. Ce passage ciblé
   n'est pas une qualification globale des tests Studio ni une session GUI.
4. **Faits et ownership.** Les14 rapports natifs complets de la référence sont
   identiques hors durées aux nouveaux rapports, flottants comparés bit à bit ;
   les16 nouveaux rapports sont conservés. Aucun état de mouvement ni mémoire
   modifié par l'attente. Noyau Linux `.a` identique à H et au lot mémoire par
   SHA-256 `e1c356b4cd45f58179c2fd3af9f0d3ba40188215b937930176db1c9506595dad`.
5. **Revue et profil.** Clang22 passe sur les deux unités ; clang-tidy22 passe
   sur le propriétaire. Le filtre du header `Runner` signale un padding hérité
   de36octets ; le même diagnostic exact est reproduit sur la référence avec
   les mêmes checks. Pas de suppression ni d'ordre de champs changé : constat
   sous ARCH-001/LINT-002, aucune propreté globale annoncée. Le profil CPU Linux
   du contrat stopping complet passe à99Hz/DWARF49152octets : zéro inconnu et
   aucune perte observée ; environ45,5% inclusifs dans le contrôleur et37,4%
   dans le rollout (chevauchements, pas une somme),0,14% dans l’attente.
   Les essais16K avec piles tronquées et65528octets avec pertes sont gardés ;
   un buffer4096pages est refusé par le système, sans changement de ses limites.
   Le [manuel perf](https://www.man7.org/linux/man-pages/man1/perf-record.1.html)
   décrit les paramètres de pile et de buffer d’instrumentation. Seul le profil
   final sans perte/inconnu sert à cette attribution ; aucun gain CPU revendiqué.

![Attribution CPU Linux](flamegraph.png)

Largeur : temps CPU utilisateur échantillonné inclusif ; hauteur : pile d’appels, couleurs
pour distinguer les fonctions. [SVG interactif](flamegraph.svg). L’attente
endormie n’apparaît pas comme calcul CPU ; les mesures murales sont séparées.

## Limites et suite

Les deux refus asynchrones découverts dans le lot mémoire ont maintenant une
qualification distincte : [oracle de prime](../studio-prime-decision-20261019/README.md)
et attente de complétion. Les neuf grands refus locaux restent ouverts, ainsi
que PLAN-001/ARCH-001 et les autres travaux de `remaining.md`. Les preuves datées
Ground, CBS borné, Java/FFM/publication et21comparatifs natifs du
[lot mémoire](../ground-route-observation-20261019/README.md) restent disponibles ;
aucune nouvelle campagne globale de ces périmètres annoncée ici.

Prochaine action : guidance/dépendances des membres encore mobiles sous les
permissions, corps au repos, réussites individuelles, ordres et plafonds existants.
Recettes, entrées, rapports et preuves négatives dans `evidence.tar.xz` ; manifeste
par membre avec relecture et SHA-256. Les exécutables restent privés.
