# Validation pendant la conception de la refonte

Le moteur et les bindings anciens sont retirés. Aucune compilation du nouveau
produit n’est disponible ; ne pas exécuter les anciens scopes ou des binaires
restés dans un cache. Les arbres locaux et références Git ne sont pas effacés.

Vérification ciblée de cette suppression, sans build, réseau ni rapport implicite :

```text
python tools/test/development.py --scope refoundation --plan
python tools/test/development.py --scope refoundation
```

Cinq catégories : retrait du runtime, retrait des points d’entrée, identité des
matériaux conservés, liens des documents actifs et traçabilité des propositions.
Cette porte de contrôle est un instantané de retrait ; elle devra être remplacée
quand une implémentation approuvée prendra la place des matériaux de référence.
Ce n’est pas un contrat interdisant éternellement de nouveaux modules/builds.
Le nettoyage Markdown explicitement demandé a son propre inventaire et instantané
`markdown-cleanup.json` ; le manifeste de retrait initial reste inchangé.

Contrats déjà existants du bootstrap FlameGraph, sous Linux/WSL uniquement :

```text
python3 tools/test/development.py --scope profiling-bootstrap --python-test test_analysis_bootstrap.py
```

Ces tests utilisent des outils factices, sans téléchargement ni installation.
Ils ne qualifient ni le fonctionnement de `perf` sur l’hôte, ni les performances
d’un nouveau moteur. Un skip Windows n’est pas une validation Linux.

Les futurs scopes seront ajoutés pour les composants effectivement implémentés.
Pas de sélection `auto`/`full`, pas de campagne des autres composants par défaut.
