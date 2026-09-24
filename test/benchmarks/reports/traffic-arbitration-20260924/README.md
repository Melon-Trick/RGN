# Arbitrage sous congestion — 24 septembre 2026

Le trafic collecté est désormais consommé pendant la navigation, sur activation
par agent. Engine C++/C/Java (ABI 1.89) et Studio comparent les prévisions de deux
contrôleurs depuis la même observation et sur une même capture de trafic. Gain
absolu/relatif et délai entre changements limitent les remplacements marginaux.
Un candidat refusé conserve la route, la demande et le mouvement actifs.
[Configuration et limites](../../../../docs/traffic_routing.md).

## Validation

- Régression avant/après : Lazy Theta* acceptait systématiquement un raccourci
  visible plus coûteux que l'arête ordinaire. À l'échelle 1/32, coût 6,125 avant
  correction, plafond inchangé 0,9375. Les 18 combinaisons A*/Theta*/Lazy Theta*,
  trois échelles et deux sens passent après correction.
- Le scénario natif de trafic vérifie remplacement, conservation de la demande,
  cooldown après disparition du trafic, refus pour gain insuffisant, refus du
  quota de prévision et arrivée physique après refus. Les macros C par défaut
  sont instanciées dans le test pour vérifier leur version et leur disposition.
- Campagne complète : **212/213**. Seul le garde des valeurs publiques refuse
  les deux nouvelles macros C. Les sept valeurs de comportement sont déjà dans
  le schéma ; seuls les zéros de padding/diagnostic sont ajoutés à la référence
  après revue. Correction également du nom de constante de version dans ces
  macros. Rejeu final : **7/7**, dont ces contrôles, la reprise réservée et les
  deux contrats Studio. Aucun seuil de comportement ou de temps modifié.
- Profil minimal **138/138** ; Java FFM/layout et Gradle `build verifyPublication`
  passent. Garde de parité : **461 fonctions, 44 configurations**, trois tests
  de mutation passent. Les 23 unités modifiées passent clang-tidy ; le diagnostic
  initial et sa correction finale sont conservés dans l'archive.
- Studio : aller/retour et terrain initial/édité sur les 32 cas Dungeon, seuil
  historique d'arrivées inchangé. Le test de persistance suit physiquement
  l'agent et vérifie les métriques historiques de la timeline. Ceci ne certifie
  pas 32 arrivées sur des routes initialement indisponibles.
- Duplication : aucun clone C++ jscpd ; quatre blocs d'import Java déjà connus
  maintiennent le refus du seuil zéro. AST : 1 435 fichiers, 8 224 méthodes,
  159 fichiers avec erreurs de parsing ; aucun nouveau corps substantiel exact
  dans les fichiers modifiés. La compilation ne remplace pas cette couverture
  incomplète de l'analyse syntaxique.

## Performances et comparaison fonctionnelle

Référence propre `50c48d7f`, même compilation Release Windows ARM64. Le framework
exécute huit paires alternées et ses contrôles de référence. **20 benchmarks**
passent strictement. Le pipeline conserve toutes ses métriques fonctionnelles,
sauf les expansions de réparation courte : **123 → 115**, conséquence du meilleur
choix de relaxation. Le plafond historique de 165 reste inchangé.

Le rapport strict refusé est conservé. La revue séparée verrouille exactement
ces deux valeurs ; les autres métriques et tous les seuils restent stricts.
Médiane : **440,06 → 436,13 ms**, contrôle de référence **439,26 ms**, accepté.
Les scripts du dossier rejouent les mesures ; les commandes, hashes des binaires,
politiques et distributions sont dans les deux rapports compressés. Aucun gain
global de performance n'est déduit de cette variation inférieure à 1 %.

## Image et portée restante

![Routes retenues et positions exécutées](traffic.png)

Image inspectée, générée par `tools/visualization/render_traffic_arbitration.py`
depuis le CSV natif. Les scores 49,75 → 4,88/4,94 s incluent une pénalité de trafic ;
ce ne sont pas des durées de bouchon mesurées. Les échelles des deux vues sont
identiques. La zone orange disparaît après la première décision dans le test,
afin de vérifier le cooldown et la conservation de la route.

L'arbitrage est synchrone, désactivé par défaut, et couvre un trajet cinématique
continu. Coordination collective, publication asynchrone, actions, modèles,
réservations et `noLocomotion` restent à intégrer. Les graphes fins incrémentaux,
flow fields, CBS physique et GPU ne sont pas clos par ce lot. Aucun ticket clos,
aucune validation WSL/macOS/CLion revendiquée.
