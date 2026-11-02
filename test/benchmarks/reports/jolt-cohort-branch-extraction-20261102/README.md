# Branche collective native : phases, stockage et dynamique séparés

Base `e30c8b2eb`, sous ARCH-001/KIN-001. `JoltCohortBranch` possède désormais
admission mémoire/worker, snapshot, read-set source, phases de prédiction/fit/rejeu
et application unique. L’ancien propriétaire physique contenu dans la fixture
est retiré. `CapturedScene` ne conserve que les frames attendues et leurs
assertions ; son factory délègue aussi les crédits/réservations au noyau natif.

## Contrats et propriétaires

Le protocole statique `JoltCohortDynamicsContract` sépare calcul/observation de
l’orchestration. `JoltCohortDynamics<N>` réutilise les observations et le servo
existants, prépare toutes les forces puis utilise l’unique autorité Context.
Les frames possédées et leur égalité exacte sont partagées dans l’observation
native ; le helper de test ne recopie plus leur lecture ni leur comparaison.
La lecture ordonnée des paires coûte O(N+P), P=N*(N-1)/2, avec stockage de sortie
O(N+P) et O(1) pile propre ; verrous/traversal Jolt restent séparés.

La composition fournit capacité de payload, intervalle et threads explicitement,
sans défaut caché ni nouveau réglage public. La capacité n’est pas retenue après
la capture unique du préfixe. L’intervalle immuable est conservé dans la place
libre d’alignement de l’observateur ; exécution et vérification du callback
utilisent cette même valeur. Aucune copie indépendante de réglage utilisateur.
Les métadonnées du propriétaire de test restent exactement **6 912 octets**
sur les deux OS, avant et après. Aucun budget/default relevé, allocation de
registre ou objet de scène supplémentaire dans les parcours historiques.

Le noyau possède registration Jolt avant les records et le worker, les baux
jusqu’à libération effective, et les crédits cumulés jusqu’à la fin de la
branche. Le callback de rejeu ne peut garder sa source linéaire ; ses résultats
sont des faits possédés. Source et calcul restent sérialisés, le payload et les
bindings immuables après capture. Libérer la mémoire ne rembourse aucun travail.
L’ancien contrat interne d’exception `runtime_error` reste conservé.

Intentions et contrôles viennent du producteur ; calcul sur worker fermé sans
avancement de la source. Le certificat conserve observations, identité/version,
clock déclaré et entrées corporelles. La même admission revalide avant publication
logique et application physique unique. Refus, exception, permission et source
périmée ne créent ni retry, renouvellement ni transfert implicite d’autorité.
Une exception peut suivre des effets physiques ; pas de rollback hôte promis.

Le producteur individuel historique conserve ses capacités de source linéaire
et de sous-rejeu, absentes de ce profil collectif. Les deux réutilisent les mêmes
primitives de corps/recorder, contrat de restauration et services de ressource ;
aucun second Engine ni algorithme de navigation n’est introduit.

## Qualification retenue

Dix seuls CTests directs par OS avant/après sur les arbres existants Windows
MinGW et WSL. Les **24 302 anciennes lignes** sont identiques, hors valeurs des
deux champs CPU racine des19 JSON d’admission. **161 artefacts par OS** comparés :
12 CSV exacts,92 JSON et57 NDJSON hors `metrics.initial_query_milliseconds` et
`metrics.wall_clock_milliseconds`. Valeurs brutes et tous les autres champs
conservés. Trente parcours Volume et trente Ground historiques restent exécutés ;
Ground garde soixante arrivées corporelles et maximum1 276/2 305 crédits.

Trente nouveaux essais natifs à un acteur couvrent cinq catégories, six variantes
chacune : prédiction puis application exacte, A/B/A de fit, quota épuisé,
permission refusée et mutation de source. Crédits exacts7/9/4/6/7 par catégorie ;
six seules applications vivantes, aucune avance pendant le calcul. Tous les
baux reviennent à zéro après libération, crédits conservés. Les cas à trois
acteurs continuent via ce même noyau, y compris phases/quota et scènes partagées.
Cela qualifie ces deux cardinalités et ces profils, pas tout N ou tout monde.

![Noyau partagé, métadonnées inchangées](capture.png)

Le tableau distingue le propriétaire à trois acteurs (méta avant/après) et les
trente essais supplémentaires à un acteur. Aucun gain CPU/RSS général déduit.

Les seize revues stricte/cognitive sont liées aux huit inputs finaux. La première
compilation a conservé les erreurs d’accès à des noms hérités privés ; visibilité,
source de binding et opérations spéciales du borrow sont corrigées. Les quatorze
imports devenus inutiles sont supprimés. Une relance prématurée sans changement
de source est conservée et n’étend pas la qualification. Après les changements
finaux limités aux deux fixtures, seuls les cinq CTests `lab-shared-scene` sont
rejoués ; les cinq autres gardent leurs sources/binaries de production inchangés.
Le vérificateur compose les sorties brutes et vérifie cette provenance.

## Limites, suite et stockage

Pas de nouveau mode/API/ABI public. La composition du driver/fit et de son
admission avec les propriétaires natifs de navigation reste à raccorder avant
les capacités/parités publiques. Profils de source étendus, replan, autres
formations/actions et mondes hôtes arbitraires restent ouverts. Les refus mono-
agent historiques restent actifs ; aucun fallback de capacité ajouté.
ARCH-001/KIN-001/PLAN-001 restent ouverts ;128/222 et onze tickets inchangés.

Scratch prévu à64Mio avant campagne, aucun SDK/worktree/binaire copié. Rapports
WSL écrits sous `/tmp`, compressés/copiés avant sortie. Le propriétaire temporaire
stable configuré est réutilisé ; seuls les rapports possédés vérifiés sont retirés.
L’absence finale de `/tmp` ne prouve pas toute sa rétention historique.
`storage.json` précise empreinte et retrait. Le nom du rapport a été vérifié
absent avant création ; les preuves antérieures sont conservées.

Vérification sans build :
`python -X utf8 test/benchmarks/reports/jolt-cohort-branch-extraction-20261102/verify.py`.

Les 21 206 226 octets de scratch Windows possédé ont été vérifiés puis retirés ;
l’archive dédupliquée conservée mesure 3 766 896 octets.
