# Registration Jolt partagée — ARCH-001 / KIN-001

L’ancien créateur de `PhysicsWorld` retirait la Factory globale alors qu’un
second monde existait encore : probe original retourne1, le même probe après
correction retourne0. L’initialisation Studio remplaçait séparément cette Factory.
Ces deux chemins sont retirés au profit de `rgn_jolt_runtime`, composé par les
deux consommateurs et indépendant du SDK.

Le [bail et son contrat](../../../runtime/jolt/README.md) précèdent les ressources
Jolt ; leurs destructeurs/jobs terminent avant le dernier bail. Une Factory hôte
déjà enregistrée reste empruntée : identité, classes et matériau sont conservés,
ainsi que les cinq callbacks d’allocation complets. Une configuration partielle
refuse par exception avant registration ; l’acquisition suivante peut réussir.
Le propriétaire sérialise les acquisitions/libérations, sans autorité de mouvement.

| Catégorie du contrat ciblé | Vérifications conservées par OS |
| --- | --- |
| Registration et concurrence | 8 cycles et128 intervalles de ressource sur quatre threads |
| Mondes physiques | Deux ordres de destruction, pas du survivant et transfert par move |
| Studio et composition | Deux ordres de meshes, requête statique et deux ordres Lab/Studio |
| Hôte externe | Factory/classes/matériau intacts et cinq callbacks conservés |
| Refus et reprise | Callbacks incomplets refusés sans remplacement ; acquisition réparée libérée |

Neuf seuls CTests passent par OS : nouveau contrat, cinq Lab et trois
consommateurs corporels Studio, dont le rapport Recast historique. La fixture
initiale utilisait une résolution invalide ; elle est corrigée dans la plage
existante, sans changer le validateur. Le test historique Studio a aussi révélé
la [garde de carré manquante](../studio-jolt-sweep-range-20261029/README.md), corrigée
dans un commit distinct avec rejeu isolé de l’ancien objet.

Les quatre unités passent les revues stricte/cognitive Linux dans les versions
décrites : owner et deux consommateurs propres dans le lot neuf ; constat
`vector::emplace_back` du nouveau test corrigé par ses quatre slots de thread.
Après cette seule correction et renforcement des assertions hôtes, seul le
contrat `jolt-runtime` est rejoué sur les deux OS, avec revues des deux unités
runtime/test. Neuf tests Python de composition des scopes passent sous Windows.
Les erreurs de temporaire sandbox du premier lancement sont conservées, puis
résolues par un emplacement temporaire possédé, sans modifier les tests.

Revue SOLID : ownership commun de la registration, adaptateurs consommateurs,
interface de bail étroite, contrats hôtes conservés et composition explicite.
Pas de hiérarchie virtuelle, nouvelle stratégie ou dépendance Native vers Jolt.
La requête statique isolée acquiert/libère son bail ; les consommateurs durables
le conservent avec leurs ressources. Aucun gain CPU ni qualification globale.
Les copies Jolt indépendantes et les mutations externes concurrentes des globaux
restent hors contrat. Le bail n’invente pas de transaction de physique hôte.

Prochaine lacune reproduite, laissée ouverte : modifier la masse du scénario
retenu après initialisation donne deux pas réussis/scénario valide, mais des
vitesses0,498437 et1,99375, facteur4. Le servo relit la masse, le corps conserve
celle installée. L’ownership de configuration et l’emprunt Terrain doivent être
fixés avant une capture pure du modèle physique ; aucune solution de contact
ou couture Ground n’est déduite de ce lot. Compteur remaining128/222 inchangé.

La première compilation conserve les diagnostics de headers vendus, corrigés
par les includes `SYSTEM` explicites existants chez les consommateurs.
La première configuration Linux est arrêtée pour réparer les échecs Windows,
puis le même cache et les mêmes chemins CMake/Ninja/compilateur sont repris.
La configuration suivante prend481s et son build368s, sans migration d’outils.
Les rapports Linux vivent dans `/tmp` ; métadonnées de tests empruntées puis
restaurées. Les snapshots, commandes, échecs et manifestes sont retenus.

Le collecteur initial a signalé79 000 471 octets contre son estimation de64MiB,
à cause des rapports Studio : cette borne reste non passante et n’est pas
relevée pour annoncer un succès. L’archive intégrale vérifiée est conservée et
le scratch retiré ; la reprise finale ciblée collecte514 029 octets. La
qualification des neuf CTests est distincte de ce dépassement de collecte.
L’archive finale partage88 captures identiques après conversion réversible des
fins de ligne, au lieu de les recopier ; chaque octet Windows reste vérifiable.
Après vérification des archives et empreintes,259 fichiers/94 425 734 octets
logiques Windows sont retirés du propriétaire clos et des quatre sorties de
tests possédées. Archive finale :3 118 728 octets. Aucun scratch Linux du lot ne
subsiste ; builds configurés et références actives conservés, sans compaction
du VHD revendiquée. Le préflight de retrait a été corrigé pour distinguer les
objets `DirectoryInfo` ; son premier refus intervient avant toute suppression.

```powershell
python -B -X utf8 test/benchmarks/reports/jolt-runtime-lifetime-20261029/verify.py --check-source
```

Références primaires : [registration et matériau Jolt](https://jrouwe.github.io/JoltPhysics/_register_types_8h.html)
et [ordre de destruction de l’exemple Jolt](https://github.com/jrouwe/JoltPhysics/blob/master/HelloWorld/HelloWorld.cpp),
confrontées aux sources vendues effectivement compilées. Aucun changement de
défaut, budget, tolérance ou assertion historique.
