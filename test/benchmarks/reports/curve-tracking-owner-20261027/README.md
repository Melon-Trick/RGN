# Producteur courbe dans le propriétaire du suivi

Extraction depuis `fa680bf1`, sans changement de comportement :
`TrajectoryTrackingProducer` appartient à `motion/following` et retourne le même
contrat privé `TrackingIntent` que le producteur discret. Le contrôleur compose
les producteurs puis conserve certification, admission et autorité physique.
L'ancien `followTrajectory` du contrôleur est supprimé ; son fichier passe de
545 à 429 lignes. Ce déplacement ferme l'écart de propriétaire identifié dans
le [lot précédent](../tracking-approach-contract-20261027/README.md), sans fermer
ARCH-001/KIN-001 ni une case globale : **125/222 cochées, 97 ouvertes**.

Le producteur reçoit les seules valeurs utilisées : quatre paramètres de suivi,
raffinements, politique d'anticipation de courbure et trois limites dynamiques.
Ces valeurs sont copiées du profil utilisateur ; il ne dépend plus du contrôleur,
du fitting ou du moniteur de progrès. Courbe/oracle empruntés synchrones, curseur
dans la transaction existante ; refus tardif et rollback conservent leurs
propriétaires. Aucun événement par échantillon, publication, état retenu,
allocation, mode ou défaut ajouté. Ce contrat de calcul ne certifie pas le monde.

Le scan de courbure est isolé, avec les mêmes 17 lectures et opérations ; il
coûte O(log A) pour A échantillons retenus, O(1) de stockage, sans oracle/allocation.
La composition ajoute O(1) de valeurs, sans amélioration CPU revendiquée.
Le script `compare.py` reconstruit le corps original après renommage des champs,
composition du booléen de politique et réinsertion du scan extrait : mêmes
opérations, branches, ordre et littéraux. Les réglages techniques hérités,
notamment projection 0,025/24, restent des dettes déjà suivies sous KIN-001.

## Cinq catégories ciblées

1. Scope explicite `path-tracking`, seulement `rgn.path-following` et
   `rgn.movement-controller`, passant sur Windows/Linux. 192 nouvelles variantes
   permanentes : Hermite/Catmull/naturelle, destination finale/intermédiaire,
   anticipation, oracle optionnel, curseur dépassant une courbe raccourcie et
   quatre poses. Origine refusée sans consommation du curseur ni métadonnée
   périmée. Les 384 variantes de proposition discrète restent passantes.
2. Programme identique contre les deux SDK réels : 64 parcours complets,
   17 922 commandes et 512 observations publiques par OS, bit à bit identiques
   avant/après **séparément par OS**. Quatre topologies, linéaire/Hermite,
   prédiction désactivée/par défaut, deux portées et deux sens. Flux originaux
   conservés ; le décodage Windows corrige uniquement la traduction CRT LF/CRLF,
   sous contrôle du schéma de mots explicite. Aucune identité entre OS déduite.
3. Trois unités passent la revue stricte. Producteur et nouvelles fonctions sous
   complexité cognitive 25 ; seule l'ancienne fixture `semanticBoundaryRefusals`
   reste à 59, reproduite sur le parent, diagnostic conservé et dette ouverte.
   Memcheck : 3 722 allocations/libérations, 2 446 358 octets cumulés, zéro erreur
   ou fuite. Ces comptes comprennent la construction des fixtures.
4. Deux comparatifs contrôlés concernés passent sans changement de politiques :
   navigation-engine 31,747399→31,576715 ms, maximum 36,747399 ; avoidance
   55,983341→55,521094 ms, maximum 61,581675. Huit triplets et contrôles de
   référence stables, mêmes objets workload/probe, contrats absolus et métriques.
   Le binaire path-following est identique : aucune nouvelle mesure temporelle.
5. Headers publics, implémentation publique du follower, ports C/Java inchangés ;
   tailles follower/contrôleur 360/752 octets conservées. Sources, recettes,
   identités SDK et manifeste reliés par SHA-256. SDK existants réutilisés,
   configuration Linux passante en 582,401 s avec les outils du cache ; aucun
   plafond CTest ni budget de navigation augmenté.

Pas de campagne Java, Studio, GPU, Recast ou benchmark sans rapport avec cette
extraction ; aucun passage global déduit. Aucun profil ou visuel nouveau requis
pour un déplacement de calcul prouvé identique, aucun gain de performance annoncé.

## Limites et diagnostics

Le ralentissement aux cibles discrètes mobiles reste ouvert : le témoin droit
de 6 m conserve environ 0,5 m/s avec portée 0,25 m, contre 2 m/s avec portée 4 m.
Prochaine action : distinguer dans le producteur discret cible de prévisualisation
et waypoint nécessaire, sans effacer corners, actions, métadonnées ou limites
physiques. Enveloppes et jerk continu ne deviennent pas qualifiés par ce refactor.

La première fixture utilisait un stamp sans source valide et était refusée avant
fitting ; elle fournit maintenant une identité valide. Les diagnostics d'includes
directs sont conservés puis corrigés, sans modifier les règles strictes. Le premier
observateur Windows a quitté sans sortie avant préparation correcte de son PATH ;
aucune commande ne provient de cet essai. Les résultats finaux sont ceux référencés
par `qualification.json`, les tentatives précédentes restent dans l'archive.

## Preuves et stockage

`evidence.zip` conserve 200 fichiers : sources avant/après, recettes, flux,
résultats finaux, diagnostics et contrôles. Vérifier sans recompiler ni rejouer :

```text
python test/benchmarks/reports/curve-tracking-owner-20261027/verify.py --check-source
```

[qualification.json](qualification.json) porte les empreintes et limites.
Archive de 5 732 191 octets pour 10 477 357 octets logiques de scratch ; le
[reçu](cleanup.json) ne retire que les fichiers archivés vérifiés. Builds et
références actives conservés, aucune contraction globale du VHD revendiquée.
