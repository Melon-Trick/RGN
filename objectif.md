# Objectif RGN

## Tâche courante — Steering automatique sur trajet

U23 et U25. Le suivi dispose déjà de recettes et d'un programme de choix,
d'une anticipation configurée et d'une autorité de mouvement qui valide les
commandes. Le lot doit proposer une composition native optionnelle qui
ajuste l'allure et le regard selon le trajet et les observations. L'hôte
déclare les repères et les contraintes de ses franchissements. Le profil
manuel fournit la référence de comparaison.
[Périmètre et critères](docs/navigation.md#adaptive-steering-plan).

### Décisions de départ

- Partir de l'observation physique et de la portion utile du guide.
  Borner l'anticipation selon la vitesse et les réglages du profil.
  Évaluer une régulation de l'allure à l'approche d'un virage serré.
  Le suivi à distance fixe reste un point de comparaison et une
  composition valide pour les profils qui le choisissent.
- Réutiliser les recettes, les limites et les règles d'admission
  existantes. Donner la priorité au repère de franchissement déclaré
  quand la commande exige un alignement. L'évitement reste une
  composition de mouvement et reçoit la vitesse préférée.
- Mesurer les limites d'accélération et de regard avec l'intervalle
  d'observation physique. Vérifier la stabilité avec plusieurs cadences
  de rendu. Comparer les variations de consigne avant d'introduire un
  état de lissage ou une hystérésis, qui compliqueraient la reprise.
- Qualifier d'abord la locomotion au sol et le regard séparé. Le vol
  et les transitions physiques requièrent leur propre preuve. Le
  modèle de poursuite d'un robot à commande longitudinale ne décrit
  qu'une partie des locomotions de RGN. Réutiliser ses idées
  d'anticipation bornée et de régulation dans les contrats RGN.

[Reynolds, suivi et composition du steering](https://www.red3d.com/cwr/steer/gdc99/) ·
[Macenski et al., anticipation et régulation](https://arxiv.org/pdf/2305.20026) ·
[Van den Berg et al., vitesse préférée et évitement](https://gamma.cs.unc.edu/ORCA/).

### Validation et prochaine action

Auditer le calcul de cible dans `PathFollowingBuilder` et les signaux
existants de `SteeringProgram`. Identifier le point de composition où
le profil règle l'anticipation et où le modèle physique expose une entrée
de passage orienté. Mesurer le coût réel du suivi manuel sur les mêmes
observations avant d'ajouter la politique native.

Comparer cinq catégories. Trajet libre à plusieurs vitesses, corridor
serré, passage orienté fourni par l'hôte, agent mobile avec évitement,
puis observation périmée et quota épuisé. Relever écart, oscillations,
temps d'arrivée, refus, travail et mémoire. Qualifier la politique retenue
par les DSL C++ et Java.
