# Objectif RGN

## Tâche courante — Composition publique, parcours mixte et JNI du streaming

U07, U08, U10, U18, U25 et U31. Le [plan de streaming](docs/navigation.md#regional-streaming-plan)
fixe le dernier lot. Le service natif charge les détails sous quotas,
regroupe les edits et les vérifie sur le snapshot courant. Les parcours
Ground et Volume atteignent leur but après une réouverture observée.
Il faut qualifier la composition publique du même service et une jonction
mixte puis exposer son contrat dans les bindings.
[Révisions et preuves natives](docs/navigation.md#regional-streaming-revisions).

### Contrats à qualifier

- Le fournisseur raccorde le détail résident au préparateur régional Ground
  ou Volume selon le contrat déjà utilisé par le DSL. Les entrées de
  préparation, les budgets du corps et les validations du monde restent
  associés à la demande physique. Le worker possède les données nécessaires
  à la géométrie et le propriétaire forme la source de mouvement. Une
  composition par domaine conserverait des caches et des politiques
  d'admission concurrents pour une jonction.
- Projeter vers Java la demande de détail manquante, les limites par frame,
  la résidence et les résultats d'admission. La composition réutilise
  les propriétaires de `RegionalWorld` et du plan. Les callbacks JNI
  actuels de `RegionalGeometry.Provider` empruntent leurs entrées pendant
  un appel. Leur projection asynchrone demande des données possédées ou
  des poignées à durée de vie explicite et un exécuteur borné. Capturer
  un `JNIEnv` ou les références locales du fournisseur dans le travail
  rendrait les accès invalides sur un worker.
- Les diagnostics Studio et le banc partagent les compteurs natifs.
  Les rapports de mesure portent sur une comparaison identique et
  reposent sur des sorties explicites. Le comportement de production
  reste mémoire seule.
- Pour le comparatif Studio, partir du parcours `regional-passage-availability`
  en Ground et Volume. La scène expose le même détail aux deux modes au
  même passage. En mode streamé, le worker construit la géométrie à partir
  de la scène immuable, puis le thread propriétaire publie sa clé physique
  et la préparation emprunte son bail. Rejouer ensuite l'admission à partir
  de l'arrêt observé. Le délai scénarisé rend la référence synchrone
  comparable. La durée du worker, les passages du propriétaire et le temps
  simulé du déplacement ont des horloges distinctes. Le plafond par frame
  s'applique à chaque appel du propriétaire, y compris pendant l'attente.
  Une simple visualisation de file ne vérifierait pas l'emprunt. Un
  constructeur lancé dans la frame masquerait le coût du chargement.
  [Unreal, tuiles dans l'espace chargé](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh) ·
  [Recast, mise à jour incrémentale des tuiles](https://recastnav.com/classdtTileCache.html) ·
  [LCM, plafonds de génération par frame](https://lcmnav3d.github.io/settings.html).

[JNI, confinement du pointeur d'interface](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html) ·
[C++ Core Guidelines, transfert par valeur entre threads](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#cp31-pass-small-amounts-of-data-between-threads-by-value) ·
[OMPL, propriétaires de la validation du mouvement](https://ompl.kavrakilab.org/core/stateValidation.html) ·
[LCM, diagnostics de streaming](https://lcmnav3d.github.io/editor-tools.html).

### Validation et prochaine action

La référence mixte Windows x64 Release passe les quatre cas
`rgn.joined-movement-regional*`. Dans `regional-relay`, le parcours
Ground–Volume–Ground atteint le but en 8 unités de temps simulé. Le cas
`regional-revoked` confirme un arrêt en vol à 6 unités sous le permis
initial. Le pic conjoint des baux de ces deux fenêtres est de 160 octets
hors géométrie de la scène. Les mêmes trajets passent avec le
fournisseur résident via le DSL, y compris le catalogue résolu
et ses refus. [Contrats et mesures mixtes](docs/navigation.md#regional-streaming-mixed).

`PlanningException.missingRegion()` apporte la révision exacte au
demandeur Java pour les ouvertures directe et réparable. La projection
JNI121 et la garde d'ABI passent sur le paquet Windows x64.
[Diagnostic et bancs JNI](docs/build.md#jni-regional-missing-detail).

JNI122 projette le pilotage par frame, la résidence et les refus en
conservant l'exécuteur de l'hôte. Le fournisseur résident se raccorde
aux ouvertures du guide et à l'autorité physique existante. Windows
qualifie huit cibles dont l'arrivée mixte et la fermeture avec baux
vivants. [Contrat et validation JNI122](docs/build.md#jni-regional-streaming).
La référence Windows x64 Release retrouve les 23 contrats ciblés et les
mesures de frame, de résidence et d'attente sur 21 répétitions.
[Mesures de référence](docs/navigation.md#regional-frame-streaming).

Prochaine action. Raccorder le rapport de frame natif à un trajet
Studio qui emprunte réellement le détail chargé. Mesurer l'attente
et les compteurs de cache et de file dans le scénario, puis vérifier
la reprise physique. Comparer à la référence synchrone sous les
mêmes limites. Finaliser les tests du paquet JNI Linux et rejouer les
mesures d'attente, de travail et de mémoire sur le trajet Studio. En cas de
changement JNI, remplacer le JAR Maven Local 1.0.0 après validation de
ses paquets. Les extensions any-angle et le steering adaptatif
restent suivis dans [remaining.md](remaining.md).
