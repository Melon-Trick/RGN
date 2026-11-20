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

### Intégration de l'option

L'utilisateur demande une activation explicite. Le sous-chaînage C++
`following(...).adaptive(...)` ajoute trois paramètres au contrat de suivi.
Le DSL Java transmet les mêmes valeurs au résolveur natif. La distance
de regard existante sert de plafond, avec un plancher et un horizon de
temps fournis par le profil. Une absence conserve le suivi à distance fixe.

La première jonction éditable fournit deux cordes adjacentes. L'écart de
leurs tangentes, rapporté à la corde la plus courte, donne une estimation
discrète de courbure pour limiter l'allure préférée. L'anticipation peut
alors raccourcir. La régulation reste une préférence avant ORCA et avant
la vérification physique des deux phases. Elle conserve les limites
explicites du modèle et les barrières du guide. Une géométrie dégénérée ne
donne aucune information de courbure. L'option ne rééchantillonne pas une
trajectoire et n'alloue aucun état par agent.
[Sullivan, mesure discrète du changement de tangente](https://arxiv.org/pdf/math/0606007).

Pour le regard indépendant, la cible observée par l'hôte est prioritaire.
Avec l'option activée, le point du guide sert de cible en son absence.
Une recette qui possède déjà son regard garde son acquisition d'origine.
Le contrat ne transforme pas une anticipation géométrique en prédiction
de déplacement du corps.

### Validation et prochaine action

Les cinq catégories et leurs régressions de suivi passent sous Windows
x64 (63/63). Le banc fermé au sol mesure les écarts observés, les essais
refusés, le travail, le pic mémoire et l'arrivée pour le suivi fixe et
adaptatif. Le regard et l'évitement sont exercés au sol et en Volume
avec une autorité existante. La décision est reproductible à observation
physique identique.
[Contrat et mesures](docs/navigation.md#adaptive-steering-plan).

Le DSL Java expose la même option. Les quatre contrats JNI ciblés
passent sous Windows x64. Terminer les tests natifs et JNI Linux x64.
Vérifier ensuite les deux bibliothèques dans le JAR Maven Local publié.
