# Lab : séparer préparation et application du pas physique

30 octobre 2026 — ARCH-001 / KIN-001. Extraction de production à comportement
conservé, après le [diagnostic du raccord modèle/actionneur](../ground-driven-bridge-20261030/README.md).
Le modèle libre expérimental reste hors production ; aucune stratégie,
configuration, ABI ou API publique n'est ajoutée.

![Comparaison des contrats et captures](outcomes.png)

Par OS : cinq seuls CTests Lab directs ;48 CSV identiques à la référence
(36 avec obstacle et12 plats). Les cinq autres fichiers du parcours procédural
sont identiques, avec seulement deux champs de temps CPU exclus de la comparaison
de son résumé. Les48 CSV incluent des échecs : cela ne transforme pas les12
parcours linéaires incomplets en succès. Le tableau est une preuve de conservation,
pas une qualification globale.

## Une commande complète et une autorité

`PhysicsWorld::stepWithReceipt` garde les validations de requête et la lecture
fraîche de l'actionneur. Il compose maintenant deux responsabilités privées :

```text
requête + observation actuelle
    → Implementation::prepareStep (lecture seule)
        → refus typé, sans commande applicable
        → PreparedPhysicsStep {force, cible obstacle, activation, intervalle}
    → Implementation::applyStep
        → MoveKinematic → AddForce → un Update → observe → reçu
```

La préparation réutilise le servo partagé, le garde numérique de réponse libre,
les bornes corporelles et le sampler d'obstacle existants. Elle conserve l'ordre
des refus : requête, disponibilité du corps, servo, réponse/bornes libres,
cible d'obstacle. Elle ne déplace aucun corps, ne réveille personne et ne
recalcule pas une physique concurrente. Une variante discriminée contient soit
la commande complète, soit une cause et son diagnostic statique. Un refus ne
transporte donc pas une force partielle applicable.

La commande stocke les **entrées réelles du backend**, avec leurs conversions
de repère, pas une vitesse ou une pose attendue. L'application ne refait ni
servo ni sampling : elle consomme cette force/cible/activation/intervalle une
seule fois. Une consigne nulle conserve `DontActivate`, une autre conserve
`Activate`. Cela ne change ni le freinage borné ni la permission de sommeil.
Jolt garde sa réponse de contact, son réveil et ses corrections de position.

Le candidat reste local à **un appel synchrone sérialisé du même World**.
Aucun callback, réentrance ou mutation ne sépare préparation et application.
Les formes et faits lus appartiennent au World ; aucun emprunt de corps ne
s'échappe, aucun candidat n'est exposé au caller, stocké pour un tick futur,
appliqué à un autre World ou reconduit après remplacement de source. Cette
portée lexicale constitue son contrat de validité actuel. Elle ne suffit pas
à définir un futur candidat public/retenu : celui-ci nécessiterait un protocole
explicite de provenance, péremption et revalidation. Aucun tel grant n'est créé.

L'application reste dans l'implémentation propriétaire. Elle exécute un seul
Update puis appelle l'observation partagée, y compris après une erreur Jolt.
Le reçu conserve phase, cause, observation réelle, intervalle consommé et bits
du backend. Un refus avant application consomme zéro ; un update terminé en
erreur n'est pas un rollback. L'adaptateur booléen appelle toujours ce même
chemin une fois. Les anciens blocs de préparation et d'application entrelacés
sont retirés du point d'entrée, sans chemin concurrent ou nouvel entry point.

## Revue d'architecture

| Contrat | Propriétaire |
| --- | --- |
| Intent | Requête de pas Lab et configuration retenue par World ; aucun réglage caché ajouté. |
| Candidate | `prepareStep` en lecture seule et `PreparedPhysicsStep` privé complet. |
| Certificate | Gardes numériques/bornes existants, valides pour cette tentative ; aucune preuve de futur contact ou parking. |
| Admission | Point d'entrée sérialisé, sans mutation/réentrance entre lecture et consommation ; refus sans commande et sans Update. |
| ExecutionAuthority | `Implementation::applyStep` reste seul écrivain ; `observe` et `PhysicsStepResult` rapportent les faits. |

SOLID : SRP sépare préparation et effets dans le propriétaire existant. OCP/DIP
réutilisent les contrats du servo, des entrées et du reçu ; les consommateurs
LabRunner/Ground n'ont pas à connaître les détails de Jolt. ISP n'ajoute aucune
opération publique sans consommateur. LSP conserve les garanties, unités,
causes/ordre de refus, activations et intervalles du contrat existant, vérifiés
sur ses consommateurs directs. Deux types valeurs privés et leur somme typée
suffisent ; aucun framework, hiérarchie virtuelle, fichier de stratégie ou bus
n'est créé. Les événements/rapports du Runner gardent leur frontière existante.

Ce lot n'est pas une optimisation : même calcul de force/gravité/amortissement,
même ordre d'opérations numériques et mêmes appels physiques. Aucun gain CPU
ou mémoire n'est déduit des mesures du runner. Les corps et ressources restent
possédés comme auparavant, sans nouvelle copie de monde ni cache persistant.

## Validation ciblée

Les deux OS utilisent le même cache et leur toolchain existants. Seul World est
modifié ; scopes explicites de `tools/test/development.py`, jobs2 :

- `lab-agent-body` : servo, corps et entrées possédées ; notamment3 défauts,
  18 choix/72 pas libres,15 refus d'entrée/intervalle,5 refus numériques avant
  Update et15 variantes d'ownership, zéro divergence.
- `lab-update-observation` :288 variantes,252 échecs tardifs,576 refus avant
  backend, zéro observation périmée ; pas de retry ou de temps remboursé.
- `lab-ground-physics` :12 allers-retours plats, repos/réveil conservés.
- `lab-world-regression` : seul scénario procédural historique, sans autre scène.
- `lab-physics-admission` :591 updates du parcours normal,14 parcours d'échec
  avec finitude/temps/frames/événements conservés ; parcours configurés591/593,
  clamp nul incomplet après2400 updates et refus numérique avant toute avance.

Les reproductions explicites Ground avec obstacle sont rejouées sous les mêmes
trois modes : mode0 retourne1 avec7 refus/5 plafonds ;7/8 retournent0 avec
12/12 allers-retours chacun. Leurs36 CSV par OS sont identiques au lot parent
d'actuation. Les12 CSV plats sont aussi identiques ; les cinq fichiers ordinaires
du CLI procédural restent identiques sauf `wall_clock_milliseconds` et
`initial_query_milliseconds` du résumé. Aucun changement de chemin n'est masqué.

La revue `clang-tidy-22` stricte puis cognitive du seul World passe sous Linux,
sans suppression ou relèvement de seuil. Les warnings supprimés par le filtre
appartiennent aux dépendances non possédées ; aucun warning propriétaire ne
reste dans la revue stricte. Aucun test Java, Studio, Jolt-runtime, Python global,
benchmark ou campagne Native générale n'est lancé. ABI/headers publics, runtime
Jolt, schéma et valeurs générées ne changent pas.

Sources figées pendant les builds/tests/revues. Métadonnées CTest redirigées vers
les sorties possédées puis restaurées octet par octet. Les résultats Linux sont
écrits sous `/tmp`, archivés et copiés avec vérification avant retrait du scratch.
Le source original World, les nouvelles sources, commandes/reçus et captures
restent dans `evidence.tar.xz`. Le vérificateur relit les archives actuelles et
parentes, les cinq tests effectivement exécutés, les métriques et les comparaisons.
Les corrections du seul chemin d'archive du script de comparaison ne changent
aucun résultat natif.

## Limites et suite

La séparation préparation/application est qualifiée dans ces cinq contrats
directs. Elle ne résout pas la progression linéaire physique, ne qualifie pas
les autres corps/contacts/mutations et n'autorise pas le modèle libre à certifier
la réponse Jolt. Avant d'exposer une commande préparée à une prévision externe,
qualifier sa provenance et sa péremption ; ne pas exporter les valeurs privées
comme capacité publique implicite. La prochaine tranche concerne le raccord de
maintien/réveil physique : confronter les commandes sélectionnées, leur activation,
la réponse réelle et l'exigence de parking explicite avec les propriétaires
existants, sans arrondir une vitesse, projeter une pose ou modifier la gravité.

Les binaires configurés et deux références actives restent conservés. Le seul
scratch du lot est supprimé après vérification ; `storage.json` consigne les
fichiers/logical bytes retirés, sans gain d'allocation VHD revendiqué. Aucun
ticket clos et aucune case ajoutée artificiellement : **128/222,94 ouvertes**.

```powershell
python -B -X utf8 test/benchmarks/reports/lab-step-preparation-20261030/verify.py --check-source
```
