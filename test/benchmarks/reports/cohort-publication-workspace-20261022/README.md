# Publication de cohorte : mécanisme partagé et grant figé

Lot PLAN-001 / ARCH-001, référence `21d26785a24b571f7fe25860200275300a4d750f`.
Ce lot extrait le mécanisme nécessaire au prochain consommateur de freinage
initial. Il conserve le consommateur stationnaire et n'intègre pas encore le
freinage collectif initial dans Runner. Les neuf grands cas Ground restent ouverts.

## Propriétaires et garanties

La transaction distingue maintenant :

- `cohort_publication.cpp` : capacités Ground, repos initial, requêtes et préparation
  stationnaire native, puis orchestration du propriétaire public existant ;
- `publication_workspace.{h,cpp}` : contrôles cumulés, sources capturées, staging
  des contrôleurs/points, table privée, capture de l'exécuteur, read-set et commit ;
- `cohort_publication_types.h` : reçu commun et paire table/exécuteur à installer.

Le contrat statique `PreparedCohortTrajectories` emprunte un résultat natif immuable.
Ses lectures de candidats et de points ne font ni recherche ni callback. Il
n'ajoute aucun solveur, intégrateur, registre ou algorithme Java. Le mécanisme
consomme le grant figé, revalide les sources après tous les callbacks, puis ne
fait que des swaps non levants. Le propriétaire garde les anciens payloads
jusqu'à l'installation conjointe de la table et de l'exécuteur.

Les corps déplacés ne restent pas en double dans le composite. Le nouvel objet
est compilé une fois dans `rgn_editor_simulation` et reste dans le souspackage
de la fonctionnalité. Les sources et les occupations fixes gardent leur contrat ;
le marqueur de guidance est un effet de publication explicite, pas un sélecteur
d'algorithme. Aucun réglage, défaut numérique, schéma, ABI native ou mode n'est ajouté.

La revue a détecté une erreur dans le premier essai d'extraction : lire la marge
ou le pas dans le grant de l'appelant après les callbacks peut diverger du
certificat natif. Le cas privé rouge refuse précisément la marge publiée ; le
correctif lit `native.grant()` pour le staging ET la capture d'exécution. La
régression permanente couvre neuf variantes (trois échelles × marge/pas/les deux).
Cet essai régressif n'a pas été commité.

## Cinq catégories de validation

1. **Contrats et ports.** 14 CTests Windows et 13 Linux passent avec Gradle
   `check nativeTest build verifyPublication` par OS. Après le correctif final
   touchant uniquement Studio : 6 contrôles Windows (panneau ImGui et desktop
   compris) et 5 Linux passent, avec les neuf variantes du grant figé. Le test
   privé rouge/vert relie les archives entières, sans remplacer d'objet natif.
2. **Architecture.** Neuf étapes Clang/tidy/cognition référence/candidat passent
   sur les deux unités de production ; deux contrôles supplémentaires couvrent
   le nouveau contrat de test. Le premier build refusé (déclaration anticipée
   manquante) et la première revue refusée sont conservés ; imports, noms
   masqués et déclarations de membres spéciaux ont été réparés. Les opérations
   de valeur du port abstrait restent celles de son ancienne base sans état.
   Capture d'acteur19, orchestration13 et publish7 restent inchangés ; le staging
   partagé mesure26 contre23 auparavant, car la copie des points est maintenant
   dans sa boucle. Aucun gain cognitif global ou CPU n'est revendiqué.
3. **Anciens consommateurs.** Neuf scènes Linux comparent les deux rapporteurs
   complets et gardent strictement leurs faits hors neuf champs CPU nommés ;
   leurs scènes sont aussi comparées sans filtre. Quatre anciens succès et
   deux anciens refus immédiats restent tels quels. Les trois grands replays
   restent en échec à 3 600 pas avec 61/23/25 états terminaux observés selon
   l'ordre ; aucune arrivée finale collective n'est ajoutée. Le SDK natif Linux
   est identique octet par octet au SDK du [lot précédent](../intent-capture-pipeline-20261022/README.md)
   qualifié sur les 21 benchmarks ; sources natives, C/Java et configuration
   sont inchangées. Ces benchmarks ne sont pas remesurés pour l'adaptateur hôte.
4. **Mémoire ciblée.** Memcheck passe le contrat sans Jolt : neuf variantes de
   grant, douze publications et douze transferts réels de freinage, sept refus
   tardifs, quatre capacités et les phases de retrait. 30 776 allocations sont
   libérées, zéro erreur/fuite. Le wrapper appelle les tests existants et les
   archives complètes. Les deux consommateurs Recast/Jolt ne sont pas exécutés
   sous Valgrind3.22, dont la limite AVX déjà documentée est conservée.
5. **Exécution et vue.** Les consommateurs Recast du contrat terminent deux
   routes sous chacun des modes ordinaires configurés : quatre arrivées par
   suite, sans double exécuteur. Les rapports/reset et les refus réentrants sont
   conservés. L'[image inspectée](playback.png) projette les positions réelles en
   XY ; les vitesses sont les différences finies des observations 3D natives.
   Ronds = départs, étoiles = arrivées, pointillés = plafonds ; axes/horloges
   identiques. Chaque mode termine en 480 pas, 8,0000004 s, marge 0,025 m.

## Limites et reproduction

Le contrat natif, C ABI et Java restent les mêmes. Ce lot ne démontre ni nouvelle
parité d'une transaction hôte Java, ni progression des neuf grands cas, ni session
GUI interactive ou contrat RSS. Les deux préparations (au repos et freinage)
gardent leurs sémantiques distinctes ; l'adaptateur de freinage devra capturer ses
contrôleurs avant les callbacks et préserver l'occupation après l'arrêt.

Les références exécutables complètes et les archives restent sous
`build/cohort-publication-workspace-20261022`. Les recettes, sources de référence,
reçus, refus et journaux sont conservés dans `evidence.zip`. Les rapporteurs
historiques sont identifiés par leurs empreintes ; ils ne sont pas présentés
comme des builds exacts du parent. La comparaison statique du source parent
ajoute seulement l'import de déclaration du type de résultat déplacé, avec les
headers actuels ; elle ne remplace pas d'objet natif.

Vérification :

```sh
python test/benchmarks/reports/cohort-publication-workspace-20261022/verify.py --current
```

Le prochain lot doit préparer un groupe en mouvement derrière le même port,
capturer tous ses contrôleurs avant les callbacks, installer l'autorité de façon
atomique et maintenir l'occupation des corps freinés au repos. Il ne doit ni
fabriquer une arrivée, ni transformer une prévision privée en publication hôte.
