# Admission collective des clôtures natives

Sous ARCH-001/KIN-001, depuis `d991d16d4dfec57c4a2028f6fb10ed72b5a93833`,
`ServiceUpdate::acknowledgeAll` compose les contrats de reçu et de publication
terminale existants. Il ferme le manque de propriété démontré par une boucle
d’acquittements individuels : cinq membres peuvent finir avant le refus du sixième.
Cette référence est retenue comme témoin du contrat **individuel**, qui n’a jamais
promis une atomicité de groupe ; aucun ancien CBS ou nouvel algorithme n’est en jeu.

Le propriétaire synchrone privé `ServiceUpdate::CompletionBatch` reste dans
`movement_acknowledgement.cpp`, sans nouveau fichier de production ou Engine.
Son protocole est explicite :

```text
Forme / propriétaire / consommation → métadonnées admises → doublons
  → prise de tous les claims → contrôles natifs communs de tous les membres
  → préparation de toutes les publications et sorties
  → publication sans échec des états puis sorties → réclamation différée
```

Les vues empruntées, observations, Service et sorties restent exclusifs et
stables pendant l’appel. Les callbacks de query ne réentrent/mutent aucun
participant ; la réclamation peut inspecter les faits cohérents, jamais modifier
les propriétaires participant encore au scope. Le résultat typé indique statut,
index dans l’entrée d’origine, cause native éventuelle et **claims pris ou non**.

Un refus de forme, propriétaire, consommation, doublon ou admission initiale de
workspace préserve les claims. Ensuite **tous** sont consommés avant la première
query de domaine, y compris en cas de refus ou exception. Aucun retry implicite.
Les sorties du demandeur restent inchangées sur tout refus/throw. Après succès,
elles suivent son ordre ; leurs anciens payloads et tous les contrôleurs retirés
restent détenus jusqu’après publication complète, via swaps non levants.

## Validation ciblée

Cinq seuls CTests `service-destination` passent avant/après par OS :
navigation-service, movement-controller, engine-driven, engine-driven-interruption
et lab-physics-branch. Les deux dernières évolutions de fixture sont rejouées
uniquement dans navigation-service ; aucune production ne change après ce groupe
de cinq. La source finale est reconstruite, ses empreintes et celles des unités
de production correspondent aux **14 décisions Clang22 strictes/cognitives**.

| Catégorie | Cohortes/OS | Résultat |
| --- | ---: | --- |
| Six membres intacts | 6 | 36 clôtures, sorties dans l’ordre demandé |
| Dernier membre invalide / dernière query qui lève | 6 | 3 refus `invalidObservation`,3 exceptions originales, zéro publication |
| Dernière requête remplacée explicitement | 6 | `stalePublication`, aucune autre requête modifiée |
| Identité dupliquée / reçu d’un autre Service | 6 | 3 doublons/3 `wrongOwner`, claims préservés |
| Ressources occupées avant / après prise des claims | 6 | 3 refus avant claim/3 après, sorties et états inchangés |

Trois échelles, deux ordres d’entrée ; **30 cohortes/cinq catégories par OS**,
36 clôtures et24 cohortes non publiées. Le provider/oracle analytique retenu
implémente les contrats existants, sans modifier Service, les acteurs ou sa
géométrie pendant les queries. Un autre consommateur occupe explicitement les
crédits restants du ledger partagé ; aucune limite par défaut n’est augmentée.
117 queries mesurées dans cette matrice ;21 tentatives prises consomment tous
les claims.12 refus de forme et21 replays prouvent l’absence de prise/requery
implicite. Tous les crédits de workspace sont libérés, sans remboursement de travail.

Dix sous-cohortes supplémentaires, de **1/2/3/4/6 membres**, dans les deux ordres :
32 clôtures et projections complètes concordantes avec l’état Service après
publication (identité, requête, état, chemin, destination, segment, diagnostic,
progression et absence de nouvelle commande). Agents, claims et buffers hors
du lot restent inchangés. Le test de référence individuel conserve5 clôtures
avant1 refus ; il est séparé des résultats de l’API collective.

Les **12 526 anciennes lignes natives** restent exactes par OS hors fins de ligne,
y compris les anciennes clôtures/retentions et les vrais parcours World/Service
du contrat Lab. L’ancienne API individuelle est conservée pour son usage propre,
sans nouvelle allocation de batch ou changement de ses règles.

La première revue refuse la complexité52 du nouveau témoin monolithique, une
initialisation redondante et un include direct manquant. Le témoin est séparé
en setup, capture, invocation et vérifications sous son propriétaire `Case`.
Une seconde remarque impose l’initialisation membre de la mesure mémoire :
son helper garde le point de mesure **après** la configuration. Aucune suppression,
hausse de seuil ou correction de production pour une identité de fixture.

## Architecture, coût et limites

Les candidats ne publient rien ; l’admission réutilise `MovementStep::admitCompletion`
avec ses checks de route/support/réservation et ses refus de contexte. La
publication réutilise `DestinationCompletion` et `ClearPublication`. La projection
préparée passe par `Implementation::output` ; le progrès après clear provient
d’une copie/reset du moniteur existant, sans recopier ses règles numériques.
SRP : vérification, admission, préparation, publication et réclamation séparées.
OCP/DIP/LSP : mêmes contrats et propriétés natives, sans allowlist ou stratégie
dupliquée dans le coordinateur. ISP : seules les vues de clôture sont demandées,
aucun monde physique, moteur parallèle, navigation ou bus global.

Pour N membres, O(N log N) comparaisons de handles et O(N) métadonnées temporaires
admises dans le **budget Service existant**, via les allocateurs/owners communs.
Le nombre ne dépasse pas la cardinalité des slots retenus : borne structurelle
d’un groupe d’identités uniques, aucun nouveau plafond utilisateur. Les queries,
diagnostics facultatifs, stack du tri et coûts d’allocateur/réclamation gardent
leurs contrats propres ; les payloads existants sont transférés, sans copie
de géométrie. La phase de publication est O(N), sans query, allocation ou
réclamation. Aucun gain CPU/RSS revendiqué, aucun champ d’agent ajouté.

Il s’agit d’une **admission de cycle de vie native privée**, après application et
observation supposées conformes au contrat de l’hôte. Les nouvelles fixtures de
protocole ne simulent pas une physique externe et ne certifient pas de contacts
denses. Aucun nouveau mode, API/ABI publique, grant, parking, renouvellement ou
backend. Les callbacks qui muteraient/réentreraient les participants violent
le contrat ; aucune transaction de physique externe ou observation concurrente
de données en cours de publication n’est promise.

Suite : raccorder cette admission aux lectures physiques réelles de la cohorte,
sous même source/observation, crédits cumulatifs et sérialisation hôte ; qualifier
contacts partagés, autres perturbations/actions et parités physiques publiques.
Le constat hérité d’`ActionStep::interrupt` reste sous ARCH-001/KIN-001.
**128/222,94 cases ouvertes,11 tickets** inchangés : ce noyau ne ferme pas la
garantie générale de composition physique.

## Preuves et rejeu

![Cohortes mesurées](cohorts.png)

![Sous-cohortes mesurées](sizes.png)

Les tables réutilisent `tools/visualization/render_metric_table.py` à partir des
sorties natives. Légende : publications/refus en cohortes dans la première ;
clôtures/hors-lot en agents dans la seconde. Commandes, sources, revues initiales
refusées/finales, journaux complets et métriques figurent dans `evidence.tar.xz`,
avec index dédupliqué et empreintes par fichier dans `archive.json`.

```text
python -B test/benchmarks/reports/service-collective-admission-20261102/verify.py
python -B tools/test/development.py --scope service-destination --build build/Windows/editor --jobs 4 --output build/service-collective-replay --path modules/rgn-engine/src/engine/session/execution/movement_acknowledgement.cpp --path modules/rgn-engine/internal/rgn/engine/session/execution/service_update.h
```

Linux : réutiliser `build/Linux/editor-headless`, logs vivants sous `/tmp`, copie
terminée puis retrait du scratch exact. Native/Java/Studio/benchmarks sans rapport
ne sont pas lancés. Scratch prévu16Mio, archive vérifiée avant retrait
(`storage.json`) ; aucun SDK, exécutable ou arbre additionnel créé par tentative.
