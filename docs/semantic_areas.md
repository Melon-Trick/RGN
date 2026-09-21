# Zones sémantiques partagées

ABI 1.59 : `NavigationSemanticPolicy` implémente le contrat spatial commun
`NavigationQueryPolicy`. Ground, Surface et Volume utilisent les mêmes règles
d'admission et de coût. Le filtre historique Volume appelle ces mêmes règles.

```java
try (var areas = sdk.semantics()) {
    long id = areas.put(SemanticArea.at(bounds, s -> s
            .semantic(SemanticKind.DOOR)
            .action(NavigationActions.identifier("my-game.open-door"))
            .priority(10).traversalCostMultiplier(3).userData(42)));
    try (var capture = areas.snapshot();
         var policy = capture.policy(s -> s.allowedSemantics(SemanticKind.DOOR));
         var path = volume.findPath(start, goal, q -> q.customPolicy(policy))) {
        var annotations = capture.annotate(path);
    }
}
```

C++ propose `semanticArea(bounds, callback)` et `semanticPolicySettings(callback)`.
Les champs restent accessibles directement. C expose le magasin, ses révisions,
les captures, lectures, annotations et politiques retenues ; chaque propriétaire
a sa fonction de destruction. Le résultat `NOT_READY` signale une zone absente.

- Une identité zéro insère une zone ; une identité non nulle met à jour une zone
  existante. `remove` et `clear` ne modifient pas les captures antérieures.
- La plus grande priorité gagne ; à priorité égale, la plus petite identité gagne.
- Le facteur de coût est fini et au moins égal à un. Une zone bloquée est refusée,
  sauf dérogation explicite ; son masque sémantique doit encore l'autoriser.
- La politique échantillonne la **destination** du segment dans le repère du
  provider. Hors zone, elle conserve le comportement natif. Elle ne remplace
  pas un oracle de collision balayée ; un algorithme à grands sauts peut sauter
  une zone non échantillonnée, comme avec le filtre historique.
- `action` et `userData` restent des métadonnées intégralement conservées.
  Une annotation ne crée pas un lien et n'exécute aucune action. Le moteur hôte
  définit les liens et leur exécution.

Une capture copie une génération cohérente sous verrou. Le transport C conserve
une vue indexée des zones ; une politique retient uniquement la génération native.
Java utilise `RetainedQueryPolicy`, sans callback Java par expansion. Une politique
survit à la fermeture du magasin et de la capture qui l'ont créée.
Le constructeur C++ empruntant une couche conserve son comportement historique
vivant : ne pas modifier cette couche pendant une requête ; préférer une capture
pour les tâches différées ou concurrentes.

Les dix catégories intégrées sont exposées sans modifier leurs identités.
Leur remplacement par des identités extensibles reste **SEM-001**. Les modificateurs
à flags/coût maximal et ces zones à priorité portent deux sémantiques distinctes ;
ils partagent le contrat de requête, sans fusionner leurs règles de composition.

[Preuves et limites](../test/benchmarks/reports/semantic-api-20260921/README.md).
