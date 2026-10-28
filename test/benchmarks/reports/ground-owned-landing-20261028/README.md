# Refus de réception après remplacement Ground possédé par Engine

KIN-001 / ARCH-001 / REG-002, base `a02b8225`, 28 octobre 2026.

Le remplacement `NavigationEngine::replaceGround` arme une invalidation que la
reconstruction directe du provider ne déclenche pas. Le nouveau test reproduit
un refus `failed/noPath` correctement renvoyé au tick de réception, mais masqué
par `status()` en attente de replanification. L'intention d'invalidation restait
armée alors que la session avait refusé la réception physique.

La façade consomme maintenant le refus terminal avant de décider d'une nouvelle
requête. Elle retire l'ancienne intention de récupération ; la politique existante
pour une source périmée reste active après une réception physiquement valide.
Les décisions de requête observée et de destination après exécution sont des
helpers synchrones du propriétaire Engine, sous son verrou existant. Aucun
second contrôleur, algorithme ou état d'autorité n'est ajouté.

## Périmètre de la matrice

Les deux adaptateurs utilisent la même fixture et les mêmes contrôles : provider
emprunté reconstruit directement et région possédée par Engine remplacée en
conservant son handle. Chaque adaptateur couvre 144 situations dans cinq catégories :
24 constructions refusées avec arrivée au repos, 24 publications en vol, 24 après
acquittement, 24 mauvais planchers et 48 supports courants inconnus/non supportés.
Trois échelles, deux translations, deux orientations et deux sens. Les 72 refus
physiques par adaptateur vérifient aussi le statut et un tick ordinaire ultérieur,
sans commande ni changement de requête. Les anciennes 120 situations restent
sélectionnées séparément.

L'intention reste la destination native ; le candidat est le MotionPlan existant ;
le certificat distingue support retenu et fraîcheur de publication. La session
admet le contact avant la reprise ; l'hôte possède le vol et rapporte son impact.
Le remplacement ne renouvelle ni l'action, ni son horloge, ni ses extrémités.
Une construction refusée laisse l'ancienne publication exploitable. L'adaptateur
Engine vérifie son handle stable ; il n'invente pas une révision publique absente.

## Validation ciblée

Windows et Linux : **6/6 contrats ciblés passent** après la correction et
l’extraction (2,23 s et 2,11 s pour les étapes CTest, plafonds inchangés).
Format, revue stricte et cognitive des trois fichiers C++ passent. Le contrôle
Memcheck du seul nouvel adaptateur possédé passe : 1 062 996 allocations
et libérations, zéro octet restant et zéro erreur, sans suppression.
Cela ne borne ni le pic mémoire ni la physique hôte arbitraire.

![Situations natives par propriétaire et OS](metrics.png)

Les colonnes rapportent les situations passantes de chaque adaptateur/OS ;
les nombres proviennent des sorties XML natives, sans simulation Python.
Seuls les trois contrats Ground et les trois consommateurs directs Engine sont
sélectionnés. Aucun Java, Studio, Recast ou benchmark extérieur à cette transition
d'état. Le rouge initial est conservé. La première validation Linux a passé, mais
son rapport complet et les logs de la première revue ont disparu de `/tmp`
avant copie ; les statuts observés et le `LastTest.log` initial sont retenus,
sans les présenter comme reçus complets. La validation finale et la revue
copient leurs fichiers dans le même appel WSL après fermeture des writers.
Le premier diagnostic cognitif (34 > 25) et l’import direct manquant sont
consignés ; les contrôles finaux passent sans désactivation de règle.

```sh
python tools/test/development.py --scope ground-landing-publication --scope engine-execution-recovery --build build/Windows/editor --jobs 2 --path native/src/engine/navigation_engine_agents.cpp --path native/tests/ground_jump_publication_tests.cpp --path native/tests/include/rgn_test/ground_jump/fixture.h --path native/tests/CMakeLists.txt --path tools/test/development.json
python test/benchmarks/reports/ground-owned-landing-20261028/verify.py --check-source
```

Même arbre Linux configuré réutilisé, aucun SDK/source copié. La régénération
initiale a pris l'essentiel des 641,61 s du build ; le build final incrémental
prend 66,49 s, avec un seul objet SDK recompilé. Ces temps ne mesurent pas
une optimisation du moteur. Ni configuration publique ni ABI modifiée.

## Limites et suite

Publication monolithique de la même géométrie, corps radial de rayon positif et
hauteur, vol analytique et observation de contact hôtes. Aucun obstacle physique
nouveau, corps non sphérique ou modèle piloté qualifié. Les notifications
indépendantes après un refus terminal et l'interruption d'action avec invalidation
armée restent à vérifier. La récupération stale est observée au tick de transfert,
sans prétendre qualifier sa nouvelle recherche ni ses crédits cumulatifs.

`replaceGround` existe en C++ mais n'a pas de transport C/Java correspondant.
Cette matrice ne peut donc pas être annoncée comme qualifiée sur ces ports ;
fermer cette dette avant de les requalifier, puis reprendre les mutations physiques.
127/222 cases cochées, 95 ouvertes et 11 tickets actifs ; aucune clôture globale.
