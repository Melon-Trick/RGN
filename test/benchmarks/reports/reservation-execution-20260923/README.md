# PLAN-001 — contrôle d’exécution des réservations

Implémentation : `0a852555aae62153096390bbdbd9e64d681026e1`, sur `main`.
Windows ARM64, LLVM/MinGW, Release. La campagne a commencé sur l’arbre modifié
depuis `653e08e3` ; [provenance et empreintes](provenance.json).

Le service Engine contrôle la commande du contrôleur ordinaire dans le tube
réservé avant de la publier. Il vérifie l’intervalle complet avec le même
`checkStep` que le service autonome, sans remplacer vitesse, accélération ou jerk.
La source est retenue après fermeture du handle C/Java ; une identité est exclusive
au sein d’un service. La configuration chaînée et les diagnostics utilisent
l’ABI 1.79, sans déplacer les offsets antérieurs.

## Résultats

| Contrôle | Résultat |
| --- | --- |
| Contrats fonctionnels candidat | **176/176** |
| Contrats fonctionnels référence `441c3faa` | **144/144** |
| Suite Java, layouts et appels natifs réels | Passe |
| Profil minimal sans Ground/avoidance | **5/5** ciblés |
| Clang-tidy sur les six unités modifiées/testées | Passe ; diagnostics tiers conservés |
| Spotless | Passe |
| Garde déclaratif + mutations de champs/setters/paramètres | **452 entrées, 40 configurations**, passe |
| Contrats des benchmarks | **20/21**, refus streaming |
| Comparaisons temporelles globales | Non exécutées après ce refus |

Le test dédié rejoue **148 pas**, **4,625 s** simulées, avec les mêmes commandes
que la référence sans réservation. Il vérifie aussi une génération périmée,
un départ anticipé, une déviation observée, un remplacement de configuration
refusé, un propriétaire en double, le détachement explicite et la conservation
de l’occupation après destruction. Une route avec action est refusée avant
d’engager l’exécuteur. Une requête non encore contrôlée n’a pas de succès implicite.
Java vérifie notamment un décalage corporel non nul et la durée de vie native.

Le corpus Recast existant est rejoué avant/après édition et dans les deux sens.
Le nouveau contrôle compare le **premier pas** des routes exécutables au pas
ordinaire, avec le profil ponctuel déjà utilisé par ce corpus. Les routes à
actions/multiples segments et les refus du contrôleur préexistant sont distingués
dans les sorties. Les sorties JUnit de succès sont tronquées par CTest : elles
ne constituent pas un décompte exhaustif des contrôles acceptés. Ce rejeu ne
certifie pas le suivi physique complet de toutes les routes externes.

![Dérivées du contrôleur natif](execution.png)

[Mesures CSV natives](execution.csv). Le contrôleur ordinaire déclare l’arrivée
dans sa tolérance, à X = 3,768 m pour une destination à X = 4 m, avec une vitesse
terminale de **0,398 m/s**. Le garde conserve ce comportement : il ne certifie pas
un arrêt physique. Les oscillations du freinage viennent aussi de la référence.
Les temps d’update de cette figure sont des mesures de cette fixture, pas une
preuve de gain de performance.

## Refus de performance conservé

La [campagne](regression.json) refuse `ground-streaming` à **329,531 ms**, pour
un plafond inchangé de **320 ms**. Aucun test ni seuil historique n’est retiré.

Un [diagnostic borné](streaming-diagnostic.json), lancé une seule fois, utilise
les huit paires et contrôles référence du framework existant :

- Médiane du timer des requêtes : référence **211,4135 ms**, candidat **212,5205 ms**.
- Contrôle du même binaire référence : **212,3245 ms** de médiane.
- Sept métriques de comportement/ressources concordent.
- Un pic candidat à **325,912 ms** dépasse encore le plafond : le diagnostic
  reste refusé malgré des comparaisons médianes acceptées.

Le benchmark utilise directement `GroundNavigationStream`, sans agents Engine
ni réservations ; sa source est inchangée. La cause du pic reste à établir sous
REG-002. Le diagnostic ne remplace pas la campagne globale et ne la rend pas verte.

## Qualité et portée

Tree-sitter parcourt 1 349 fichiers / 7 943 méthodes ; 154 fichiers présentent
des erreurs de parsing, dont le paramètre C++ avec initialiseur `{}` du nouveau
contrat, accepté par le compilateur. Aucun nouveau doublon substantiel exact
de production n’est détecté. jscpd reste rouge au seuil zéro : les quatre blocs
d’imports Java du lot précédent ; aucun clone C++ détecté. Cela n’est pas une
preuve universelle d’absence de duplication ou de code mort.

Les premières compilations, diagnostics d’inclusions et sondes refusées sont
conservés avec leurs corrections. La fixture à deux petits volumes exige une
résolution de 0,5 m ; sa version initiale à résolution par défaut refusait déjà
la recherche du lien. Le test final donne une action autorisée avec exécuteur
explicite, puis vérifie que le garde ne l’engage jamais.

Restent ouverts : horaires physiquement réalisables, attente/freinage, recalage
et récupération coordonnée, actions, consommateur Studio, intégration fine des
services incrémentaux/flow fields et formations/CBS, puis GPU après profilage.
Les réservations restent publiées après erreur/arrivée/destruction logique ;
l’hôte doit gérer la présence du corps et sérialiser publication/application.

## Reproduction

[Journaux et rapports bruts](validation.zip) : CTest/JUnit, Java, lint, audits,
diagnostic borné et erreurs initiales. Les profils et baselines sont inchangés.

```powershell
ctest --test-dir build/Windows/native-dev -R 'reservation|query-policy|engine-setup' --output-on-failure
python tools/test/check_java_api_parity.py
python -m unittest discover -s tools/test -p test_java_api_parity.py -v
python tools/visualization/render_reservation_execution.py `
    build/Windows/native-dev/reservation-execution.csv execution.png `
    --environment 'Windows ARM64 · Release'
```

Le rendu nécessite les dépendances de `tools/visualization/requirements.txt`.
La campagne complète utilise `tools/test/run_native_regression.py`, profil
`native-common.json`, référence `build/Windows/congestion-reference` et candidat
`build/Windows/native-dev` ; ses commandes exactes restent dans les rapports.
