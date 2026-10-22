# Freinage initial explicite d'une cohorte Studio

Le port C++ hôte est `Runner::prepareInitialBrakingCohort(document, control)`.
Il compose les contrats natifs existants ; ce n'est ni un nouvel algorithme Java,
ni un nouveau mode de recherche, ni un déclencheur automatique.

## Entrée et responsabilité des paramètres

L'appelant accorde un `QueryControl` avec un ledger mémoire retenu obligatoire
et, s'il le souhaite, une échéance absolue. Les contrôles des acteurs activés et
de l'avoidance sont combinés sans réinitialiser les crédits. Les observateurs et
les ledgers acteurs distincts sont refusés. Les contrôles acteurs peuvent omettre le ledger ou partager celui de l'appelant.
Le pas physique est celui du Runner. `document.reservationRecovery` fournit
l'horizon **par acteur**,
la marge de suivi, la durée du maintien final et les capacités de table.
La composition n'augmente aucun de ces réglages après refus.

La cohorte est initialement sans réservations, indépendante, de type once/idle.
Chaque mobile possède un plan contraint et une observation complète. Les membres
fixes sont déjà au repos exact. Actions, modèles, trafic, formations mobiles,
comportements répétés et remplacement d'une autorité réservée sont refusés.
Ground et Volume utilisent le même mécanisme, chacun gardant son propre support.

## Pipeline et propriété

1. `PreparedBrakingActorCohort` capture tous les contrôleurs et observations avant
   le premier callback de prévision. Les supports et chemins immuables restent
   partagés ; les identifiants copiés sont admis sur le ledger.
2. Chaque contrôleur prépare son freinage natif dans son mode de prédiction
   existant. Aucun ordre alternatif ou changement de route n'est essayé.
3. `PreparedCohortTrajectories` donne accès aux résultats immuables. Le workspace
   partagé prépare la table complète, les bindings et l'unique exécuteur avant
   toute installation dans les acteurs.
4. `publish` revalide les supports, puis le read-set hôte sans callback. Les swaps
   n'altèrent ni pose, ni élan, ni cible, ni arrivée. Le propriétaire préparé
   conserve les anciens payloads jusqu'à l'installation des deux autorités.
5. L'exécuteur publie chaque observation native complète. Une fois le freinage
   au repos exact, il renouvelle l'occupation. L'agent conserve sa cible et ne
   devient pas arrivé. Un contrôleur ordinaire momentanément immobile conserve
   sa trajectoire future.

L'API préparée hors Runner exige le même ordre d'installation : conserver le
`PreparedBrakingActorCohort` jusqu'à ce que `PublishedActorCohort::table` **et**
`execution` soient installés. Les callbacks ne peuvent ni avancer ni reconstruire
l'hôte. Réentrance refusée ; exceptions hôtes propagées sans publication partielle.
Les mutations hôtes/configurations doivent respecter leur contrat de révision et
rester sérialisées sur le thread propriétaire.

## Développement et limites

Le scope composable `initial-braking` construit le nouveau consommateur et rejoue
la cohorte stationnaire, l'ancien adaptateur et les gardes de frontière :

```sh
python tools/test/development.py --scope initial-braking --build build/Windows/editor
python tools/test/development.py --scope initial-braking --scope bindings --publication --build build/Windows/editor
```

L'extension réutilise `publication_workspace`, la préparation native et
`IReservedActorContinuation` ; elle ne duplique pas la table, les swaps ou un
algorithme de freinage. Les ports C/Java du moteur restent propriétaires de leur
transport natif ; l'opération Runner est propre au consommateur Studio C++.

## Transfert explicite depuis le repos

`Runner::prepareRestedStationaryCohort(document, grant, modes)` conserve le
ledger, l'échéance absolue et tous les signaux déjà capturés. Aucun nouveau
`QueryControl` n'est accepté. Les plafonds physiques/d'ordres/de certificat du
grant sont des **totaux** : ils comprennent les prévisions du freinage et les
tentatives précédentes, même refusées ou non publiées. Les frames d'exécution
ne sont pas des crédits de prévision. Les exceptions étrangères de préparation
sans compteurs épuisent conservativement les crédits restants.

Le port `IReservedActorContinuation::restedHandoff` vérifie le repos complet,
l'absence de frame en attente, l'horloge, les bindings et l'observation attendue
par le natif. Mettre une vitesse à zéro côté hôte ne suffit pas. Une mutation
de génération de table ou une révocation tardive empêche la publication. Le
préparateur partagé débite les crédits ; le Runner ne recopie pas ce mécanisme.
L'ancienne autorité reste retenue jusqu'à l'installation atomique de la nouvelle.
Les exécuteurs ordinaires ne proposent pas cette capacité par défaut.

La table et les miroirs standards restent bornés par leurs capacités publiques,
distinctes du ledger des préparations et de l'exécution. Ce ledger ne borne pas
le RSS du processus. L'arrêt certifié ne prouve pas qu'une reprise ou une route
collective finale est réalisable. Un transfert réussi sur les routes accessibles
ne qualifie pas les neuf grands cas Ground. Aucun bouton GUI, permission
persistée supplémentaire ou retry n'est implicite dans ces appels. Chargement et reset ne le déclenchent pas.
