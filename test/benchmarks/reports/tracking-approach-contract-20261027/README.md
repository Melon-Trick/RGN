# Contrat privé de préparation du suivi

Extraction d'architecture à comportement conservé depuis `1dd59e04` : le
producteur de suivi discret fournit maintenant sa règle d'approche dans
`TrackingIntent`. Le contrôleur consomme cette proposition sans déduire la règle
de la représentation de la route. **Le ralentissement excessif aux cibles de
prévisualisation mobiles reste ouvert.** Aucune case close : 125/222, 97 ouvertes,
11 tickets globaux ouverts.

Ce contrat géométrique privé n'est ni une seconde intention Engine ni un
certificat. Le follower prépare une proposition dans la transaction existante ;
certification, admission et autorité physique restent chez leurs propriétaires.
La distance de ralentissement vient du profil utilisateur. Une règle absente
rend la borne neutre mathématique positive infinie. Le consommateur réutilise
sa distance déjà calculée : métadonnées/calcul O(1), sans nouvelle allocation,
sonde, recherche ou état retenu. Le coût existant du follower reste inchangé.
Aucun gain CPU revendiqué.

Les headers publics, le follower public et son implémentation, les transports
C/Java sont inchangés. Tailles follower/contrôleur : 360/752 octets sur les deux
OS. Aucun mode, défaut, budget, comportement public ou transfert d'autorité ajouté.
Le producteur courbe `followTrajectory` demeure dans le contrôleur : son extraction
vers `motion/following`, derrière ce même contrat avec paramètres restreints,
est la prochaine dette ARCH-001/KIN-001 avant modification des enveloppes.

## Qualification ciblée

1. Scope explicite `path-tracking` : seulement `rgn.path-following` et
   `rgn.movement-controller`, passants Windows/Linux. 384 variantes permanentes
   par OS : sources possédées/partagées, avec/sans oracle, portées, vitesses,
   ralentissements, poses et raffinements. Mêmes motion, curseur, distance restante
   et appels oracle que le follower public ; proposition invalide sans métadonnée
   périmée. Les neuf tests du registre des scopes passent.
2. Sonde identique contre les deux SDK réels avant/après : 64 parcours complets,
   17 922 commandes et 512 observations du follower par OS. Quatre topologies,
   deux modes de courbe, prédiction désactivée/par défaut, deux portées et deux
   sens. Champs et états terminaux bit à bit identiques **séparément par OS**.
   Le CRT Windows a traduit les LF en CRLF dans le flux binaire : original
   conservé, décodage validé par le schéma explicite et normalisation limitée
   à cette traduction. Aucune identité flottante entre OS revendiquée.
3. Deux unités Clang-tidy strictes passent ; Memcheck : 3 644 allocations et
   libérations, 2 435 160 octets cumulés, zéro erreur et fuite. Ces allocations
   comprennent les fixtures, pas un coût ajouté au contrat de valeur.
4. Deux comparatifs contrôlés concernés passent, politiques inchangées :
   navigation-engine 31,651763→32,575110 ms (maximum 36,651763), avoidance
   59,892376→59,2994975 ms (maximum 65,8816136). Contrôles stables et mêmes objets
   workload/probe. L'ELF path-following est identique : pas de nouvelle mesure,
   sa qualification temporelle antérieure reste datée.
5. Identité des sources publiques et recettes/outils/configuration conservés ;
   source finale reliée aux preuves par SHA-256. Réutilisation des SDK configurés.
   Configuration Linux passante en 600,149 s après reprise des outils du cache ;
   seul le timeout de l'outil de configuration a changé, aucun plafond de test.

Pas de campagne Java, Studio, GPU ou globale. Pas de nouvelle qualification
visuelle ni profil CPU pour cette extraction sans changement de comportement ;
les profils antérieurs gardent leur date et leur périmètre.

## Diagnostics et limites conservés

Le témoin inchangé de route droite de 6 m, vitesse maximale 2 m/s, avance à
environ 0,5 m/s avec portée 0,25 m et termine en 398 frames ; portée 4 m ou
suivi courbe : 2 m/s, 145 frames. Ce témoin démontre une dette d'approche,
pas une impossibilité de chemin ni une correction dans ce lot. Il faut distinguer
la cible mobile du waypoint nécessaire sans effacer corners, actions ou frontières
sémantiques ; jerk continu et enveloppes globales restent ouverts.

La proposition initiale modifiant le header public/renommant le kernel privé est
rejetée et archivée. Les diagnostics d'initialisation optionnelle GCC/Clang sont
conservés, corrigés par le constructeur de valeur explicite final. Le premier
harness de référence omettait l'objet allocation-probe : aucun résultat fonctionnel
ou temporel n'en provient ; son stderr original a été supprimé par le premier
driver, cette limite est consignée. Le driver corrigé et ses logs sont conservés.
Ces essais ne remplacent pas les résultats finaux indiqués ci-dessus.

## Preuves et rétention

`evidence.zip` conserve sources avant/après, recettes, diagnostics, flux complets,
résultats finaux, contrôles de binaires et manifeste de 186 fichiers. Vérification
sans recompiler ni rejouer les timings :

```text
python test/benchmarks/reports/tracking-approach-contract-20261027/verify.py --check-source
```

[qualification.json](qualification.json) relie les empreintes, les rapports et
les limites. Archive vérifiée : 5 766 088 octets pour 10 368 729 octets logiques
de scratch. Le [reçu de nettoyage](cleanup.json) retire uniquement les fichiers
archivés vérifiés ; SDK configurés et références actives conservés. Aucun gain
global disque ou contraction du VHD déduit.
