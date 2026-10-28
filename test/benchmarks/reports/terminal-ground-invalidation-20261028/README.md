# Une notification de monde ne renouvelle pas une exécution terminale

KIN-001 / ARCH-001 / REG-002, base `3551d46a`, 28 octobre 2026.
Windows et Linux : **9/9 tests ciblés passent** ; tous les reçus finaux sont
retenus avant intégration (étapes CTest 4,16 s et 3,61 s, plafonds inchangés).

La notification consultait encore une ancienne route après un refus physique,
puis armait une nouvelle tentative. L'interruption physique pouvait aussi laisser
armée l'invalidation reçue pendant son freinage. Le même contrat privé
`ServicePlanning::requiresExplicitRequest` décide maintenant ces deux frontières :
refus terminal/interruption exigent une nouvelle commande ; une source périmée
après réception valide conserve sa récupération documentée. L'invalidation d'une
requête explicite déjà acceptée et non publiée conserve son protocole existant.

Le prédicat lit uniquement état et cause typés. L'invalidation consulte l'état
et le chemin sous le verrou de requête, sans copie du stockage ni des diagnostics.
La façade retire une intention antérieure devenue interdite avant de publier
le statut. Aucun algorithme, mode, réglage public ou ABI ajouté. La destination
reste l'intention ; MotionPlan et ses sources portent candidat/certificat ; la
session et la façade consomment l'admission avant reprise. L'hôte/modèle reste
l'unique propriétaire de l'intégration physique.

## Régressions retenues

Deux adaptateurs Ground : provider emprunté et région monolithique possédée.
240 situations chacun, cinq catégories de 48 : support inconnu, non supporté,
mauvais plancher, cancellation et échec hôte. Trois échelles, deux translations,
orientations et sens ; avec/sans invalidation antérieure, puis notification après
l'état terminal. Les régressions valides passent de **48/240 à 240/240 par
adaptateur sous Windows** ; cancellation était le contrôle positif. Elles
vérifient statut, tick suivant, identités, absence de requête/commande nouvelle et
préservation de l'observation physique. Cancellation et échec sont observés en
vol à vitesse non nulle ; aucun freinage ou arrêt hôte n'est inventé. Une nouvelle
commande explicite reçoit une nouvelle identité, sans promettre une route Ground
faisable depuis la pose aérienne.

La cancellation Engine conserve le résultat de la dernière recherche réussie ;
son état d'exécution est `cancelled`. L'interruption physique modèle a son propre
résultat `cancelled`. L'acquittement hôte `interrupted` reste refusé. Le premier
essai qui l'employait est conservé comme erreur de fixture, sans changer ce
protocole pour le rendre passant.

Le consommateur modèle existant ajoute huit parcours : interruption/échec,
notification avant/après l'état terminal et deux sens. Ils utilisent freinage,
repos complet observé, proposition et acquittement modèle existants. Les dix
anciens parcours sont conservés ; les quatorze parcours positifs des dix-huit
terminent après récupération explicitement demandée. Les quatre négatifs
conservent observation perturbée ou cancellation en attente. Aucun remplacement
hôte instantané, aucune interruption mobile accordée.

CTest tronque à 1 024 octets les sorties passantes dans son JUnit. Les deux
`LastTest.log` complets des mêmes runs sont retenus pour compter les parcours
modèle ; aucune sortie manquante n’est reconstruite ni plafond modifié.

Les matrices antérieures restent sélectionnées : 144 publications par adaptateur
et 120 résultats de saut historiques. Seuls neuf CTests Ground/Engine directs
sont concernés ; aucune campagne Java, Studio ou benchmark sans rapport.

![Régressions natives avant/après notification](metrics.png)

P = provider emprunté ; E = région Engine. Les deux adaptateurs ont les mêmes
résultats rouges Windows, conservés séparément. « Inconnu » désigne le support
physique courant. Aucun rouge Linux n'est déduit du rouge Windows.

Memcheck ciblé : Ground possédé 1 193 757 allocations/libérations ; modèle
36 373. Zéro erreur, zéro octet restant et aucune suppression dans les deux cas.
Ces totaux ne sont pas des pics mémoire ni des budgets de production.

## Structure et revue

La régénération initiale a refusé les 608 lignes de la façade du lot précédent.
Son build incrémental n'avait pas revérifié ce garde après extraction. La
projection pure `requestFrame` rejoint le convertisseur de trames existant,
sans nouveau fichier de production ni relèvement du plafond de 600. La
reproduction rouge valide ce déplacement avant toute correction de permission.
Les prérequis d'import du port privé sont maintenant explicites et l'assertion
sur le certificat retenu contrôle aussi son prérequis non nul.

Neuf fichiers passent la revue stricte et le format. Le contrôle cognitif passe
pour sept fichiers ; deux fonctions héritées restent refusées : publication
d'obstacle temporaire `replace` à 30 et fixture modèle `replay` à 66, seuil 25.
Leurs sources de base donnent les mêmes valeurs ; aucun diagnostic n'est
transformé en passage ni règle désactivée. Dettes conservées sous ARCH-001.

```sh
python tools/test/development.py --scope ground-landing-publication --scope engine-execution-recovery --build build/Windows/editor --jobs 2 --path native/src/engine --path native/internal/rgn/engine/navigation_engine_frame.h --path native/internal/rgn/engine/session/service_planning.h --path native/tests/ground_jump_publication_tests.cpp --path native/tests/engine_driven_interruption_tests.cpp --path native/tests/include/rgn_test/ground_jump/fixture.h --path native/tests/CMakeLists.txt --path tools/test/development.json
python test/benchmarks/reports/terminal-ground-invalidation-20261028/verify.py --check-source
```

Arbres configurés réutilisés, sans nouvelle copie SDK/source complète. Les sources
unitaires rouges/de base sont retenues pour la reproduction. Rapports WSL écrits
dans `/tmp`, puis copiés dans le même processus après fermeture des writers.
La régénération prend l'essentiel des 657,55 s du build Linux ; aucun gain CPU
ou pic mémoire global n'est déduit de ces temps de compilation.

## Limites et suite

Monde physique inchangé : notifications ou publications monolithiques de même
géométrie, empreinte radiale/hauteur Ground et fixture Volume pour le modèle.
Pas de collision physique arbitraire, corps non sphérique, jerk continu ou
modèle Ground universel qualifié. Aucun gain CPU ou borne de pic mémoire déduit.
`replaceGround` manque encore dans les transports C/Java ; fermer cette dette
avant le port de la matrice, puis reprendre les mutations physiques de KIN-001.
Les historiques de fidélité refusée restent ouverts sous REG-002.
127/222 cases cochées, 95 ouvertes, 11 tickets actifs : aucune clôture composite.
