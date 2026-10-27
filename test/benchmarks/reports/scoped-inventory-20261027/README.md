# Inventaire du retour court — 27 octobre 2026

REG-002/ARCH-001, référence `54e7ee22`. L'inventaire préparatoire Git du dernier
lot natif a pris environ onze minutes avant le build Linux. Avec des scopes
explicites, `--path` limite désormais inventaire et contrôle de diff au composant
déclaré. Il ne change pas la sélection des tests et ne qualifie pas les autres
modifications du checkout. `remaining` reste à 126/222 validés, 96 ouverts.

Cinq catégories directement liées au runner sont vérifiées :

1. Contrat de portée : scopes explicites obligatoires ; `auto` garde l'inventaire
   global. Refus des chemins vides, parents, absolus, lecteurs/UNC et caractères
   NUL ; séparateurs normalisés et doublons retirés. Aucun fallback global caché.
2. Git réel en dépôt temporaire : suppressions, deux côtés d'un renommage,
   nouveau fichier avec espace et nom `[x].h` conservés littéralement. Les fichiers
   hors liste restent hors inventaire ; l'inventaire global historique reste testé.
3. Même filtre pour `diff --check` : violation dans le périmètre refusée, violation
   hors périmètre non revendiquée. Timeout propagé avant build, sans retry. Le
   rapport conserve `change_inventory` et `declared_paths` ; aucun test natif/Java
   lancé par l'option. Les ports de sélection et d'exécution restent séparés.
4. Régressions : **28 tests Python par OS** dans les seuls trois modules
   `test_development*.py`, dont six nouveaux contrats. Outils du cache, échecs sans
   rebuild/retry, composition des scopes, JUnit et arguments Gradle sont conservés.
   Les ports natifs/Java de ces unitaires sont des mocks, pas des builds exécutés.
5. Commandes réelles sur quatre chemins du composant : plan en 0,293 s Windows /
   0,457 s Linux ; retour Git `docs` en 0,409 / 0,679 s, uniquement diff/révision.
   Le plan `tools` est une sélection affichée, jamais une campagne globale exécutée.
   Ce sont des mesures finies avec un périmètre plus petit, pas un benchmark
   contrôlé ni une promesse de facteur constant sur tous les dépôts.

`development_inventory.py` possède les opérations Git et leur contrat ; le
runner compose sélection, inventaire et exécution. Pour R entrées suivies et
F fichiers couverts par les chemins déclarés, Git peut toujours lire son index
O(R) et parcourir des métadonnées. Les pathspecs limitent les vérifications de
contenu au sous-ensemble ; aucun O(F) global prétendu. Le stockage Python des
noms est O(C) pour C changements retournés, sans nouveau cache persistant.

La première invocation Windows a rencontré un refus d'accès dans le répertoire
temporaire choisi par le sandbox. Son résumé reste conservé séparément ; la
validation utilise ensuite un TMP possédé dans le workspace. Aucun seuil ou
assertion modifié pour masquer un échec. WSL écrit ses rapports vivants sous
`/tmp`, puis les copie et supprime son scratch dans le même processus.
Les preuves et sources sont archivées sans SDK ni dépôt temporaire conservé.

Les tests sont ceux du runner seulement : aucune requalification native, C/Java,
Studio ou GPU, aucune nouvelle case de navigation cochée. Les autres dettes
REG-002/ARCH-001 restent ouvertes. Utiliser cette option en déclarant tous les
fichiers concernés du composant, y compris headers et régressions directes.

```sh
python test/benchmarks/reports/scoped-inventory-20261027/verify.py --check-source
```
