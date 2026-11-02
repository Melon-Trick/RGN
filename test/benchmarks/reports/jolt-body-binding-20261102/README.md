# Bindings corporels séparés de l’environnement Jolt

Sous ARCH-001/KIN-001, depuis `915cebeb0`, le propriétaire privé embarqué
`JoltPhysicsContext::BodyBindings` possède réglages d’agent, identifiants des
trois rôles legacy et compteurs de contact. Ses méthodes lisent l’observation
et l’actuation sur le backend emprunté, ou enregistrent les faits de contact.
La scène garde environnement, solveur, ressources et validité de source.
Le Context compose les deux, conserve son cache `PhysicsState` historique et
son listener stable ; les consommateurs World/branche gardent leurs contrats.

Les réglages sont installés depuis les entrées admises avant initialisation ;
aucun nouveau choix, défaut ou plafond. Le backend n’est ni copié ni possédé par
le binding. La registration du parent et le lease de scène gardent leurs durées
de vie ; la fermeture des corps précède la destruction du backend. Aucun nouvel
objet heap, body, thread, PIMPL, registre ou autorité physique.

La branche capture une valeur plate **possédée**, au format compact historique ;
elle réinstalle environnement et réglages dans son worker admis. Les captures
ne deviennent pas des emprunts vers les champs séparés. Le helper de test lit
une copie possédée et édite les champs par références bornées au callback :
invalidation avant écritures et mutations en place, même si le callback lève.
Aucun chemin de copie/commit qui annulerait ces mutations n’est ajouté.

## Validation ciblée

Dix seuls CTests Lab par OS avant/après : agent/body, observation, admission,
Ground, branche et cinq catégories de cohortes physiques. Puis seule branche
par OS après réparation des includes directs du helper. Douze revues source
strictes/cognitives qualifiées pour les six fichiers ; six formats vérifiés.
La revue initiale refusait quatre includes manquants du helper : preuve conservée,
deux seules revues de ce header rejouées, sans masquer l’échec initial.

| Mesure | Windows avant/après | Linux avant/après |
| --- | ---: | ---: |
| Taille du Context | 1408/1408 octets | 1568/1568 octets |
| Alignement | 16/16 | 16/16 |
| Pas réels des cohortes | 17625/17625 | 17625/17625 |

Les13 752 lignes historiques restent identiques par OS hors deux seules mesures
CPU dans19 JSON d’admission (`initial_query_milliseconds`,
`wall_clock_milliseconds`). Valeurs CPU brutes retenues, autres champs et refus
comparés exactement ; aucun seuil changé ni gain CPU annoncé. Trente cohortes
gardent180 jambes,108 clôtures et17 625 pas par OS, dans des Worlds indépendants.
Les cinq familles de sources de branche, les restaurations détachées, erreurs,
exceptions et refus de source/quota restent rejoués. Le contrat de branche final
garde exactement la sortie du premier passage après extraction.

Les sources et commandes de chaque phase sont conservées ; rebuild réel des
unités Context/branche, puis du seul consommateur du helper réparé. Les cinq
autres fichiers et le corps du helper sont identiques entre ces deux phases.
Aucun test Java, Studio ou benchmark extérieur n’est lancé pour ce déplacement
privé à comportement conservé. Aucun SDK, build ou worktree supplémentaire.

## Architecture et limites

Responsabilités : la scène possède ressources/environnement, le binding les faits
corporels, le Context leur composition et le protocole `PhysicsContext`, la branche
son candidat fermé. Admission, certificat de source et autorité d’exécution ne
changent pas ; les événements/résultats synchrones existants restent propriétaires.
Le contrat statique de pas et les interfaces World/branche restent la frontière
substituable. Aucun dispatch algorithmique ou interface par champ n’est ajouté.

Lectures/scalarisation et délégations ont un stockage auxiliaire O(1) ; le nombre
de rôles legacy est fixe. Copie d’entrée, pin de Terrain, locks Jolt et callbacks
gardent leurs coûts antérieurs ; aucune amélioration asymptotique ou CPU revendiquée.
La quote conserve sizeof(Context), les objets backend, l’identité et l’arène.
Pools Jolt, géométrie retenue, piles/RSS et overhead d’allocation/contrôle restent
hors de cette borne ; aucun nouveau budget global n’est affirmé.

Le binding décrit toujours un agent et ses rôles d’environnement, pas un registre
multi-acteurs. Les corps supplémentaires restent refusés par capture. Le vrai pas
et les contacts entre corps d’une même scène, les perturbations actives et les
parités publiques restent ouverts. Aucun mode public/SDK ou modèle de contact
nouveau. Compteurs inchangés :128/222 et11 tickets actifs.

## Preuves

![Empreinte mesurée](layout.png)

Légende : tailles/alignements et pas mesurés avant/après dans le même build de
chaque OS ; aucune comparaison de taille entre ABI. Figure produite avec
`tools/visualization` et inspectée. Commandes, snapshots, revue initiale refusée,
passages corrigés et comparaisons sont dans `evidence.tar.xz`, indexés par
`archive.json`. `storage.json` conserve plafond et retrait du scratch possédé.

Vérification indépendante, sans extraction ni rebuild : `python verify.py`.
