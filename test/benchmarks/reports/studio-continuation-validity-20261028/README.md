# Studio : fraîcheur des observations avant reconstruction et publication

KIN-001 / ARCH-001 / REG-002, base `93fe0b21`, 28 octobre 2026.

## Défaut reproduit et correction commune

Une capture prise avant une action pouvait être réutilisée pendant cette action :
`continuation()` refusait une nouvelle capture, mais `rebuild(document, old)`
acceptait l'ancienne. La nouvelle instance remplaçait l'autorité et restaurait
l'ancienne horloge/pose. Le seul contrat `editor-action-continuation` reproduit
ce défaut sur la base ; le reçu rouge et son entrée reconstructible sont conservés.
Le patch rouge est reconstruit depuis la base et le premier ajout de test ; il
n'est pas présenté comme une image brute capturée du fichier initial.

La correction s'applique aux deux frontières :

- `Runner::rebuild` revalide une capture avant toute annulation ou construction
  lorsqu'il remplace une instance vivante. Une instance vide prépare un candidat.
- `Application::pollJob` revalide la même source avant publication finale.
  La seule révision du document ne suffit pas si l'observation a avancé.

L'admission des acteurs possède maintenant capture, comparaison et restauration
sous un même contrat. La comparaison réutilise l'identité native du mouvement,
contrôle cibles/programme, modèle/actionneurs et révision de route. Cette dernière
est une provenance : elle n'est jamais restaurée dans la nouvelle route.
`RunnerContinuation` lie aussi configuration ordonnée, horloge et révision source.
Une action engagée, un worker de frame/traffic en attente ou une préparation de
cohorte empêche la capture/admission. Un refus conserve l'autorité antérieure,
le mouvement et les compteurs ; il n'autorise aucune relance ou remise au repos.

`SceneJob` conserve une unique capture immuable partagée entre requête et résultat,
indépendamment du préparateur interchangeable. Il attache lui-même la source au
résultat : une stratégie qui l'omet ne contourne pas l'admission. Le contrôle
final lit la capture avant de déplacer le candidat. Le chemin de reset explicite
sans continuation conserve son contrat.

Pour C octets de configuration, N acteurs et T cibles : comparaison O(C+N+T),
O(1) espace auxiliaire, sans allocation/callback/annulation. La capture conserve
ses copies d'observations/cibles/configuration et les références de routing ;
un wrapper partagé fixe est alloué par job, sans seconde copie de ce payload.
La durée de vie va jusqu'au poll/admission et reste bornée à l'unique job détenu.
Ces coûts ne qualifient ni le scratch/RSS global ni le contexte interopérations
encore ouvert. Aucun coût de navigation n'est présenté comme O(1).

## Cinq catégories de read-set et parcours complets

La fixture d'admission conserve 55 mutations indépendantes : mouvement/support
et zéro signé (14), programme (20), provenance de route (2), modèle (11),
actionneurs/compteur de modèle (8). Elle teste états cinématique et modèle,
source inchangée, modification refusée et absence de mutation de la source.

Les quatre parcours historiques (échelle et plateformes, deux sens) refusent une
capture après changement de source, après avance, pendant l'action et après sa
complétion. Les captures fraîches avant/après l'action restent admises ; chaque
parcours atteint son but au repos, avec audits de corps conservés. Les jobs de
scène rejouent aussi leurs quatre continuations Ground/Volume aller/retour et
un préparateur interchangeable qui omet le read-set. Le consommateur modèles
historique conserve ses continuations physiques et refus de géométrie.

Sous Windows, le vrai `Application::pollJob` est exercé sans fenêtre graphique :
deux publications fraîches et deux refus périmés, avec deux sens. Les quatre
parcours poursuivent l'autorité conservée/publiée jusqu'à l'arrivée au repos.
Les autres contrats d'entrée du même exécutable restent exécutés.

Windows : cinq seuls CTests passent et le binaire graphique concerné est
reconstruit. Linux headless : quatre seuls CTests passent, sans GUI. Neuf unités
source/tests passent la revue stricte et cognitive, sans règle désactivée.
La fixture jobs sépare préparation de scène et exécution ; le helper de capture
inline précédent est remplacé par l'unique propriétaire partagé.

Les quatre bibliothèques natives C++/C complètes restent identiques par OS.
ABI 1.140, configurations et algorithmes natifs ne changent pas ; la production
Studio, elle, change son admission. Aucun gain CPU global n'est revendiqué.

Memcheck du seul propriétaire d'observation : 139 allocations/libérations,
zéro erreur et zéro octet restant. Ce contrôle ne mesure pas le RSS global ni
le pic des jobs de reconstruction. Tests : 12,71 s Windows / 10,21 s Linux ;
builds existants réutilisés (152,01 s / 893,98 s, dont régénération Linux),
sans seconde copie du SDK. Aucun timeout ou quota n'est augmenté.
Les 103 fichiers bruts (3 512 672 octets) sont compactés en 507 679 octets puis
retirés après vérification intégrale. Copies temporaires Linux (515 227 octets)
et huit copies de rapports de parcours (1 492 082 octets) retirées également.
Les builds configurés et la référence historique encore nécessaire sont conservés.

![Cas vérifiés dans le périmètre de continuation](metrics.png)

Les nombres désignent les cas dont les assertions ont passé ; `n/a` indique
l'absence de GUI dans le build Linux headless, pas un test ignoré transformé en
passage. Les rapports de parcours sont conservés avec leur verdict physique
inchangé.

## Limites conservées

Cette correction qualifie la fraîcheur du read-set capturé sous les règles de
sérialisation du propriétaire. Elle ne promet pas un transfert d'action active
à chaud : Studio refuse cette continuation, selon son contrat existant.
Aucun algorithme, mode, réglage comportemental, schéma persisté ou API native
C/Java ajouté. Aucun ancien test supprimé ni seuil/budget augmenté.

Les rapports d'action gardent `physics=not_simulated` et `verdict=unverified`,
malgré navigation réussie et balayages Jolt sans échec. Le rail/arc cinématique
avec réception tenue n'est pas une simulation de contact : accélérations/jerks
élevés restent visibles. Corps/modèles supplémentaires, mutations physiques,
contacts et jerk continu restent sous KIN-001. L'identité du rapport historique
reste ouverte sous REG-002. Aucune qualification GUI Linux ou de toutes les
interactions graphiques par le test Windows sans fenêtre.

127/222 cases cochées, 95 ouvertes, 11 tickets actifs. La case composite KIN-001
reste ouverte ; son trou d'admission de captures anciennes est corrigé.

```sh
python tools/test/development.py --scope studio-continuation-validity --scope studio-continuation-publication --build build/Windows/editor --jobs 2 --path tools/editor/src/runner_continuation.cpp --path tools/editor/src/actors/runtime/admission.cpp --path tools/editor/src/jobs --path tools/editor/src/application_jobs.cpp --path tools/editor/include/rgn_editor --path tools/editor/tests/action_continuation_tests.cpp --path tools/editor/tests/actor_admission_tests.cpp --path tools/editor/tests/scene_job_tests.cpp --path tools/editor/tests/input_tests.cpp --path tools/test/development.json
python test/benchmarks/reports/studio-continuation-validity-20261028/verify.py --check-source
```

Sous Linux headless, sélectionner seulement `studio-continuation-validity`.
Les reçus gardent les chemins précis déclarés, leur sélection et les outils du
cache. Aucune suite Java, campagne CBS, benchmark ou validation globale lancée.
