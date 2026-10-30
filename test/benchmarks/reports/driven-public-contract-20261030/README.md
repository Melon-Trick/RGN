# Contrat C++ commun du reçu piloté

30 octobre 2026 — ARCH-001/KIN-001, référence `4da957de`. Les faits déjà
produits par Motion, Service et Engine deviennent accessibles aux consommateurs
C++ par les propriétaires existants. Aucun mode, défaut, budget, intégrateur ou
algorithme de navigation n'est ajouté ou modifié.

## Contrat et propriétaires

`NavigationDrivenStepOrigin` et `NavigationDrivenStepReceipt` vivent dans
`motion/control/navigation_driven_step_receipt.h`. Les cinq origines restent
modèle, parking promis par l'hôte, attente réservée, prédiction d'action et
acquittement d'une observation. La source décrit le producteur effectif ; elle
n'est déduite ni du statut, ni du travail, ni du certificat.

Les surcharges de `driveMovement` et `executeReservedDrivenMovement` fournissent
l'origine seule. Celles de `NavigationService::drive` et `NavigationEngine::drive`
fournissent aussi le certificat optionnel du segment préparé. Les anciennes
signatures et les champs des résultats restent conservés. Chaque ancienne
entrée partage l'implémentation existante avec la surcharge correspondante.

Trois contrats internes sont supprimés : `driven_step_origin.h` et les deux
`driven_step_access.h`. Les accès amis `DrivenStepAccess`/`DrivenEngineAccess`
disparaissent. Le seul dispatch de commande du service reste dans
`engine/execution/service_step.h`, implémenté par l'unité Engine existante.
Le service ne dépend pas de la façade et aucun propriétaire concurrent n'est créé.

Intent et Candidate gardent les observations/configurations et propositions
existantes. Le reçu transporte les faits du Certificate ; les portes existantes
du service puis de la façade possèdent Admission. L'hôte conserve seul
ExecutionAuthority. Le reçu ne constitue ni commande d'actionnement, ni capacité
de parking, ni certificat de contact, ni permission de rejouer une prédiction.

L'optional appartient à l'appel ; aucun propriétaire ne le retient. Il est vidé
avant validation/callbacks et reste absent sur refus/exception. Engine garde le
reçu local jusqu'à sa frame finale applicable, y compris pour une destination
suivante ou une attente asynchrone. Aucun état d'agent, verrou, retry, crédit ou
bus d'événements supplémentaire. Les coûts fixes O(1) et leurs exclusions sont
documentés au contrat ; aucun gain de performance n'est revendiqué.

## Qualification ciblée

`development.py --scope driven-body --scope driven-engine-origin` sélectionne
six seuls contrats : mouvement natif, port C, Engine piloté, interruption,
trafic composite et publication asynchrone. Les six passent avant/après sur
Windows et Linux. Les sorties natives des douze paires sont exactement égales,
sans filtrage. Les dix-sept inputs du manifeste de cohorte restent identiques. Le manifeste
courant en contient dix-huit : `navigation_driven_motion.h`, compilé par ces
tests mais omis de l’inventaire initial, y est maintenant explicite. Son
dernier ajustement est uniquement le format : les580765 tokens de l’unité
prétraitée Clang, en-têtes inclus, sont identiques avant/après ; les deux probes
publiques sont rejouées.
La preuve et la copie avant format sont conservées, sans nouveau test runtime
pour cette correction de blancs.

Les tests Motion, Engine et publication asynchrone utilisent maintenant les API
publiques et compilent sans répertoire d'include interne sur chaque OS. Le
témoin `public_probe.cpp` compile les quatre surcharges avec les seuls en-têtes
publics sur les deux compilateurs configurés. Les sept corps de structures de
résultat comparés et l'en-tête C ABI 1.140 restent identiques à la référence.

Les régressions conservent douze parcours de service, avec 149 frames modèle,
27 frames parking, douze prédictions d'action et douze acquittements par OS.
Les seize variantes de façade couvrent deux modèles, deux directions, deux
translations et achèvement/interruption. Dix-huit refus, deux corps masqués et
les quatre attentes réelles de worker restent contrôlés ; les anciens refus et
comptes de travail du port C sont préservés. Le zéro d'attente dans les douze
parcours de service ne qualifie pas une attente réservée : celle-ci conserve son
contrat Motion distinct dans `driven-motion`.

Onze unités passent la revue stricte ; huit unités de production passent la
revue cognitive. Le corps de `composedReplay` reste identique et conserve sa
complexité héritée55 sous LINT-002. Le test d'appel d'un Engine déplacé est
intentionnel : le garde d'implémentation absente doit refuser et vider le reçu.
Ses deux diagnostics de déplacement sont annotés uniquement sur cet appel,
avec justification ; aucune règle n'est désactivée en production. Dix-sept fichiers
C/C++ passent le contrôle de format.

Les diagnostics initiaux sont conservés : compilateur Windows lancé sans son
répertoire de DLL dans PATH, tentative de lecture du mauvais type de cache,
include direct absent et diagnostics du test déplacé. Le PATH corrigé reprend
le compilateur du cache, sans changer l'outil ni ses options. Le rapport JSON
initial du runner Linux sous `/tmp` a disparu au redémarrage WSL avant copie ;
son `LastTest.log` et l'achèvement observé sont conservés, sans reconstituer ce
rapport absent. Les cohortes suivantes copient et vérifient leurs rapports avant
la sortie WSL, puis retirent leur scratch.

## Preuves et limites

`qualification.json` contient comparaisons de sorties, compteurs, corps de
résultat et commandes des trois consommateurs sans accès interne. L'archive
vérifiée conserve journaux, cohortes d'inputs, commandes, scripts et diagnostics.
`archive.json` répertorie ses membres avec tailles et SHA-256 ; `storage.json`
borne et constate le retrait du scratch. Les builds configurés et références
physiques/historiques sont préservés ; aucun SDK n'a été recopié.

![Faits du reçu contrôlés dans les sorties natives](outcomes.png)

La table compte les frames/parcours indiqués, par OS ; elle ne mesure ni vitesse
d'exécution, ni qualité de contact, ni taux de réussite général.

Suite : transport C/Java/Studio compatible, avec reçu séparé des anciens layouts
C imbriqués et champs réservés. La consommation physique doit ensuite établir
ses capacités et observations propres ; les contre-exemples de servo/parking et
les parcours Ground incomplets restent ouverts. Aucun Java, Studio, Lab, Recast,
benchmark ou parcours global n'est lancé ou qualifié par ce lot. Aucune case de
`remaining` close :128/222,94 ouvertes,11 tickets actifs.
