# Rétablir la reconfiguration sans relever la limite des sources

1er novembre 2026, ARCH-001/KIN-001 ; parent `3349e92b1`.
Unité séparée du profil de commande terminale en cours.

L’enregistrement de ses régressions a déclenché une reconfiguration qui refuse
`movement_controller.cpp` :602 lignes face à la limite600. Le dépassement était
déjà présent dans le parent ; une compilation incrémentale seule n’avait pas
réexécuté ce garde de configuration. Les deux échecs CMake Windows/Linux sont
retenus avec leurs commandes. Aucun seuil ou budget historique n’est relevé.

Les trois prédicats `MovementControllerSettings::valid`, `MovementState::valid`
et `MovementController::valid` rejoignent le propriétaire existant
`movement_lifecycle.cpp`, près de l’initialisation et des transitions qui les
consomment. Leurs corps sont exactement conservés, sans ordre d’évaluation,
constante, API/ABI, état, allocation ou règle d’erreur modifié. Les includes
suivent leurs usages ; le contrôleur passe de602 à582 lignes, le cycle de vie
de100 à121. Aucun fichier source ou chemin concurrent n’est ajouté.

Ces prédicats restent des contrats purs de valeurs/configuration, sans nouvelle
autorité ni événement par calcul. La revue SOLID vérifie cette responsabilité
cohérente dans le propriétaire de cycle de vie ; sélection d’algorithmes,
préparation, certificats, admission et exécution gardent leurs propriétaires.

- Le vérificateur compare les trois corps déplacés octet pour octet après
  normalisation des fins de ligne et vérifie leur disparition du premier fichier.
- Les mêmes arbres configurés passent maintenant leur reconfiguration, puis
  quatre seuls CTests directs par OS : `driven-motion`, `driven-motion-api`,
  `movement-controller`, `lab-physics-branch`. Les trois sorties natives sont
  exactes face à la référence conservée ; Lab reste exact face à la capture du
  profil privé déjà présent dans le checkout, avant cette extraction. Ce lot
  ne prétend donc pas être une qualification globale d’un checkout vierge.
- Format et quatre revues stricte/cognitive des deux unités passent. Les autres
  modifications du checkout restent exclues de ce commit ; aucun mode ou
  contrôle physique n’est livré par cette réorganisation.

Aucun gain CPU ou performance globale n’est annoncé. La protection de taille
reste un garde de configuration, pas un nouveau scan de chaque build ; vérifier
la taille des unités modifiées reste nécessaire dans la revue ARCH-001.
[Qualification](qualification.json), [preuves](archive.json), [stockage](storage.json).
Scratch borné vérifié puis retiré, arbres et exécutables courants conservés.
Suite : terminer séparément les régressions permanentes et le rejeu physique
du profil terminal ; aucun ticket ou item global clos par cette réparation.
