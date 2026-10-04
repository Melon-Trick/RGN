# CBS : scalaire déjà lu — candidat rejeté

Essai du **4 octobre 2026**, ARCH-001 / PLAN-001. **Aucune intégration** :
les dix scènes conservent leur résultat fonctionnel, mais trois pics mémoire
augmentent contre la production actuelle. Aucun 24 résolu, aucun seuil relâché.

## Contrat et implémentation isolée

Le candidat transmet le scalaire de la lecture existante à un observateur
synchrone, séparé de l’oracle de calcul. Concepts d’observation/minimum observé,
politique sans observation dans sa propre unité pour les anciens consommateurs,
composition du collecteur par le domaine relatif. Pas de lecture, stockage,
géométrie ou mode ABI ajouté ; complétude, tick et identité préservés. Les
masques sont normalisés uniquement avant admission, moteur partagé et clés
retenues immuables. Malgré cette architecture et les contrats finis conformes,
l’ordre de recherche modifié augmente des pics : le candidat reste isolé.

## Quatre catégories

1. **Contrats** : 80 cas valides cache chaud, ordre/forme singleton ou multiple,
   bits hauts, coût/noPath complet/partiel, départ nul/positif sur le singleton,
   aggregate exact/cutoff, consommation répétée, refus avant observation, valeur
   inchangée pour le consommateur sans observateur. Une seule lecture payée par appel,
   aucun oracle invoqué sur le raccourci, pool fixe 64 octets.
   Tout le contrat historique du domaine passe aussi : 1 312 500 supports,
   phases/contacts bit-à-bit, 13 500 minima, identités et lectures conservés.
2. **Anciens consommateurs** : cinq exécutables reliés au candidat passent,
   optima fixes/catalogues (256 chacun), catalogue large (256 × 3 375 et
   256 × 8 000 affectations), Engine dans les deux sens, huit catalogues
   physiques jusqu’à 128 et 72 variantes de quotas. Aucun quota augmenté.
3. **Studio et ressources** : dix replays, quatre originaux et six variations
   ordre/corps/repère. Les deux 12 arrivent avec exactement les mêmes routes,
   coûts, contrôles et mémoire ; huit 24 restent au million sans arrivée ni
   impossibilité certifiée. Sept gardes scratch passent, **trois échouent** :
   aller +2 800 octets, ordre aller +5 416, repère aller +13 088.
4. **Intégrité** : SHA des sources/main/WSL, bibliothèque et Studio vivants
   inchangés ; seul un objet CBS est remplacé dans une copie isolée. Gardes
   Java/RGN/IDE/diff vérifiés. Pas de campagne CPU, C/Java/publication ou globale
   annoncée pour ce candidat rejeté ; physique hôte `not_simulated`.

| Scène | Admissions | Pic scratch (octets) |
| --- | --- | --- |
| catalog-12-volume-False | 907 → 907 | 3719168 → 3719168 |
| catalog-12-volume-True | 53 → 53 | 2955616 → 2955616 |
| catalog-24-volume-False | 358 → 357 | 5970168 → 5972968 |
| catalog-24-volume-True | 189 → 188 | 5649200 → 5643784 |
| catalog-24-volume-False-mixed | 548 → 548 | 6744416 → 6744416 |
| catalog-24-volume-False-order | 357 → 358 | 5954768 → 5960184 |
| catalog-24-volume-False-transform | 350 → 352 | 5850864 → 5863952 |
| catalog-24-volume-True-mixed | 425 → 425 | 6576320 → 6576320 |
| catalog-24-volume-True-order | 199 → 199 | 5690376 → 5690376 |
| catalog-24-volume-True-transform | 218 → 220 | 5714560 → 5710696 |

![Variations mémoire mesurées](resource-deltas.png)

Rouge : hausse rejetée ; vert : baisse/égalité. Échelle unique et valeurs
issues des sorties natives. Une baisse des admissions ne suffit pas à qualifier
la mémoire ni le progrès. Les preuves disponibles sur les raccourcis étaient
[mesurées auparavant](../cbs-support-shortcuts-20261004/README.md), sans gain prédit.

## Refus antérieurs et prochaine action

Conserver le premier arrêt du lanceur (cible singulière incorrecte), puis
l’échec du fixture initial : un tick positif sur une route ambiguë violait le
contrat d’encodage. Les 16 combinaisons invalides multiples/multiples sont
écartées, les départs positifs portent sur le singleton de chaque sens ;
les 80 cas valides ne changent aucun garde ou test historique. Les sources,
sorties et candidats de ces étapes sont archivés, ainsi que le premier arrêt
sur `ValueError` de ressource avant l’achèvement des dix scènes.

Prochaine action : mesurer les requêtes radiales de minima couvertes par les
bandes de retard déjà certifiées, avant tout contrat de réemploi. Conserver
géométrie, identité/snapshot/fenêtre, coût objectif et charges ; un intervalle
partiel ne prouve pas ses sorties sûres. Ne pas ajouter de crédit ou cache
implicite, ni importer les hypothèses de vitesse/attente du
[CCBS continu](https://ojs.aaai.org/index.php/AAAI/article/view/17338).
Cette piste est une inférence pour RGN, aucun résultat intégré n’est annoncé.
PLAN-001 et ARCH-001 restent ouverts, production de [71c75935](../cbs-route-support-20261004/README.md).

## Preuves et rejeu

Référence `b34abfc5c5cc1506a35f4e5b7856c760f39da20b`, checkout WSL `c738208ce6e18a2b83eb3d1b52e892d73479ad5f`
avec sources synchronisées. Linux x86_64, Clang 22.1.8 Release/libstdc++13,
CMake 3.28.3/Ninja 1.11.1, JDK 25, CPU ; Vulkan/LAB/profiling désactivés.
Les rapports vivants sont sous Linux `/tmp`. [evidence.zip](evidence.zip) :
**108 entrées**, **1597966 octets**, SHA-256
`e87c72836d290dc3aabbe6d4176c69771a33b8fbc273235751fd41615d95bd42` ; manifest et lecture ZIP vérifiés.
[Manifest](manifest.json), [mesures](measurements.json), [gardes](guards.json).
Extraire, adapter les chemins `main/root/build` des producteurs et reconstruire
le candidat ; lancer les contrats, consommateurs et replays. Comparaisons avec
le lot supports archivé, mêmes politiques native-common ; aucun binaire livré.
