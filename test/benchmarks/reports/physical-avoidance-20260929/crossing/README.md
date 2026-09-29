# Croisement physique réciproque

Le test permanent `physical_avoidance_tests.cpp::symmetricPhysicalCrossing` place
deux agents de rayon 0,3 m sur des caps opposés. Il vérifie chaque déplacement
publié pendant 600 pas : vitesse, accélération, jerk, intégration de position et
distance minimale des segments balayés. Les deux agents doivent franchir la
rencontre ; un arrêt perpétuel ne satisfait pas le test.

Avant correction, le pas devient physiquement irréalisable pendant l'approche.
Après, les deux agents passent avec une séparation minimale mesurée de
**0,600021 m** pour 0,6 m requis. La sonde utilise le même objet de test et la même
archive cohérente ; seule l'unité `agent.cpp` est remplacée par sa version sans
anticipation commune ni biais de cap. Les deux résultats sont conservés.

Le contrat de stratégie sépare construction des plans et correction facultative
de préférence. ORCA anticipe la séparation à partir du cap nominal et de la limite
effective `min(avoidance, profil)` ; le biais ne remplace aucune certification.
Les plans réciproques, contraintes vitesse/accélération/jerk, terrain et corps
sont toujours appliqués avant publication. La stratégie de freinage réciproque
réutilise la certification commune sans ce biais.

Checkpoint partagé : `build/plan-team/avoidance-smoke/20260929-110507-7a88e059`.
Les contrats natifs physiques, le test pur ORCA, le port d'intentions et les anciens
contrats de l'éditeur passent. Les quatre variantes des essaims passent aussi.
Le lot complet donne 16/18 : deux tests de patrouille restent en échec avant
raccordement du port d'intentions dans Studio. Les seuils historiques sont conservés.

Configuration : Windows ARM64, Release. Ce cas ne démontre pas une garantie
universelle de progression pour tous les croisements et toutes les contraintes.
