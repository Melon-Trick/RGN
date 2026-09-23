# PLAN-001 — collecte du trafic et contrôle des réservations

Collecte atomique des observations en C++/C/Java, collecte des ancres Engine et
collecte périodique des corps Studio. Les routes planifiées après collecte
consomment les coûts natifs existants. Dans Studio, contrôles, scènes, snapshots
worker, rapport et calque Trafic utilisent le même runner GUI/headless.

Les groupes peuvent remplacer leurs réservations en une transaction. Un conflit,
un doublon ou un dépassement de quota conserve toutes les réservations précédentes.
Le service interpole les horaires et contrôle le déplacement linéaire entier,
y compris les virages intermédiaires : des extrémités correctes ne suffisent pas.
Ces trois opérations sont exposées par l’ABI 1.78 et les bindings Java.

## Contrats ciblés

- Publication complète, retrait des absents, génération des identités Engine,
  EWMA/décroissance, refus atomiques et lectures concurrentes cohérentes.
- Groupes : remplacements simultanés, conflit entre nouveaux horaires ou contre
  un agent inchangé, capacités avant lecture des payloads ABI, priorité stale.
- Suivi : attentes, vitesses aux virages, endpoint final, déviation intérieure,
  tolérance réservée, corps trop grand, horloge et invalidation du monde.
- Les horaires CBS Recast sont publiés atomiquement et contrôlés segment par
  segment puis sur des sous-intervalles interpolés, avant/après édition et dans
  les deux sens. Les quotas CBS et résultats attendus sont inchangés.
- Les 96 demandes congestionnées natives/Engine utilisent la nouvelle collecte ;
  la politique hôte indépendante et les contrats de coût sont conservés.
- Scène Studio importée : coût initial 22,6274, congestionné 32,8098 ; arrivée à
  8,1 s simulées, observations suivant le corps et aucune erreur du rapport.
  La géométrie de la fixture est conservée ; son agent de sérialisation ancien,
  aux endpoints aériens et paramètres non exécutables, est remplacé explicitement
  par un agent actuel. Aucun échec de navigation valide n’est masqué.
  Le verdict navigation est `succeeded` ; le verdict global reste `unverified`
  avec corps `checked_samples`, car cette exécution n'est pas une certification
  dynamique complète. Le rapport compressé conserve routes, corridor, trace,
  métriques et trafic ; seules les inspections denses de voxels, inutilisées par
  cette figure, sont omises. Leur source intégrale est identifiée par SHA-256.
- Suite Java complète, offsets/layouts et appels natifs réels ; Spotless et
  clang-tidy ciblé passent. Les diagnostics tiers restent comptés par clang-tidy.
- Build minimal sans Ground/avoidance : les cinq contrats ciblés passent.
- Tree-sitter : 1 345 fichiers / 7 911 méthodes, 153 fichiers avec erreurs de
  parsing signalées ; aucun nouveau corps substantiel exact dans les fichiers
  du lot. jscpd reste rouge au seuil zéro : quatre blocs d’imports Java, dont
  un nouvel alignement d’imports entre réservations et CBS après mutualisation
  du codec temporel. Aucun clone C++ détecté ; aucun seuil ni import modifié
  pour contourner le détecteur.

Les premières sorties de compilation/lint et les sondes refusées sont conservées
avec les validations finales. Le premier rejeu global a révélé deux défauts du
lot : reformatage d’un header historique affectant le garde des valeurs par
défaut, et déplacement du bouton timeline par le nouveau panneau. Les diffs ont
été réduits et le panneau déplacé après les boutons ; aucun seuil ni assertion
historique n’a été assoupli.
Le gate suivant a révélé le nouveau macro `BTS_RESERVATION_SAMPLE_INIT` absent de
la baseline. Son ajout est classé comme initialisation neutre d’une structure de
sortie (zéros et taille/version ABI), sans paramètre de politique ni modification
d’une valeur antérieure. La classification ajoute une seule ligne.

## Portée

Campagne finale : **175/175 contrats natifs candidat**, **144/144 référence** et
**21/21 contrats de benchmark**. Le gate temporel reste **inconclusif**, arrêté
sur `clearance` : médiane référence 35,6884 ms, candidat 36,2437 ms, contrôle du
même binaire référence 42,3925 ms, plafond 40,6884 ms. Les neuf métriques de
comportement/ressources concordent et le candidat est sous la limite, mais la
variation référence/contrôle interdit de déclarer le gate vert. Les vingt autres
comparatifs temporels n'ont pas été exécutés après cet arrêt.

Une seule calibration bornée supplémentaire compare la référence à elle-même et
passe. Elle ne remplace pas l'échec conservé et n'identifie pas sa cause. Aucun
nouvel essai candidat ni seuil relevé ; REG-002 reste ouvert. `regression.json`,
`clearance-self-control.json` et les sorties brutes conservent les échantillons.

Le service réserve des sphères en espace-temps. `checkStep` ne certifie ni le
terrain, ni l’accélération, ni un lien custom. Les routes congestionnées actives
ne sont pas automatiquement arbitrées/replanifiées. Le suivi physique coordonné
Engine/Studio, les adaptateurs incrémentaux/flow fields, les formations/CBS et
le GPU restent ouverts. La sonde Vulkan avec la couche D3D plante, mais le pilote Qualcomm direct
répond (Adreno X1-45, Vulkan 1.3.295). Les trois sorties sont conservées ;
aucun backend GPU ni gain GPU n’est annoncé.

La figure provient du rapport natif Studio, avec la dernière zone de coût observée.
Les temps isolés servent au diagnostic et ne démontrent pas un gain de performance.

![Trafic observé et navigation](traffic.png)
