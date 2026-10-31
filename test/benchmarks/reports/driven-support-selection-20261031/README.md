# Sélection d’un candidat avec support retenu

31 octobre2026 — ARCH-001/KIN-001. Intégration sur `313542f3` ; premier essai
sur `f208d278` conservé, défaut d’interpolation corrigé séparément. Le propriétaire
du mouvement compose maintenant la dynamique et son support avant sélection.
L’admission de la réponse finale reste indépendante ; aucun nouveau modèle,
mode, défaut, budget, schéma, ABI ou port Java/C/Studio.

## Contrats et architecture

L’objectif et le rollout restent chez le driver. La porte native vérifie sa
contrainte obligatoire avant d’invoquer `IMotionDriverConstraint` supplémentaire.
Une violation positive/infinie conserve son score et tout le travail dépensé ;
aucune propriété non interrogée n’est prétendue vérifiée. Le port interne reçoit
donc uniquement les prédictions admissibles nativement. Cette règle remplace
l’ordre provisoire documenté dans le rapport d’extraction du port.

`DrivenCandidateSupport`, dans le propriétaire Control, emprunte la contrainte
immuable et le rayon de sa feuille pour ce seul fit. Il ne connaît aucun World,
réservation, Source d’autorité ou moteur parallèle. Le modèle et le noyau numérique
ne dépendent pas de géométrie Ground. Tous les providers passent par le même
contrat swept-segment ; aucun nom de scène, coordonnée, ordre ou identité dans
la décision de production. Refus/données ne sortent que dans les types existants.

Un échantillon admissible dynamiquement mais refusé spatialement conserve un
fait local de refus. Si le fit ne fournit pas de candidat, ce fait préserve
`supportRejected` ; sans un tel témoin, `commandRejected`. Ce n’est pas une preuve
d’infaisabilité globale. Une exception garde sa cause ; aucun retry ou refund.
Le contrôle final du segment de la réponse réellement retournée est maintenu,
même si les échantillons précédents ont passé. Tracking ne publie qu’après
ce contrôle ; une publication interne n’applique pas le corps externe.

| Rôle | Propriétaire |
| --- | --- |
| Intent | Contrôleur/cible et réglages publics existants |
| Candidate | Driver, rollout isolé, porte native puis support fourni |
| Certificate | Propriétés des échantillons ; contrôle distinct de la réponse finale |
| Admission | Transaction de tracking, puis admission scène/physique de l’hôte |
| ExecutionAuthority | World/hôte seul applique et acquitte la commande |

La préparation du corps consomme le port ; la composition possède le terrain.
SRP/ISP/DIP : chaque owner garde son calcul, son résultat et son effet ; pas de
bus ni d’événement par calcul pur. Substituabilité : mêmes unités, source fermée,
refus typés, durée de vie, quotas et absence de mutation. La politique ne retient
aucun callback après le fit, aucune nouvelle allocation ou donnée par agent.

## Travail et optimisation mesurée

Premier filtre : la même condition dynamique était recalculée avant sa requête
spatiale (`!D || S`). Le driver imposait déjà D. La porte partagée consomme ce
verdict une seule fois, puis S ; les deux compositions acceptent exactement
`D && S`. Les48 trajectoires et leurs compteurs physiques sont identiques par OS.
Les constantes/stencils de recherche et le Source de rollout restent inchangés.

Pour E contrôles évalués/F≤E candidats admissibles nativement : O(E) opérations
scalaires propres, F requêtes supplémentaires, O(1) stockage/état, aucune
allocation propre. Intégrations, oracles, callbacks, verrous, allocations et
reclamation gardent leurs coûts. Réduction de constantes par suppression du
calcul redondant ; pas de gain asymptotique. Commentaires détaillés aux deux
implémentations, avec lien vers ces mesures.

Trois Callgrind complets sur les mêmes contrats natifs historiques, exécutables
Release existants et sorties bornées à16 MiB/fichier :

| Variante | Ir |
| --- | ---: |
| Parent | 4,925,306,261 |
| Filtre conditionnel | 5,430,844,583 |
| Porte partagée | 5,298,524,479 |

**−2.44 %** face au double calcul, mais **+7.58 %** face au parent :
la nouvelle validation de support a un coût. Ce sont des instructions exclusives/
totales, pas du temps CPU ([manuel Callgrind](https://valgrind.org/docs/manual/cl-manual.html)).
Le mode privé `--legacy-contracts-only` écarte les nouvelles fixtures de cette
comparaison ; aucun nouveau build de profil ou SDK copié. `Vec3::finite` et
`Vec3::normalized` restent deux gros postes du corpus natif ; aucune optimisation
globale de validation ni gain CPU/RSS prétendu. Le profil physique Jolt antérieur
reste inconclusif sous REG-002.

## Qualification directe et externe

Quatre seuls CTests par OS : modèle/API, mouvement piloté, transport C et branche
physique Lab. Cinq catégories12/12/12/12/12 : candidat spatialement admissible
en mouvement, refus spatial, refus dynamique, exception originale de l’oracle
après premier forecast, corruption de pose dans la seule réponse finale. Trois
échelles/deux axes/deux sens ; source inchangée, refus sans origine publiée,
tracking rollback et compte de modèle exact. Le rouge parent reproduit l’absence
du candidat admissible sur chaque OS, avant le raccord.

Six canaris supplémentaires du seul contrat modèle : deux rollouts et trois
échelles. Le modèle conserve une vitesse hors limite et la politique suivante
lève si elle est appelée. Rouge avant la porte commune, puis refus natif sans
appel supplémentaire, avec les crédits des modèles conservés. La première
insertion du canari avait échoué avant écriture ; les phases `gate-red` sans
canari sont explicitement exclues comme contre-exemple.

Les sorties historiques sont identiques sauf les deux fixtures de modèle qui
s’échappe :501→1550 appels, exactement rapportés sur refus. Les chemins et leurs
valeurs hors de ces compteurs restent identiques, CSV modèle compris. La fixture
finale a corrigé l’initialiseur atomique redondant signalé en revue, sans changement
de comportement ; seuls les contrats natif/C affectés sont rejoués à cette étape.
Douze revues strictes/cognitives passent au seuil25 ; six unités formatées LLVM22.

Le complément privé `--recast-support <fixtures>` réutilise le lecteur OBJ commun,
les presets/settings publics, `settings.profile()`, les feuilles admises et
`driveMovement`. Trois meshes Recast v1.6.0 (`dungeon`, `nav_test`, `undulating`),
Source de base et géométrie translatée en Z, cinq paires/deux sens : **60 requêtes
par OS**, **48 candidats vérifiés**, **12 refus de route avant fit**. Les hashes
des fixtures sont retenus. Les candidats respectent dynamique et segment balayé ;
aucune application World ni arrivée sur un trajet Recast complet déduite. Les
snapshots édités sont reconstruits indépendamment, pas une mutation live qualifiée.

Aucune campagne générale Java, Studio, CBS, GPU ou benchmark. Le relink n’élargit
pas la sélection. Le premier ajout de header de test a régénéré CMake Linux :
555,84s de build, commande/cache conservés et source gelée jusqu’au rouge terminé.
Aucun nouvel arbre ni nouvelle copie SDK créée pour ce délai.

## Parcours physiques : progrès et limites

Même fixture privée, une sweep, un horizon d’un pas, anticipation récursive
écartée explicitement ; terminal8+64 fourni par le caller.2048 pas par sens,
4096 sur l’épisode et81 920 000 crédits cumulatifs inchangés. Toutes les sorties
complètes/refusées sont conservées ; aucun forecast appliqué après limite.
Les96 CSV de la référence courante sont identiques au rapport terminal précédent
et retirés après comparaison des hashes, dont les originaux restent archivés.

| Issue finale par OS | Avant | Après |
| --- | ---: | ---: |
| Aller-retour physique complet |9 |9 |
| Refus dynamique de fit |26 |26 |
| Refus spatial |9 |4 |
| Plafond de pas |3 |7 |
| Horizon terminal insuffisant |0 |1 |
| Refus du certificat terminal |1 |1 |

Les12 allers et neuf allers-retours restent acquis, sans nouvelle arrivée.
Cinq refus spatiaux sont évités, mais deviennent quatre plafonds et un horizon.
Le cas7 avance plus de frames sans réduire sa distance finale : ne pas confondre
activité et progrès.39 CSV restent identiques ; neuf changent, dont deux seulement
en travail. Les sept autres changent de trajectoire/échéance. La centralisation
conserve ensuite tous les48 CSV et mesures du filtre conditionnel, par OS.

![Observations et profils](progress.png)

À gauche : dernière distance de suivi au but **brut**, divisée par l’échelle ;
gris parent, vert après. Ce n’est ni le rayon résolu d’admission ni un verdict
d’arrivée. Le cas11 concerne le retour. À droite : Ir mesuré, pas temps CPU.

![Neuf parcours physiques observés](actual.png)

Couleur par échelle ; avance projetée/vitesse réelles, frames physiques en
abscisse. À droite, les48 issues avant/après : vert aller-retour, jaune aller
seul, gris aucun aller. Aucun tracé synthétique ou forecast ; figures inspectées.

Prochaine action concrète : le nouveau refus terminal survient avec52 pas
restants pour une famille demandant72. Qualifier le sens de cette borne et une
continuation complète dans la durée disponible, sans agrandir le quota, arrêter
instantanément le corps, supprimer l’ordre de route ou renouveler le grant.
Les autres plafonds/refus nécessitent ensuite observation de progression et
admissibilité dynamique, puis perturbations, dense et ports. Les paramètres de
ce consommateur expérimental ne représentent pas toutes les capacités publiques.

`qualification.json` relie source, rouge/vert, matrices, profils et limites.
Aucun contact/parking SDK, agent inconnu ou progrès universel qualifié ;
ARCH-001/KIN-001 restent ouverts,128/222 et11 tickets actifs. Le scratch32 MiB
est vérifié/dédupliqué/archivé puis retiré sous son owner exact ; arbres configurés
et références utiles conservés. Voir `archive.json` et `storage.json`.

Stockage clos :766 fichiers/25 480 696 octets Windows vérifiés puis retirés ;
archive1 012 780 octets. Scratch Linux final absent, zéro fichier à cette
vérification, sans prétention de rétention historique complète de `/tmp`.
