# Ajustement natif sur une branche physique privée

31 octobre 2026 — ARCH-001/KIN-001, référence `29777d6f`.
Le vrai ajusteur natif consomme maintenant, dans la composition privée Lab,
la réponse d'un worker physique capturé. Son objectif, sa recherche et son
adaptateur stateless restent inchangés. Aucun mode SDK ou port public ajouté.

## Composition et garanties

`physics/motion_driver_rollout.h` satisfait `IMotionDriverRollout` par
`PhysicsMotionDriverRollout`. Il emprunte un `LinearPhysicsBranch` déjà possédé
et admis ; sa durée de vie et le ledger parent dépassent celle de l'adaptateur.
Le concept ajoute à `PhysicsBranchReplay` la description de source fermée.
Jolt et le producteur scripté de test satisfont la même frontière. Pas de
World caché dans un modèle stateless, de création de worker par évaluation,
d'allocation de workspace ou d'état global. Le consommateur natif ne dépend pas de Jolt.

La capability optionnelle `JoltPhysicsBranch::linearSource` dérive ses conditions
des propriétés du corps capturé : orientation identité, trois translations,
aucune vitesse angulaire. Les autres sources refusent explicitement cette
capacité ; la capture générale garde son contrat antérieur. La gravité provient
du backend au moment de capture, distincte du scénario éventuellement ancien.
Le driver n'invente ni moteur/rapport, ni traction/risque à partir des contacts.

La source de fit doit correspondre exactement à cette observation : position,
vitesse, frame, état angulaire/moteur et gravité. Les autres métadonnées de
l'environnement ne pilotent pas Jolt : les propriétés/matériaux réellement
capturés restent propriétaires de cette réponse. Cette liaison concerne une
source **fermée** ; elle ne prouve pas la fraîcheur d'un World vivant ultérieur.
L'hôte devra toujours revalider avant publication. Aucun World source n'est
retenu/restauré/avancé par l'adaptateur ; l'horloge reste celle de la capture.

`VelocityControlMap` est un contrat de calcul en valeurs : sept coefficients
vectoriels obligatoires, copiés et immuables dans l'adaptateur. Leur choix
appartient à l'appelant ; aucune vitesse, pondération ou règle de freinage
cachée. Les coefficients nuls désactivent explicitement les canaux. Les
contrôles sélectionnés donnent une consigne du servo ; la réponse observée
sert au score et au résultat. Elle n'est jamais réinjectée dans un second servo.

Le replay indexé commun partage la même boucle pour séquence stockée et contrôle
maintenu : restart, lecture du contrôle, pas, reçu, arrêt au premier échec.
Les callbacks sont synchrones/non réentrants ; leur exception remonte après
les effets réellement produits. La façade par spans vérifie toujours sa capacité
de sortie avant tout appel. Pour P pas d'horizon : P+1 intégrations tentées,
deux restarts ; le résultat immédiat final exige un restart et une intégration.
Chaque intégration est comptée avant appel, y compris refus/exception. Le compteur
ne déborde pas et le ledger parent ne se réinitialise pas entre candidats.
`PhysicsRolloutError` conserve refus d'admission et dernier reçu physique,
y compris update terminé en erreur. Aucun remboursement/retry implicite.

Temps O(P), mémoire auxiliaire O(1), hors restauration/Jolt/locks et leurs
allocations, callbacks, diagnostics d'exception et libérations. Aucune amélioration CPU revendiquée.
La capture conserve son quota métadonnées/payload ; worker, géométrie/Jolt/RSS,
crédits modèle, itérations solveur et CPU restent des portées distinctes.
L'adaptateur exige un worker déjà admis ; il ne prétend pas résoudre l'admission
globale des ressources. Aucun défaut/plafond public n'est relevé.

SOLID : contrat natif du driver, orchestration de replay commune, calcul de
contrôle en valeurs, source/backend dans leur propriétaire, câblage privé Lab.
Intent conserve choix et limites ; le Candidate est privé, ses faits portent la
source fermée, l'Admission vivante reste à l'hôte, World garde ExecutionAuthority.
Reçus/refus synchrones, sans bus ou autorité supplémentaire.

## Qualification ciblée et limites

Les seuls contrats `lab-physics-branch` et `motion-model-api` sont sélectionnés,
avec leurs arbres configurés. Aucun Java/Studio/Python/Recast ou benchmark général.
Les preuves finales et identités sont dans `qualification.json` et l'archive.
Les deux contrats passent d'abord par OS, puis seul celui de branche est rejoué
après les ajustements de revue. Les neuf lignes historiques de branche et les
38 lignes du modèle, dont 36 traces, sont identiques aux archives authentifiées ;
CSV du modèle identique octet pour octet par OS. Neuf identités natives de
l'ajusteur/contrats/régressions sont inchangées. Aucun nouveau passage global.

![Métriques du raccord privé par OS](outcomes.png)

Le tableau indique les variantes d'horizon/immédiat, les fits suivis de leur
application réelle, les différences observées si la vitesse prévue devient une
seconde consigne, et les octets de métadonnées. Les dix contre-exemples par OS
ne prétendent pas que tout double servo diverge. Le nouveau champ de gravité
réelle porte `sizeof(branch)` de1 328 à1 344 octets ; le quota le réserve par
`sizeof`, payload inchangé, aucun gain mémoire/CPU revendiqué.

Six revues strictes/cognitives passent, cinq sources ont leur format vérifié.
Après qualification, seul le commentaire de coût du replay est précisé : slots
du span distingués du dernier reçu retenu, coûts des callbacks exclus. Remplacement
textuel exact et empreintes avant/après conservés ; aucun token de code changé,
aucun nouveau test natif pour cette seule précision documentaire.
Les premières revues signalent l'opérateur vendor de combinaison de flags,
le destructeur requis, les includes directs de fixture et `driverRefusals`30
au seuil25. Comparaison des bits nommés sans conversion enum, destructeur,
includes directs et séparation des cas terminaux/liaisons réparent ces constats,
sans suppression ni seuil relâché. Le premier harness de revue utilisait encore
les flags Linux précédant la régénération ; les flags finaux portent le répertoire
interne nécessaire. Diagnostics initiaux retenus, aucun build rouge masqué.
Le build Linux initial prend552,88s avec régénération ; les builds suivants
réutilisent le même cache/outillage. Ce n'est pas une mesure CPU contrôlée.

Les anciennes prévisions/captures/refus de branche restent actifs. Les cinq
catégories couvrent 90 variantes d'adaptation horizon/immédiat ; 15 fits sans limites de profil par le
vrai ajusteur sont suivis de l'application unique des contrôles sélectionnés
dans la source réelle. Les contre-exemples du double servo restent mesurés.
Source solveur/observations inchangées pendant le fit, compteurs et mémoire
retenus après échec. Les tests scriptés couvrent ordre, source incompatible,
refus et exception sans retry ; ils ne remplacent pas les parcours physiques.

Ce raccord privé ne publie aucun mouvement SDK et ne qualifie pas un parking,
une réservation ou une route Ground complète. Suite : composition avec le
propriétaire de tentative, admission/fraîcheur source et ressources du worker,
puis parcours individuels/denses/perturbés avant exposition et parités publiques.
Recherche cognitive58 et paramètres manuels World restent des dettes distinctes.
**128/222**, 94 ouverts, 11 tickets actifs ; aucune clôture composite déduite.
Les builds/références restent intacts ; scratch du lot archivé/vérifié puis retiré,
avec statut WSL effectif dans `storage.json`.
