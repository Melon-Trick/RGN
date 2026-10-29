# Registration Jolt partagée par les outils

`rgn_jolt_runtime` possède le bail `JoltRuntimeLease`, sans dépendance au SDK,
au Lab ou à Studio. Lab et Studio le composent avant leurs ressources Jolt ;
le SDK C++/C/Java reste indépendant de Jolt. Les tests sont enregistrés après
les consommateurs disponibles, avec le scope explicite `jolt-runtime`.

Un bail conserve la registration de cette instance liée de Jolt. Les acquisitions
et libérations sont sérialisées par le propriétaire commun ; le dernier bail
retire uniquement la Factory créée par ce propriétaire. Chaque corps, maillage,
shape, collecteur et job doit finir avant son bail. Les membres de ressources
sont donc déclarés après le bail pour être détruits avant lui ; les requêtes
statiques Studio prennent un bail local couvrant leurs shapes/collecteurs.
Un appel isolé peut nécessiter une nouvelle registration ; les propriétaires
durables amortissent ce coût en conservant leur bail entre les requêtes.

Une Factory préexistante est empruntée, supposée déjà enregistrée par l’hôte.
Celui-ci conserve Factory, types, matériau et callbacks jusqu’au dernier usage,
et sérialise toute modification externe. Le bail ne remplace ni ne détruit
cette Factory. Les cinq callbacks d’allocation complets restent inchangés ;
une configuration partielle lève `std::logic_error` avant registration. Le
défaut Jolt est installé seulement si aucun callback n’est fourni. Les échecs
d’allocation/registration propagent leur exception sans crédit de bail retenu.

Ne pas acquérir un nouveau bail après la destruction des services statiques,
ni remplacer les globaux Jolt pendant des usages vivants. Des copies de Jolt
chargées indépendamment dans plusieurs modules nécessitent une composition hôte
adaptée ; la qualification actuelle porte sur une seule instance liée.

Ce propriétaire gère une ressource de l’adaptateur physique, sans algorithme,
configuration de navigation, bus d’événements ou autorité de mouvement.
Il maintient O(1) de compteurs/verrou par instance liée ; attentes de verrou,
registration des types, tables Jolt, allocations, jobs et destruction des
ressources conservent leurs propres coûts. Aucun gain CPU n’est annoncé.
La préparation pure reste dans son contrat ; World reste l’unique avance
physique et BodyAudit reste un consommateur de collision.
