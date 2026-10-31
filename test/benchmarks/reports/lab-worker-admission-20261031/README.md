# Admission des ressources des workers physiques

31 octobre 2026 — ARCH-001/KIN-001, référence `366e8480`.

Le worker privé du Lab est maintenant construit après admission explicite de
ses ressources déclarées. Il réutilise le profil initialisé de la source et
partage son terrain immuable. La branche reçoit un backend vide ; son bind
installe les trois rôles capturés une seule fois. Le chemin qui préparait un
second World complet avant de supprimer ses corps est retiré des consommateurs.

## Contrat et composition

`IPhysicsWorkerAdmission` fournit un bail pour les octets déclarés, une instance
et les threads demandés. `PhysicsWorkerBudget` compose le ledger mémoire partagé
existant avec les deux compteurs sous un même verrou. Tous les plafonds sont
requis ; zéro refuse la ressource concernée. Aucun défaut numérique, reclaim,
clamp, retry ou renouvellement de travail n'est ajouté. La factory vérifie le
bail avant de construire le backend ; un fournisseur substitué ne peut pas
accorder moins que la demande sans provoquer un refus typé.

Le caller choisit explicitement le nombre de threads créés, entre zéro
(exécution sur le caller) et la capacité réelle de la source. La préparation
débite une opération du même `PhysicsBranchWork` avant validation/admission,
y compris en cas de refus ou d'exception. Détruire un backend libère ses
ressources après les jobs/joins, sans rembourser le travail consommé. Le bail
retient son propriétaire et le ledger même si la façade d'admission disparaît.

La source et ses mutations restent sérialisées. Les ressources sont admises
avant l'arena, les jobs, les pools et les corps ; les exceptions de construction
remontent sans retry implicite. Une branche refuse un backend non admis, même
vidé manuellement. Le chemin de préparation historique du World ne peut pas
réinitialiser un worker admis pour contourner son quota de threads.

SOLID : le contrat d'admission appartient à `physics/worker_resources`, la factory
et le profil backend à `JoltPhysicsContext`, la capture/relecture à
`JoltPhysicsBranch`. La composition fournit le provider, le ledger parent et le
choix de threads. Le provider réel, un refus substitué et un bail insuffisant
exercent la frontière consommateur. Aucun registre global, deuxième Engine,
algorithme de navigation ou autorité de mouvement n'est ajouté. Cette admission
de ressources ne remplace ni Certificate de mouvement ni Admission de publication.

Pour T triangles de terrain, la préparation du worker copie un pin immuable
en O(1), avec O(1) stockage propre, au lieu de reconvertir une géométrie O(T)
et de construire un BVH finalement abandonné. Les corps préparés passent de
trois à zéro. Le bind conserve les formes natives déjà capturées. Coûts de
construction backend, pools, arena, threads, callbacks et réclamation exclus ;
aucun gain de temps CPU ou de RSS n'est revendiqué. Les commentaires du code
définissent aussi la portée constante des compteurs et des baux.

## Qualification ciblée

La qualification finale et ses identités sont dans `qualification.json` et
`inputs.json` ; les commandes, journaux et sources sont conservés dans l'archive
indexée. Les seuls cinq CTests Lab directement affectés sont sélectionnés :
`lab-physics-branch`, `lab-agent-body`, `lab-update-observation`,
`lab-physics-admission` et `lab-ground-physics`.
Les cinq passent avant et après sur les deux OS, y compris la version finale
avec le garde de réinitialisation. Les quatorze revues strictes/cognitives et
le format des neuf fichiers C++ passent. Par OS : douze CSV identiques et
92 JSON/57 NDJSON concordants hors les deux métriques CPU déclarées.

![Cinq catégories de contrat](outcomes.png)

Les cinq catégories nouvelles couvrent les limites/refus avant construction,
la durée de vie et la réutilisation explicite, l'admission concurrente,
les prévisions réelles avec zéro/un thread créé, et le refus d'un backend
non admis. Le worker et la capture peuvent partager un unique ledger d'octets.
Les prévisions zéro/un thread égalent le même vrai pas source. Les refus de
travail, de capacité et de bail insuffisant n'allouent aucun backend.

Les anciens résultats stdout sont comparés après séparation des cinq nouvelles
lignes `worker_*`. Tous les CSV et fichiers JSON/NDJSON du périmètre sont
comparés ; seuls les deux champs CPU historiques explicitement nommés dans la
qualification sont exclus des JSON, y compris ceux imprimés sur stdout.
Les autres faits sont comparés exactement. Les 90 variantes physiques,
15 fits et 48 tentatives transactionnelles précédentes restent actifs.
Une opération supplémentaire est désormais imputée à la préparation du worker ;
les assertions de travail l'explicitent sans relever les budgets existants.

La revue conserve les diagnostics initiaux : copies de headers manquantes dans
le harness de référence, includes directs et conversion de taille à expliciter.
Les corrections n'ajoutent aucune suppression et ne relâchent aucun seuil.
Le premier harness CRLF a refusé avant tout build ; son diagnostic est conservé.
Les mêmes arbres et outils configurés sont réutilisés après chaque correction.
Quatre régions de comportement existantes sont comparées au code de référence,
en normalisant seulement blancs/commentaires : création des corps après
initialisation backend, exécution/observation, capture/bind/rejeu/pas de branche
et noyaux génériques de travail/rejeu. Factory, admission et nouveau garde
de réinitialisation sont revus séparément.

## Limites et prochaine action

Le quota d'octets couvre **l'arena et les objets C++ fixes du backend**, pas les
pools dynamiques de Jolt, les formes/géométrie retenues, les piles des threads,
l'overhead d'allocateur ou le RSS. Les threads constituent une dimension séparée.
L'arena reprend sa taille réelle dans la source : `TempAllocatorImpl` appelle
`abort` en cas d'épuisement ; ce lot n'expose donc pas une petite arena arbitraire
en prétendant qu'elle refuserait proprement. Le profil historique de World et
ses plafonds manuels restent une dette explicite sous ARCH-001/KIN-001.

Cette factory est privée au Lab. Le read-set de production, l'acquittement des
effets hôtes, les autres mutations et les parcours complets individuels/denses/
perturbés restent à composer avant exposition. Aucun nouveau mode SDK/C/Java/
Studio, certificat universel de contact, quota CPU ou borne mémoire totale livré.
128/222 cases cochées, 94 ouvertes ; aucun ticket clos.

Le stockage est borné à un scratch de campagne et aux arbres configurés
réutilisés. `archive.json` indexe chaque fichier et ses doublons ; `storage.json`
porte les tailles et le retrait vérifié. Les références actives sont conservées.
