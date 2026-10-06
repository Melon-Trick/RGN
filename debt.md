# Diagnostics ouverts

État du **6 octobre 2026**, avec les
[résultats Studio limités](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
Ce document distingue défaut reproduit, limite contractuelle et validation
manquante. Aucun ticket n'est clos par cette migration. Les anciennes
chroniques sont dans Git ; les rapports et régressions restent versionnés.
[Actions](remaining.md) · [Tickets](tickets.md) · [Passation](docs/HANDOFF.md).

<a id="plan-001"></a>
## PLAN-001 — Coordination, routage retenu, formations et GPU

La table de modes de formation prend explicitement les adresses des stratégies
de largeur : compilation C++20 stricte GCC 13 refusée avant, acceptée après.
Cette correction de déclaration ne qualifie pas toute la navigation Linux.
[Preuve](test/benchmarks/reports/formation-gcc-portability-20261002/README.md).
Le catalogue de génération des alternatives applique la même déclaration
explicite, avec compilation Clang 22/libstdc++ 13 refusée avant puis acceptée.
[Preuve](test/benchmarks/reports/route-catalog-portability-20261002/README.md).
Le test de récupération rend explicite son compteur de préchauffage, sans
changer les pas simulés : Clang 22 refuse avant et accepte après.
[Preuve](test/benchmarks/reports/recovery-loop-portability-20261002/README.md).
Trois contrats de copie scheduler sont rendus portables : la tâche est copiée
au passage de l’API, sans supposer que la bibliothèque standard copie un
temporaire déplacé. Aucun code scheduler modifié ; trois refus avant, trois
passes après. [Preuve](test/benchmarks/reports/scheduler-copy-portability-20261002/README.md).

Les quatre chantiers sont **partiels**. Les services et consommateurs existent ;
la présence d'une API ne garantit ni progression collective universelle, ni
fluidité, ni gain de performance.

| Problème / limite | État et prochaine action | Preuve reproductible |
| --- | --- | --- |
| Orchestration physique CBS | Choix du conflit sous concept, borne commune ; moteur 39 → 22. Temps, sortie, extrémités, occupation, capacité, indices, paires, départs et admissions de recherche séparés ; préparation 125 → 11. Composition mémoire RAII stable, pic PMR dans le framework ; A11 intégré dans ce périmètre, audit global ouvert | [Composition mémoire A11](test/benchmarks/reports/cbs-memory-composition-20261003/README.md), [paires](test/benchmarks/reports/cbs-pair-contact-20261003/README.md), [contrats A10](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md) |
| Catalogues physiques Volume à 24 agents, aller/retour | Objectif canonique corrigé dans la composition CBS : admission temporelle sous contrat, preuve dyadique complète et famille exacte/conservatrice séparées, parcours unique et slots64 conservés. Six régressions rouge/verte, deux substitutions chacune6 720 cas/31 248 feuilles, 12 240 admissions rationnelles et helper847/3 388. 405 domaines temporels/11 664 préfixes, arrivée physique vérifiée, chacun1 722 préfixes matching/48 transitions/48 seuils PMR/576 refus numériques ; 1 728 traces historiques exactes. Clang22/Linux et GCC13/Windows, CBS11/Recast18/coordination35 et Java/publication passent ; strict3, admission17/preuve7/plancher3/somme6/dispatch1, fixtures nouvelles≤17 après verify27→15. Dix Studio exacts, deux12 arrivées et huit24 refusés au quota ; 19 benchmarks identiques, navigation-engine et catalogues passent les comparatifs contrôlés sans gain CPU revendiqué. Les enveloppes toutes routes restent qualifiées hors moteur : la preuve exacte + encadrement corrige le coût global sans repayer leur couverture. Streaming échec/inconclusif, autres domaines/plateformes et SRP globale restent ouverts ; aucune qualification globale. Cache CBS sous contrats stateless/noexcept et PMR query-local : indices compacts32 avec fallback64, entrées56/64 octets et2 048 slots ; gain précédent16 384 octets par scène conservé sans compenser les groupes refusés. Mots uint32 indépendants maintenant admis dans la même étendue, vues typées mutables/readonly, aucune allocation supplémentaire ; zéro avant admission, certificats préservés après collisions/évictions et aucun hint sélectionné. Deux dispositions génériques,2 048 cas de certificats non nuls,18 refus quota/cancel/OOM et2 publications invalides passent Clang/GCC ; kernel1/CBS11/Recast18/coordination35 et Java/publication. Traces historiques exactes6 883 840 et69 336 opérations ; fixtures slots/priming déjà séparées, verify11/payload11/oracle13, couvertures conservées. Dix Studio gardent tous les champs non temporels, scratch compris ; deux12 arrivent, huit24 restent refusés au million. Strict5, nouvelles fonctions≤8, projection1/lecture4/preview11 ;19 benchmarks identiques, navigation-engine et huit catalogues passent les comparatifs contrôlés, sans gain CPU annoncé. Historique privé injecté sous contrat de source borrowed/factory stateless dans960 mots existants :153 620 contrôles, capacités/refus/identités complètes et canaries Clang/GCC ; aucun pool supplémentaire. Deux substitutions4 536 valeurs/1 347 192 objectifs indépendants,1 974 préfixes/144 transitions/48 PMR chacun ; math/travail/appels exacts Windows, vector<bool>4 contre8 octets pour3 240 petits cas, pas de parité mémoire globale. Strict3, contrat retained renforcé et optional réparé, binaires identiques ; quatre catégories de preuves et refus conservés. Essai de groupe hors main :12aller668 487/3 163 572/855, retour exact163 975/2 795 156/53 ;24aller reste au million,371→372 états et+576 scratch, arrêt avant retour/variantes/scopes/timings. Diagnostic privé des deux côtés reproduit les champs natifs et attribue+576 à+24/+48/+128/+384−8 au pic, cache inchangé ; registres du diagnostic hors quota/process, aucune qualification de mémoire totale ou timing. Ordre intégral partagé qualifié et compilation Studio GCC13 réparée : refus reproduit sur main inchangé, kernel standard/comparateur scalaire pour flags, masques et matrices ;960 048 paires/six types Clang/GCC, strict2/fixture≤8, kernel1/CBS11/Recast18 édité deux sens/coordination35 et Java/publication passent. Dix Studio exacts jusque dans le scratch, lanceur Windows réel3/3 et capture import inspectée ;19 benchmarks identiques, navigation-engine/huit catalogues sous contrôles passent, aucun gain CPU promis ni suppression de warning. Cinq catégories bornées, aucun mode/ABI public ni groupe/rétention ajouté. Rétention des états développés qualifiée contre e572d791 : clé canonique complète possédée séparée du nœud de travail, contrat statique consommé et politiques whole/canonical distinctes, transition de frontière partagée sans réadmission. Ownership/rollback/alias/terminal et six dispositions relatifs passent Clang/GCC et ASan/UBSan ciblés ;128 traces et six buts substituables identiques,16 384 affectations indépendantes. Strict4 réel, transfert4/rebind2/fixture≤7, moteur22 inchangé ; kernel1/CBS11/Recast18 édité deux sens/coordination35 et Java/publication passent. Dix Studio gardent tous les champs non temporels sauf scratch réduit de696 à13 128 octets ;deux12 arrivent, huit24 restent refusés au million. Unité native Studio GCC13 Release et lanceur réel3/3/capture inspectée passent ;19 benchmarks identiques, navigation-engine/huit catalogues passent les comparatifs contrôlés sans gain CPU promis. Chevauchement de contrôle PMR payé, refus/alias forts/move throwing gardent le nœud, comparateurs purs/nonthrowing et aucun alias faible/raw sont des préconditions internes ; aucun mode/ABI public ou groupe ajouté. Cinq catégories bornées, mémoire totale/autres distributions/plateformes et architecture globale non qualifiées. Historique de groupe rejoué contre5d645b64 avec ordre portable/rétention actuels : stockage153 620 et deux substitutions4 536/1 347 192, préfixes1 974/transitions144/PMR48 exacts Clang/GCC ; strict3 final et snapshot de test reserve réparé sans changement natif. Deux12 passent :aller668 487/3 151 308/855, retour exact163 975/2 794 460/53. Premier24 toujours refusé au million,371→372 états, scratch5 317 472→5 318 024 :+552 refusés, arrêt avant retour/variantes/scopes/timings. Sources et quatre catégories retenues pour cet essai refusé. Composition courante qualifiée contre04f82ea7 : historique dans toute la capacité déjà admise, contrat d’étendue stateless et moteur unique ;147 identités complètes dans2 048 mots, ancien préfixe fixe sous politique distincte. Bornes triangle/clique uniforme dans leurs unités, preuve entière complète, cinq probes supplémentaires payées et validation partagée des deux membres supplémentaires ; aucun pool, mode public/ABI ou algorithme Java ajouté. Cinq catégories :48 uniformes/4 096 graphes pondérés,24 576 adaptateurs et matching/six exposants/six gains stricts,491 584 contrôles d’historique/16 capacités/deux propriétaires,40 refus membership/40 transitions ; Clang/GCC et ASan/UBSan ciblés passent. Kernel1/CBS11/Recast18 édité deux sens/coordination35, Java/publication, cinq unités prototypes/trois intégrées/deux finales strictes passent ; fixtures nouvelles≤17, moteur22 inchangé, régressions conservées. Dix Studio passent les gardes et le build intégré :aller12−9 092 contrôles/−6 528 octets, aller24−488, ordre aller24−14 728, repère aller24−6 648/retour24−144 ; autres scratch stables, états/conflits bruts retenus. Deux12 arrivent ; huit24 toujours refusés au million. Lancement Windows réel3/3/capture inspectée ;19 benchmarks identiques, navigation-engine et huit catalogues passent contrôles de ressources/process/natif sans gain CPU/global revendiqué. Essai fixe à quatre encore refusé+552 ; diagnostic12aller :62 triangles/aucun quatrième avec fixe,33/aucun quatrième avec admis, gains natifs non attribués au nouveau kernel. Contrat d’étendue complété :minimumRecords size_t constant/positif désormais exigé, taille annoncée représentable et résultats sous minimum refusés avant accès. Quatre refus structurels rouge/vert, overflow115 reproduit puis refusé, trois résultats invalides/canaries2 050,491 584 contrôles historiques Clang/GCC et ASan/UBSan ciblés passent. Kernel1/CBS11 et deux unités strictes passent ; binaires bibliothèque/Studio headless identiques àfa1241f4, pas de campagne globale ni de rejeu inchangé annoncé. Prochaine action : examiner la disponibilité des identités de paire du cache déjà certifié avant de renforcer la borne pondérée du sous-graphe borné ; préserver probes payées, ownership, quotas et gardes, aucun solveur global non borné. Les dix anciens groupes et les essais fixes refusés576/552 restent exclus ; la composition à capacité admise conserve ces refus et ne compense aucune hausse. Conserver quotas, couvertures et clés figées ; aucune exception de fixture ou conformité globale. | [Contrat d’étendue, quatre catégories](test/benchmarks/reports/cbs-history-extent-contract-20261006/README.md), [Historique admis et groupes bornés, cinq catégories](test/benchmarks/reports/cbs-admitted-clique-20261006/README.md), [Groupe après rétention, refus conservé](test/benchmarks/reports/cbs-word-history-retention-rejected-20261006/README.md), [Rétention des clés, cinq catégories](test/benchmarks/reports/cbs-node-retention-20261006/README.md), [Ordre portable et Studio, cinq catégories](test/benchmarks/reports/cbs-integral-order-20261006/README.md), [Historique et refus, quatre catégories](test/benchmarks/reports/cbs-word-history-rejected-20261005/README.md), [Métadonnées, cinq catégories](test/benchmarks/reports/cbs-pair-metadata-20261005/README.md), [Priming, quatre catégories](test/benchmarks/reports/cbs-mask-fixture-srp-20261005/README.md), [Slots, quatre catégories](test/benchmarks/reports/cbs-slot-fixture-srp-20261005/README.md), [Cache compact, cinq catégories](test/benchmarks/reports/cbs-cache-keys-20261005/README.md), [Groupes entiers, refus conservés](test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md), [Objectif certifié, cinq catégories](test/benchmarks/reports/cbs-certified-objective-20261005/README.md), [Toutes routes, cinq catégories](test/benchmarks/reports/cbs-route-envelope-20261005/README.md), [Routes fixes, cinq catégories](test/benchmarks/reports/cbs-fixed-route-envelope-20261005/README.md), [Certificat radial, cinq catégories](test/benchmarks/reports/cbs-radial-escape-envelope-20261005/README.md), [défaut numérique retenu](test/benchmarks/reports/cbs-canonical-objective-probes-20261005/README.md), [égalités observées](test/benchmarks/reports/cbs-equal-cost-profile-20261005/README.md), [matrices certifiées](test/benchmarks/reports/cbs-byte-bounds-20261004/README.md), [sources/limites](docs/cbs_scalability.md) |
| Foules locales Ground | Passage 23–25/64, trou 0/64, flux opposés 0/64 dans trois ordres : 18/27, y compris transformé. Trafic et réservations sont désactivés dans ces fixtures. Coordonner la progression persistante sans sacrifier les certificats | [Rejeu complet](tools/editor/tests/CROWD_MATRIX.md), [récupération](test/benchmarks/reports/crowd-tracking-recovery-20261001/README.md) |
| Fluidité des formations | 20/28 : 8/8 arrivées ; retour Volume 28 : 104,65 s simulées et 980 494 contrôles. Réduire les arrêts et qualifier les capacités mixtes/tiers mobiles | [Formation 28](test/benchmarks/reports/formation-budget-20261002/README.md) |
| Modèles/actions combinés | Interruption, reprise et arbitrage sont livrés dans les contrats exercés ; élargir les combinaisons, échecs hôtes et observations périmées. Les contacts dépendent du modèle fourni | [Actions physiques](test/benchmarks/reports/physical-actions-20260929/README.md) |
| Routage incrémental / champs | LPA*, D* Lite et graphes fins intégrés ; capture 96³ sous 512 Mio. Restent coût des prévisions froides, foules contraintes et mémoire hors buffers. Le calcul différé Studio existe déjà | [Capture](test/benchmarks/reports/fine-volume-storage-20261001/README.md), [suspension de frame](test/benchmarks/reports/studio-intent-step-20260929/README.md) |
| GPU | Vulkan Bellman–Ford matériel livré ; CPU pour LPA*/D* Lite, construction terrain et réparation. Aucun gain global établi sur Adreno ARM64 ; autres matériels/plateformes non qualifiés | [Contrat](docs/gpu_routing.md), [replays](test/benchmarks/reports/gpu-replay-20261001/README.md) |
| Résidence, lots et carving | Leases automatiques des corridors, cache de build Ground, consommateurs Studio, débits/pics des lots restent à qualifier/raccorder ; carving géométrique dynamique non livré | [Résidence](docs/terrain_residency.md), [lots](docs/path_batches.md), [actions](remaining.md#planification-avancee) |

L'admission Studio consomme maintenant le témoin natif de conflit du catalogue
pour essayer les autres affectations configurées. Régression rouge avant,
quatre cas de cible occupée Ground/Volume aller/retour verts après ; les scènes
Ground finales passent de 6/8 à 8/8 sans changement d'entrée. Douze scènes sur
quatre terrains : 36 arrivées, audits de séparation continus conformes. Huit
grands graphes fins Volume refusés à 65 536 nœuds vérifient un arrêt explicite
avant mouvement ; les quatre scènes Volume réussies sélectionnent le mode
ordinaire explicitement. Contrats 35/35 et Java/publication, anciens consommateurs
5/5, Studio élargi 10/10 et benchmarks séparés 21/21 passent. Aucun gain ni
progression universelle annoncé. [Preuves](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).

Lot antérieur : pression spatiale autour des départs/buts partagée Engine/Studio,
62 scènes / 236 arrivées. Les anciens retours Volume avec mur et les deux
catalogues à 12 passent, sans relâcher les quotas. Sur un croisement contrôlé,
coût de récupération +6,8 %, dans la garde de 10 % ; aucun gain de vitesse annoncé.
La pression guide les alternatives ; seul CBS certifie leur séparation physique.

La fusion des branchements est **rejetée** : dix contrats passent, mais aucun
cas à 24 n'est résolu et le retour à 12 consomme davantage. Les sources livrées
ont été restaurées. Ne pas réintégrer ce prototype comme un correctif acquis.
Les autres essais et contre-exemples restent dans leurs rapports, notamment
[catalogue incompatible](test/benchmarks/reports/catalog-feasibility-20261002/README.md)
et [admission simultanée rejetée](test/benchmarks/reports/crowd-coupled-proposals-20261001/README.md).

Clôture : corriger les refus ou établir leur impossibilité sous le contrat,
tester variations de géométrie/échelle/ordre/capacités et anciens consommateurs,
mesurer coût/mémoire, garder les contrats C++/C/Java/Studio alignés. Les catalogues
CBS finis ne prouvent pas l'optimalité parmi tous les chemins géométriques possibles.

<a id="stream-001"></a>
## STREAM-001 — Support des coutures et parité streaming

Dernier audit strict retenu : **2 110/281 877 points** hors plage de support
attribuée après conservation des endpoints exacts ; six routes supplémentaires
et 49 écarts d'actions restent à qualifier. Certains connecteurs appartiennent
à une plage voisine ; un autre témoin dépasse une arête de quelques dixièmes de
millimètre vers 5 000 m. Cela ne prouve pas à soi seul une collision corporelle.
Établir support des jonctions, arrondis, dégagement et exécution des actions,
puis comparer streaming/monolithique avant/après édition, dans les deux sens.
Ne pas élargir les tolérances ni substituer un build monolithique en production.

[Audit strict et images](test/fixtures/recast-v1.6.0/support-audit-20260914/README.md),
[endpoints](test/benchmarks/reports/junction-endpoints-20260914/README.md),
[coutures avec actions](test/fixtures/recast-v1.6.0/ACTION_VALIDATION.md).
Les deux réparations Ground du 28 septembre ont leur [preuve distincte](test/benchmarks/reports/retained-load-20260928/README.md) ; elles ne requalifient pas cet audit complet.
Les refus temporels historiques relèvent aussi de REG-002.
Le fichier utilisateur historique de capture n'était pas disponible lors du
diagnostic ; les corpus Recast versionnés permettent de poursuivre indépendamment.

<a id="kin-001"></a>
## KIN-001 — Continuité dynamique et certification corporelle

Courbes/optimiseurs composables et marge latérale séparée sont livrés.
Restent conservation de l'élan aux transitions, réception/contact, gabarits non
sphériques, mutation du monde après publication et fluidité sous avoidance.
La réinitialisation de vitesse à réception est signalée dans le lot du 22 septembre :
la requalifier avec les modèles/actions actuels avant modification.
Le gradient local n'est pas CHOMP et ne garantit pas un optimum global.

Le refus Linux de l’escalier inversé à 580 pas est corrigé : les optimiseurs
de knots ne désactivent plus la prévision physique du contrôleur. Les quatre
replays initial/édité et aller/retour passent, sans modification des quotas,
limites dynamiques ni oracle retenu ; Java FFM et six contrats de bindings passent.
Les deux arrivées Recast incomplètes et l'escalier transformé à 499 pas sont
corrigés par la projection continue commune, indépendante du rayon final.
La projection grossière sélectionnée par le rayon nul déplaçait les fenêtres
de courbure/freinage. Régression rouge avant correction, cinq contrats ciblés,
extension 9/9 et chacun des deux corpus Recast de 32 cas passent, aux quotas,
tolérances et limites inchangés. Le build complet et 375/375 contrats Linux,
Java FFM/publication et 21/21 benchmarks séparés passent. GCC 13 valide l'objet
contrôleur seulement ; performances comparées et autres plateformes restent ouvertes.
Les anciennes campagnes 369/371 et 8/9, ainsi que les prototypes de plafond,
priorité terminale et prévision systématique rejetés, sont conservés.
[Projection, contrats et limites](test/benchmarks/reports/motion-continuous-projection-20261002/README.md),
[prévision et premier contre-exemple](test/benchmarks/reports/motion-support-forecast-20261002/README.md).

Le corpus lissage conserve six routes indisponibles et quatre incomplètes.
Le corpus réservé du 24 septembre conserve 41/96 arrivées, 20 refus au premier
mouvement et 35 routes avec transitions : ces résultats historiques exigent un
rejeu actuel, pas une clôture déduite des petites campagnes ultérieures.
[Lissage](test/benchmarks/reports/smoothing-algorithms-20260922/README.md),
[prévision](test/benchmarks/reports/motion-prediction-20260924/README.md).

L'oracle balistique doit couvrir l'arc entier, corps et espace inconnu ; sa
révision avant publication ne verrouille pas les mutations futures. Les rails
guidés ont leur transport C/Java ; le helper balistique et son exposition doivent
être audités séparément. Un contact frais exigé à l'arrivée ne certifie pas toute
la dynamique hôte. Vérifier suivi/courbure/jerk, boucles, replans et transitions
multi-providers selon les [actions](remaining.md).

<a id="pub-001"></a>
## PUB-001 — Admission mémoire et transactions restantes

Rollback Ground, diagnostics C/Java, publications Volume et remplacements
Volume/Surface ont des régressions ; ne pas les réécrire. Restent :

- Scratch profond de rasterisation/publication/reconstruction, coexistence
  coarse/fine et anciennes/nouvelles générations ; coût COW sous mutations répétées.
- Allocations imbriquées de profils, callbacks, résultats/événements, objets et
  control blocks non encore imputés ; allocations Java et getters publics.
- Caches de clearance, sélection temporaire de volumes, post-traitement, requêtes
  World et copies de résultats. Une charge de buffers n'est pas le RSS total.
- Piles et allocations internes des threads/pilotes ; distinguer garanties
  contractuelles et mémoire opaque mesurée.
- Verrous pendant construction/publication ou requêtes synchrones, observation
  inchangée O(régions × propriétaires), maintenance Ground asynchrone et diagnostic
  détaillé non exposé partout. Une barrière d'exception n'est pas une transaction du monde.

Auditer chaque chemin sur les sources actuelles : plusieurs sous-postes ont
déjà été admis, sans fermer le budget transversal. Refus d'allocation, rollback,
réessai et libération du dernier propriétaire sont les critères.
[Résidence transactionnelle](test/benchmarks/reports/adaptive-residency-20260922/README.md),
[graphes retenus](test/benchmarks/reports/retained-routing-budget-20260928/README.md),
[inventaire d'actions](remaining.md#6-budget-mémoire-transversal-et-low-memory).

<a id="surf-001"></a>
## SURF-001 — Contrat corporel Surface

Le contrat actuel est celui d'un point sur une feuille : rayon positif refusé,
pas de `captureMotionConstraint` corporel. Le graphe fin et les champs intégrés
ne changent pas cette limite. Définir contact/attachement, dégagement, snapshot
retenu/révisionné et suivi des normales ; tester plis concaves/convexes, bords,
trous, étages voisins et corps positifs jusqu'à Engine/C/Java.
[Portée Surface](test/benchmarks/reports/fine-surface-routing-20260928/README.md).

<a id="edit-001"></a>
## EDIT-001 — Studio et parité physique

Le lancement Windows par `tools/editor/run.ps1` est restauré sur GCC13
MinGW x86_64 Release : copies, masquages, invariants nullable explicites et
tri lexicographique du tableau de six sommets corrigés sans warning désactivé.
Build desktop/capture inspectée, coordination35/Java/publication, incrémental22
et CBS/Recast18 passent ; neuf unités natives strictes. Le refus d’import
avec un acteur non admis est corrigé sous `IScenePreparer` : erreur globale
distincte du rapport d’acteur, huit admissions build/import Ground/Volume et
ordre inverse ; rouge avant/vert après, Windows6/Linux7, launcher3/3 et deux
captures inspectées. Les continuations refusées et prévisions restent gardées.
[Préparation et limites](test/benchmarks/reports/studio-actor-import-20261005/README.md). Aucune qualification
globale GCC/SRP/CPU ; formation42, récupération49, évitement Volume36 et
build de graphe60 restent à séparer sous ARCH-001/PLAN-001.
[Build, refus conservés et limites](test/benchmarks/reports/studio-gcc-launch-20261005/README.md).

GUI et headless partagent le runner. Import/build sont asynchrones ; annuler
la publication n'interrompt pas encore tout calcul natif de construction.
Restent copie des gros documents, deux builds du detail mesh du port, picking,
streaming/chunks/hiérarchie, transitions automatiques marche/vol, contacts/prises,
départs de chute obstrués, alternatives autorisées et télémétries des obstacles mobiles.
Qualification macOS/distributions autonome et campagne Linux globale manquent.

**Défaut non élucidé :** remplacement intermittent de `permission-roundtrip.json`
sous Windows. Diagnostic enrichi et rejeu passé ; cause non établie, pas de
correction certifiée par ce seul passage.
[Sauvegarde](test/benchmarks/reports/scene-save-diagnostic-20260918/README.md).

Le catalogue 24/24 est rejoué sous Linux avec les corpus/rapports Recast, mondes
édités et deux sens. Douze nouvelles scènes coordonnées passent après correction
du consommateur de conflit ; huit refus de capacité restent visibles et testés.
GUI/headless partagent ce runner, sans qualification des interactions graphiques.
[Preuves actuelles](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).
Le catalogue historique 24/24 et ses variantes ne couvrent pas toutes les foules.
Le saut hors portée est corrigé sous Windows ; Linux ciblé ultérieur ne vaut pas
qualification globale. `physics=not_simulated` doit rester explicite : les
balayages de corps et arrivées ne constituent pas un moteur physique hôte complet.
[Usage](tools/editor/README.md), [fluidité](test/benchmarks/reports/map-fluidity-20260915/README.md),
[saut](test/benchmarks/reports/jump-range-20260916/README.md),
[reprise Linux ciblée](test/benchmarks/reports/postprocess-api-20260921/README.md).

<a id="arch-001"></a>
## ARCH-001 — Revue transversale et parité

Migration RGN demandée le 2 octobre : contrats et consommateurs C++/C/Java/CMake/
Studio renommés ensemble ; garde d’identité ajouté, anciens formats réservés à
la lecture. IDs intégrés figés dans un contrat numérique commun C++/C/Java.
SDK installé C++/C/plugin, Java/Javadoc/publication locale, 12 contrats de frontière
et outillage Linux (119 exécutés, trois ignorés) validés dans le lot de migration.
La correction KIN-001 partage la projection continue indépendamment de l'arrivée,
avec la prévision physique et ses budgets conservés : 375/375 fonctionnels
Clang 22, Java FFM/publication et 21/21 benchmarks séparés passent. Cela ne
certifie pas un gain temporel ni la conformité architecturale du projet entier.
Le consommateur Java de formation utilise l'endpoint natif projeté, sans
tolérance élargie ni copie d'algorithme.
[Qualification actuelle du suivi](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
[Reproduction et rejeu complet Java](test/benchmarks/reports/java-formation-endpoint-20261002/README.md).
La revue globale reste ouverte. Les hints de groupes entiers refusés restent
hors main : injection des contrats et admission des 4 096 octets de métadonnées
hors PMR doivent être établies avant toute sélection ; propriétaire PLAN-001.
[Diagnostic et refus](test/benchmarks/reports/cbs-integral-groups-rejected-20261005/README.md).
[Preuves et limites de migration](test/benchmarks/reports/rgn-identity-20261002/README.md).

La recherche CBS ne choisit plus elle-même son conflit : concept statique,
implémentation sans état et composition explicite, avec validation commune des
bornes racine/enfants. Moteur 39 → 22, 128 substitutions et optimum indépendant,
contrats CBS/Recast et parité C++/C/Java validés.
[Contrats et limites](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
La préparation compose maintenant temps (3/13), admission de sortie (5/5),
scratch/copie (3/1/4) et certificat d'extrémités fixes (12), avec des contrats
de valeur privés. Le contrôle d'occupation suit un concept statique distinct
de son implémentation physique et des diagnostics (8/3). La capture de capacité
retenue possède les identités dans une valeur PMR non copiable, calcul 6 ;
croissance/ordre/refus et indépendance des sources caractérisés. La capture des
indices possède conteneurs/bornes PMR et emprunte les points, calcul 6 : ordre,
identités, neuf refus d'allocation et quinze annulations caractérisés.
Les services de paires distinguent premier contact et témoin sous contrats
statiques : géométrie empruntée, diagnostic (1) et enrichissement positif (2).
Kernels continus et bande partagés. L'admission des départs (10) satisfait des
contrats ordinaire/route imposée ; acceptation injectée, repos physique partagé
avec la priorité, 36 864 comparaisons à un oracle indépendant. Travail/objectif/capacité des nœuds sont aussi séparés sous contrats statiques
consommés par le contexte commun, avec refus et compteurs conservés.
Composition mémoire RAII stable (3), mécanisme de pic sous contrat PMR dans le
framework ; ressources/leases restent vivants jusqu’au contrôle final.
Complexité 125 → 11. Cinq catégories
qualifiées et quatre anciens catalogues exactement conservés.
[Services et limites](test/benchmarks/reports/cbs-pair-contact-20261003/README.md).
[Départs et contrats](test/benchmarks/reports/cbs-departure-admission-20261003/README.md).
[Admissions de recherche et preuves](test/benchmarks/reports/cbs-search-admission-20261003/README.md).
Ordre des tiers/restrictions, marges et témoin précédent conservés ; contrôles
substituables et dix-huit croisements transformés caractérisés.
Rollback, contrôle final, refus des
allocations scratch et ownership sont caractérisés ; absence de certificat
d'extrémité distincte de la certification des trajectoires mobiles.
A11 est intégré dans le périmètre de préparation, avec ownership, ordre des
contrôles et budgets conservés ; l’audit global ARCH-001 reste ouvert.
[Composition mémoire et limites](test/benchmarks/reports/cbs-memory-composition-20261003/README.md).
Le rejeu historique sur b89937cf passe 400/400 Linux x86_64, outillage et Java ;
les quatre catalogues archivés conservent leurs arrivées/refus. L'objet CBS
antérieur aux captures capacité/indices produit exactement les mêmes métriques
sur ces quatre cas. Cela ne remplace pas l'audit global ; les deux refus à 24
et les écarts antérieurs avec Windows ARM64 restent suivis avec REG-002.
[Rejeu et isolation des captures](test/benchmarks/reports/historical-replay-20261003/README.md).
[Phase et caractérisation](test/benchmarks/reports/cbs-time-domain-20261003/README.md).
[Admission de sortie](test/benchmarks/reports/cbs-output-admission-20261003/README.md).
[Matérialisation](test/benchmarks/reports/cbs-output-payload-20261003/README.md).
[Extrémités fixes](test/benchmarks/reports/cbs-fixed-endpoints-20261003/README.md).
[Occupation et diagnostics](test/benchmarks/reports/cbs-occupancy-contract-20261003/README.md).
[Capacité retenue](test/benchmarks/reports/cbs-retained-capacity-20261003/README.md).
[Capture des indices](test/benchmarks/reports/cbs-trajectory-capture-20261003/README.md).
[Sources et choix d'expériences](docs/cbs_scalability.md).

Le consommateur Studio conserve aussi le témoin natif de conflit pour la boucle
commune d'affectations, avec refus de capacité distinct et remise à zéro des
réservations initiales à chaque tentative. Contrats publics et stratégies restent
chez leurs propriétaires ; A9 documente la revue et ses limites.
[Preuves](test/benchmarks/reports/studio-coordination-maps-20261003/README.md).

Le mandat [CODE_REVIEW.md](CODE_REVIEW.md) demeure obligatoire ; il accompagne
PLAN-001 et n'en bloque pas la reprise. Kernel/transport, codecs Java et nombreuses
frontières Studio sont séparés. Contrats, helpers et propriétaires sont dans la
[carte](docs/frameworks.md), les travaux restants dans la [matrice](docs/architecture_review_findings.md)
et l'[audit de stratégies](docs/algorithm_strategies.md).

Restent responsabilités de session/frames, familles encore mélangées, budgets,
callbacks/réentrance, audit sémantique C++/C/Java/Studio et code mort. Le nombre
d'exports ou d'enums ne prouve pas la parité comportementale. Le mode SDK sans
locomotion n'a pas de contrôle Studio livré par son lot.
Dernier audit AST cité le 2 octobre : aucun **nouveau** clone substantiel,
213 fichiers à parsing limité préexistants ; ce n'est pas zéro duplication
globale. Les trois clones historiques d'import Java restent à revoir.
[Preuves ciblées](test/benchmarks/reports/cbs-occupancy-20261002/README.md).

<a id="sem-001"></a>
## SEM-001 — Identités sémantiques extensibles

`NavSemantic` est fermé ; `NavAreaMetadata::valid()` borne encore les valeurs
à `restricted` et le filtrage public utilise un masque de 32 bits. Une catégorie
unique ne compose pas directement des propriétés orthogonales.
[Contrat](native/include/rgn/planning/semantic/navigation_semantic.h),
[validation](native/src/planning/semantic/navigation_semantic.cpp).

Définir identités hôtes typées, catégories combinables, règles de priorité/coût,
inconnus/doublons/collisions et limites déterministes. Migrer C++/C/Java sans
allocation ni recherche de chaînes par expansion ; mesurer avant/après et tester
zones superposées/restrictions. Ajouter un enum ou renommer ne ferme pas ce ticket.

<a id="lint-002"></a>
## LINT-002 — Analyse statique globale à requalifier

Le build desktop GCC13 du launcher est restauré sans désactiver les warnings ;
neuf unités natives passent Clang-tidy strict. Les méthodes héritées complexes
restent sous ARCH-001/PLAN-001, sans nouveau scan global certifié.
[Preuves](test/benchmarks/reports/studio-gcc-launch-20261005/README.md).

Les qualifications de types Java sont déplacées dans les imports (33 usages
dans quatre fichiers, dont un corps de méthode). Règle obligatoire et garde
CTest/scopes Java ; sept contrats de frontière, Java FFM/publication locale
et 142 tests d'outillage Linux passent (trois ignorés).
[Périmètre et preuve](test/benchmarks/reports/java-import-style-20261002/README.md).

La table déclarative Vulkan garde ses 55 entrées ordonnées ; la convention
de statement X rend clang-format 22 idempotent sur cette table.
[Preuve](test/benchmarks/reports/format-macro-stability-20261002/README.md).

Deux masquages de paramètres de trafic réservé sont corrigés : compilation
C++20 GCC 13 avec `-Wshadow -Werror` refusée avant, acceptée après. Le refus
Release dans `addBoundaryRuns`/`vector::insert` est corrigé en ajoutant puis
permutant les mêmes points. GCC 13 strict compile le module mouvement ; sept
contrats Clang et toute la suite Java FFM passent, sorties identiques au relevé
antérieur. Pas de qualification globale GCC ni de gain temporel annoncé.
[Preuve](test/benchmarks/reports/trajectory-gcc-portability-20261002/README.md).
[Preuves ciblées](test/benchmarks/reports/reserved-traffic-shadow-20261002/README.md).

Le retour de `invalidPreparedReservations` conserve directement son optional :
diagnostic `bugprone-optional-value-conversion` reproduit sur la référence, puis
lint strict propre sur deux unités. 10/35 contrats natifs, Java/publication,
quatre catalogues physiques et comparatif contrôlé rejoués. Les binaires
diffèrent ; leur identité n'est pas revendiquée. La référence restaurée retrouve
les deux empreintes qualifiées antérieures. Aucun scan global actuel certifié.
[Retour, diagnostic et preuves](test/benchmarks/reports/prepared-optional-return-20261003/README.md).

Scan du **11 septembre**, pas état mesuré du code actuel : 254/270 unités passent,
21 diagnostics sur 16 unités (bitwise et mémoire de fixtures, autres diagnostics).
Les scans propres des fichiers modifiés ne le remplacent pas. Refaire le scan
first-party, traiter les constats en préservant assertions C, injections de panne,
prototypes stricts, exports et portabilité ; pas de suppressions générales.
[Inventaire initial](test/benchmarks/reports/clang-tidy-23/lint-inventory.json),
[dernière référence globale citée](test/benchmarks/reports/morton-lut/README.md).

<a id="reg-002"></a>
## REG-002 — Mesures et qualification multiplateforme

Les six contre-exemples du matching canonique sont corrigés dans le lot certifié : preuve dyadique du domaine, encadrement générique et certificat entier à deux termes. CBS11/Recast18/coordination35/Java, dix Studio exacts et comparatifs contrôlés passent. Les anciens essais refusés sur ressources12 restent dans leur rapport daté ; ce correctif ne qualifie pas streaming, ARM64 ou l’architecture globale.
[Correction actuelle et limites](test/benchmarks/reports/cbs-certified-objective-20261005/README.md).

Qualification datée du lot diagonal CBS (4 octobre) : **20/21** gardes absolus,
streaming `query_total_ms=389.519` > 320 ms. Référence/candidat streaming
bit-identiques ; huit rondes avec contrôles de référence donnent un verdict
**inconclusif**, jamais un pass. Le seul benchmark dont le binaire change
(`navigation-engine`) et les huit catalogues CBS passent leurs comparatifs
contrôlés, sans gain CPU revendiqué. Refus initial, logs, hash et seuils
conservés ; aucune qualification globale.
La largeur certifiée conserve ces résultats par identité des19 binaires
inchangés ; le seul navigation-engine modifié repasse son contrat et ses
huit rondes contrôlées, aucune mesure streaming répétée.
[Comparatif courant et preuves héritées](test/benchmarks/reports/cbs-bounded-storage-20261004/README.md).
[Preuves du lot diagonal](test/benchmarks/reports/cbs-zero-diagonal-20261004/README.md).

Le contrôle numérique compare les déclarations complètes plutôt que leur
formatage : 181 en-têtes aux tokens identiques, baseline de 168 déclarations
extraite de la copie non formatée, 16 régressions et deux contrats intégrés
conformes. Outillage Linux : 135 exécutés, trois ignorés ; Windows refusé
sur 11 tests d'infrastructure faute de Ninja local.
Le lot projection passe 375/375 contrats fonctionnels Linux et, dans une campagne
distincte, 21/21 contrats de benchmark ; Java FFM/publication passent également.
[Campagnes et périmètre](test/benchmarks/reports/motion-continuous-projection-20261002/README.md).
Le lot de contrats CBS compare huit catalogues physiques : 41 métriques exactes
conservées, huit rondes et contrôles de référence conformes au garde 10 % / 5 ms
(médiane native +4,27 %, dispersion visible). Studio final passe 6/6 isolé ; le
rejeu à deux workers conserve 5/6 et le timeout Volume à 240,02 s.
[Mesures, sorties et refus](test/benchmarks/reports/cbs-conflict-contract-20261003/README.md).
Depuis, le scope à deux workers passe 6/6 avec le seul rejeu Volume `RUN_SERIAL`
(176 s) ; commandes, quotas et délai 240 s identiques. Les autres tests gardent
leurs workers parallèles. Cela qualifie cet ordonnancement, sans prouver un
temps universel ni corriger les anomalies d'horloge historiques.
[Isolation et métadonnées comparées](test/benchmarks/reports/studio-volume-isolation-20261003/README.md).
La phase temporelle CBS conserve ensuite 41 métriques exactes, avec médiane
native +2,09 % et contrôles conformes au même garde. Les 26 logs bruts de chacun
des deux comparatifs sont comparés en pleine largeur indépendamment du parseur
générique. Celui-ci conserve déjà le texte des métriques fonctionnelles : leur
égalité, dont le digest numérique, est exacte. Seul le garde numérique de
ressources les convertissait en flottants et perdait les hausses au-delà de 2^53.
[Vérification exacte et phase actuelle](test/benchmarks/reports/cbs-time-domain-20261003/README.md).
Le garde de ressources est désormais décimal exact : 18 refus manquants
reproduits avant, puis 145 tests recensés / 142 exécutés / trois ignorés
conformes et 52 logs CBS rejoués. Seul ce défaut est corrigé ; validation des
timings et limites historiques restent identiques.
[Correction, source et rejeu](test/benchmarks/reports/resource-integer-guard-20261003/README.md).
Le comparatif antérieur s'arrête sur sa référence à 369/373 (ancien contrôle
numérique, deux replays Recast, escalier retour) ; aucune mesure comparée
du candidat n'est qualifiée. Son résultat 20/21, streaming
`query_total_ms=363.485` au-dessus du plafond inchangé de 320 ms, reste conservé.
[Entrées et refus historiques](test/benchmarks/reports/numeric-default-format-20261002/README.md).

Les lanceurs de formatage excluent les sources archivées dans les rapports :
découverte Linux/Windows identique, seules six preuves retirées de la sélection.
[Contrôle](test/benchmarks/reports/format-evidence-ownership-20261002/README.md).

Isolation des 21 benchmarks et remplacement atomique des rapports corrigés ;
la cause des variations historiques n'est pas établie. Des binaires identiques
ont dépassé les gardes (`world-state`, `bounded-wall-pressure-64`, streaming
320 ms). Les passages plus récents ne transforment pas ces refus en succès.
Une divergence d'environ 9 % des horloges Windows/WSL a été observée hors moteur :
ne pas soustraire CPU/écoulé pour attribuer une attente ni appliquer une correction empirique.

Linux ARM64 a conservé 137/140 dans le lot spatial : attente `clock_nanosleep`,
compteurs scheduler, timeout headless/Python. La reprise globale du 3 octobre
qualifie b89937cf sur Linux x86_64 Clang 22 Release : 379/379 fonctionnels,
21/21 benchmarks dans le même CTest, 142 tests d'outillage exécutés / trois
ignorés et Java/publication locale. Les 396 anciens tests sont conservés,
timeouts identiques ; scheduler, headless, post-traitement et saut Studio passent.
Cette configuration est qualifiée, sans établir la cause de l'ancien refus
ARM64 ni des variations d'horloge. Les quatre catalogues Studio archivés
conservent leurs statuts, sélections et coûts ; préparation +24 octets par route
et sept contrôles de moins sur l'aller à 12 face à Windows restent à expliquer.
Une substitution isolée de l'objet CBS 859b4569 reproduit exactement toutes les
métriques actuelles : écarts antérieurs aux deux dernières captures, pas une
régression de celles-ci ni une qualification complète interplateformes.
Qualifier environnement/horloge, conserver refus et contrôles ; pas de relances
jusqu'au vert. `inconclusive` reste bloquant.
[Rejeu complet, sources et contre-exemples](test/benchmarks/reports/historical-replay-20261003/README.md),
[Horloges](test/benchmarks/reports/stream-diagnostic-20260914/README.md),
[refus Linux](test/benchmarks/reports/spatial-api-20260921/README.md),
[protocole](tools/test/NATIVE_REGRESSION.md).

<a id="tool-001"></a>
## TOOL-001 — Index Codebase Memory heuristique

Le fork local v0.10.8 omet un appel `MovementController::maintainTrajectory` vers
le tracker et associe `std::min` à `RgnAabb::min`. Un essai annonce 53 230 nœuds /
233 213 arêtes puis zéro projet ; nouvelle indexation : `Pipeline failed`.
Reproduire disponibilité et résolution ; confirmer toute relation avec sources,
`rg` et outils compilateur. L'index annoncé ne certifie ni absence d'appel ni
absence de duplication. Cet outil optionnel ne bloque pas le build.
[Installation, reproduction et limites](tools/codebase-memory-mcp/README.md).
