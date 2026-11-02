# Capture, restauration et libération sous le propriétaire physique

Base `86ad9e959`. Le contexte physique existant possède maintenant le port de
capture complète, l’entrée de restauration et la libération des corps du worker.
Le propriétaire collectif privé compose ces opérations ; il ne passe plus par
`JoltPhysicsContextTestAccess` pour capturer, restaurer les rôles ou détruire les
corps. Les assertions de résultat restent des consommateurs de test.

## Contrat et autorités

`captureScene` reçoit les requêtes corporelles uniques/complètes, les records et
le payload préadmis par l’appelant, ainsi que le worker compatible déjà préparé.
Le contexte vérifie la forme de sortie, la disponibilité et la topologie prise
en charge, puis réutilise `captureJoltBody` et `captureJoltSceneState`. Il vérifie
son epoch après la copie. Les causes de refus restent typées ; aucun préfixe
partiel de records ou de payload ne constitue un snapshot publiable.

`restoreScene` réutilise le contrat statique `JoltSceneReplayBinding` du producteur
individuel. Le contexte invalide avant toute écriture, y compris refus/exception.
Les callbacks de liaison n’effectuent que les opérations prévues par ce contrat ;
la vérification finale porte toujours sur les poses/vitesses/activité, contacts
par paire et observations du propriétaire. Les emprunts de listener restent
valables jusqu’à leur retrait explicite avant destruction de l’un ou l’autre
objet. Aucune référence de corps ne devient une permission d’application. Les requêtes
uniques et complètes, la compatibilité du worker préparé et le profil sans
callbacks/contraintes utilisateur ou extensions mutables sont des préconditions
explicites ; aucune capacité de monde hôte arbitraire n’est déduite.

`restoreSceneObservation` conserve la seconde invalidation historique avant
rôles/sidecars. `releaseSceneBodies` retire le listener avant les corps créés,
puis réinitialise les mêmes rôles et observations, dans l’ordre antérieur.
Un échec de restauration peut avoir des effets partiels sur le worker fermé ;
les phases terminales restent chez le producteur. Aucun rollback externe promis.

Intention/calcul, certificat de cohorte/source/temps, publication/admission et
crédits cumulés restent chez leurs propriétaires existants. Le contexte reste
la seule autorité physique ; les candidats ne modifient pas la source vivante.
Aucune API/ABI publique, famille d’algorithmes ou configuration n’est ajoutée.
Les champs retenus du propriétaire collectif sont identiques. Les tableaux de
requêtes temporaires appartiennent au cadre de pile, sans registre retenu.

Pour B requêtes et S octets : O(B) appels d’adaptateur plus O(S) copie bornée,
O(1) état auxiliaire du port ; les records/payload de l’appelant occupent O(B+S).
La fixture assemble O(B) requêtes temporaires. Verrous/traversal Jolt, allocations,
références de formes, callbacks et libération conservent leurs coûts séparés.
Aucun gain CPU/RSS ou asymptotique revendiqué ; budgets/défauts inchangés.

## Qualification ciblée

Les preuves se vérifient avec `verify.py`. Les 24 272 anciennes lignes par OS
sont conservées, avec trente lignes nouvelles de suite de capture. Les dix
revues qualifiées correspondent aux cinq sources finales : huit revues initiales
réutilisées par empreinte et deux reprises après ajout de l’include direct de
`PhysicsState`. Le diagnostic initial et les reconstructions sont conservés.

Dix seuls CTests directs par OS avant
et après, via les scopes physiques existants ; aucune campagne Java/Studio/CBS
ou benchmark supplémentaire. Les anciennes lignes restent comparées, hors les
valeurs de deux champs CPU racine dans les 19 JSON du contrat d’admission.
Les 161 artefacts de chaque OS restent comparés : 12 CSV exacts, 92 JSON et 57 NDJSON
hors `metrics.initial_query_milliseconds` et `metrics.wall_clock_milliseconds`.
Les champs et valeurs brutes sont conservés, aucune autre différence masquée.

La nouvelle suite couvre cinq cas : sortie mal dimensionnée, topologie incomplète,
type de corps incompatible, payload insuffisant et capture réussie. Six variantes
par catégorie de scène, trente essais de suite/150 appels de capture par OS.
Chaque suite consomme six crédits avec la préparation de son unique worker ;
aucun Update ni corps créé pendant la capture ou les refus. La source et son
identité restent identiques. Libérer le worker restitue la mémoire, sans refund.
Les anciens rejeux A/B/A, refus mono-agent, permissions, mutations et quotas,
trente parcours Volume et trente Ground restent exécutés avec leurs assertions.
La composition publique et les mondes hôtes arbitraires ne sont pas qualifiés.

![Capture et crédits conservés par OS](capture.png)

Le tableau porte sur les 150 appels de capture de chaque OS. Les six crédits
par suite incluent la préparation du worker et les cinq appels ; la libération
ne les rembourse pas.

## Limites et suite

Le mécanisme backend appartient maintenant au contexte, sans second Engine.
Le producteur collectif conserve encore ses phases et stockage dans le support
privé : leur extraction vers le propriétaire de branche partagé, puis les
capacités/admissions et parités publiques restent à qualifier. Contacts complexes,
perturbations/replan et autres formations/actions restent ouverts.
ARCH-001/KIN-001/PLAN-001 et onze tickets restent ouverts ; 128/222 inchangé.

## Stockage et reproduction

Arbres et outils configurés réutilisés ; aucune copie SDK, worktree ou binaire.
Scratch prévu à 64 Mio avant campagne d’après le lot précédent. Compression et
copie vérifiées avant sortie WSL, archivage dédupliqué puis retrait des seuls
fichiers possédés. `archive.json` associe chaque nom logique au membre conservé ;
`storage.json` précise les octets et les limites d’observation.

Le paramètre local `RGN_LAB_TEST_OUTPUT_ROOT` de l’arbre Linux désigne désormais
un propriétaire temporaire stable indépendant du lot :
`/tmp/rgn-lab-direct-rgn/lab-output`. Il reste configuré pour les lots suivants ;
les deux familles de rapports closes sont retirées seulement après vérification.
Ce choix de développement n’ajoute aucun writer à la navigation en production.
L’absence finale de `/tmp` ne prouve pas toute sa rétention historique.

`python -X utf8 test/benchmarks/reports/jolt-collective-scene-owner-20261102/verify.py`
vérifie les preuves sans lancer de build ni scanner le checkout.

Le premier nom de rapport entrait en collision avec un lot antérieur. Ses six
artefacts ont été restaurés octet pour octet depuis Git ; ce lot utilise le
chemin distinct ci-dessus. `report-location-repair.json` conserve la vérification
et les destinations des scripts sont corrigées. Les résultats natifs ne changent pas.

Les 15 542 744 octets du scratch Windows possédé ont été vérifiés puis retirés ;
l’archive dédupliquée conservée mesure 3 541 064 octets. Les arbres configurés
et les références actives sont préservés.
