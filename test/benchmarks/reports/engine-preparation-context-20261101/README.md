# Préparation injectée dans le contexte d'exécution Engine

1er novembre 2026, ARCH-001/KIN-001 ; parent `b2cf55fd1`.

Les étapes d'exécution consultaient directement `NavigationDrivenForecast.model`.
Le contexte emprunte maintenant un tuple privé `DrivenInput` : producteur sous
`IDrivenMovementPreparation`, réglages et observation. Les étapes ne voient aucun
modèle dans cette vue. `updateImpl`, point de composition existant, construit
l'adaptateur historique après les mêmes gardes, puis le lie à cette vue.

Le tuple est synchrone et n'acquiert ni modèle, état physique, workspace,
permission ou crédit. Il pointe vers les mêmes réglages/observation du demandeur.
Le producteur est déclaré avant la vue pour être détruit après elle ; le contexte
et ses étapes meurent avant ces deux objets. Les sorties sont des valeurs ;
aucun pointeur emprunté ne s'échappe. Le contexte conserve un seul pointeur,
dont seul le type pointé change ; aucun membre retenu par agent n'est ajouté.

Le consommateur ordinaire appelle le producteur ; le consommateur réservé
appelle l'admission commune du [lot précédent](../driven-preparation-owner-20261101/README.md).
Suivi/transaction, attente explicite, réservations, calcul de provenance,
masquage des reçus et acknowledgement gardent leurs propriétaires et leur ordre.
La présence/absence de source conserve les branches d'action/départ ordinaires.
`extraction.json` vérifie les gardes d'entrée inchangées et le corps de mouvement
identique hors les substitutions de dépendance. Le chemin direct concurrent
dans `MovementStep::computeMovement` est retiré, les entrées publiques conservées.

Les cinq contrats s'appuient sur les mêmes demandeur/plan/réglages, production
privée du candidat, garanties calculées existantes, admission du curseur et hôte
d'application. Le contexte ne crée ni second Engine ni autorité de mouvement,
ni certificat physique ou permission de recapture.

Cinq seuls CTests passent avant/après sur chaque OS : engine-driven,
engine-driven-interruption, engine-composite-traffic, engine-async-publication
et driven-motion-api. Ils exercent les reçus refusés, commandes ordinaires,
parking/attentes, actions et acquittements, interruptions/récupération,
trafic composé et publication asynchrone. Les111 lignes natives de valeurs
historiques restent exactes par OS, sans nouveau marqueur de fixture.
Les assertions existantes sont conservées ; aucun test miroir de construction
de tuple ou nouveau mode de test n'est ajouté.

Six décisions finales strictes/cognitives et format couvrent les trois sources.
La première revue directe du header signale des includes transitifs hérités ;
les includes publics de service/contrôleur et `<optional>` sont ajoutés, le
diagnostic initial conservé. Les deux unités d'exécution passaient déjà.
Les builds existants sont réutilisés sans migration d'outils ; build final Linux
104,07s et cinq tests3,08s. Aucun benchmark ou autre campagne Native,Java,Studio
ou Lab n'est lancé pour cette extraction.

Coût propre de liaison O(1) temps/pile : deux objets optionnels locaux,aucune
allocation,copie de modèle/observation ou nouvel appel de modèle. Les coûts de
préparation,admission,callbacks et reclamation restent séparés. Aucun gain CPU
global revendiqué,aucun réglage/quota/default numérique changé. API/ABI publique
et politique de choix du modèle restent inchangées.

Le choix public est toujours le modèle existant ; le raccord physique capturé
n'est pas exposé par cette injection interne. Suite : qualifier le producteur de
capture Lab derrière l'admission réservée commune avant tout port physique
public. Actions,dense,autres perturbations et parités de cette future capacité
restent ouverts ; ARCH-001/KIN-001 partiels,128/222 inchangé.

Rejeu : `python -B -X utf8 tools/test/development.py --build <build-existant>
--scope driven-engine-origin --path modules/rgn-engine/internal/rgn/engine/session/execution/step_context.h
--path modules/rgn-engine/src/engine/session/navigation_service_execution.cpp
--path modules/rgn-engine/src/engine/session/execution/movement_command.cpp`.
Scratch8MiB par plateforme,sorties closes compressées et archive SHA-256
vérifiée avant retrait exact ; aucun SDK,binaire ou worktree copié. Les arbres
configurés restent conservés. `storage.json` borne l'inventaire final Linux.

`python -B verify.py` vérifie les preuves retenues sans compiler.
