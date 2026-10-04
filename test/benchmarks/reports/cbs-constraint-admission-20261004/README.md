# CBS : admission des contraintes avant clone

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `847bef09`.
Une arête déjà contradictoire déclenchait un clone du nœud et de sa matrice
avant le rejet : sous scratch épuisé, allocation inutile et refus mémoire
avant le contrôle partagé. Le domaine admet maintenant l’arête sur une vue
immuable du parent fermé, puis clone seulement si la fermeture est utile ou
redondante. La géométrie et le certificat de bande restent partagés.

## Cinq catégories

1. **Contrats substituables** : deux politiques, chacune **2 520 cas / 20 160
   préfixes** budget/annulation, dense/int64/int16, tailles1/2/3/8/24/64,
   caps7/32767/32768/INT64_MAX/4, trois matrices fermées, sept gaps et deux
   orientations. Même résultat, travail payé et matrice partielle/finale face
   au kernel antérieur capturé uniquement dans les preuves ; parents immuables.
2. **Défaut rouge/vert et ownership** : même source échoue avant (bad_alloc),
   passe après sur **144 cas** : tailles2/3/8/24, caps2/8, deux ordres, trois
   dispositions, succès/refus budget/annulation. Deux admissions payées,
   aucun clone/allocation refusée/enfant ; parent et options inchangés,
   leases PMR à zéro au retour/refus. Port de conflit scripté sur forecasts
   valides : preuve d’orchestration, pas une qualification physique autonome.
3. **Anciens consommateurs et parité** : cinq API natives recompilées,
   nouveaux runs main **CBS11/11, Recast18/18** (mondes édités et deux sens),
   **coordination35/35**, Gradle nativeTest/Javadoc/publication locale.
   Les anciennes régressions de propagation et double comptage sont conservées.
4. **Studio et ressources** : dix scènes12/24, deux sens, corps/ordre/repère.
   Routes, coûts, statuts, arrivées, clearance, contrôles et états exacts.
   Quatre pics scratch baissent, six égaux. Huit catalogues natifs, timing
   contrôlé8 rounds : **479,928 → 482,497 ms**, contrôle477,751 ms, garde
   10%/5ms inchangé, PASS, aucun gain CPU revendiqué. Vingt benchmarks hashés :
   seul navigation-engine change, contrat absolu/comparatif contrôlé passent ;
   dix-neuf héritent de leurs preuves par identité exacte. **20/21**, streaming
   identique en échec/inconclusif, aucun retry ni seuil/workload modifié.
5. **Architecture et conventions** : contrat pur de décision valeur,
   implémentation propriétaire closed_edge_admission et composition centrale.
   Vues const/mutables partagent indexation ; admission3/classifier3/fermeture8,
   split13, fixtures16/17 cohésives ; seuil0 est un inventaire, pas un garde.
   Lint strict main3/3 et trial3/3 ; includes directs réparés sans suppression,
   binaires des contrats bit-identiques. Imports Java/RGN/IDE/diff passent.
   Aucun nouveau mode/ABI/algorithme Java, aucun source retiré/dossier devenu vide.
   Audit global ARCH-001 ouvert.

| Scène | Contrôles | États | Scratch avant → après (octets) |
| --- | ---: | ---: | ---: |
|12 aller|704224|907|3319920 →3319424|
|12 retour|163975|53|2817440 →2816944|
|24 aller|1000000|371|5465800 →5463944|
|24 retour|1000000|198|5303632 →5301776|

![Différences natives de scratch](resources.png)

Vert : baisse ou égalité mesurée du pic scratch ; mêmes axes et configuration.
Les six variantes24 gardent leur pic. Tous les huit24 restent refusés au million,
zéro arrivée. Hôte `not_simulated` ; aucun progrès universel ou gain CPU établi.

## Contrat et limites

Le parent est une matrice fermée, indices admis et cap≤INT64_MAX/4.
Si gap≤L[from,to], l’arête est redondante. Si gap>cap ou
gap+L[to,from]>0, elle est contradictoire. Sinon, la fermeture demeure
nécessaire et peut encore refuser le cap ; le même kernel contrôle chaque cellule.
L’admission paie la charge antérieure une seule fois avant clone. Une décision
ne retient ni vue ni callback : elle s’applique au parent inchangé ou à sa copie
exacte avant autre insertion. Les branches redondantes gardent leur clone,
propagation et ordre de travail. Pas de mutation/publication en cas de refus.
Les limites de capacité relative, holds/forecasts et quotas restent applicables.
Les refus d’allocation utiles restent possibles ; ce correctif évite seulement
les clones d’arêtes déjà démontrées impossibles.

Prochaine action : examiner les coûts géométriques des bandes relatives et un
certificat conservateur par segments, avec fallback complet et preuve numérique,
puis comparer avant intégration. PLAN-001/ARCH-001/REG-002 restent ouverts.

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1,
JDK25 ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF.
WSL HEAD c738208ce6e18a2b83eb3d1b52e892d73479ad5f vérifié avant campagnes ;
Windows propre et sources847 vérifiées avant isolation. .a/runner finaux
bit-identiques aux dix replays ; lourds .a/.o/ELF gardés sous Linux/tmp.
Rejouer les producteurs sur847bef09 en adaptant les chemins, geler ses headers
avant de compiler le rouge, puis réutiliser le build configuré. Sources finales,
captures de l’ancien kernel, logs initiaux de narrowing/includes et réparations,
scènes/JSON, scopes/XML/Java, gardes, timing et producteurs dans
[evidence.zip](evidence.zip) : **331 entrées**, **1426098
octets**, SHA-256 `851ba986054f51dcd8dbc8db429c37a80b5323d7ecc2f052671a375923c1086a`. Archive relue ;
[manifest](manifest.json), [résultats](summary.json), [gardes](guards.json).
Les anciens résultats restent datés dans leurs rapports, sans qualification globale.
