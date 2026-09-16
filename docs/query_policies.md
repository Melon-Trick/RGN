# Politiques de recherche personnalisées — ABI 1.37

Ground, Surface et Volume acceptent le même `NavigationQueryPolicy` : filtre de
segments dirigés, coût des arêtes et heuristique. Le contexte contient des
positions spatiales, le domaine, la source, sa révision et le repère. Aucun
`Volume` ou `Int3` n'est nécessaire dans l'implémentation hôte.

Les fonctions `allowedSegment` et `exposureCost` appartiennent à ton intégration.

```cpp
#include <beyond_the_stars/planning/core/navigation_query_policy.h>
#include <beyond_the_stars/planning/core/query_options.h>

using namespace beyond_the_stars;

auto policy = std::make_shared<NavigationQueryCallbacks>();
policy->filter([](const QueryPolicyContext& c) {
    return allowedSegment(c.from, c.to);
}).traversalCost([](const QueryPolicyContext& c) {
    return c.defaultValue + exposureCost(c.from, c.to);
});
QueryOptions options;
options.customPolicy(policy);
auto result = provider.findPath(start, goal, options);
```

En Java, la configuration produit une copie immutable, sans appel terminal :

```java
import fr.vriege.beyondthestar.navigation.query.PathQuery;

var query = PathQuery.between(start, goal, q -> q.callbacks(p -> p
    .filter(c -> allowedSegment(c.from(), c.to()))
    .traversalCost(c -> c.defaultValue() + exposureCost(c.from(), c.to()))));
try (var path = source.findPath(query)) {
    // Consommer le trajet.
}
```

`QuerySetup.customPolicy` / `PathQuery.withCustomPolicy` acceptent aussi une
implémentation de `QueryPolicy`. `null` retire cette politique. Les méthodes
`with…` conservent les callbacks. Les anciens constructeurs restent disponibles.
Configurer les callbacks C++ avant de les partager ; les captures doivent
survivre aux requêtes et être sûres pour des appels concurrents.

## Contrat commun et adaptations

- Le filtre accepte ou refuse un segment dirigé : `0` ou `1` exactement en
  C/C++, prédicat booléen dans les builders. Il examine les arêtes explorées et
  le trajet reconstruit, y compris les endpoints. Les segments dégénérés peuvent
  être examinés. Il ne crée ni n'affine la géométrie du graphe.
- Le coût remplace la valeur de l'arête proposée par l'adaptateur. Zéro est
  valide, y compris pour un trajet dans une seule cellule. Les valeurs doivent
  être finies et positives ou nulles. Les autres pénalités de l'adaptateur
  peuvent s'appliquer ensuite ; `defaultValue` est la base à cet endroit.
  Le coût fixe historique remplace la distance sur Volume lorsqu'il est positif ;
  Ground/Surface l'ajoutent à leur métrique. Cette adaptation est conservée.
- L'heuristique doit rester une borne inférieure pour conserver l'optimalité
  d'A*. Dijkstra ne l'appelle jamais. Le nombre et l'ordre des callbacks
  dépendent du graphe et de l'algorithme ; ce n'est pas un journal d'exécution.
- Les références de cellules sont locales au backend, opaques et éventuellement
  nulles. Un repère mobile transforme les positions vers le repère de l'appelant
  et fournit son identité et sa révision.
- Les anciennes interfaces de plugins voxel sont conservées comme adaptateurs.
  Volume compose leur décision/coût avec la politique commune. Son préfiltrage
  hiérarchique est désactivé avec une politique hôte : une proposition grossière
  ne peut pas supposer les coûts et interdictions du client. Les cinq recherches
  fines restent disponibles. Le lissage Volume vérifie aussi les segments réels,
  et conserve le trajet brut si une optimisation ne respecte pas le filtre.
- Ground et Surface appliquent ces callbacks à leurs graphes respectifs. Leur
  filtre final refuse un trajet reconstruit non autorisé ; il ne transforme pas
  un polygone unique en graphe de contournement. Pour créer un obstacle physique,
  modifier/reconstruire la navigation correspondante. Avec un coût personnalisé,
  le coût publié suit les arêtes retenues ; ce n'est pas forcément la longueur
  du tracé final.

Une exception, un résultat non fini, négatif ou un filtre non booléen invalide
la requête entière : aucun trajet partiel n'est publié. L'état d'erreur appartient
à chaque invocation, même si plusieurs requêtes partagent les mêmes callbacks.
L'annulation et le délai sont contrôlés autour des callbacks et avant le retour
final ; l'annulation prévaut. Ces contrôles sont coopératifs : ils ne peuvent pas
interrompre de force du code hôte bloqué. Ne pas modifier ni réentrer le provider
depuis un callback. Les requêtes avec callbacks contournent le cache géré.

## Durée de vie C et Java

`bts_navigation_query_policy_create` copie `BtsQueryPolicySettings` et retient
son contexte une fois. `retain` et `release` sont appariés et obligatoires si
`user_data` n'est pas nul. Ils ne doivent pas lever d'exception. Le callback
`evaluate` retourne un statut et écrit un scalaire. Le contexte de l'appel est
emprunté uniquement pendant cet appel.

`BtsNavigationPathQuery.custom_policy` est emprunté pendant la soumission ; le
code natif en conserve une référence partagée dans les requêtes copiées. Détruire
le handle initial n'invalide donc pas un travail en file. Le dernier propriétaire
natif libère le contexte. Java utilise trois stubs FFM permanents et une entrée
de registre retenue par requête ; cette entrée est retirée quand ses propriétaires
Java et natifs ont terminé. Aucune exception Java ne traverse une upcall native.
Un appel synchrone conserve la cause Java ; un travail asynchrone expose son
statut natif d'échec.

Les callbacks sont du code d'intégration, pas des valeurs de scène sérialisables.
L'éditeur continue à sauvegarder ses configurations de modes intégrés ; son
rapport expose la capacité `genericPolicy` via les masques communs. Cette API
ne fournit pas un éditeur de scripts hôtes.

## Compatibilité

La table compte 142 entrées, soit 1 168 octets sur les plateformes 64 bits.
`BtsNavigationPathQuery` passe de 192 à 200 octets, avec un appendice optionnel.
Les préfixes historiques sont toujours lus selon leur taille. La structure async
v3 fait 232 octets ; les v1 (216 octets, requête de 184) et v2 (224 octets,
requête de 192) gardent leurs offsets et leurs champs de temporisation.
Les nouveaux paramètres font 48 octets et le contexte 96 octets. Les layouts
et identités d'opérations sont contrôlés entre C et Java. Le SDK requiert 1.37.

Ce port de recherche ne remplace pas les actions de mouvement : dash,
téléportation ou grappin utilisent les liens/actions extensibles et leur
exécuteur hôte. Une règle de coût ne simule pas leur physique.
