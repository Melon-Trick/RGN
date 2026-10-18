# Fin de cohorte Studio autorisée — 18 octobre 2026

Qualification bornée sur base `be909723`. L'option
`arrival_placement.allow_rested_retarget` est exposée dans Studio, persistée et
**désactivée par défaut** depuis le schéma. Elle nécessite le placement initial
validé. Le service géométrique C++/C/Java reste inchangé en ABI1.129 ; le nouveau
propriétaire Studio prépare puis installe les contrôleurs, sans déclarer d'arrivée.
Aucun défaut numérique, quota ou seuil de progression n'est relevé.

[Contrat et limites](../../../../docs/arrival_placement.md#fin-de-cohorte-au-repos),
[services partagés](../../../../docs/frameworks.md).

## 1. Contrat, architecture et refus

`IRestedArrivalRetarget` sépare composition Runner, orchestration transactionnelle
et kernel natif. Il consomme la cohorte préparée par un placement initial réussi ;
les capacités de scène vérifiées au démarrage sont une précondition explicite.
Aucune intention asynchrone n'est en vol pendant son appel. Les snapshots et
contraintes sont retenus ; révision, sources, stamps, contrôles et observations
sont revérifiés avant les échanges non levants de tout le groupe. Le retrait des
anciens contrôleurs/prévisualisations intervient ensuite. Le voisin garé ne bouge
pas, les buts et précisions demandés restent conservés, aucun bit terminal n'est
forcé. Les vrais pas utilisent l'admission physique existante.

Contrats isolés GCC13/Clang22 passants : groupe publié sans préfixe, demande de
freinage suivie d'observations réellement au repos, sept refus distincts
(programme, étapes obligatoires, support, quota, révision, stamp, pose), annulation
et abandon de source. Ces tests d'observations ne sont pas une simulation hôte.
ASan/UBSan passent sur les unités instrumentées ; les bibliothèques gelées de
support ne deviennent pas pour autant entièrement instrumentées. Quatre unités
passent la revue stricte ; complexité cognitive du nouveau propriétaire ≤15.
Le kernel de rollout préexistant est à21 après ajout du contrôle externe, sans
revendication de conformité globale. Les deux dernières corrections de commentaires
sont reliées aux sources testées par `comment-only-identity.json`.

La construction Linux recompile les87 unités nécessaires au rapporteur actuel.
Les anciens fichiers Ninja servent uniquement de recettes de compilation : aucune
ancienne archive Studio n'est liée. Le SDK natif gelé reçoit les deux unités
modifiées, avec retrait explicite de l'ancien membre de contrôleur avant remplacement.
Les premiers refus d'assemblage d'outillage sont conservés : garde de nom de membre,
puis ordre de liaison Jolt réparé. Ils ne sont pas des passages fonctionnels.

## 2. Mémoire, dynamique et complexités

36 variantes comparent bit à bit le résultat terminal avec le planning natif
matérialisé : échelle, pas, vitesse et maintien. Statuts, pas et état complet sont
identiques ; ledgers distincts, annulation et échéance de la cohorte sont vérifiés.
32 identités supplémentaires par famille testent le transfert sans seconde copie
et l'indépendance de l'entrée empruntée.

Les commentaires détaillés du code distinguent :

| Mécanisme | Coût et invariants |
| --- | --- |
| Capture des sources | O(n+P) une fois ; contrôles suivants O(n), sans rescanner P points. n compte les emplacements d'acteurs inspectés, même désactivés. |
| Prévision terminale | Même intégrateur ; O(S×C+I) temps et O(1+I) stockage au lieu d'O(S+I) points conservés. Pas de certificat de séparation issu de ce sink. |
| Identifiants privés | Comptage O(1), copie O(I) admise ; transfert O(1) supplémentaire évitant une seconde copie O(I). |
| Staging de publication | Réserver p remplacements plutôt que n contrôleurs ; O(p) records et O(p) échanges, retrait des anciens propriétaires après le commit. |
| Contrôle externe emprunté | Pas de copie O(F) des signaux ; leur interrogation conserve son coût O(F) par pas. |

P désigne les points capturés, S les pas, C le coût propre d'une commande/oracle,
I les identifiants copiés, p les remplacements et F les signaux. Allocateurs,
callbacks, destruction et métadonnées ont leurs coûts séparés. Le ledger admet les
nouveaux payloads ; il ne mesure pas le RSS. Le support est encore possédé via
un alias du plan source : celui-ci et sa courbe restent retenus. Extraire cet
ownership indépendant reste un constat ARCH-001/PUB-001. Le pointeur de lease
est propre aux acteurs Studio, sans changement des records ABI natifs.

## 3. Configuration et frontières

50 contrats CTest Windows distincts passent :49 dans le périmètre principal,
puis le nouveau rejeu de bout en bout. Leur union égale exactement la sélection
permanente `studio-rested-retarget`. Java FFM, contrats, Javadoc et publication
Maven locale passent dans un unique graphe Gradle. Desktop compilé ; aucune
session GUI interactive n'est qualifiée. Corpus Recast édité aller/retour et
consommateurs historiques font partie du périmètre sélectionné, pas tout le catalogue.
La première sélection provisoire48/49 avait refusé le garde d'exports ; le correctif
indépendant `be909723` et les preuves antérieures restent conservés. Cette première
construction n'est pas utilisée comme qualification courante.

Le round trip, le snapshot, l'omission historique de permission et le refus d'une
permission sans placement initial sont testés. Le baseline numérique reste164.
La route de requête originale reste diagnostique ; les nouveaux plans ponctuels
peuvent n'avoir aucune courbe ajustée. Le rapport expose la sous-région, le marqueur
`rested_retargeted` et l'audit, sans maquiller les métriques ni les échecs.

## 4. Vrais replays et refus conservés

Douze variantes initialement au repos :36 arrivées, trois échelles, deux poses et
deux ordres, toutes avec publication puis vrais pas natifs. Douze configurations
de transit sur porte/flux opposés/îlot,4/8 acteurs :12/12 navigations par rôle,
72 arrivées par rôle, aucune perte individuelle. Les24 audits passent.

Capsules verticales égales sur sol plat : hauteurs0,8/1,2 m, trois dynamiques,
deux poses/ordres ;10/12 navigations par rôle,24 audits sûrs, aucune arrivée ni fin
observée perdue. Deux configurations lentes avec grille restent bloquées avec et
sans permission ; elles sont conservées dans `capsule-matrix`. L'oracle ne couvre
ni les corps inclinés/mixtes ni des axes verticaux disjoints.

Les trois scènes64 conservent leurs3Mio de préparation et3600pas explicites :

| Variante | Événements d'arrivée, inchangés | Fins observées sans → avec permission | Fin de session Windows avec permission | Alertes conservées |
| --- | ---: | ---: | ---: | ---: |
| Originale | 38 | 58→64 | 2044 pas /34,07 s | 26 |
| Ordre inversé | 33 | 60→64 | 3222 pas /53,70 s | 31 |
| Rotation | 16 | 26→26 | 3600 pas /60 s | 48 |

Les neuf exécutions Windows sont sûres. Sans permission, les trajectoires,
ressources et faits sont identiques à l'exécutable de référence hors temps et
ajout du champ de configuration faux ; aucune autre différence n'est masquée.
Les arrivées/fins de chaque participant sont conservées. Les sessions standard
terminées plus tôt ne prétendent pas satisfaire le garde à horizon identique.

Un pilote diagnostique Linux distinct continue de **vrais pas du Runner**, y
compris après stationnement, jusqu'à3600 : six replays sûrs au même horizon réel,
mêmes gains58→64/60→64, rotation26 inchangée, aucun observable individuel perdu.
Aucune trace n'est complétée artificiellement. Le `RunExecution` de production
reste inchangé. Pics privés de préparation29952/21600 octets,226/113 pas de prévision,
13/7 endpoints installés. La rotation ne déclenche aucune transaction : des membres
restent hors région. Tous ces verdicts natifs demeurent **failed** ; `physics` reste
`not_simulated`. Ceci ne certifie pas une physique hôte arbitraire.

![Observations de terminaison, échelles communes](original.png)

Les pointillés délimitent les régions originales ; vert : arrivée sans alerte,
rouge : alerte conservée. « Au repos » compte les fins observées, pas les seuls
événements ni une réussite de navigation.

## 5. Benchmarks et flamme

Quatre exécutables changés (Engine, avoidance, trajectory, retarget) repassent
leurs contrats absolus et comparatifs contrôlés, autres métriques conservées.
Les17 autres sont byte-identiques, arguments et sources protégées vérifiés ;
leurs qualifications datées sont réutilisées. Les21 comparatifs sont qualifiés
individuellement ; le plafond absolu historique streaming reste refusé. Le rapport
global absolu reste donc faux. Aucun gain CPU global n'est revendiqué.

[Flamme interactive](flamegraph.svg) : rapporteur Studio courant,64 sphères,
permission explicite, vrais3600pas, préparation3Mio ;499 Hz, DWARF, tampon512pages.
La capture4096pages refusée par le système est conservée. La finale ne signale
aucune perte, zéro symbole inconnu et les mêmes champs hors chronométrage que
le rejeu non profilé. Frames inclusives observées : propriétaire0,01265%,
prévisions30,08%, amélioration des arrêts33,59%, certification de paires1,88%,
commandes5,59%, audit4,81%, BodyAudit11,81%. Ces parts se recouvrent ; une frame
absente peut être inlinée, elle ne prouve pas un coût nul.
Le brut reste sous Linux au chemin et SHA consignés dans `qualification.json`.

## Preuves et suite

[Validation](validation.zip), [empreinte](validation.sha256),
[mesures structurées](qualification.json). ZIP SHA256 :
`519 ad9878a1135172f46609a53bf3380867255551be26ecc66486282e4c0d93e`.
Sources, commandes, cas refusés, rapports, comparatifs et contrôles sont retenus ;
objets et exécutables volumineux restent dans leurs emplacements gelés identifiés.

PLAN-001/ARCH-001 restent partiels. Prochaine action : admettre une guidance
spatiale partagée pour les membres encore hors région, préserver les deux refus
lents des capsules et chaque succès historique. L'ownership du support est un
lot mémoire distinct. Réservations à grande échelle, orchestration hôte C/Java,
corps mixtes/inclinés, incrémental/fields, formations et GPU restent à qualifier.
Les huit grands optimums CBS exacts restent hors critères de clôture acceptés.
