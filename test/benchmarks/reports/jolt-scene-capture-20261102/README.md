# Capture physique commune sous le backend Jolt

Sous ARCH-001/KIN-001, depuis `e603d2b78`, `physics/jolt_scene_capture.h/.cpp`
porte les records corporels, leur création par ID et le flux d’état borné.
`JoltPhysicsBranch` utilise ces mêmes mécanismes à la place de son ancien
recorder et de sa création privée, retirés. La branche conserve admission,
phases, provenance, observation/horloge et crédits ; aucun nouvel Engine.

`CapturedJoltBody` garde exactement les champs/alignment de l’ancien record.
La masse de construction vient de l’entrée admise ; inverse de masse et inertie
réels sont restaurés sans substitution par deux réciproques. Les refus de corps,
group filters, contraintes, capacité, source et erreurs restent chez leurs
propriétaires. Une création qui lève détruit son corps partiel ; le propriétaire
gère les succès précédents. Un restore peut déjà modifier le worker : aucune
transaction physique externe, retry, renouvellement ou publication implicite.

Le Context possède maintenant la restauration de son cache/compteurs de contact.
Le caller invalide avant les écritures ; ni identité ni grant renouvelé. La
registration Jolt reste antérieure aux records/shapes et à leur destruction.
Les géométries/materials demeurent épinglés sous leur contrat d’immuabilité.

## Qualification

Onze seuls CTests directs par OS au premier passage : branche, cinq cohortes
historiques et cinq scènes partagées. Puis branche/six contrats après corrections
des fixtures ; enfin seules cinq scènes pour renforcer l’observation initiale et
l’horloge. Seize revues strictes/cognitives qualifiées sur huit fichiers, huit
formats. Deux refus initiaux de revue conservés : include direct et division
entière dans un contexte float. Le premier build Linux, reconfiguration comprise,
coûte729,68 secondes ; builds existants réutilisés, sans conclusion CPU.

Par OS, les cinq situations physiques conservent24 variantes chacune : trois
échelles, rotation, deux ordres de création et sphère/capsule, trois masses.
**120 captures des cinq corps, 120 états initiaux et3 840 frames/contacts de rejeu
exacts après destruction des sources**. Le source continue32 pas pour produire
la référence ; le worker indépendant rejoue ces mêmes commandes. Chaque frame
compare les trois agents (pose, vitesse, activité, paires en contact) et le cache
primaire (obstacle/terrain compris), avant tout Update puis après chaque pas.

L’obstacle distant se déplace pour exercer l’instant source explicitement capturé
(1 seconde ici), sans modifier la géométrie des interactions historiques. Le
worker reçoit inputs, IDs, observation, horloge et réglages en valeurs possédées.
Son seul parcours physique réutilise le même staging/Update de production.
Les callbacks vérifient32 Updates réels, sans pas caché. Les120 paires couplées/
contrôle gardent leurs15 360 Updates source ; les replays ajoutent3 840, soit
19 200 Updates dans cette fixture par OS, hors les autres contrats historiques.

Chaque capture réserve metadata+payload avant allocation, puis un worker admis
caller-only. Le ledger unique compte owner/worker/capture/restore et32 pas :
36 crédits, jamais remboursés après libération vérifiée de la mémoire. La trace
de référence est une borne de fixture incluse dans son metadata, pas un nouvel
état de production. Le payload reste à16 384 octets dans ces tests ; aucun défaut
ou budget utilisateur n’est augmenté.

Les onze anciennes sorties comparées restent identiques après retrait des seules
nouvelles lignes de captures. Références archivées précédentes réutilisées,
commandes/empreintes retenues ; aucun replay préliminaire inutile. Taille de la
branche conservée à1376 octets sur les deux OS ; Context1408 Windows/1568 Linux,
alignement16. Aucun nouveau champ de production, body, allocation ou worker dû à
l’extraction elle-même. Les cinq refus `unsupportedSource` mono-agent restent
actifs ; la capture physique de fixture n’est pas un fallback de navigation.

## Architecture, coûts et limites

Contrat du parent : `PhysicsBranchReplay` et cycle de vie/source de branche
existants. L’adaptateur Jolt partagé porte ses contrats de copie/matérialisation ;
`JPH::StateRecorder` est son interface substituable de flux. Les fixtures sont
des points de composition, pas des stratégies de navigation. Intent, admission
et autorité publiées restent dans leurs propriétaires. Aucun algorithme, mode
public, port C/Java/Studio ou certificat de trajectoire collectif ajouté.

Pour B corps, metadata O(B), travail local O(B) hors locks/refcounts/backend.
Pour K appels du recorder, S octets copiés et R octets zéro-remplis lors des
lectures refusées : O(K+S+R) temps/O(1) état d’adaptateur ; payload caller O(S).
Traversée/allocations Jolt, pools, géométrie épinglée, piles/RSS, callbacks et
réclamation gardent leurs coûts et limites séparés. Aucun gain CPU/asymptotique
ou borne mémoire globale revendiqué.

Source sérialisée, corps rigides et shapes/materials immuables, sans contraintes,
group filter capturé ni callback physique à effets. Le listener de test est une
observation sans écriture physique ; son emprunt cesse avant destruction.
Seul le worker fermé est restauré. L’égalité finie de ces campagnes ne qualifie
pas des contacts arbitraires ou une enveloppe continue entre observations.

Suite : composer le propriétaire de capture et les bindings/observations de
cohorte, puis admission native collective, perturbations actives et parités.
La branche et le World publics restent mono-agent, avec refus conservés.
ARCH-001/KIN-001/PLAN-001 ouverts ;128/222 et11 tickets inchangés.

## Preuves

![Captures et frames vérifiées](captures.png)

Légende : payload min/max mesuré par situation et OS ; nombre de frames exactes
après destruction source. Les tailles ABI ne constituent pas un gain CPU.
Figure issue des sorties natives via `tools/visualization`, puis inspectée.
Sources, commandes, premières revues refusées et passages corrigés sont dans
`evidence.tar.xz`, indexés par `archive.json`. Scratch borné à16 MiB, vérifié puis
retiré ; arbres/SDKs et références actifs conservés. `storage.json` distingue
constat final et rétention historique. Vérification : `python verify.py`.
