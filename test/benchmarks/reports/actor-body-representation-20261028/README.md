# Représentation corporelle Studio

KIN-001 / ARCH-001 / REG-002, 28 octobre 2026. Base
`7e2c9ed1fd11e88a5d253c703b16100d8e91ecb3` ; portée limitée à
`actors/body`, son adaptateur Jolt, ses bornes de sélection/collecte de trafic
et leurs régressions directes. Aucun changement du SDK natif, ABI, binding Java,
schéma, réglage utilisateur, budget ou intégration hôte.

Une capsule plus courte que son diamètre dégénère déjà en sphère dans le
contrat natif et Jolt. Son maillage était pourtant aplati et ses anciennes
bornes omettaient la partie sous les pieds. Le rouge conservé mesure, pour
rayon 0,1 et hauteur 0,0625, maillage `[0;0,0625]` contre primitive
`[-0,06875;0,13125]`. Le test échoue sur cette divergence, après compilation
réussie. L'essai `red` antérieur ne compilait pas : alias Vec3 manquant ; il
n'est pas une preuve fonctionnelle. `red-corrected` porte le véritable témoin.

Le correctif conserve la collision existante et les dimensions choisies. Les
hémisphères du maillage partagent leur centre quand le cylindre disparaît.
`actorBounds` exige maintenant l'identité du corps et enferme à la fois les
supports natifs et le maillage, en tenant compte de leurs deux ordres
d'addition binary32. Aucune marge métrique ajoutée. Les boîtes gardent leur
hauteur. La validation d'identité/dimensions appartient à la fabrique commune ;
Jolt réutilise ce contrôle, Ground ne transforme plus une identité inconnue en
capsule. L'ancienne signature et le contrôle Jolt dupliqué sont retirés.

Le propriétaire reste `actors/body`, contrat de données/calcul sans état,
callback, publication ou hiérarchie virtuelle supplémentaire. Intent et
Candidate restent détenus par les propriétaires existants ; BodyAudit fournit
ses observations géométriques, admission et autorité d'exécution restent
distinctes. Ce correctif ne simule aucune réponse physique aux contacts.
Trois supports et leur union sont O(1) en temps/mémoire auxiliaire ; maillage
O(R×S) en temps/sortie et O(R) en pile pour les tessellations existantes.
Allocation/réclamation et consommateurs ont leurs coûts séparés ; aucun gain
CPU n'est revendiqué et aucun benchmark/flamegraph sans rapport n'est lancé.

Les reçus et sources qualifiées sont contenus dans `evidence.tar.xz`, indexés
par contenu via `MANIFEST.json`. `qualification.json` donne les empreintes,
les reçus finaux et les contrôles après correction des includes. Vérification :

```text
python test/benchmarks/reports/actor-body-representation-20261028/verify.py --check-source
```

Les scopes permanents sont `studio-actor-body`,
`studio-body-shape-consumers` et, sous Windows, `studio-body-shape-ui`.
Le relink de leurs dépendances ne sélectionne aucun autre test.

La campagne géométrique varie deux corps, trois échelles, cinq hauteurs et deux
positions : 60 représentations, 106 refus de dimensions/identités/positions
invalides, avec appartenance des sommets de capsule à la surface native et
inclusion stricte des deux constructions dans les bornes. S'y ajoutent 12
contacts analytiques de sphère compacte/boîte, les anciens 48 cas géométriques,
96 paires relatives et trois refus de forme. Windows vérifie six sélections
sous l'ancre des pieds, ainsi que le contrat ImGui antérieur. Le trafic conserve
son parcours, coût natif, arrivée physique et persistance.

![Étendues mesurées](extents.png)

Bleu : étendue verticale de la primitive native ; orange : maillage produit ;
pointillés : ancre des pieds. Mêmes axes pour les deux corps, rayon 0,40 m,
hauteur choisie 0,50 m. Les valeurs viennent de stdout du test C++ Windows,
sans recalcul de géométrie dans le graphe. La sélection conserve son contrat
d'intersection des bornes ; ce visuel ne prétend pas tester le rendu GPU.

Les tests initiaux et finaux restent séparés. Une relance dupliquée du build
Windows a été arrêtée après constat que le premier processus était toujours
actif hors de la vue isolée ; elle ne compte pas comme validation. Le lancement
initial puis le contrôle final terminé portent les quatre résultats Windows.
Les unités UI absentes du catalogue headless sont analysées avec les includes
explicites conservés dans `ui-review/commands.json`.

La première revue stricte conserve ses refus : include direct `std::abs`
retiré à tort de BodyAudit puis rétabli, déclarations ActorState/ActorDefinition
transitives dans le trafic remplacées par leurs includes propriétaires, et
commande UI sans catalogue headless remplacée par le contrôle explicite.
Les contrôles finaux sont distingués des essais refusés. Memcheck du seul
calcul géométrique : 709 allocations/709 libérations, zéro erreur/bloc restant.
La fonction héritée `Runner::reconsiderTraffic` reste à 33 contre le garde 25 ;
son corps est identique à la base, empreinte conservée. Ce constat reste sous
ARCH-001 et n'est ni supprimé ni transformé en passage global.

Sept unités passent le contrôle strict final ; leurs nouveaux calculs restent
sous le garde cognitif 25. Les trois seuls consommateurs corporels sont rejoués
sur chaque OS après correction des includes ; l'unité ImGui inchangée conserve
son passage Windows. Aucun autre test sélectionné.

L'archive de 9 129 324 octets est vérifiée avant retrait de 8 211 879 octets
logiques de scratch Windows et des quatre seuls fichiers de trafic générés
(90 856 228 octets). Les deux campagnes Linux retirent leur scratch dans leur
processus propriétaire : 182 759 139 octets logiques cumulés. Builds courants
conservés, aucune copie de SDK/source, aucune contraction du VHD ou baisse
globale du stockage revendiquée. [Reçu de rétention](storage.json).

Restent ouverts : réponse physique après contact/publication, mutations en
vol, autres corps/modèles et qualification des plages numériques extrêmes.
Les huit limites Recast précédentes restent celles du rapport de suivi ;
elles ne sont pas rejouées pour ce seul adaptateur Studio. Aucun test Java,
campagne Native générale ou corpus Studio complet. La case composite de
physique reste ouverte : **128/222**, soit **94** actions restantes.
