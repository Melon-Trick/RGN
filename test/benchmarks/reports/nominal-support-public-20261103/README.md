# Support nominal public — 3 novembre 2026

Parent : `b89c50600`, correctif natif du [heading nominal](../native-nominal-support-20261103/README.md).
Lot ARCH-001/KIN-001 : tests et sélection de validation, aucun changement de production.

Les ports C et Java lisent le même
[`nominal-intent-support.csv`](../../../../modules/rgn-java/src/test/resources/nominal-intent-support.csv).
Un provider public fournit une route rectiligne et un oracle de bande convexe.
Les sphères aux deux extrémités certifient le segment entier dans cette géométrie ;
rayon inclus, sans échantillonnage ou epsilon. La méthode de suivi, le shaping,
la prévision et l'admission restent exclusivement natifs. Aucun header privé
n'est inclus par la nouvelle fixture C ; sa vraie commande de compilation et
les revues stricte/cognitive sont conservées.

## Contrats et résultats

Par port et par OS : cinq catégories × trois bases × trois échelles × deux
stratégies, soit **90 cas**. Les deux premières catégories poursuivent le parcours
jusqu'au signal terminal avec vitesse et accélération nulles, au plus600 ticks
explicitement choisis dans le corpus de test. Les autres effectuent un seul
appel ; une prévision refusée n'est jamais transformée en succès ou retry.

| Catégorie | Cas | Résultat attendu |
| --- | --- | --- |
| Préférence nominale avec inertie latérale |18| Prévision initiale ; parcours au repos |
| Préférence nominale directe |18| Première admission réactive ; parcours au repos |
| Mémoire1 octet |18| `NONE / BUDGET_EXHAUSTED`, état corporel observé conservé |
| Prévision1 pas |18| `REACTIVE / BUDGET_EXHAUSTED` ; pas réel certifié publié, refus visible |
| Annulation avant admission |18| `NONE / INTERRUPTED`, état corporel observé conservé |

Les **36 parcours terminent** sur chaque port/OS. Leurs6 060 frames, cas ponctuels
compris, sont comparées champ par champ :15 composantes float32 (position,
vitesse, accélération, forward/up), contact observé, admission, statut, travail
et mémoire. L'égalité est binaire pour les float32 après décodage round-trip,
y compris entre Windows et Linux. Les traces originales sont conservées.
Les contraintes survivent à la fermeture du provider et de l'Engine ; le C
vérifie que toutes les rétentions de callbacks sont libérées à la fin du cas.

`Intent` reste le contrôleur et l'intention publics ; le candidat réactif et les
certificats physiques sont préparés par le noyau. L'oracle fournit seulement
géométrie/stamp. L'admission commune publie le groupe et l'autorité du système
d'avoidance avance son corps natif. Ce témoin est individuel : aucune physique
externe, contact de solveur, foule dense ou garantie générale d'arrivée déduits.

## Contre-épreuve et périmètre

La seule condition d'exclusion des vitesses égales à la préférence est restaurée
temporairement, puis compilée dans les deux bibliothèques. Le nouveau test C et
le main Java échouent au premier cas sur les deux OS : `REACTIVE / NOT_REQUESTED`
à la place de la prévision. Les erreurs attendues et identités des bibliothèques
sont archivées. Le noyau publié est ensuite restauré octet pour octet ; les logs
prouvent sa vraie recompilation, puis le port Java charge la même image que C.

Validation finale par OS : quatre seuls CTests (nouveau corpus C, transport de
préparation historique, parité API et imports Java),23 tests du seul
`test_development_scopes.py`, et `JavaIntentPreparationTest` dans `nativeTest`
Gradle. Ce main réutilise les classes et rejoue aussi les anciens contrats de
worker, borrow, révocation et publication. Spotless inspecte exactement les deux
fichiers Java, sans changement de leur contenu final ; C++ strict/cognitif propre.
Scope reproductible : `nominal-support-public` et [commandes](../../../../tools/test/DEVELOPMENT.md).
Aucun Studio, benchmark, corpus Recast ou suite FFM complète lancé par ce lot.

Les premiers essais conservent deux corrections de fixture : le quota public de
mémoire est vérifié avant la copie du tableau d'intentions, donc1 octet refuse
sans publication ; le provider C exige les callbacks de rétention explicites.
Une collision initiale des répertoires de reçus C/Java est signalée ; seules les
phases finales distinctes, avec commandes et images authentifiées, qualifient les
ports. Aucun ajustement du noyau, défaut, plafond ou seuil pour obtenir un passage.

## Preuves et stockage

[Authentification](verify.py), [qualification](qualification.json),
[archive](archive.json), [métriques natives](metrics.csv), [rétention](storage.json).
Les arbres natifs et Gradle existants sont réutilisés. L'estimation initiale8MiB
est portée avant les parcours complets à32MiB de scratch et16MiB de sorties du
composant ; ces plafonds concernent la preuve de développement, pas le runtime.
Archive lossless211 496 octets, puis retrait authentifié de15 416 979 octets de
scratch Windows et6 755 995 Linux (22 172 974 au total) ;
aucun binaire de référence ou SDK supplémentaire, builds courants conservés.
La capture est générée depuis les métriques natives par
`tools/visualization/render_metric_table.py`, puis inspectée.

![Corpus public de support nominal](capture.png)

ARCH-001/KIN-001/PLAN-001 restent ouverts ; compteur global128/222 inchangé.
Suite : réexaminer les neuf refus Ground collectifs historiques à budgets
conservés, dans les propriétaires du pipeline, avant tout nouveau correctif.
