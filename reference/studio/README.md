# Studio — matériau de reprise, produit suspendu

Sources conservées sans le moteur. Build Gradle/CMake et lanceurs de l’ancien
produit sont retirés pour empêcher un lancement implicite d’un binaire périmé.
Ce dossier ne se compile pas et n’est pas une nouvelle architecture Studio.

Reprendre les éléments utiles après décision des contrats du nouveau kernel :
édition de géométrie/scènes, rendu, inspection des trajectoires et mesures.
La logique de navigation/coordination ancienne présente dans ces matériaux n’est
pas approuvée pour le nouveau produit. La trier lors du portage, puis supprimer
ce qui n’a pas de consommateur. Ne pas conserver ce dossier comme un second runtime.

Les fichiers conservés, y compris les vendors et leurs notices, n’ont pas été
réécrits pendant le déplacement. Les anciennes instructions locales des vendors
s’appliquent si leurs sources sont ultérieurement modifiées.
Voir [le cahier des charges](../../cahier_des_charges.md).
