# Propriétaire embarqué de scène Jolt

Sous ARCH-001/KIN-001, depuis `543e9a47d`, `JoltPhysicsContext::Scene` regroupe
le solveur, les filtres, l’arène, les jobs, le lease de worker, le profil de
ressources, les entrées retenues et l’identité/version de source. Le Context
conserve ses rôles corporels, son observation et son listener de contacts.
La scène est embarquée et non déplaçable : aucune allocation de scène, nouveau
PIMPL, body, thread ou autorité supplémentaire.

La registration Jolt reste chez le parent, déclarée avant la scène et détruite
après elle. Le lease du worker reste le dernier membre de scène libéré après
solveur/jobs/arène. Les adresses de filtres/listener, l’ordre de construction,
la fermeture des corps et les joins gardent leur contrat. Le listener emprunté
par le solveur appartient au Context stable ; il ne peut pas être déplacé.

La scène possède initialization/advance et la validité de source. Les méthodes
historiques du Context délèguent ce cycle de vie ; le backend de pas utilise
le même noyau commun, avec le même unique Update et le nombre de collision
steps historique, maintenant nommé et justifié. La branche compose cette scène
via les accès privés existants : mêmes corps/observations capturés, admission
et restauration. Aucun nouvel accès mutable pour les consommateurs.

Les champs remplacés sont retirés du Context ; pas de doublon de solver, source,
profil ou quota. Le helper de test borne toujours les mutations et invalide
avant callback, y compris en cas d’exception. Aucun nouvel Engine ou algorithme.

## Qualification ciblée

Un probe de taille/alignement est ajouté **avant** le déplacement, puis les
dix seuls contrats physiques directs sont joués sur Windows/Linux avant/après :
agent-body, update-observation, physics-admission, ground-physics, physics-branch
et cinq catégories physical-cohort. Les sources finales sont réellement
reconstruites dans les mêmes arbres. Dix revues Clang22 strictes/cognitives et
cinq contrôles de format correspondent à leurs empreintes.

| Mesure | Windows avant/après | Linux avant/après |
| --- | ---: | ---: |
| Taille du Context | 1408/1408 octets | 1568/1568 octets |
| Alignement | 16/16 | 16/16 |
| Pas réels des cohortes existantes | 17625/17625 | 17625/17625 |

La formule de quote garde le même sizeof(Context), les mêmes objets backend,
token et arène ; aucune hausse cachée des crédits/instances/threads. Les plafonds
utilisateur sont intacts. Ces quotes n’incluent toujours pas pools Jolt, géométrie,
piles/RSS ou overhead de contrôle/allocation : aucune borne nouvelle revendiquée.

Les13 752 lignes de référence incluent le nouveau seul probe ; elles restent
identiques par OS hors les deux seuls champs CPU `initial_query_milliseconds`
et `wall_clock_milliseconds` dans19 JSON d’admission. Écarts CPU bruts retenus,
tous les autres faits comparés sans exclusion ; aucun seuil relâché, gain CPU
ou amélioration algorithmique annoncé. Les30 cohortes gardent180 jambes,
17 625 vrais pas et108 clôtures par OS, dans leurs Worlds indépendants.
Les cinq familles de sources physiques existantes, erreurs après Update,
exceptions, refus de version/quota et ressources restent rejouées.

Le premier script de déplacement a aussi remplacé `physics` dans quatre chemins
d’include de deux fichiers : build refusé avant tests. Les snapshots et logs
initiaux sont conservés ; seuls ces chemins sont réparés, puis le même build
reprend sans nouveau SDK/arbre ou source de validation restaurée hors provenance.
Le passage corrigé et les dix revues sont verts.

## Architecture et limites

La scène porte les ressources/source partagées ; le Context possède encore les
rôles et observations singuliers. Le contrat de pas dépend d’un backend emprunté,
la composition lui fournit le propriétaire ; les consommateurs restent sur les
contrats World/branche, sans connaître la représentation de scène. Le regroupement
préserve les erreurs, budgets, ordre des faits et substituabilité des ports
existants. Il ne crée pas une capacité par héritage ni une interface par champ.

Délégations de source O(1), stockage fixe, aucun nouvel état ou allocation.
Initialization/Update gardent leurs coûts de pools, BVH, contact/jobs, callbacks,
refcounts, locks et réclamation. Le déplacement ne réduit pas leur complexité.
Runtime, travailleurs et géométrie gardent leurs propriétaires et limites.

Les entrées retenues décrivent encore la scène legacy à un agent ; leurs réglages
corporels ne deviennent pas interchangeables entre plusieurs acteurs. La capture
refuse toujours les corps supplémentaires non pris en charge. Suite : séparer
bindings/observations et paramètres corporels de l’environnement, puis qualifier
un vrai pas/contact partagé. Aucun World multi-corps, mode SDK ou API/ABI nouveau ;
perturbations actives et parités publiques restent ouvertes.128/222 et11 tickets
inchangés.

## Preuves

![Empreinte mesurée](layout.png)

Légende : valeurs mesurées avant/après par OS, pas de comparaison de taille entre
ABI. La table utilise `tools/visualization`. Commandes, sources, premier échec,
revues, comparaisons et journaux complets sont dans `evidence.tar.xz`, indexés et
dédupliqués par `archive.json`. Scratch borné16Mio, vérifié avant retrait ; aucun
binaire, SDK ou worktree ajouté. L’absence finale de `/tmp` ne prouve pas sa
rétention historique complète.

```text
python -B test/benchmarks/reports/jolt-scene-owner-20261102/verify.py
```

Les dix sélections et commandes de rejeu exactes sont dans `policy-red.json`,
`cohort.py`, `before-*/command.json` et `repaired-*/command.json` de l’archive.
Réutiliser les builds configurés, sans campagne Java/Studio/CBS/benchmark sans
rapport. Le scope `lab-physical-cohort` reste disponible séparément.
