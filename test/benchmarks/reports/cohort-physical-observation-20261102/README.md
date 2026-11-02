# Observations physiques cohérentes d’une cohorte

Sous ARCH-001/KIN-001, depuis `c167d0685`, le contrat statique
`PhysicsCohortObservationSource` et son noyau capture/validation vivent dans
`physics/observation/cohort.h`. L’adaptateur Jolt partage sa primitive de champs
avec le Context individuel, via deux ports : actuation seule, puis observation
complète d’un corps. Le port individuel conserve son optional et les faits non
finis réels ; il ne lit pas pose/activité ou metadata de cohorte inutilement.

Les quatre conversions Z-up/Y-up existantes sont déplacées inchangées dans
`jolt_coordinates.h`. Le Context conserve son état, son autorité et sa durée de
vie ; aucun nouvel état retenu de production, défaut ou mode public.

## Contrat de lecture et de validité

La cohorte porte des clés backend strictement ordonnées, position/activité et
actuation réelle : vitesse, gravité, facteur, amortissement, inverse de masse,
plafond, masse/accélération choisies et force accumulée. L’identité épinglée
inclut la scène ; les clés numériques n’accordent aucun accès à une autre scène.
L’epoch est vérifiée avant/après tous les corps. La revalidation relit aussi les
entrées d’actionnement, pour détecter leurs changements sans version backend.
La position est celle de l’origine physique du corps en repère Lab Z-up ;
l’offset d’ancrage natif et l’orientation restent des contrats distincts.

Un crédit cumulé précède chaque appel, refus et exception compris. La sortie
est un staging privé caller ; un refus/throw peut y laisser des faits partiels,
mais aucun metadata/count de cohorte utilisable. Pas de World Update, retry,
renouvellement d’instant ou remboursement. L’instant fini est déclaré par l’hôte,
qui sérialise accès/configuration ; ce port ne mesure pas son temps externe.

Les observations capturées sont finies et cohérentes sous ces hypothèses. Elles
ne certifient ni une trajectoire, ni la cohérence d’un cache de publication natif,
ni une autorisation de mouvement. Le binding/lifetime hôte reste explicite.

## Qualification ciblée

**90 cas scriptés par OS**, cinq catégories, deux adaptateurs substituables,
trois échelles et cohortes de1/3/6 corps. Couverture : capture/revalidation,
entrée/stockage invalides, clés dupliquées/faits non finis/refus typé, mutation
d’epoch/exception originale, puis temps/entrée d’actionnement/quota périmés.
Les refus ne publient pas de préfixe valide et n’invoquent pas la source quand
l’admission les précède.

**120 cas Jolt par OS**, cinq catégories et24 variantes géométriques chacune,
trois agents dans le même solveur. Capture/revalidation laissent les octets
sérialisés, pose/temps/callbacks et epoch inchangés. Une force ajoutée au corps
secondaire invalide toute la cohorte avant query, malgré poses/vitesses égales ;
la nouvelle lecture explicite conserve cette force. Le changement de permission
de sommeil refuse également sans Update. Masse/accélération de binding, clock,
rôle statique non supporté, budget épuisé et autre identité sont vérifiés.
La matrice consomme432 crédits de lecture/validation, zéro Update supplémentaire.

Quinze seuls CTests directs par OS avant/après : scènes partagées, branche,
cohortes historiques et quatre propriétaires directs d’actuation. Les anciennes
données restent exactes hors deux mesures CPU dans19 JSON d’admission ; valeurs
brutes retenues, aucun seuil relâché ou gain CPU annoncé. Les120 captures fermées
et3 840 frames détachées précédentes restent actives. Aucun test Java/Studio ou
benchmark extérieur sans rapport.

Dix-huit revues strictes/cognitives qualifiées, neuf formats. Les diagnostics
initiaux d’includes et de copies de tokens sont conservés. La revue des
consommateurs a aussi séparé le port individuel minimal du port de corps complet,
sur une même primitive. Les quinze contrats sont rejoués après ce changement.
Builds/configurations réutilisés, vrais rebuilds et sources/empreintes conservés.

## Architecture et limites

Le parent possède stockage, attempt ledger, binding et publication. Le contrat
et ses valeurs n’ajoutent pas de bus ou de propriétaire de mouvement. La lecture
seule est substituable ; l’adaptateur ne cache pas une requête de navigation.
Le backend Jolt accepte ici les corps rigides dynamiques ; ses rôles statiques/
kinématiques ne deviennent pas des acteurs contrôlés par ce nouveau port.

Pour N corps : O(N) orchestration, O(1) auxiliaire et N slots caller ; pas de
tri/registre/allocation caché. Queries/locks/callbacks, token refcounts et
réclamation gardent leurs coûts propres. Les ports Jolt ont un coût local fixe,
sans borne CPU/RSS nouvelle. Ordre des bindings et configuration stables pendant
un appel, accès sérialisé : pas de qualification concurrente ou réentrante.

Suite : composer le propriétaire de capture et les bindings de cohorte avec ce
read-set avant admission native collective ; puis parcours complets, autres
perturbations et parités C/Java/Studio. La branche reste mono-agent et conserve
`unsupportedSource`. ARCH-001/KIN-001/PLAN-001 ouverts ;128/222 et11 tickets.

## Preuves

![Lectures et refus mesurés](observations.png)

Légende : cas réels par catégorie, crédits d’opérations et lectures de corps
comptés par les adapters ; aucune de ces sondes n’avance la physique. Figure
produite depuis les sorties natives avec `tools/visualization`, puis inspectée.
Commandes, sources, premières revues refusées et passages corrigés sont dans
`evidence.tar.xz`, indexés par `archive.json`. Scratch borné à16 MiB, vérifié puis
retiré ; arbres/SDKs/références actifs conservés. `storage.json` conserve la portée
du constat final. Vérifier sans rebuild : `python verify.py`.
