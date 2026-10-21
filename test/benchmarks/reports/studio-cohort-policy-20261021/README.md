# Grant collectif Studio persisté et contrôle explicite

Qualification ciblée du 21 octobre 2026, PLAN-001 / ARCH-001. Le schéma Studio10
conserve le grant natif, les modes ordonnés et le contrôle d'exécution collectif.
Le panneau et `Runner::prepareConfiguredStationaryCohort` réutilisent la
[transaction existante](../studio-cohort-publication-20261021/README.md).
Chargement, reconstruction et reset ne déclenchent rien. Le déclenchement après
blocage et son freinage autorisé restent ouverts ; les neuf grands cas restent
non résolus. [Contrat courant](../../../../docs/studio_stationary_cohort.md).

## Cinq catégories

1. **Codec et permission.** Rouge conservé : le codec précédent perd le bloc de
   grant. Vert : sauvegarde/chargement/snapshot conservent ses valeurs et l'ordre
   des modes. Cinq omissions ne créent aucun plafond implicite ; dix entrées
   malformées sont refusées. Quatorze demandes configurées incomplètes ou à
   échéance non représentable ne publient rien. Le port lie l'origine au temps
   courant et conserve le reçu d'un exécuteur déjà installé. Le lecteur9 qualifié
   refuse réellement10 ; les anciens formats restent lisibles sans opt-in.
2. **Consommateurs et ImGui.** Vingt contrats Windows et vingt Linux passent,
   dont l'ancien exécuteur, codecs/snapshots, placement, guidance, rapports,
   contrôles de configuration et corpus Recast édités aller/retour. Après revue,
   six contrôles Windows finaux passent avec desktop compilé. Le vrai panneau
   ImGui est piloté par événements souris, sans fenêtre de bureau externe :
   douze cas désactivés ne déclenchent rien, deux groupes mobiles refusent sans
   mouvement, deux clics autorisés et leurs refus de répétition donnent quatre
   arrivées Recast. Le port C++ configuré donne séparément quatre arrivées sous
   les deux modes ordinaires. Pas de qualification GUI globale/macOS.
3. **Anciens replays et limites réelles.** Neuf comparaisons Windows conservent
   strictement leurs faits hors CPU. Le comparateur vérifie précisément9→10 et
   le nouveau bloc désactivé/non accordé égal au DTO par défaut capturé ; seule
   cette migration documentée est ramenée à9 avant comparaison. Tout autre
   changement reste un échec. Les grands cas avant/arrière/ordre19 restent à
   61/23/25 terminaisons et conservent leurs refus. Le pilote64 sauvegarde puis
   recharge sa permission et appelle le nouveau port : refus de budget à
   1 594 pas prévisionnels/2 080 contrôles, zéro publication et zéro arrivée.
   Aucun corps, mode ordinaire, marge, plafond par défaut ou seuil n'est relevé.
4. **Architecture et suppressions.** DTO de permission dans `coordination/cohorts`,
   composition Runner existante et UI consommatrice dans `panels`. Le codec et
   l'éditeur de listes ordonnées sont partagés avec le détour individuel ; ses
   anciens helpers de liste/statut et sa boucle de décodage sont retirés. Les
   libellés ImGui sont des littéraux statiques terminés par zéro. Onze unités
   passent Clang/tidy ciblés, y compris les nouveaux headers de policy/codecs ;
   les échecs initiaux sont conservés. `readArrivalPlacement` passe de33 à20,
   le port configuré/les nouveaux helpers restent sous25. L'inspecteur acteur156
   est reproduit sur la source parente ; sérialiseur de formation31,
   `saveRunReport`129 et `stepFrame`29 restent des dettes ARCH-001, pas un audit
   global propre. Le contrôle de suppressions inclut build/CI/scripts/docs/tests.
5. **Mémoire et observation.** Memcheck sur transaction et codec : 898 460
   allocations libérées, zéro erreur. Le client appelle les fonctions de test
   réelles et lie les archives entières, sans objet de production substitué.
   Les chemins Runner/Recast/ImGui avec Jolt ne sont pas qualifiés par Memcheck :
   l'instruction AVX non prise en charge reste documentée dans le lot précédent.
   Image issue des rapports natifs du port configuré, générée avec
   `tools/visualization` et inspectée : bandes = réservations initiales,
   traits = poses exécutées, ronds/étoiles = départs/arrivées. La vitesse est une
   différence finie des traces ; les durées affichées ne prouvent aucun gain CPU.

Le SDK natif, son ABI1.137, les C/Java et les valeurs du schéma de navigation ne
changent pas. Les 21 benchmarks conservent la qualification du
[lot natif inchangé](../cohort-departure-grid-20261021/README.md) ; aucune nouvelle
campagne native/FFM inchangée n'est présentée comme une optimisation.
Les miroirs hôtes, acteurs, tables et traces gardent leurs contrats distincts :
ce lot ne clôt pas PUB-001 ni une borne RSS transversale.

Rejeu court GUI :

```sh
python tools/test/development.py --scope stationary-cohort-policy --build build/Windows/editor
python test/benchmarks/reports/studio-cohort-policy-20261021/verify.py --current
```

Recettes, sorties, configuration par défaut, échecs initiaux et hashes sont
retenus dans `evidence.zip`. Le suivi reste partiel, sans nouvelle case cochée.
