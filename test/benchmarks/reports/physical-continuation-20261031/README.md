# Certificat privé de continuation physique

31 octobre 2026 — ARCH-001/KIN-001 ; référence `8b3b66f0`.

La prévision neutre du diagnostic Ground vérifiait ses pas dans une boucle locale.
Le même replay est maintenant composé avec un **contrat statique de domaine** :
contrôles de chaque transition observée, puis contrôle terminal seulement après
un préfixe complet admissible. L’ancienne boucle est supprimée. Aucune recherche,
commande, durée, tolérance, permission ou application physique ne change.

## Propriétaires et portée

| Rôle | Propriétaire conservé |
| --- | --- |
| Intent | Fixture : séquence explicite, horizon, rayon et endpoint résolu de sa feuille |
| Candidate | `PhysicsWorldAttempt` : source/horloge et worker fermé, quotas et commandes empruntées |
| Certificate | `physics/continuation.h` : orchestration du replay ; politique Ground séparée pour dynamique, support balayé et repos dans le but |
| Admission | Caller sérialisé : `validateSource` après prévision ; aucune permission d’application déduite du certificat |
| ExecutionAuthority | World hôte, jamais appelé par ce helper ; reçu réel obligatoire pour toute future application |

La politique emprunte seulement le profil, le contrat de support et son rayon,
l’offset centre/ancre et la région terminale. Elle ne connaît ni Engine ni World.
Le noyau commun ne connaît ni Ground, ni Jolt, ni algorithme de commande. Les
implémentations de replay et de politique restent substituables par leurs ports.
Pas d’allocation, d’autorité globale, de nouvelle hiérarchie publique ni de copie
de physique. Les reçus initial/final sont des valeurs de prévision, pas des reçus
d’application. Le caller doit conserver la provenance de son Attempt : le résultat
isolé n’est ni une preuve de source courante ni un objet transférable d’admission.

Le premier refus dynamique/spatial reste mémorisé même si les pas suivants sont
valides. Le replay borné poursuit ces contrôles pour conserver les diagnostics ;
une faute backend/physique ou une limite de travail arrête selon le contrat commun.
Les reçus disponibles et la cause de replay restent distincts du premier refus de
politique. Aucun contrôle terminal après un préfixe rejeté ou incomplet. Une entrée
vide/non finie ou un intervalle invalide refuse avant restart. Exceptions propagées,
aucun retry ni remboursement. Pour N commandes, O(N) d’orchestration et O(1) de
stockage propre ; backend, callbacks/oracles, allocations et destruction exclus.
Cette extraction n’annonce aucun gain CPU ni une garantie générale de locomotion.

## Validation ciblée

Seul `tools/test/development.py --scope lab-physics-branch` construit et rejoue
le contrat sur les deux arbres configurés existants. Pas de campagne Native,
Java, Studio, Recast ou benchmark sans rapport avec ce changement privé Lab.

Douze variantes physiques par OS : trois échelles, deux axes, deux origines.
Source réellement endormie après les vrais pas World ; aucun état injecté.

| Contrat | Contrôles par OS |
| --- | --- |
| Repos soutenu dans le but résolu, 64 vrais pas de branche | 12 acceptations, 65 opérations cumulées chacune |
| Même repos, région terminale distincte | 12 refus terminaux malgré replay complet |
| Repère centre/ancre incompatible avec le support retenu | 12 refus de support natif, aucune interpolation corrective |
| Séquence vide | 12 refus avant backend, aucun crédit consommé |
| Refus intermédiaire et replay incomplet | 4 probes de protocole isolées |

Les quatre probes scriptées vérifient : dynamique au deuxième pas, support au
deuxième pas, quota après deux pas, vraie forme de reçu Update terminé en erreur.
Ces doubles servent uniquement aux fautes de protocole ; ils ne remplacent pas
les observations physiques des 48 contrôles précédents. Le succès final ne masque
pas un refus intermédiaire ; le quota et l’erreur physique restent différenciés.
Le World réel et la source restent identiques après toutes les prévisions.

Les anciennes sorties du contrat sont identiques avant le bloc ajouté. Les
**30 prévisions neutres directement affectées** conservent leurs journaux et CSV,
comparés chacun à leur OS dans le rapport précédent. Même nombre de pas/travail,
mêmes 14 repos hors rayon sur 15 par OS ; aucun trajet réel requalifié. Les 96
anciens CSV complets n’ont pas été tous régénérés dans ce lot : leur passage daté
reste celui du [lot précédent](../ground-terminal-contract-20261031/README.md).

Les cinq unités modifiées passent les revues stricte et cognitive au seuil25
inchangé ainsi que le formatter LLVM22. Les premiers diagnostics d’includes,
de conversion float/double de fixture et de dépendance nullable sont retenus :
includes directs réparés et interface réduite au support emprunté par référence.
Aucune suppression de warning. Le producteur de comparaison normalise seulement
les fins de ligne des journaux ; les CSV sont comparés octet par octet.

## Limites et suite

Ce certificat valide une proposition fournie, il **ne choisit aucune commande**.
Il ne certifie ni consommation ordonnée d’un itinéraire, ni séparation collective,
ni validité future des observations ou du monde. Ces obligations restent aux
propriétaires navigation/coordination et à l’Attempt.
Le repos réel dans le but après une approche reste à préparer et à admettre sous
le même contexte, avant toute application. Ne pas remplacer les 14 refus par un
rayon élargi, un snap, un parking ou un nouvel essai implicite. Garder ensuite les
refus d’ajustement/support, perturbations, parcours denses et ports publics.
ARCH-001/KIN-001 restent ouverts, compteur128/222 inchangé.

Le manifeste lie les sources et les preuves retenues. Le scratch possède un seul
owner ; aucune copie SDK/worktree créée, builds configurés et références préservés.
Son retrait vérifié et le bilan de stockage figurent dans `storage.json`.

Stockage clos : 199 fichiers Windows, 8715385 octets
logiques vérifiés puis retirés ; archive 576756 octets. Scratch
Linux final absent ; aucune prétention de rétention complète de l’ancien `/tmp`.
