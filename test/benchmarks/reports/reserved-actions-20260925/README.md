# Admission d’un tick d’action réservé — ABI 1.98

`executeReservedAction` et `ActionTrajectory.advanceReserved` contrôlent le
déplacement proposé depuis la pose réellement observée contre toute l’occupation
réservée du tick. Ils réutilisent l’horloge/échantillonnage natifs et le même
contrat de sphère, décalage, identité et génération que les autres exécuteurs.

Le résultat ne contient aucun pas en cas de refus. La courbe, le corps, l’horloge
et les callbacks d’action ne sont pas modifiés ; les sorties C de mouvement et
de temps restent intactes. L’hôte conserve le temps proposé après admission et
application. Une courbe terminée requiert une réception ou continuation explicite.

Windows ARM64 Release, base `80aacc2c` + manifeste archivé :

- 9/9 contrats natifs/ABI/parité, Java FFM/check/Spotless/Javadoc/publication :
  **29,77 secondes** dans la boucle incrémentale.
- Enrichissement final du contrat natif : passage après ajout des sorties C
  inchangées et du refus d’un grand tick coupant une occupation courbe.
- 3/3 contrats minimaux action/ABI ; 5 unités clang-tidy après annotation de la
  définition nécessaire du handle opaque. Le refus initial du lint est conservé.
- La fixture balistique a d’abord été refusée car son enveloppe omettait vitesse
  et direction de lancement ; celles-ci sont maintenant explicitement définies.
  Les seuils de production n’ont pas été assouplis.
- Le garde natif/C/Java couvre 484 fonctions et 46 configurations.
- jscpd retrouve les trois clones d’imports Java préexistants (38 lignes), sans
  nouveau clone. Le seuil zéro reste donc refusé ; ce n’est pas un audit global vert.

`evidence.tar.xz` conserve rapports, logs positifs/négatifs, commandes et manifeste.
La déclaration CMake mal formée et la cible minimale inexistante ont été corrigées
avant validation. Aucun nouveau benchmark global ou replay Studio n’est revendiqué :
la nouvelle entrée vérifie une proposition, elle ne modifie pas les consommateurs
existants, dont les replays sont conservés dans le lot précédent.

**Limites ouvertes** : départ différé, contacts/capacités, corps en vol après refus,
composition et exécution complète des actions réservées Engine/Studio. L’admission
porte sur les déplacements linéaires du tick ; elle ne certifie ni la courbure non
échantillonnée ni les collisions terrain ou les limites d’un actionneur.
