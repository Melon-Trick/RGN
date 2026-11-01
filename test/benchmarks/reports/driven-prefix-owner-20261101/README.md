# Un propriétaire commun pour la prévision et la préparation pilotées

1er novembre 2026, ARCH-001/KIN-001 ; parent `0b9d0b56b`.

La boucle d’anticipation était enfermée dans l’entrée publique stateless de
`driveMovement`. Le fournisseur physique possédant maintenant des sources
intermédiaires ne doit ni copier cette boucle ni lui prêter un état futur sous
une source initiale incompatible. Le propriétaire partagé
`motion/control/prediction/driven_preview.h` remplace la boucle inline ; le
raccord effectif du fournisseur physique reste la prochaine étape.

## Contrats et responsabilités

Deux ports statiques explicites préparent le préfixe et la commande réelle.
Chaque callback reçoit le même contrôleur et l’observation qui lui appartient ;
la commande finale reçoit toujours l’observation initiale. Une source de prévision
doit correspondre à son observation précédente acceptée. Les callbacks possèdent
leurs validations, modèles, captures et crédits. Ils ne peuvent conserver aucun
emprunt, pointeur d’origine, état de contrôleur ou callback après l’appel,
remplacer sa route, le déplacer ou réentrer dans ce propriétaire.

Le préfixe utilise exclusivement `maximumPredictionSteps` du contrôleur.
Ses sorties sont des faits distincts : préfixe borné terminé, refus avec son
statut natif exact, report vers une stratégie de corps, ou parking. Report et
parking ne deviennent ni une arrivée réelle ni une autorisation au-delà de cette
frontière. La préparation finale reçoit la décision d’anticiper après refus,
sans recevoir une pose future ou remplacer son propre résultat par ce refus.

```mermaid
flowchart LR
    Observe[Observation initiale] --> Trigger[Validation et capacité native]
    Trigger --> Prefix[Préfixe configuré sur sources compatibles]
    Prefix --> Restore[Restaurer le suivi sans rembourser le travail]
    Restore --> Actual[Préparer une fois depuis la source initiale]
    Actual --> Check[Valider travail représentable et provenance]
    Check --> Tracking[Publier suivi et origine locaux]
    Tracking --> Host[Admission et application chez leur propriétaire]
```

Le suivi de prévision est toujours restauré. Le suivi final et son origine ne
sont conservés qu’après préparation complète et cumul de travail représentable.
Un débordement, une exception, un refus, un report ou une provenance manquante
laissent l’origine vide et restaurent le suivi. Les débits et les effets réels
des callbacks ne sont jamais remboursés ou annulés. Une exception après un calcul
ne signifie pas qu’aucun effet externe n’a eu lieu.

Intent reste l’observation et la demande géométrique ; Candidate les pas privés ;
Certificate les vérifications des producteurs et la borne du préfixe. Admission
de scène/source/réservation et l’unique ExecutionAuthority restent en dehors de
ce calcul. La transaction locale du contrôleur ne constitue pas une transaction
de physique externe. Aucun Engine, bus global, mode public ou ABI n’est ajouté.
Les callbacks permettent de substituer le backend sans modifier l’orchestration.

La capacité provient du registre natif de politique, sans allowlist recopiée.
Le déclencheur conserve les validations et la géométrie existants. Le fournisseur
stateless utilise les mêmes appels, leur ordre et leurs entrées ; la dernière
commande n’est calculée qu’une fois. La boucle et son cumul inline remplacés
sont supprimés, sans chemin concurrent conservé.

## Preuves retenues

- Quatre seuls CTests directs par OS : `driven-motion`, `driven-motion-api`,
  `movement-controller`, `lab-physics-branch`. Leurs anciennes sorties sont
  exactement conservées, hors la nouvelle ligne de contrat. Après la seule
  correction de header de test Windows, ce seul test avait été rejoué ; la
  qualification finale couvre les quatre avec les dernières sources.
- Six variantes (trois échelles, deux sens), cinq catégories et deux producteurs :
  script contrôlé indépendant et véritable fitter/contrainte retenue. Bornes
  zéro/un/trois pas, observation chaînée, travail réel, rollback, refus typé,
  parking/report, exceptions originales et absence de retry sont contrôlés.
- La préparation finale repart de l’observation et du suivi initiaux. Débordement
  du préfixe ou du cumul final, erreur après préparation et provenance absente ne
  peuvent publier le suivi ou l’origine ; les callbacks exécutés restent débités.
  Modes non supportés, observation/réglage/intervalle invalides et prévision
  désactivée ne déclenchent pas d’intégration par le préflight.
- Huit revues stricte/cognitive et format des quatre fichiers passent. Les revues
  des unités inchangées sont réutilisées par hash ; l’include initial inutilisé
  et les phases préliminaires restent conservés, exclus de la qualification finale.
- Sur trois meshes Recast, versions éditées et les deux sens : 60 requêtes par OS,
  48 candidats et 12 refus avant fit, stdout identiques aux preuves conservées.
  Aucune arrivée physique Recast n’en est déduite.

Pour N pas configurés : O(N) copies/comptabilité propres, O(1) pile et aucun
historique ou allocation propre ; un seul callback final. Le checkpoint local
supplémentaire est en O(1). Captures/restaurations, solveur, fitting, géométrie,
callbacks, allocations et destruction gardent leurs coûts distincts. Aucun gain
CPU, limite de RSS totale ou hausse de budget n’est annoncé.

[Qualification](qualification.json), [preuves](archive.json), [stockage](storage.json).
Les arbres configurés sont réutilisés, sans SDK/worktree/binaire copié ; le
scratch borné est archivé puis retiré après vérification. Les 48 parcours privés
physiques ne sont pas rejoués ici : leur noyau de pas reste inchangé, et le nouveau
préfixe n’y est pas encore raccordé. La qualification parent reste40/48 par OS,
avec six refus de support, un natif et un terminal. Aucun de ces points ni ticket
global n’est déclaré clos. Suite : composer `withCurrentSource` derrière les deux
ports puis qualifier les parcours affectés, sans changer les limites.
