# Capture physique privée et rejeu possédé

31 octobre 2026 — ARCH-001/KIN-001, référence `dbf489203`.
Le Lab peut maintenant capturer une source fermée et rejouer ses commandes sur
un worker explicitement fourni. Il ne restaure ni n'avance le World vivant.
Ce lot qualifie cette frontière privée ; le raccord au driver reste à faire.

## Contrat, propriétaires et composition

`physics/context.h` porte le contrat statique `PhysicsBranchReplay`, les phases,
refus et reçus typés, le ledger de travail et l'orchestration commune
`replayPhysicsBranch`. Celle-ci vérifie la capacité de sortie, redémarre une fois,
applique chaque contrôle une fois et s'arrête au premier refus/échec. Le reçu
terminal est conservé ; les exceptions remontent sans retry ni remboursement.
Pour N contrôles : O(N) orchestration et O(1) stockage auxiliaire, hors coûts du
backend ; les N sorties appartiennent à l'appelant. Jolt et le producteur scripté
de test satisfont ce même contrat ; aucune branche par backend dans le consommateur.

`physics/jolt_branch.h/.cpp` possède le payload et un `JoltPhysicsContext` préparé
fourni par composition. Aucun World, job system ou SDK n'est créé implicitement
par évaluation. Une capture réussie par tentative ; le worker est reconstruit
avec les identités capturées au premier restart, puis réutilisé par restauration.
La source n'est que lue. Les appels et mutations de source sont sérialisés,
sans alias mutable du worker après transfert. Le lease Jolt est libéré après
les formes retenues et le worker, y compris si la source meurt avant eux.

La capture retient `SaveState(All)`, les entrées initialisées/terrain immuable,
les propriétés réelles des corps, les réglages du solveur, les observations,
compteurs de contact et l'horloge fournie. Elle vérifie l'accord observation/corps
avant capture. Les trois rôles structurels du World sont terrain statique,
agent dynamique et obstacle cinématique ; ce n'est pas une limite d'agents MAPF.
Topologie/contraintes incompatibles, filtres de groupe personnalisés ou fonctions
de combinaison incompatibles sont refusés. Formes et matériaux restent immuables ;
les extensions mutables et callbacks hôtes ne font pas partie de ce contrat.

`GetBodyCreationSettings` reconstruit la masse par réciproque. La recréation utilise
la masse finie admise du scénario comme graine, puis restaure l'inverse réellement
stocké et l'inertie. Cela évite la substitution par un aller-retour de réciproques,
y compris pour `FLT_MAX` : le refus physique original `unrepresentableForce`
reste observé avec zéro intervalle consommé, sans clamp caché.

L'admission mémoire réserve `sizeof(branch)+capacité du payload` dans le
`RetainedMemoryBudget` partagé **avant allocation**. Le recorder copie dans un
buffer fixe ; aucun agrandissement, fichier, stringstream ou cache persistant.
Cette portée exclut le worker préadmis, les allocations internes Jolt, la
géométrie épinglée, le bookkeeping de l'allocateur et le RSS. Ce n'est donc pas
une borne totale de mémoire physique. La mémoire est libérée à destruction.

`PhysicsBranchWork` appartient à la tentative appelante et survit à ses branches.
Chaque capture/restart/step tenté débite une opération avant travail, même en
refus ou exception ; aucun reset/refund. Une sortie trop petite refuse avant
appel du backend. Les opérations ne représentent ni `modelSteps`, ni itérations
du solveur, ni échéance/CPU. Les limites doivent être choisies explicitement ;
aucun défaut public ou plafond hérité n'est augmenté.

Les phases empty/captured/ready/requiresRestart/poisoned sont distinctes. Échec
partiel de bind/restore ou dépassement du recorder rendent le worker inutilisable.
Un pas refusé/échoué/levant impose un restart explicite ; un update terminé en
erreur conserve son temps réel. Une horloge float qui ne peut plus avancer est
refusée. Aucun refus ne renouvelle capture, horloge, travail ou autorité.

SOLID : contrat et orchestration sans Jolt ; stockage/restauration dans leur
adaptateur ; contexte backend réutilisé, aucune seconde façade. Intent conserve
les contrôles/temps/limites de l'appelant. Le Candidate reste privé. La capture
certifie seulement la source fermée sous ces hypothèses ; elle ne certifie pas
la fraîcheur d'un World ultérieur, une route, la séparation ou le parking.
L'admission mémoire n'autorise aucun mouvement vivant ; ExecutionAuthority
reste World. Les transitions/reçus synchrones portent les faits sans bus global.

## Qualification ciblée

![Cinq catégories, compteurs par OS](outcomes.png)

Chaque ligne représente 18 variantes par OS : trois échelles, sphère/capsule et
trois intervalles. Réel = pas source comparés ; Prévu = deux replays de six pas
effectués avant les updates source ; Détaché = replay après destruction de la
source, du scénario et du terrain. **90 variantes, 540 pas réels et 1 620 pas de
branche par OS**, comparés composante par composante, sans tolérance ajoutée.
Le setup attend les faits contact/sommeil, borné à 4 096 pas de fixture ;
13 023 pas de setup sont distincts des 540 pas comparés. Les 72 sources de
contact et 18 sources endormies sont réellement observées. Le worker commence
avec une autre configuration ; friction, restitution, damping, réglage solveur
et inverse de masse réellement modifiés à la source sont conservés.

Les bytes solveur et observations de source restent identiques pendant les
prévisions. Le payload mesuré vaut 334–544 octets dans ces seules fixtures,
hors métadonnées/worker/géométrie. Les 22 opérations par variante restent débitées
après destruction ; la réservation mémoire revient à zéro. Les tests distincts
couvrent payload nul/trop petit/exact, mémoire refusée, quota cumulatif, source
alias/périmée puis rafraîchie, horloge, état empoisonné/vide, restart requis,
sortie insuffisante, arrêt sur reçu physique en échec et exception propagée.

Les cinq seuls CTests `lab-physics-branch`, `lab-agent-body`,
`lab-update-observation`, `lab-physics-admission`, `lab-ground-physics` passent
par OS, avec les **14 seuls tests Python de `test_development_scopes.py`**.
Les quatre consommateurs historiques gardent leurs 854/144/2/25 lignes brutes,
y compris les anciennes lignes de préparation et de cycle de vie. Douze CSV
identiques octet pour octet, 92 JSON et 57 NDJSON égaux hors les seuls
`metrics.initial_query_milliseconds` et `metrics.wall_clock_milliseconds`.
Ensembles de fichiers identiques. Comparaisons par OS, pas de promesse générale
d'identité binaire interplateforme. La référence archivée authentifiée est lue
en streaming ; aucun nouveau build/copie SDK de référence.

Huit revues strictes/cognitives passent : ancien contexte et trois unités
candidates, sans nouvelle suppression. Six fichiers formatés, portions modifiées
seulement pour les deux fichiers de contexte hérités. Noyaux initialize/step,
World public et préparation pure inchangés ; lecture d'observation extraite,
destruction agent/obstacle/terrain conservée avec invalidation des IDs détruits.
La complexité58 du driver et les neuf anciennes plages de duplication World
restent des constats hérités, sans nouvelle approbation ni scan global.

L'ordre des champs alignés des trois records retire **96 octets de padding** :
`sizeof(branch)` 1 424→1 328 sur les deux compilateurs configurés. O(B) mémoire
retenue, O(1) accès, complexité inchangée ; commentaire détaillé à l'implémentation.
Aucun gain CPU, RSS ou coût total du worker annoncé. La valeur de résultat garde
aussi ses membres dans un ordre sans trou inutile ; aucune ABI publique modifiée.

Les premiers builds Windows échouent sur la dépendance runtime directe puis
les headers Jolt classés comme headers possédés. Lien explicite et include
`SYSTEM` du seul vendor réparent la cible ; `-Werror` possédé reste actif.
Deux régénérations Linux devenues obsolètes sont interrompues explicitement
après identification de ces erreurs : PID/commande et échecs terminaux retenus,
aucune qualification Linux issue de ces builds. Le premier test de branche
échoue sur le setup de contact trop court ; attendre le fait réel corrige la
fixture sans exception de scène en production. Tous ces diagnostics restent
archivés. Les cohortes finales réutilisent les mêmes arbres/outils.

## Limites et suite

Le driver natif n'utilise pas encore cette branche. Prochain lot : adaptateur
privé derrière `IMotionDriverRollout`, liaison explicite source/observation/temps
et admission des ressources/travail de tentative. Prédire la réponse aux
contrôles choisis, puis appliquer ces mêmes contrôles une fois ; ne jamais
réinjecter une vitesse prédite dans un second servo. Qualifier les parcours
composés avant toute exposition de capacité SDK/C/Java/Studio. Les plafonds
manuels hérités du World ne constituent pas l'admission de plusieurs workers.

**128/222**, 94 ouverts, 11 tickets actifs ; aucune case composite close.
Les preuves et diagnostics sont dédupliqués et vérifiés avant retrait du scratch
possédé. Builds configurés et références actives conservés ; aucune mesure de
stockage globale du produit ou contraction de VHD déduite. Voir `storage.json`
pour le bilan effectif de ce lot et le statut du scratch WSL.
