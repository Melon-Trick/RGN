# Anticipation du suivi réel et préfixes réutilisables

Qualification du 20 octobre 2026, référence livrée `8aa6d5df`.
Les validations finales Windows/Linux sont terminées. Ce rapport qualifie
le périmètre fini décrit ci-dessous et ne clôture aucun ticket.

## 1. Défaut, contrat et régressions

Une corde de roue libre ne certifie pas le virage que le contrôleur fera
ensuite. Sur le contre-exemple à deux sphères, l'ancien déclencheur ne s'active
qu'au pas40 ; son préfixe prédit alors le refus onze pas plus loin. Un correctif
de freinage distinct avait perdu une arrivée Recast : il reste exclu.

Le noyau prévoit maintenant la commande nominale certifiée puis les mêmes pas
de suivi réactif, avec le plafond utilisateur existant. Un refus prédit autorise
l'anticipation de courbure existante, avant les récupérations de freinage
certifiées. Les transactions restaurent curseurs/progrès, y compris sur exception.
Les effets des callbacks et les crédits consommés ne sont jamais remboursés.
Zéro désactive la prévision ; un ne prévoit que la commande nominale.

Soixante-douze variantes — trois échelles, quatre rotations, trois plans et deux
ordres des corps — comparent aussi chaque commande et la progression à la version
sans réemploi. Cinq horizons0/1/2/8/32 vérifient une exception et une correction
d'observation d'un ULP. Au repos final prédit, les consultations s'arrêtent : pour
le contre-exemple à horizon4096 et quota1000, 6189 consultations deviennent87 ;
la commande courante valide ne devient pas une arrivée.

## 2. Résultats natifs et anciens consommateurs

Les cinquante routes diagnostiques restent admises. Les suivis indépendants
passent de 43 à47 fins, sans réussite perdue : aller26, retour24, ordre mixte3/8.
Les trois refus restants sont aller4/10/38, aux pas195/164/220. Leurs nouveaux
états terminaux ont de nouveau un contact inévitable sous les bornes de jerk et
l'intégrateur capturés : réparer la dernière commande ne suffit pas ; la décision
doit changer en amont. Cette preuve ne porte pas sur tous les états antérieurs.

L'ancienne arrivée Recast est conservée à29,983334897 s sous 1800pas.
Les 149 anciens rapports Linux passent les contrôles de sécurité et de
conservation des arrivées : 108 historiques,27 rapports de catalogues, huit bornés
et six grands Ground. Les huit bornés conservent192 arrivées. Statuts de requête,
admissions et verdicts restent identiques ; les grands Ground restent refusés,
avec26/15/21 arrivées selon l'ordre, y compris leur variante de finition.

La revue conserve24 différences d'identité explicites : treize rapports ont
des sous-régions finales différentes, toujours incluses dans les régions
originales avec les arrivées à l'intérieur ; neuf préparations sélectionnent
d'autres routes du catalogue autorisé ; deux préparations déjà refusées au
quota produisent un nombre différent de routes privées avant refus (80→79 sur
l'une d'elles). Les plafonds et les statuts sont conservés, les options et
ancres sont contrôlées ; aucun seuil de collision/qualité n'est relâché.
Les traces, différences et deux revues sont retenues. Aucune identité globale
hors CPU n'est annoncée pour ce correctif comportemental.

![Trois anciens refus, trajectoires natives et repos finaux](tracking-preview.png)

Orange : ancien suivi ; bleu : suivi avec anticipation ; croix : refus ; étoile :
repos dans la région. Gris : corps fixes dilatés. Axes à même échelle, horizon32
lu dans la configuration des scènes. Ces diagnostics excluent les autres agents
mobiles et ne qualifient pas le propriétaire de récupération Studio.

## 3. SDK, architecture et configuration

Windows : 18 contrats de suivi et Gradle `check nativeTest build verifyPublication`
passent. Le passage élargi donne94/95 : seul le garde d'architecture refuse le
nouveau header à la racine. Le workspace est ensuite déplacé dans `schedule`,
sans exception au garde. Sept contrats finaux et les mêmes tâches Java passent.
Les six objets natifs et l'archive sont identiques avant/après déplacement ;
toutes les sections de l'exécutable intent-step sont identiques, seul
l'horodatage du lien et son checksum diffèrent. Les 94 passages sont donc des
preuves datées réutilisées, pas une nouvelle campagne95/95 annoncée.

Le test Studio auparavant arrêté à180 s passe à121,62 s ; le mode stopping passe
à124,12 s, sous les mêmes180 s. Ces replays comparent les états/événements
synchrones et asynchrones à chaque frame, en aller/retour et mondes édités.
Linux passe95/95 et les mêmes tâches Gradle. La revue extrait ensuite l'identité
binaire commune aux prévisions de réservation et au workspace : Windows passe
56 contrats et Java/publication après cette extraction ; Linux passe également
les 56 contrats et les mêmes tâches Gradle. Sur chaque plateforme,35 rapports
référence/candidat conservent leurs faits hors CPU après cette extraction ;
les huit catalogues bornés conservent192 arrivées par rôle et plateforme. Seul
l’objet CBS change dans les deux archives, les autres unités restent identiques. La normalisation erronée de `+0`/`−0` est rejetée par un test
rouge/vert, sans augmenter l'horizon ni rembourser les callbacks.
Aucun défaut, budget, seuil, mode public ou identité ABI n'est relevé.

Le checkpoint `ControllerTrackingState` centralise la capture mutable de la
transaction et du workspace. Ce dernier appartient à un seul rollout ordinaire
isolé : route, mode et pas constants, support stable, absence de réentrance.
Seul un état physique attendu bit à bit autorise le réemploi ; refus,
déplacement et exception invalident. Aucun cache par agent ni copie de route.
Les modèles pilotés conservent leur exécuteur distinct.

## 4. Numérique, compilateurs et mémoire

Le visiteur ULP conserve les coordonnées et l'ordre des certificats, mais
calcule chaque coordonnée immuable une fois. Pour `n=2E+1`, travail de voisinage
`O(n³E)→O(nE)`, total `O(n³+nE)` ; deux lignes paresseuses `O(n)` sur pile,
72 octets àE4, sans heap/cache retenu. Les appels de certification restent
bornés par `n³`. Les effets ambiants d'errno/flags FP ne constituent pas le
flux de coordonnées ; les cinq consommateurs physiques ont été revus.

Les 3344 cas couvrent quatre modes d'arrondi, zéros signés, subnormaux,
frontières, infinis/NaN, premières acceptations et exceptions. Memcheck :
zéro erreur, zéro fuite. Les variantes de suivi passent sous GCC13/Clang 22.
ASan/UBSan partiels instrumentent six unités de contrôle/prévision et leur
fixture ; les autres consommateurs et dépendances restent non instrumentés. La revue ciblée ne trouve
pas de nouveau diagnostic ; les diagnostics hérités restent ouverts sous
ARCH-001/LINT-002, sans suppression ni scan global déclaré propre. La compilation
Clang stricte du contrat CBS complet refuse17 diagnostics hérités, identiques
sur référence et extraction, notamment des promotions float→double ; ce n'est
pas une qualification Clang globale. Le nouveau contrat d'identité et son
consommateur passent leur revue ciblée, sans ajouter de diagnostic.

## 5. Coûts mesurés et limites

Le même refus natif à54pas, sorties identiques et sans le correctif fonctionnel,
coûte105626154→46570937 instructions Callgrind : **−55,91 %** pour le cache final.
Ce chiffre ne mesure pas le coût global du nouveau comportement.

Dans un rollout sans invalidation, le workspace prolonge d'un pas la queue du
préfixe déjà certifié : pourS pas et horizonN, `O(SN)→O(S+N)` appels noyau,
`O(1)` stockage temporaire. Les coûts propres des kernels, callbacks, allocations,
destructions et points de sortie restent séparés. Une invalidation peut imposer
un nouveau préfixe `O(N)` ; le pire cas reste `O(SN)`.

Sur un seul replay patrols aller/non édité sync+async, la prévision représente
88,17 % des échantillons CPU avant réemploi. Les deux profils49 Hz/DWARF32768 ont
zéro perte/pile inconnue ; 4,234→2,136 s avec perf est une observation, sans verdict
de gain global contrôlé. Les flammes et les trajectoires ont été inspectées.

Les 21 entrées de benchmark utilisent20 exécutables distincts : link-publication
réutilise multi-domain avec son argument historique. Tous sont liés à l’archive
SDK finale complète : neuf objets changent face à la référence, y compris les
consommateurs inline stopping-arrival et stopping-detour. Deux entrées modifiées
passent huit paires, un warmup, contrôles de référence stables et plafonds absolus
d'origine ; dix-neuf entrées gardent leur identité d'exécutable et leurs preuves
datées. Médianes de processus : navigation-engine33,163→33,001 ms ;
avoidance60,764→62,011 ms. Aucun gain CPU global robuste n'est revendiqué.

Les neuf grands refus locaux Ground, les refus distincts de préparation des
catalogues, la physique hôte arbitraire, les actions/modèles pilotés, la GUI et
la qualification globale d'architecture restent hors de ces preuves ciblées.
Le périmètre CBS borné accepté ne change pas ; aucun grand optimum exact
supplémentaire n'est déclaré résolu.

## Reproduction des preuves

[Manifest et résultats](qualification.json) ; [archive intégrale](evidence.tar.xz).
Les 1201 membres conservent leurs octets natifs, résultats négatifs et recettes.
La compression XZ remplace seulement le codec gzip ; le hash du tar non compressé
est retenu dans le manifest, sans suppression ni reconstruction de données.

Depuis la racine, sous WSL avec Python3 et NumPy :

```sh
python3 test/benchmarks/reports/ground-prediction-gate-20261020/verify.py
```

Le vérificateur contrôle chaque membre et son hash, puis les observations natives :
16553 cordes et 814938 paires sphère/corde sont séparées selon le contrat de contact
exact, sans epsilon ajouté. Il vérifie aussi47 fins/50, les 149revues historiques,
les validations finales56par plateforme, le mode borné et les mesures retenues.
Cette vérification des observations ne prouve pas la progression universelle ni
la sûreté de prévisions sous un hôte différent.
