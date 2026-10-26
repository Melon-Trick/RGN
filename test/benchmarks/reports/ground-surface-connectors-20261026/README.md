# Connecteurs entre surfaces Ground sélectionnées

Qualification du 26 octobre 2026, base `98da481a`, STREAM-001 / ARCH-001 / REG-002.
Le compteur reste **122/222 validées, 100 ouvertes**. Les cases globales Ground,
Studio, suivi et physique ne sont pas closes par ce lot.

Un stream peut conserver deux projections distinctes à une jonction continue.
Dans Dungeon après édition, leurs écarts mesurés sont 0,000000238419 m et
0,00000192219 m. Les plages 0:63 / 64:112 étaient rejetées avant toute
certification, alors que leur corde est supportée par l’union sélectionnée.
Aucun epsilon, arrondi des points ou agrandissement de surface n’est ajouté.

## Contrat et architecture

`motion_route_layout` partage la règle pure d’ordre des indices avec MotionPlan :
un point commun ou deux indices adjacents, sans waypoint intermédiaire omis.
Cette règle ne certifie aucune géométrie. `GroundTrajectoryConstraint` conserve
l’union immuable et vérifie explicitement chaque corde exposée, avec le rayon
supplémentaire utilisateur, avant courbe **ou** mode linéaire. Les limites de
triangles et les gabarits baked restent inchangés. Une union refusée ne retombe
jamais sur deux feuilles qui omettraient le connecteur ; le repli historique aux
feuilles demeure pour les coutures à waypoint partagé.

Intent : requête et corps publics ; Candidate : route et points conservés ;
Certificate : union/corps/cordes sous les contrats existants ; Admission :
publication Service et read-set existants ; ExecutionAuthority : contrôleur
unique inchangé. Aucun nouveau mode, réglage, ABI ou algorithme de binding.
Pour G connecteurs, T triangles et P paires de l’union, les contrôles ajoutent
O(G·(T+P)) de travail, avec scratch partagé O(T+P), bookkeeping O(1).
Il s’agit d’un correctif, sans gain CPU général revendiqué.

## Cinq catégories de validation

1. **Régression et refus.** 24 variantes permanentes : trois échelles, rotation/
   translation négative, deux sens, courbe/linéaire. Avant correction : 48 assertions
   échouent, 24 admissions directes et 24 compositions. Après : toutes passent,
   y compris vrais trous, waypoint omis, corps trop grand et quota insuffisant.
2. **Consommateurs et ports.** Six contrats natifs puis 15 contrats natifs/C/Java
   par OS ; Gradle `check`, `nativeTest`, `build`, FFM et `verifyPublication` passent
   dans le même graphe. Les SDK Windows/Linux configurés sont réutilisés.
3. **Corpus et parcours.** Six configurations Recast par OS, avant/après édition,
   deux sens : 1 536 comparaisons, zéro perte, point hors support, orphelin ou erreur.
   Les quatre extras projetés et 37 différences d’actions restent ; 54 actions
   sélectionnées correspondent à des liens attachés. 279 822 points Linux et
   279 819 Windows : pas de qualification bit à bit. Sur les 24 parcours courbes
   initiaux, arrivées 6→15, dont 12/12 depuis le départ projeté ; neuf refus depuis
   une observation hors support sont conservés. Rayons 0 / 0,25 / 0,6 m, hauteur 2 m.
4. **Revue et mémoire.** Trois unités Clang strictes, zéro diagnostic/suppression.
   Memcheck Ground : 2 624 351 allocations/libérations ; MotionPlan : 5 326.
   Zéro erreur, fuite ou octet vivant. Les octets alloués cumulés ne sont pas le RSS.
5. **Non-régression.** 21 gardes absolus et huit triplets contrôlés pour chacun des
   trois ELF modifiés passent, sans seuil changé. Workloads : 20 objets identiques.
   Médianes référence/candidat : Engine 47,172/47,540 ms ; avoidance 66,905/66,437 ms ;
   trajectoire 86,982/87,390 ms. Le binaire streaming est inchangé.

## Contre-exemples conservés et suite

Le rejeu étendu compte 64 essais par OS : 24 arrivées, 16 refus de corps 0,75 m,
18 refus depuis l’observation et **six limites de 16 384 pas atteintes en marche
linéaire aller**. Curseur 68, distance finale résolue 13,1317 m ; ce n’est pas un
passage. Les courbes restent à 15 arrivées et le linéaire à neuf. Les transferts
sans commande sont observés avant de continuer : six parcours avec liens arrivent
ainsi en linéaire, au lieu du diagnostic initial qui s’arrêtait au transfert.
Les deux relevés sont conservés. Prochaine action : support du trajet brut et
suivi linéaire autour de ce curseur, puis exécution des différences d’actions.

Les intégrations sont cinématiques ; aucune simulation Jolt, collision avec le
monde autoritaire ou foule physique n’est déduite. Une arrivée vise l’endpoint
résolu par le provider : elle ne prouve pas une destination exacte de formation.
Le certificat reste l’enveloppe des surfaces sélectionnées et du gabarit baked,
sans preuve supplémentaire de plafond libre. Les refus exacts CBS restent acquis.

## Preuves et stockage

`evidence.zip` contient sources avant/après, commandes, sorties, échec initial,
parcours et leurs limites, revue, mémoire et mesures brutes. `qualification.json`
décrit les périmètres ; `verify.py --check-source --check-references` vérifie les
empreintes. `connector.png` provient des sorties natives via
`tools/visualization/render_ground_evidence.py` et a été inspectée : orange =
monolithique aux endpoints résolus du stream, bleu = stream, violet = demande.
La vue 3D affiche explicitement son relief ×4 ; ce dessin n’est pas une simulation.

Les références `/tmp` ont disparu entre appels, sans cause système affirmée.
Les trois ELF de référence sont restaurés avec deux objets d’origine et retrouvent
**exactement** leurs SHA-256 connus. Aucun second arbre SDK n’a été créé ; seule
une archive de liaison temporaire a été utilisée. Les clients courants immuables
sont retenus sous `build/ground-projected-journeys-20261026/bench-active/candidate`,
avec propriétaire et manifeste explicites. Les produits remplacés sont retirés
après vérification de l’archive ; voir `cleanup.json`. Aucun gain physique de VHD
ni nettoyage de fichiers utilisateur n’est annoncé.
