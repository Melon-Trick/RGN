# Capture Studio avant publication des acteurs

PLAN-001 / ARCH-001, parent `5732abe2`, 21 octobre 2026.

`capturePreparedReservedActorContinuation` capture les contrôleurs, observations,
bindings et révisions futurs depuis des valeurs de staging, avant installation
dans les acteurs vivants. L'entrée historique des acteurs déjà réservés reste
disponible. Les deux entrées partagent allocation/admission et le même propriétaire
`IReservedActorContinuation`, qui délègue à l'exécuteur natif existant.

Cette entrée rend possible la préparation d'une transaction collective privée ;
elle ne crée ni table, ni grant Studio, ni publication collective dans Runner.
L'activation persistée et la transaction complète restent à composer. Aucun des
neuf grands refus Ground ni aucune des 104 cases ouvertes n'est clos par ce lot.
Les domaines, budgets, défauts, ABI1.137 et seuils existants restent inchangés.

## Contrat et architecture

Les membres sont empruntés synchroniquement, avec indices strictement croissants
dans l'étendue d'acteurs déclarée. Cette règle prouve l'unicité en une passe,
sans tableau temporaire de tous les emplacements hôtes. Table et bindings peuvent
rester privés ; leurs occupations sont déjà publiées dans cette table. Le port
ne change aucun acteur et ne retient aucun pointeur vers les records de staging.

Le consommateur garde les vérifications de capacités, permissions et read-set.
Avant la première avance, il doit publier atomiquement les contrôleurs de support,
bindings, observations complètes, révisions et buffers reservedPoints correspondants,
avec comportements et états terminaux compatibles. Les membres fixes ont au moins
deux slots de points pour les renouvellements. Une entrée sans binding valide est
refusée, y compris après déclaration C++ sans accolades.

Pour M membres et A emplacements hôtes, capture des indices/bindings en O(M)
temps et stockage admis, indépendant de A, avec O(1) scalaires auxiliaires.
Aucune copie de `ActorState[A]` n'est construite. Capture des contrôleurs/signaux,
géométrie, table, callbacks, allocation et réclamation gardent leurs coûts propres.
Les commentaires détaillent ces hypothèses. Aucun gain CPU n'est revendiqué.
Les deux fonctions publiques satisfont le même contrat d'exécution ; ni moteur
ni politique de mouvement ne sont recopiés. Aucun fichier de production ajouté.

## Cinq catégories de qualification

1. **Accord physique.** Douze replays historiques et douze préparés : trois
   échelles, deux sens, modes linéaire/Hermite. Chaque état complet publié est
   identique bit à bit à l'exécuteur natif indépendant, attentes et corps fixe
   inclus. Chaque paire de routes termine au repos ; l'acquittement reste distinct
   de l'autorisation native et le ledger n'est pas réinitialisé par frame.
2. **Capture et durée de vie.** Les callbacks constatent l'absence de bindings
   futurs dans les acteurs ; ils altèrent ensuite un record encore emprunté.
   Les indices, révisions et bindings capturés restent corrects. Les contrôleurs
   temporaires et records sont détruits avant la première avance. Les anciennes
   réentrances, révocations, exceptions et refus de publication restent vérifiés.
3. **Refus et admission.** Onze axes : entrée vide, étendue trop petite, index
   hors limites, doublon, ordre non admis, autre table, pas/hold invalides,
   annulation, ledger insuffisant et record sans binding. Aucun acteur ni contenu
   de table publié et aucun crédit retenu après refus. Ces tests ne remplacent pas les exigences de read-set du futur consommateur.
4. **Consommateurs et historique.** 35 contrats et Java FFM/Spotless/Javadoc par
   plateforme passent, desktop Windows compilé ; Linux headless remplace seulement
   la cible desktop. Réservations, actions/modèles, CBS, intentions, corpus de
   réservation et Ground, frontières et configuration sont inclus. Trois contrôles
   finaux par OS reprennent l'include direct et le record sans binding ajoutés après
   cette campagne, sans modification du chemin Runner existant. Le client historique
   inchangé, compilé une fois, passe avec les bibliothèques propriétaire du parent
   et du candidat, sorties identiques. Le SDK natif commun est bit-identique ;
   aucun algorithme natif n'est modifié et aucun nouveau gain CPU n'est mesuré.
5. **Revue, mémoire et observations.** Deux unités passent Clang/tidy et revue
   cognitive ciblée. Le premier refus include-cleaner est retenu, puis réparé par
   l'import direct de span, sans relaxation. Memcheck final ne signale aucune
   erreur/fuite ; les compteurs complets sont dans son log. Les diagnostics hors
   unités restent hors périmètre, pas de propreté globale revendiquée.

La figure provient de 1 032 observations natives appliquées par le module acteur,
sur deux routes et un membre fixe, aller/retour, domaine Volume planaire de test.
Positions, vitesses et échelles sont mesurées ; point initial, étoile terminale,
vitesse pleine et limite pointillée. Le membre violet est déjà fixe au départ.
Ce n'est ni une scène GUI ni une exécution des neuf grands cas Ground.

![États natifs appliqués par les acteurs](playback.png)

## Intégrité et rejeu

```sh
python test/benchmarks/reports/studio-prepared-continuation-20261021/verify.py
python test/benchmarks/reports/studio-prepared-continuation-20261021/verify.py --current
```

Le manifeste et evidence.zip retiennent SHA-256, sources initiales/finales,
sélections et JUnit, commandes/logs complets, replays historiques, CSV, image,
recettes de campagne et refus de revue. Les recettes utilisent development.py et
les arbres configurés ; les rapports Linux sont écrits sous /tmp puis copiés
après achèvement. Les bibliothèques de référence restent sous build, avec SHA
et parent Git conservés ; les commandes permettent leur reconstruction.
Le mode courant vérifie aussi les sources normalisées et binaires locaux.
L'édition utilisateur étrangère docs/edgn/steering.txt est exclue de la preuve.

Suite : composer cohorte native, table privée, captures de contrôleurs et validation
finale des faits hôtes, puis publier le groupe atomiquement dans Runner. Exposer
permission/grant, configuration persistée et rapports avant activation utilisateur.
Ne réinitialiser ni quotas ni horloge, ne réduire aucune marge, ne déplacer aucun
agent garé. PLAN-001/ARCH-001 et l'objectif remaining complet restent ouverts.
