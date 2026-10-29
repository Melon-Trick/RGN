# Entrées physiques possédées — ARCH-001 / KIN-001

Le servo relisait un `Scenario` emprunté alors que Jolt conservait la masse
installée à l’initialisation. Le même programme natif retrouve un scénario
toujours valide et deux pas réussis, mais son ratio de réponse passe de4 à1
après correction. Aucune valeur utilisateur n’est changée pour obtenir ce résultat.

![Mesure du premier pas](response.png)

La table reprend les valeurs imprimées par le probe natif : premier pas de
1/64s en gravité nulle, source de masse modifiée après initialisation. Le témoin
reste0,498437m/s ; le sujet passe de1,99375 à0,498437m/s. Le ratio est celui
rapporté par le programme, avec ses arrondis d’affichage. Ce n’est pas une
qualification de contact ou de progression Ground arbitraire.

`Terrain` conserve désormais une représentation immuable partagée de ses
réglages/échantillons/triangles. Les copies épinglent les mêmes buffers en O(1),
sans copie profonde par monde ; moves standards, vue déplacée vide/invalide et
accesseurs sûrs. Le seed de construction n’est plus retenu inutilement.
L’ordre des calculs de génération et de hauteur reste inchangé. La complexité
et les coûts exclus sont commentés dans le header ; aucun gain CPU mesuré annoncé.

`PhysicsWorld` capture Agent/Obstacle et le terrain, prépare un Jolt privé et
publie par swap synchrone seulement après construction/capture complètes.
L’ancien monde conserve ses ressources jusqu’à cette admission. Un refus
précoce ou de mesh après initialisation Jolt le laisse avancer avec ses anciennes
entrées. Un succès remplace le monde à l’origine demandée, sans Update caché.
Les ressources ancien/candidat coexistent temporairement ; le pin O(1) n’efface
pas les coûts Jolt. Aucun plafond de ressources ou budget n’est relevé.

| Contrat sémantique | Propriétaire dans ce lot |
| --- | --- |
| Intent | Appel explicite `initialize(terrain, scenario, start)`, arguments sérialisés |
| Candidate | `Implementation` privée et ses entrées capturées |
| Certificate | Validation existante des entrées, shapes/mesh vérifiés et capture initiale ; aucun certificat général de collision |
| Admission | Swap après succès ; erreurs et ancien état conservés sur refus |
| ExecutionAuthority | World publié, seul appelant d’Update via le reçu physique existant |

Cette composition interne du Lab ne remplace pas l’acquittement d’une application
hôte ni les contrats Native. Pas de nouveau mode, prédicteur ou hiérarchie virtuelle.
La durée du diagnostic emprunté et la sérialisation des appels World sont explicites.

| Catégorie | Cas par OS | Pas comparés témoin/sujet |
| --- | ---: | ---: |
| Réglages mutés, dix champs/groupes, trois échelles/deux sens | 60 | 960 |
| Terrain source réaffecté, buffers épinglés | 3 | 48 |
| Sources temporaires et transferts World/Terrain | 3 | 48 |
| Refus précoce et refus tardif de mesh | 2 causes | 16 |
| Remplacement réussi après une vraie avance | 3 | 48 |

Total1120 pas comparés par OS, chaque comparaison exécutant les deux hôtes.
Les sources expirent avant la continuation ; aucun accès à un ancien emprunt
n’est requis. Le rejeu du seul objet World parent, compilé contre le nouveau
Terrain et lié aux tests actuels, retourne1 dès la première mutation de masse,
avant les cas d’expiration/remplacement. Les assertions restent inchangées.

Sept seuls CTests passent par OS : cinq Lab, `jolt-runtime` et le consommateur
`editor-scene-edit`/`Document.generate()`. Le premier scope Studio visait les
primitives ; il est conservé dans le reçu initial et ne qualifie pas Terrain.
La sélection finale cible effectivement la génération de document.
Neuf tests Python de composition des scopes passent sous Windows. Pas de suite
Native/Java/Studio globale, campagne CBS ou benchmark supplémentaire.

Les trois unités et headers possédés passent strict/cognitive Linux, dont les
deux compilations Lab/Studio de Terrain. Premiers constats conservés : move
copiant, affectation non conventionnelle, usage après move et import direct
TriangleSoup absent. Corrigés par moves standards, réaffectation avant réemploi
dans le test et import propriétaire, sans suppression ni seuil modifié.

Par OS,12 CSV plats et quatre fichiers procéduraux sont identiques au parent.
Le résumé complet est conservé hors les deux seuls champs explicitement exclus :
`metrics.initial_query_milliseconds` et `metrics.wall_clock_milliseconds`.
Statuts, routes, événements, frames et temps simulé ne sont pas exclus.
Les mêmes caches/outils sont repris ; aucune reconfiguration ou copie SDK.

Limites : injections de panne d’allocation non réalisées, plages dérivées
extrêmes Terrain/physique et contacts/support arbitraires non qualifiés.
Prochaine action : qualifier ces calculs dérivés avant la capture d’un modèle,
puis composer préparation pure/observations via les contrats existants.
Pas de lecture/mutation d’un World vivant dans un prédicteur pur.
Compteur remaining128/222 inchangé ; ARCH-001/KIN-001 restent ouverts.

Les rapports Linux vivent dans `/tmp`, puis leurs archives sont vérifiées et
les scratchs retirés. `evidence.tar.xz` conserve sources, commandes, reçus,
échecs et captures ;80 captures Windows partagent leur représentation Linux
avec conversion réversible des fins de ligne au lieu d’être recopiées.
Après vérification,174 fichiers/25 165 288 octets logiques Windows sont retirés
du propriétaire clos et des trois sorties possédées. Archive :2 895 504 octets,
plus la table PNG inspectée. Aucun scratch Linux de validation/rendu ne subsiste ;
builds configurés et références conservés, sans compaction VHD revendiquée.

```powershell
python -B -X utf8 test/benchmarks/reports/lab-owned-inputs-20261029/verify.py --check-source
```
