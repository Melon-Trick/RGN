# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T123 — Admettre le suivi de guide et son raccord local en C et Java

### Contexte et exigences

[T122](docs/build.md#java-steering-phase) expose une phase locale
physiquement vérifiée. Le [suivi des plans et sessions](docs/kernel.md#owner-following)
et le [raccord après déviation](docs/kernel.md#guide-recovery) sont
déjà disponibles dans le noyau. Raccorder le suivi linéaire et la
reprise locale aux bindings pour U03, U04, U06, U07 et U19. Les
autres axes de suivi et la coordination gardent leurs contrats natifs.

### P01 — Attacher la politique au guide réellement admis

Exposer les réglages, poids, modèles autorisés, clôtures et plafonds
au moyen des propriétaires Plan et Session. Les permissions doivent
viser la version exacte du guide retenu après lissage éventuel.
Préparer les candidats dans le monde physique courant et retourner
séparément le rapport de transfert et les reçus d'exécution.

Extraire puis recopier le guide créerait un propriétaire concurrent.
Attacher une policy à un guide périmé affaiblirait ses permissions.
Sélectionner la policy en cours de commande modifierait une autorité
déjà engagée. Le raccord natif garde la sélection explicite et les
budgets propres au Plan ou à la Session.
[Macenski et al., suivi régulé de trajectoire](https://arxiv.org/abs/2305.20026) ·
[Detour, ajustement local du corridor](https://recastnav.com/classdtPathCorridor.html) ·
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Distinguer raccord, arrêt et nouvelle recherche

Le raccord part de l'état observé sous l'autorité engagée. Il
consomme le grant cumulé, teste les seules phases autorisées et
garde le reçu pour fixer le nouveau point de suivi. Quand il échoue,
le binding expose la demande d'arrêt et laisse la recherche depuis
l'arrêt confirmé au propriétaire de planning.

Un retour par simple projection sur le guide ignorerait l'état
et les obstacles entre les deux poses. Replanifier automatiquement
au premier écart masquerait un changement de stratégie et de budget.
Les limites et le comportement des reçus restent explicites.
Voir les sources de P01.

### P03 — Résoudre les options à l'ouverture et les permissions à l'admission

Les ouvertures Ground et Volume partagent un record d'options avec
le lissage. Le résolveur natif possède les poids sous quota avant de
construire le Plan ou la Session. Les paramètres de suivi restent
immuables pour cet owner. L'admission accepte des phases
représentatives des modèles permis et des indices de clôture. Le
binding vérifie le guide et l'épisode avant d'emprunter les modèles
existants. Le registre intégré est partagé entre les owners du même
thread et la politique en retient une référence.

Un identifiant de modèle fourni seul pourrait désigner plusieurs
instances. Les indices n'ont de sens qu'avec le guide exact.
Résoudre les permissions par révision et indices conserve les
objets natifs sans recopier le guide. L'admission prépare la policy
sous un grant distinct sur Plan. Sur Session, le grant fourni
continue avec l'exécution adoptée. Voir P01 pour les sources.

### Critères de fin

1. Configurer le suivi depuis les entrées C et Java sous quotas,
   puis l'admettre sur un Plan et une Session avec permissions versionnées.
2. Qualifier un raccord après déviation observée au sol et en volume
   sans changer d'autorité ni renouveler le grant.
3. Vérifier les refus de guide périmé, de clôture, de ressources et de
   raccord physiquement bloqué, puis l'arrêt observé si nécessaire.
4. Rejouer les contrats ciblés C, Java et natifs, avec le paquet applicable.
   Documenter les propriétaires, limites et variantes réellement raccordés.

### Prochaine action

Les contrats directs, le paquet Windows et les régressions natives
de suivi passent. Publier le lot et remplacer ce bloc.
[Bilan de réalisation](docs/build.md#java-path-following).
