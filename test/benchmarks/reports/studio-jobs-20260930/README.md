# ARCH-001 — contrats et cycle de vie des jobs

Base `8d2b2248`, Windows ARM64 Release. `SceneJob` compose un port de préparation
injectable et `SingleTask<Result>`. La simulation ne compile plus les jobs ;
le module de jobs dépend de la simulation, jamais l'inverse. L'agrégat CMake
historique conserve les consommateurs headless et GUI.

- `editor-jobs` initial 6/6, 60,56 s compilation comprise ; final 6/6 en 16,71 s.
- Mécanisme autonome : captures/résultats move-only, admission exclusive,
  polling non bloquant, consommation unique, exceptions puis réutilisation,
  annulation coopérative et jointure avant retour du destructeur.
- Substitution de `IScenePreparer` : snapshot indépendant, révision conservée.
- Contrats historiques : import/build, échec/reprise, document éditable malgré
  refus du build, continuation Ground/Volume et sens inversé, prévisions natives,
  annulation, interaction et révisions périmées. Aucune fenêtre ouverte.
- Quatre unités clang-tidy passent, seuil cognitif 25 dans les jobs ; includes
  corrigés sans nouvelle suppression. Gardes transitifs avec fixtures négatives.

Le propriétaire garde la publication ; aucune mutation de navigation/ABI.
Annuler n'interrompt pas de force le build/import ; les bornes natives de
prévision restent celles du contrat existant. Pas de gain de vitesse revendiqué.
