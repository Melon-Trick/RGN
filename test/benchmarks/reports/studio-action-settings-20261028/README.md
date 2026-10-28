# Studio : réglages d’action possédés par l’acteur

KIN-001 / ARCH-001 / REG-002, base d65f2f33, 28 octobre 2026.

Six valeurs héritées ont leur propriétaire ActorActionSettings et leurs défauts
runtime.studioActions dans le schéma commun : délai, gravité d’arc Z-up, intervalle
de vérification, points par action, points du plan et dégagement du bord.
La tolérance du contrôleur existant est conservée sans clamp à 0,025 ; la vitesse
d’approche vient du profil public positif, sans plancher caché à 0,1.
Aucun défaut augmenté, nouveau mode ou algorithme ajouté. Le plafond d’action
14401 compte l’origine et 14400 intervalles ; il remplace le plafond implicite
d’intervalles, sans désactiver la vérification lorsque le quota vaut zéro.

ActorDefinition porte l’intention/configuration ; ActionSession prépare son
catalogue et le plan privés ; ActionTrajectory prépare l’enveloppe hôte puis
réutilise makeActionTrajectory pour la courbe native. Le préflight contrôle les
segments échantillonnés avec BodyAudit. Runner et l’admission des continuations
conservent la provenance/configuration canonique ; le service natif garde le
cycle de vie, l’acquittement et l’autorité. Le panneau emprunte les valeurs et
publie l’invalidation via Application::changed. Aucun deuxième Engine ou bus.

Les refus de ressources ont une cause typée RunFailureKind::actionBudget,
conservée depuis la préparation des liens, sans catalogue partiel transformé
en faux no-path. Une direction géométriquement impossible reste optionnelle.
maximumPlanPoints compte une fois les échantillons de chaque action choisie,
pas les copies du preview, les courbes natives, les temporaires ou le RSS.
Les débits de travail interopérations restent une dette distincte.

Les clés appartiennent au catalogue actor_actions, partagé en lecture/écriture.
Les scènes de schéma 11 conservent les six choix ; le schéma 10 reste lisible
avec omission par défaut. L’ancien lecteur local identifié par empreinte accepte
l’entrée 10 et refuse 11. Son code de sortie 1 à zéro pas sur la scène 10 prouve
l’acceptation du format, pas une arrivée. La provenance de son build exact n’est
pas reconstruite : on conserve empreinte, commande, entrées et sorties observées.

Cinq catégories de contrats : persistance/validation, gravité sur trois échelles,
échantillonnage et frontières de points, budget/délai sur deux sens, tolérance et
dégagement du guide. Les six arrivées configurées sont deux délais suffisants et
quatre tolérances ; les trois dégagements ne sont que des guides préparés.
Quatre parcours historiques complets passent, dont trois actions sur les îlots ;
les 1709 points des guides par défaut sont identiques à la référence Windows
capturée avant migration. Les tests réservés et modèles sont les consommateurs
directs, pas une campagne complète Studio.

Windows : neuf seuls CTests passent, dont la saisie réelle de délai et de points
ImGui, invalidation de la scène et autre acteur intact. Linux headless : huit seuls
CTests passent.
Java : compileJava seulement pour le fichier de constantes ; aucun main FFM.
Neuf tests du catalogue de scopes passent. Dix unités strictes sont revues dans
leur périmètre, hors headers transitifs non modifiés. Les étapes d’enveloppe et
le constructeur du catalogue sont sous le seuil cognitif 25 (47 et 44 à la base).
Step reste à 30, schedule à 68 ; le panneau passe de 41 à 42 avec son seul appel
conditionnel. La revue élargie conserve aussi les diagnostics observation/Runner
hors lot. Ces refus de revue sont conservés et ne sont pas annoncés verts.

Mémoire du codec : 10 558 allocations/libérations, zéro erreur et zéro octet
restant. L'essai complet s'arrête sur une instruction Jolt non reconnue par
LibVEX 3.22 (SIGILL 132) ; son journal reste conservé comme inconclusif. Les blocs
encore vivants lors de cet arrêt ne qualifient ni une fuite normalement terminée,
ni un passage du contrôle complet. Aucun SDK/toolchain reconstruit pour le masquer.
Les quatre bibliothèques natives C++/C Windows/Linux restent identiques à la base.
Les rapports conservent physics=not_simulated et verdict=unverified ; aucune
qualification des contacts, du jerk continu, de tous les corps ou des mutations
physiques. L’accès projeté dérivé des cellules et les autres préréglages Studio
restent à examiner dans leurs contrats ; ne pas déclarer tout hard coding éliminé.

Les scopes studio-action-settings et studio-action-controls rendent ce retour
rejouable sans campagne native, CBS ou benchmarks sans lien. Le second requiert
le build graphique Windows ; n/a GUI Linux indique le build headless.

Une régression rouge conservée montre qu'un lien inaccessible examiné après un
budget épuisé pouvait écraser son diagnostic. Le catalogue refusé cesse désormais
d'offrir des liens ; six cas (deux sens, trois plafonds insuffisants) conservent
la source du budget, sans renouveler le travail dépensé.

![Contrats mesurés dans le périmètre des réglages](metrics.png)

Chaque cellule compte les cas annoncés par les sorties natives, pas des mondes
tous qualifiés. Les 17 refus de budget comprennent neuf frontières d'action,
deux plafonds de plan et six préparations de liens. `n/a` signifie GUI absente du
build Linux ; aucun test ignoré n'est compté comme passant.

Les 313 fichiers bruts (65 485 962 octets) sont conservés sans perte dans une
archive xz de 1 457 388 octets. Le ZIP intermédiaire de 8 043 304 octets est
comparé intégralement avant retrait. Les sorties générées et le lecteur de
comparaison sont retirés après vérification : 87 293 410 octets logiques
([reçu de retrait](cleanup.json)). Builds configurés et référence
historique ouverte restent conservés. Aucun gain CPU/RSS global ou nouvelle
qualification Recast n'est déduit de ce lot.

Le [lecteur de preuves est vérifié en LF et CRLF](portability.json), depuis les
octets de l'index Git. Seules les empreintes du texte externe normalisent les
fins de ligne ; PNG et contenu de l'archive restent vérifiés octet par octet.

Rejeu Windows : `python tools/test/development.py --scope studio-action-settings
--scope studio-action-controls --build build/Windows/editor --jobs 4 --path tools/editor
--path config/navigation.schema.json --path native/include/rgn/configuration_defaults.h
--path native/include/rgn/navigation/configuration/navigation_defaults.h
--path bindings/java/src/main/java/fr/vriege/rgn/internal/configuration/NavigationDefaults.java
--path tools/test/development.json`. Sous Linux headless, sélectionner seulement
`studio-action-settings` et réutiliser son build existant. Les reçus gardent la
sélection et les outils du cache. Vérification conservée :
`python test/benchmarks/reports/studio-action-settings-20261028/verify.py --check-source`.

127/222 cases cochées, 95 ouvertes, 11 tickets actifs. Aucun ticket composite clos.
