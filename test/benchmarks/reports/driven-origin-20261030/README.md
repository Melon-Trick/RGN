# Origine du corps préparé — noyau et service

30 octobre 2026 — ARCH-001/KIN-001, référence `121f86e8`. Le propriétaire qui
prépare un corps fournit maintenant un reçu interne par appel. Ce fait ne
vient ni du statut d'achèvement, ni du travail du modèle, ni du certificat de terrain.

## Contrat extrait

`motion_detail::DrivenStepOrigin` distingue modèle, parking promis, attente
réservée, prédiction d'action et consommation d'une observation d'acquittement.
Les producteurs renseignent cette valeur dans leur branche effective ; les
prévisions intermédiaires ne remplacent pas l'origine du pas final.
L'ancienne enum locale modèle/parking est retirée.

Les fonctions publiques existantes sont des adaptateurs vers une seule
implémentation. Les entrées internes ajoutent une sortie optionnelle empruntée,
vidée avant validation/callbacks et renseignée seulement après admission du
candidat. Refus et exceptions ne laissent aucun reçu applicable, même si la
sortie était préremplie. Le coût de travail reste indépendant, y compris sur refus.

`DrivenStepReceipt` ajoute ce fait au certificat optionnel déjà transmis par
`StepContext` et `driveImpl`. `DrivenStepAccess` donne accès à ce même propriétaire
de service ; il ne possède aucun runtime, curseur ou autorité supplémentaire.
`preparePlaybackFrame` sépare la préparation d'un pas du rollout qui possède
horloges, quotas cumulés et publication finale. Sans demande de certificats,
aucune capture de certificat supplémentaire n'est déclenchée.

Le reçu est une valeur synchrone, pas une commande, capacité d'actionnement,
observation physique ou promesse de collision. Un acquittement décrit la
consommation de l'observation fraîche ; il ne demande pas de rejouer l'action.
Le modèle, les prédicteurs et leurs contrats de substitution restent inchangés.
Le caller sérialise ses contrôleurs et possède sa sortie ; aucun bus, callback
nouveau ou état « dernière origine » par agent n'est introduit.

La métadonnée coûte O(1) temps/mémoire par appel, sans allocation ni stockage
persistant. Ajustement, previews, requêtes, callbacks, rollback et physique
gardent leurs propriétaires/coûts. Aucun gain CPU n'est revendiqué. Aucun
réglage, défaut, budget, contrôle de support/collision ou mode public n'est ajouté.

| Contrat | Propriétaire conservé |
| --- | --- |
| Intent | Observation, profil, réglages et freinage existants. |
| Candidate | Préparation pure du modèle/parking et prédicteur d'action ; aucun World accessible. |
| Certificate | Capture du segment réellement préparé, avant changement de curseur ; origine distincte. |
| Admission | Support, réservation, actions et rollback existants ; le reçu suit le candidat admis. |
| ExecutionAuthority | Le World/hôte applique puis observe ; le reçu n'avance aucun corps. |

## Cinq catégories qualifiées

1. **Modèle et actionneur concordants.** Un modèle de fixture reprend le modèle
   libre de l'expérience conservée et réutilise `prepareVelocityServo`. Il capture
   les vrais paramètres par valeur, sans World ni contact. 54 pas `driveMovement`
   couvrent trois échelles, trois axes, deux signes et trois plafonds, dont zéro.
   L'origine est modèle, la préparation ne déplace aucun corps, et l'application
   des contrôles sélectionnés dans le vrai World donne une erreur de vitesse
   mesurée de zéro. La position respecte la précision explicite de fixture.
   Un second World indépendant exécutant la vitesse prédite comme nouvelle
   consigne produit 33 contre-exemples par OS. Le modèle retenu reste inchangé
   après l'avance réelle. Ces chiffres concernent ce nouveau pas contrôlé ;
   les 54 anciens ajustements autonomes / 30 contre-exemples restent dans leur
   [rapport expérimental](../ground-driven-bridge-20261030/README.md).
2. **Parking, repos et exception.** Les 18 variantes physiques existantes
   (trois échelles, sphère/capsule, trois intervalles) lisent l'origine parking
   pour la capture `advanced` et pour le repos `parked`. Sans promesse, les 18
   exceptions de modèle vident un reçu prérempli. Les 18 divergences physiques
   après rejeu des contrôles retenus, les réveils minuscules et l'équilibre
   libre actif sont conservés. Aucun backend générique de parking n'est livré.
3. **Attente réservée et refus.** Les douze cas natifs de coût vérifient aussi
   l'origine : deux attentes admises portent `reservedHold`, deux pas admis
   portent modèle ; les huit refus de commande/support/réservation/prévalidation
   vident la sortie. Comptes de travail, curseur et occupation restent inchangés.
4. **Actions et observation suivante.** Douze routes de service varient sens,
   translation, modèle véhicule/6DoF et destination à la réception ou au-delà.
   Deux snapshots comparent l'entrée publique et le reçu : mêmes commandes
   complètes, corps, contrôles, coûts et champs de cycle de vie contrôlés.
   Le playback compte 149 frames modèle, 27 parking et 12 prédictions d'action
   par OS. Douze autres interruptions vérifient l'acquittement observé avec un
   prédicteur qui lèverait s'il était rappelé.36 contrôles de refus/exception/
   identité et douze sorties terminales effacent les reçus précédents.
5. **Compatibilité et consommateurs historiques.** Six seuls CTests par OS
   passent avant/après : mouvement, port C, Engine driven, interruption,
   trafic composite et Lab agent/body. Après retrait des seules nouvelles
   lignes `driven_origin_`/`physical_model_origin`, leurs stdout historiques
   sont exactement identiques par nom de test, en LF. Cela ne prouve pas
   l'identité de tous les états non imprimés.

![Contrôles physiques et reçus](outcomes.png)

Mesures des sorties natives ; les contre-exemples désignent une application
incompatible observée, pas des parkings réussis ou des trajets Ground terminés.

## Revue et limites

Clang-tidy22 strict passe sur dix unités, dont sept de production ; ces sept
passent aussi le cognitif au seuil 25. Les helpers nouveaux passent. La fixture
historique `composedReplay` reste à 55 : corps LF strictement identique à la
référence, diagnostic intégral conservé sous LINT-002/ARCH-001/KIN-001.
Les premiers constats d'include, nom de paramètre et complexité sont conservés ;
préparation du pas/rollout séparés, sans suppression de règle ni hausse du seuil.
Clang-format22 vérifie les quatorze fichiers C++ modifiés.

Scopes explicites `driven-body` + `lab-agent-body`, jobs2, arbres et outils
Windows/editor et Linux/editor-headless réutilisés. Aucun Java, Studio, Recast,
benchmark ou campagne globale ajouté. Les dépendances privées sont ajoutées
aux trois seules cibles de test concernées, jamais aux bibliothèques World/Runner.
Les déclarations publiques et layouts existants sont conservés ; seules les
déclarations privées de service et leurs forwards/friend changent.
ABI 1.140, transport C et lecteur Java inchangés ; aucune nouvelle parité publique déduite.

**Suite concrète :** transporter le reçu dans la façade `NavigationEngine`,
avec remise à zéro sur attente asynchrone, replanification, refus et erreur de
publication, puis qualifier ses ports C/Java et les consommateurs Studio avant
exposition publique. Un hôte doit encore posséder le modèle/actionneur compatibles
et une vraie implémentation de sa promesse de parking. Le modèle libre ne
qualifie ni les contacts, ni les mutations en vol, ni un exécuteur physique général.

[Comparaisons](qualification.json), [entrées](inputs.json),
[archive vérifiée](evidence.tar.xz), [manifeste](archive.json),
[stockage](storage.json). Sources avant/après, commandes, stdout, JUnit et revues
retenus ; scratchs bornés puis retirés après vérification. Aucun SDK recopié.
128/222 cases cochées,94 ouvertes,11 tickets actifs : aucune clôture composite.
