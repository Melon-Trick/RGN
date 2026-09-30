# ARCH-001 — admission de simulation Studio

Base `b052c2ec`, Windows ARM64 Release. `Runner::reset` compose initialisation,
trafic, planning individuel et admission du groupe. `ActorObservation` et les
fonctions de restauration/admission physique vivent sous `actors/runtime`, sans
scène, Runner, GUI ni Jolt. Le registre de modèles natif reste le contrat choisi.
Aucun algorithme de formation/réservation n'est recopié dans la préparation.

- `editor-build` final : 6/6, GUI compilé, 5,39 s au total.
- Contrat autonome : compteurs/actions, état physique observé, orientation fraîche
  ou reprise, phases d'arrivée/parking, refus de modèle inconnu et registre absent.
- `editor-actors` : 6/6, 50,50 s, anciens corps/modèles composés, formations et
  déformations Recast. 144 rapports fraîchement régénérés identiques, hors champs
  de durée nommés dans `comparison.json`. Aucun seuil ni fixture modifié.
- Sept unités clang-tidy passent. Complexité de `reset` : 51 → 9 ; seuil 25
  sur les étapes de préparation. Le rapport AST au seuil zéro est un inventaire,
  pas un contrôle échoué ni un seuil de production.
- Gardes transitifs Studio inclus ; aucun transport C/Java modifié.

La composition de reconstruction et les autres responsabilités de session restent
ouvertes avec l'audit global. Ces preuves ne ferment pas ARCH-001 ni PLAN-001.
