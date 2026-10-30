# Adaptateurs du dispatch C

`NativeFunctions` compose les familles typées ; il ne possède ni handle FFM,
ni signature native, ni traduction de valeur métier. Chaque sous-package porte
les appels d'une fonctionnalité. `engine` est lui-même divisé entre agents,
actions, coordination, requêtes, monde, modèles et playback.

Chaque adaptateur reçoit le même `runtime/NativeCallContext`. Ce contexte négocie
l'ABI et partage les protocoles d'erreur, de handle et de sortie scalaire.
`internal/framework/invocation/NativeDowncalls` porte uniquement le mécanisme FFM.
Les codecs restent dans les packages propriétaires hors de `calls`.

Pour ajouter un appel :

1. Ajouter le contrat natif et son entrée versionnée selon les règles ABI.
2. Ajouter le handle, la signature et la méthode dans la famille propriétaire.
3. Raccorder le consommateur par exemple via `functions.trajectory()`.
4. Ajouter le contrat C/Java et lancer la portée `bindings` du runner de développement.

Une nouvelle famille doit avoir un propriétaire explicite dans
`modules/rgn-java/internal-packages.json` et un accès typé dans la composition.
Les familles ne dépendent pas entre elles. Le garde de parité découvre leurs
fichiers, exige la couverture de chaque entrée C et recherche leurs consommateurs.
La garde d'architecture refuse le retour de downcalls dans la composition.

Ces classes sont des adaptateurs du contrat ABI, pas des algorithmes Java ni
des points d'extension pour choisir une stratégie. Les stratégies restent natives
et leurs contrats publics sont exposés par les packages métier de l'API.
