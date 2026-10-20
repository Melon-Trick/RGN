# Prévisions ordinaires explicites — 20 octobre 2026

PLAN-001 / KIN-001 / ARCH-001. `tracking=0` reste le défaut du schéma ;
`brakingPrefix=1` est un choix explicite. Ce lot fournit les comportements à
conserver dans un futur contrôleur préparé, **pas encore le sélecteur natif**.
Le suivi livré reste qualifié à 47/50 dans son corpus antérieur ; les trois
refus isolés et les neuf grands refus locaux Ground restent ouverts.

## Contrat et architecture

`prediction_detail::Context` emprunte le contrôleur, l'observation, le candidat
déjà certifié et deux ports du même noyau physique. La table immuable choisit
`tracking.cpp` ou `braking_prefix.cpp`. `prefix.h` partage l'intégration ;
`movement_prediction.cpp` garde validation, rollback et récupération.
L'ajout ne copie ni algorithme dans les bindings ni route dans les stratégies.

Le quota N inclut la commande candidate : O(N) appels au noyau par certificat,
O(1) stockage auxiliaire, aucune allocation retenue par agent. Les coûts propres
du noyau, des oracles, allocations et destructions restent distincts. Le suivi
conserve son préfixe glissant : O(S+N) appels pour S observations réutilisables,
pire cas O(SN) sous invalidations. Le freinage ne réutilise pas une queue de suivi.
Repos terminal et horizon fini ne sont pas un certificat de progrès universel.
Les crédits et effets des callbacks ne sont jamais remboursés par le rollback.

## Cinq catégories

1. **Comportement commun.** 72 variantes de coin par mode, soit 144 cas : trois
   échelles, quatre rotations, trois plans et deux ordres des obstacles.
   Chaque cas compare commandes et progression avec/sans workspace, puis vérifie
   dynamique, support balayé et arrivée au repos exact. Quotas zéro/un,
   exception/rollback et terminaison anticipée au repos sont exercés pour les
   deux modes ; le réemploi conserve ses cinq horizons et invalidations. Le SDK
   complet reconstruit rejoue aussi les 50 diagnostics conditionnels avec chaque
   politique : suivi 47/50, freinage explicite 50/50. Ce sont des prévisions
   isolées contre les corps fixes capturés, sans publication de groupe.
2. **ABI et bindings.** ABI 1.132 ; champ à l'offset 168, structure 176 octets
   sur le contrat 64 bits. Allocation ancienne de 168 octets avec padding non nul
   acceptée sans lecture du mode ; extensions tronquées et IDs inconnus refusés.
   Anciens constructeurs Java conservés, choix préservé par les copies fluentes
   et snapshots. Un modèle piloté refuse `brakingPrefix` avant son exécution,
   sans consommer la progression ni substituer le suivi réactif. Memcheck ne
   signale aucune erreur ni fuite définitive dans le contrat C des préfixes courts.
3. **Consommateurs historiques.** Windows : 30/30 CTest, desktop compilé et
   Gradle `check nativeTest build verifyPublication` passants. Recast Dungeon
   aller/retour avant/après édition, replanification Studio et variations de
   support/dynamique incluses. Linux : 28/28 et les mêmes tâches Gradle passent.
   Les états physiques, statuts et rétentions des 50 diagnostics de suivi sont
   exactement conservés. Recast termine à 1799/1800 avec le suivi ; le freinage
   reste incomplet à 1800, sans collision signalée. Ce refus conservé exclut
   son emploi comme remplacement global du mode par défaut.
4. **Studio et image.** Même scène historique d'escalier, deux choix explicites,
   géométrie et autres réglages identiques : 724 pas / 12,066667 s pour le suivi,
   731 / 12,183334 s pour le freinage. Le garde existant vérifie arrivée,
   balayages corporels, limites d'accélération/jerk et épisodes lents. Les valeurs
   sont du temps simulé, sans comparaison CPU. Capture inspectée ; aucune session
   GUI interactive ni physique hôte simulée n'est qualifiée.
5. **Revue et configuration.** Cinq unités passent Clang-tidy 22 avec les checks
   configurés, filtre des headers propriétaires. Dix tests du garde de parité,
   dont trois mutations de la nouvelle famille, et huit tests de l'outillage
   passent. Baseline numérique inchangé : 164. Aucun défaut, horizon, plafond
   ou contrôle physique n'est relevé/affaibli.

Les refus de compilation de la nouvelle fixture et du garde numérique sont
conservés, ainsi que les diagnostics Clang initiaux. Le helper de fixture
existant vérifie le plan ; les includes deviennent directs et l'interdiction
de déplacer le workspace est explicite. Le zéro de padding est une constante
structurelle documentée, jamais un réglage ; le baseline n'est pas agrandi.
La première configuration Linux a été interrompue pour corriger ce constat,
pas à la suite d'un timeout d'observation.

Le premier comparatif du harnais isolé refuse l'égalité des compteurs : son
ancien objet appelle `MovementController::update` directement, tandis que le
harnais fraîchement compilé utilise le workspace du rollout déjà livré. Les
symboles des deux objets établissent cette différence. Tous les champs hors
compteurs de travail sont conservés, y compris les états, statuts et rétentions ;
chaque compteur de travail est contrôlé séparément sans hausse admise. Cette
différence du harnais ne constitue pas un nouveau gain du SDK ni une mesure CPU.

## Rejeu et limites

```sh
python tools/test/development.py --scope motion-prediction --build <build-configure> --jobs 4 --publication --output <rapports>
python -m unittest discover -s tools/test -p test_java_api_parity.py -v
python tools/config/audit_numeric_defaults.py
python tools/visualization/render_prediction_modes.py <suivi/report.json> <freinage/report.json> image.png --configuration "Windows GCC13 Release"
python test/benchmarks/reports/ground-prediction-modes-20261020/verify.py
```

Pour les 50 diagnostics, extraire `evidence.tar.gz` dans un dossier vide, puis
appeler `replay.py --inputs <extraction>/inputs --build <build-Linux-configuré>
--output /tmp/rejeu-modes` depuis le dépôt, après le scope de développement.
Ce rejeu portable a été exécuté sur le SDK complet. Le harnais est recompilé
avec les options du build ; aucun objet d'algorithme n'est remplacé.
Seule la cadence `time_step_s` consommée par le harnais est extraite des grands
rapports sources ; leurs empreintes et cette projection sont archivées. Les
scènes, captures physiques, références et résultats nécessaires sont conservés.

Le scope Windows final ajoute le desktop et les deux gardes de frontière Studio.
Le scope Linux headless conserve les 28 contrats de `motion-prediction`.
Le rendu utilise uniquement les traces et mesures natives ; orange = suivi,
bleu = freinage, gris = géométrie, point = départ, étoile = fin observée.
Les deux traces partagent exactement les mêmes axes et unités.

Les 21 benchmarks ne sont pas requalifiés par ces tests ; aucun gain CPU,
qualification mémoire transversale ou passage global du dépôt n'est annoncé.
La préparation multi-politique doit encore conserver son choix dans le
contrôleur retourné, partager quotas/ledger/échéance et publier atomiquement.
Elle doit distinguer les refus géométriques des refus de ressources : l'oracle
booléen existant peut aussi refuser après épuisement de son budget. Ne pas
déduire de ce seul booléen l'autorisation d'essayer une autre politique.
Le témoin hors ligne 50/50 du lot précédent ne devient pas un résultat livré.

![Deux politiques explicites sur les mêmes escaliers](prediction-modes.png)
