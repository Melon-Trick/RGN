# Reprise collective des actions réservées — 25 septembre 2026

ABI 1.100 : 492 fonctions C, 46 configurations ; publication de prévisions
composées exposée C++/C/Java. Studio partage le publisher des contrôleurs/modèles.

- 6 parcours échelle/parkour avant/arrière passent, dont deux groupes avec départ
  réellement différé. Reprise collective pendant une action et capture isolée
  comparée au tick réel. Le support des agents arrivés est conservé jusqu’à la fin
  du groupe ; le rapport d’échec avant correction est conservé dans l’archive.
- 9/9 contrats consommateurs (37,70 s), dont formations et corpus Recast ; 9/9
  contrats ciblés, Java FFM/check/Spotless/Javadoc/publication (34,60 s).
- Profil minimal : 3/3 ABI ; l’éditeur graphique compile.
- 64 agents : médiane interne 49,36985 ms contre 49,4819 ms ; contrôle référence
  49,74225 ms. 8 paires alternées, contrôles et seuils du framework inchangés.
  La référence reprend le source de reprise de `379745cb`, compilé avec la même
  commande et lié au même contrat natif inchangé. Source, commandes, empreintes et
  résultats sont archivés ; ce diagnostic ciblé n’est pas une campagne globale.
- 10 unités C++ clang-tidy passent ; le test C relève le diagnostic historique
  `memset` du header partagé. jscpd conserve trois clones d’imports Java, aucun
  nouveau clone de méthode. Le seuil zéro reste refusé : aucune clôture LINT.

Les images proviennent des sorties natives. La vitesse inclut la composante
verticale des sauts ; la réception reste la politique inélastique de Studio.
La publication ne certifie ni le terrain ni le contact. Les délais collectifs
exigent actuellement que tous puissent patienter ; un groupe en action conserve
ses horaires fixes. Freinage et replan géométrique en action, consommateur Engine,
incrémental/flow fields, formations physiques/CBS et GPU restent ouverts.

![Groupe exécuté](group.png)
![Six parcours](catalog.png)
