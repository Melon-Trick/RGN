# Read-set physique possédé

31 octobre 2026 — ARCH-001/KIN-001, référence `4826b4ce`.

Le contexte Lab possède maintenant la version de sa source physique. La branche
fermée revalide cette provenance avant la publication dans la fixture composée.
Les faits de fraîcheur viennent maintenant de `validateSource` ; les snapshots
solveur restent des assertions de non-mutation et des régressions.

## Propriétaires et contrat

`JoltPhysicsContext` ferme ses entrées, son backend, les identifiants corporels,
les jobs et les compteurs de contacts. Ces champs n'ont plus d'accès mutable
consommateur. Le cycle de vie commun `PhysicsContext` conserve ses méthodes et
les valeurs d'observation/diagnostic ; le backend Jolt reste une implémentation
privée, sans imposer son stamp aux autres contextes statiques.

Chaque écriture possédée invalide la version **avant** mutation : préparation,
application physique, politique de sommeil, observation et destruction des corps.
Bind/restauration du worker privé passent également par ce garde. Un refus avant
backend ne modifie pas la version. Les callbacks de contact s'exécutent dans
l'Update déjà invalidé ; ils n'écrivent pas le compteur sérialisé depuis les
threads Jolt. Le test-only `JoltPhysicsContextTestAccess` permet des éditions
bornées par callback void, sans borrow échappant, et invalide avant invocation,
y compris si elle lève. Ce helper n'appartient pas au SDK.

Un token immuable alloué par contexte donne une identité stable. La capture
épingle seulement ce petit objet, jamais le World/backend. Réutiliser la même
adresse pour un nouveau contexte ne peut donc pas rendre fraîche une ancienne
capture. La version sature sans wrap ; une version épuisée refuse aussi une
nouvelle capture. L'exécution physique reste possible et ne s'arrête pas à cause
de l'épuisement de cette identité de planification.

`JoltPhysicsBranch::validateSource` consomme un crédit du ledger parent avant tout
contrôle. Il vérifie phase, horloge, identité/version et concordance exacte des
observations capturée, cachée et réelle. Il renvoie un fait typé : source courante,
source périmée, observation périmée ou autre refus explicite. Il ne renouvelle
ni capture, horloge, quota, permission ou grant. L’horloge est fournie par
l’hôte et comparée au temps capturé ; ce n’est pas une lecture d’horloge externe. Son refus ne restaure ni source
ni worker et ne les empoisonne pas. Les exceptions restent celles du propriétaire.

Le caller sérialise contrôle des permissions, revalidation, publication interne
et application externe. La fixture des 48 tentatives utilise désormais ce même
read-set avant publication ; le World applique une seule fois les contrôles
retenus. Une revalidation réussie ne constitue ni un transfert d'autorité, ni un
certificat de collision, ni une transaction atomique de physique externe.

SOLID : cycle de vie et versions chez le contexte ; capture/rejeu/read-set chez
la branche ; fitting/suivi/support chez leurs propriétaires natifs existants ;
permission et application chez l'hôte. Le choix stateless/physique du rollout
reste derrière son contrat. Aucun second Engine, bus, ordonnanceur, wrapper de
World ou liste copiée des champs Jolt n'est créé. Les sources/générations restent
propres à ce backend, sans forcer des sémantiques incompatibles sur les autres.

## Coûts et mémoire

Pour S octets sauvegardés par le solveur, l'ancien gate de fixture sérialisait
O(S) octets. Le nouveau contrôle utilise O(1) comparaisons/stockage propre, sous
écritures sérialisées et referents immuables. Les rôles corporels sont les trois
rôles structurels de World, pas un nombre d'agents MAPF. Coûts des locks de lecture
du backend, allocations de l'identité, refcounts et réclamation exclus de cette
borne. Aucune amélioration de CPU, RSS ou navigation n'est déduite de ce compte.

Le contexte ajoute une allocation d'identité et ses métadonnées ; le devis fixe
du worker augmente de **33 octets** sur chaque OS, sans augmenter ses limites.
Le token est inclus dans le devis d'objet ; son contrôle partagé/overhead reste
explicitement exclu, comme les pools Jolt, piles et RSS. Les pointeurs retenus
par les captures ne constituent pas une borne mémoire totale des referents.

L'ajout initial du stamp donnait une branche de 1 376 octets. Le compteur trivial
de taille sauvegardée remplit le trou précédant les rôles alignés : **1 360 octets**,
contre 1 344 à la référence. L'ordre de destruction des membres non triviaux reste
identique, runtime acquis premier/libéré dernier et payload détruit avant son
bail. O(B) métadonnées pour B rôles, accès O(1), aucun gain CPU revendiqué.
Cette correction de padding est commentée et mesurée dans ses deux états.

## Qualification ciblée

![Cinq catégories de read-set](outcomes.png)

La référence réutilise les cinq contrats Lab retenus au commit source exact,
sans reconstruction ou copie de SDK supplémentaire. La nouvelle version passe
les cinq seuls CTests directement affectés sur Windows et Linux : branche,
agent/body, update-observation, physics-admission et ground-physics. Après le
changement de layout puis le complément de saturation, seul le CTest de branche
est rejoué par OS. Aucun Python, Java, Studio, Recast ou benchmark général lancé.

Les cinq catégories nouvelles terminent par OS :

- 12 parcours de source courante, prévisions privées et refus avant backend ;
- 72 mutations possédées : vrai pas, sommeil, réglages solveur, entrées,
  exception et destruction des corps ;
- 12 exécutions de remplacement à la même adresse et refus de recapture après
  saturation, avec libération/réutilisation explicite des ressources ;
- 12 parcours d'observation cachée et saturation sans arrêt physique ;
- 12 parcours de phase vide, horloge non finie/périmée et quota cumulatif.

La campagne varie trois échelles, sphères/capsules et deux pas physiques. Le
témoin d'identité réexécute ses six configurations d'échelle/corps deux fois.
Les 24 contre-exemples de réglages/entrées gardent exactement le même snapshot
solveur alors que la source change ; le nouveau propriétaire les refuse.
L'ancien header échoue ses deux assertions de confidentialité ; le nouveau passe.
Ce témoin de compilation utilise les arguments configurés, sans binaire SDK copié.

Les anciens stdout concordent après séparation des cinq lignes nouvelles,
des deux tailles privées explicitement vérifiées, et des deux champs CPU des
JSON. Les 12 CSV sont identiques ; 92 JSON/57 NDJSON concordent hors ces CPU par OS.
La comparaison combine les quatre contrats ordinaires de la cohorte à cinq avec
le dernier stdout de branche. Les 90 variantes physiques, 15 fits et 48 tentatives
transactionnelles historiques restent actifs.

Douze revues strictes/cognitives passent : les références et le contexte inchangés
sont conservés ; seules les unités affectées sont rejouées après correction.
Neuf fichiers ont leur format vérifié. Quinze régions de calcul/cycle de vie
gardent leurs tokens de référence après retrait des seuls appels explicites
d'invalidation, blancs et commentaires. Arithmétique, défauts, quotas, Update et
refus physiques ne sont pas normalisés. Le padding initial est conservé comme
diagnostic, sans suppression ou seuil relâché.

Les précisions documentaires de deux headers après le premier passage ont leurs
tokens C++ comparés exactement. Les dernières entrées de branche correspondent
aux sources finales. `qualification.json`, `inputs.json` et l'archive indexée
conservent commandes, identités, différences autorisées et preuves brutes.

## Limites et suite

Ce read-set est privé au Lab et vérifie un instant sous le contrat d'écritures
sérialisées. Formes, matériaux et filtres partagés conservent leur contrat
d'immuabilité/sans extension ; aucune certification d'un monde asynchrone arbitraire.
Les plafonds historiques et l'épuisement fatal de l'arena Jolt restent hérités.
Le stamp ne couvre pas des alias host illégaux contournant l'owner.

Composer maintenant le propriétaire de tentative avec World/service et la
frontière application/acquittement, puis les parcours complets individuels,
denses et perturbés avant exposition. Aucun nouveau mode physique SDK/C/Java/
Studio livré. 128/222 cases cochées, 94 ouvertes et 11 tickets actifs ; aucun clos.

Un seul scratch de campagne et les arbres configurés existants sont utilisés.
Les preuves sont dédupliquées, vérifiées puis le scratch exact est retiré ;
voir `archive.json` et `storage.json`. Les références actives sont conservées.
