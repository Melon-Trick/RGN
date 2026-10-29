# Ancres exactes de la route Ground

Le producteur fusionnait deux coordonnées proches en gardant la première
position et les métadonnées de la seconde. Une intersection de portail arrondie
pouvait ainsi remplacer un coin obligatoire du funnel : la corde suivante
quittait le support retenu et le fitter refusait la courbe. Un départ et une
destination distincts d’un ULP pouvaient aussi devenir un seul point marqué END.

`appendVertex` partage désormais un emplacement uniquement pour trois
coordonnées numériquement égales. Les ancres distinctes gardent leurs coordonnées ;
les points réellement confondus conservent les règles de flags/référence.
Une capacité insuffisante reste explicitement refusée avant débordement.
Le funnel géométrique, ses prédicats internes, les budgets, les défauts,
les limites physiques et l’ABI ne changent pas. Aucun cas de scène dans le code.

Base : `38cdcca3b2172ea419ff2bff024cbc1dd707f4a4`. La référence native
précédente `4fa9ed46` a le même producteur ; le commit intermédiaire change
seulement la fixture physique et son suivi. Identités LF des trois fichiers
qualifiés dans [qualification.json](qualification.json), sources conservées.

## Architecture et contrat

Le propriétaire privé Ground émet la géométrie du **Candidate** sans mutation
du monde publié. Les certificats de support/fitting consomment ces ancres,
l’admission et l’autorité d’exécution restent chez leurs propriétaires existants.
Le corps réel est toujours avancé uniquement par l’hôte Jolt ; aucune projection
de ses observations ni téléportation n’est ajoutée. Les deux préparateurs restent
les stratégies natives existantes derrière leur contrat commun.

Trois comparaisons scalaires : temps O(1), espace auxiliaire O(1), sans allocation,
callback ni rétention par émission. Plus de points distincts peuvent consommer
plus de places dans la capacité déjà fournie ; aucun crédit ou stockage n’est
augmenté. Le parcours du funnel/portails pour décider de l’émission reste un coût
séparé. Correctif de fidélité géométrique, aucun gain CPU revendiqué.

## Cinq catégories de preuves ciblées

1. **Rouge puis vert et stockage borné.** La fixture finale échoue sur le
   producteur original : deux extrémités distinctes ne sont pas restituées.
   Après réparation : 36 variantes, 1 296 requêtes gardées par OS
   (trois échelles, trois translations, deux axes/sens, trois options de
   croisements, quatre sorties optionnelles, trois capacités). Positions,
   flags, références, préfixes et sentinelles sont vérifiés. Les 912 anciens
   contrôles gardés, 12 routes exactes/24 refus réels et liens collinéaires
   bidirectionnels restent dans le même contrat.
2. **Consommateurs directs.** Six seuls CTests par OS passent : capacité,
   support Ground, trajectoire Ground, actions Ground, physique Lab et trace
   de routes Recast. Aucun test Java ou campagne Studio générale. Les sélections
   et commandes de `tools/test/development.py --jobs 2` sont archivées. Le nouveau
   scope permanent `ground-route-anchors` conserve le retour court de deux tests.
3. **Corps réel et préparation.** Même capsule conservée sur les deux jambes,
   trois échelles, deux axes et deux sens ; plafond 2 048 par jambe, limites et
   configuration inchangés. Polylignes coordonnée et gradient font chacune
   **12/12 allers-retours et 24/24 arrivées par OS**, contre 11/12 et 23/24
   dans le [comparatif antérieur](../ground-physical-preparation-20261029/README.md).
   Chaque mode conserve 768 observations de maintien au repos ; position dans
   la tolérance publique de la fixture, vitesse/accélération nulles, sommeil
   autorisé et contacts observés. Les préparations n’ont plus de fitting refusé
   ou corde source rejetée dans ces entrées. Les 12 parcours plats restent à
   24 arrivées/768 maintiens. Le témoin linéaire reste à **7 refus/5 plafonds**,
   ses CSV Windows sont identiques au témoin antérieur, référence rouge conservée.
4. **Routes historiques et coût.** Les 32 rapports Recast Windows gardent leurs
   scènes, géométries et nombres de pas, 24 arrivées, aucune perdue. Mondes
   édités et deux sens restent dans ce consommateur. Comparaison conservée une
   paire à la fois, sans copie JSON intégrale avant/après. Seul benchmark affecté :
   Ground navigation, huit paires/contrôles après un warmup et contrôles absolus
   de la politique existante. Médianes processus référence 218,012871 ms,
   candidat 221,4431375 ms, contrôle 219,1159875 ms ; candidat sous 239,8141581 ms,
   contrôles stables dans les deux sens, 15 métriques fonctionnelles/ressources
   contrôlées. Aucun workload ou seuil changé ; pas de gain CPU annoncé.
5. **Mémoire et revue.** Memcheck `--near-anchors-only` : 1 296 requêtes,
   zéro erreur, zéro octet retenu, 4 007 allocations/libérations.
   Les deux unités passent leur revue stricte. Comparaison cognitive avec la
   base : fonctions changées/nouveaux helpers sans constat ; cinq constats
   hérités identiques restent ouverts sous LINT-002/ARCH-001 et STREAM-001 :
   `appendPortals` 28, `findStraightPath` 95, `guardedContracts` 142,
   `publicContracts` 36, `retainsCollinearLinkInStraightPath` 40. Aucune suppression
   ou hausse de seuil ; aucune propreté cognitive globale déduite.

![Retour physique avant/après](journeys.png)

Orange pointillé : retour physique antérieur interrompu ; bleu : retour corrigé
jusqu’à l’étoile, destination ; gris : boîte statique. Même échelle sur les deux
panneaux, coordonnées divisées par l’échelle du monde. Ce sont les poses réelles
Windows de la capsule, pas les trajectoires prédites. Image inspectée.

Séparation latérale minimale capsule/boîte **échantillonnée**, normalisée par
l’échelle : coordonnée +0,050489638, gradient +0,096127995 sur chaque OS.
Linéaire −0,000677704 : séparation stricte non qualifiée. La mesure positive ne
certifie pas la réponse continue de Jolt entre observations ni les V/A/J nets.

## Limites et suite

Ces résultats qualifient ces entrées et ce contrat de production, pas tous les
mondes. Le linéaire physique, les mutations en vol, autres corps/modèles,
continuité corporelle et dynamique nette restent ouverts sous KIN-001/ARCH-001.
Quatre Recast incomplets et quatre routes indisponibles restent ouverts ; les
rapports gardent `not_simulated`/`unverified`. Pas de nouvelle campagne Java,
qualification de tous les modes ou nouvel objectif CBS exact. Compteur
**128/222**, 94 cases ouvertes, inchangé : la case corporelle composite n’est
pas close par cette fixture. Suite : établir le contrat de préparation/observation
des corps physiques sur les cas restants, sans réparation géométrique aval
spécifique aux scènes ni relâchement des certificats.

## Reproduction et stockage

`python test/benchmarks/reports/ground-exact-anchors-20261029/verify.py --check-source`
vérifie les identités, manifestes imbriqués, sorties ciblées, arrivées/maintiens,
sentinelles rapportées, refus, revue héritée, routes Recast et témoin linéaire.
Ce vérificateur relit des preuves, sans lancer de navigation ou de compilation.
`render.py` relit les deux archives avec Matplotlib pour reproduire la figure.

Archive : **10 570 476 octets, 201 fichiers, 96 664 492 octets bruts**.
[storage.json](storage.json) recense les propriétaires clos à retirer seulement
après vérification intégrale, et l’identité du binaire de comparaison retiré.
97 308 703 octets Windows logiques sont libérés ; les sorties WSL ont été
archivées/vérifiées puis retirées dans leur processus propriétaire. Le témoin
physique original et la référence historique toujours utiles sont conservés.
Pas de nouvelle copie SDK, arbre CMake ou benchmark hors composant ; aucune
contraction du VHD ou mesure globale du projet déduite.
