# Ledger mémoire stable pendant les callbacks

Qualification ciblée du **18 octobre 2026**, base `fbaa7724`, référence native
`e97cc405`. PLAN-001/PUB-001/ARCH-001 restent partiels. Ce lot corrige deux
constructeurs publics existants ; il n’intègre pas la guidance privée.

Un callback synchrone de géométrie/stratégie peut libérer ou remplacer le
`shared_ptr` que l’appelant a passé par référence constante. Les lectures
suivantes voyaient alors un ledger nul ou différent : refus contourné, ou
publication non imputée au budget initial. `MotionPlan::buildRoute` et
`NavigationTrajectory::build` capturent maintenant leur propre propriété locale
avant les callbacks, puis utilisent exclusivement cette identité.

Cette propriété locale suit la recommandation R.37 des
[C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines).
La causalité est établie par les tests natifs avant/après, pas par la référence
documentaire. Coût ajouté : **O(1)** en nombre d’opérations de compteur et stockage
de handle ; contention, callbacks, allocations et destruction du dernier
propriétaire ont leurs propres coûts. Aucun gain CPU revendiqué. Deux
`NOLINTNEXTLINE` locaux empêchent la suggestion d’une référence qui réintroduit
le défaut ; aucune désactivation globale du lint.

## Cinq catégories de validation

| Catégorie | Résultat et périmètre |
| --- | --- |
| Régression causale | 3 échelles × 3 mutations du handle × 2 plafonds × 2 API = **36 contrôles**. Référence : 12 conformes/36 ; candidat : 36/36. Le plafond de 1 octet refuse sans publication ; 1 Mio admet sur le ledger original, qui reste chargé tant que l’alias source du plan existe. Dernier alias détruit : toutes les charges libérées. Anciennes assertions MotionRoute conservées. GCC 13 et Clang 22 passent. |
| Mémoire et revue | Deux unités de production et fixture revues avec clang-tidy strict/complexité. GCC/Clang ASan/UBSan passent sur ces unités ; reste du SDK non instrumenté, aucune qualification sanitaire globale. Builders hérités encore complexes : `buildRoute` cognitif 113 ; ce correctif ne prouve pas leur conformité architecturale globale. |
| Consommateurs et transport | Scope officiel `motion-plan-admission` : **22 CTest Windows**, toute la suite Java FFM, Javadoc/Spotless/gardes et publication Maven locale passent. Recast édité et deux directions inclus. Linux : `volume-motion`, `trajectory-shape`, `ground-trajectory`, `navigation-service` recompilés sur les sources courantes et passants. ABI **1.128**, défauts et baseline **164** inchangés. |
| Replays historiques | **31 replays Linux**, 27 scènes historiques plus quatre observations de foule, sûrs et identiques à leurs références sur tous les champs hors temps. Les verdicts de navigation négatifs restent négatifs ; ce correctif ne résout pas leur progression. |
| Performance et profils | 21 comparatifs relatifs qualifiés : 17 exécutables byte-identiques conservent leur qualification datée ; quatre modifiés sont remesurés, leurs contrats absolus et contrôles de timing passent. Le plafond absolu historique de streaming **reste refusé**, donc le verdict global du rapport reste `passed=false`. Quatre profils CPU, 32 processus inchangés par rôle/benchmark, conservent tous les faits hors temps ; aucune perte signalée ni symbole inconnu. Attribution uniquement, pas une mesure de gain. |

![Observations des deux API natives](observations.png)

Brun : référence ; vert : ledger capturé. Chaque barre regroupe trois échelles
et les deux plafonds. Les observations sont émises par la fixture C++ native
liée aux deux SDK ; Python agrège les CSV et dessine. Charges/libérations et
statuts sont mesurés dans le natif. Image inspectée, axes communs et légende
conservés. Ce visuel n’est ni une simulation de navigation ni un audit RSS.

Médianes des quatre exécutables modifiés, millisecondes référence → candidat :

| Charge historique inchangée | Médiane |
| --- | --- |
| navigation-engine | 35,023506 → 34,804458 |
| avoidance | 65,783149 → 65,703629 |
| trajectory | 80,853686 → 80,660899 |
| trajectory-retarget | 38,400420 → 37,686200 |

Le contrôleur de régression du dépôt, ses workloads, métriques et seuils sont
inchangés. Les écarts ci-dessus qualifient la non-régression dans ce périmètre,
sans démonstration de gain CPU robuste. Les profils couvrent navigation-engine
(1 000 requêtes Ground et 10 Volume certifiées par processus) et trajectory.
`NavigationTrajectory::build` est inclusif sur environ 92,0%/90,9% du profil
trajectory ; les pourcentages ne s’additionnent pas entre fonctions imbriquées.
Le lancement Bash et les processus répétés font partie de la capture. Une
fonction absente peut être inlinée, son absence ne prouve pas un coût nul.

## Essai rejeté et limites

Le premier candidat préadmettait propriétaire/source et transmettait le budget
retenu au fitter complet. Ses 22 contrats natifs passaient, mais
`JavaEngineCacheTest.java:128` refusait un cas historique correctement calibré.
Le contrat public de `MotionPlan::buildRoute` **exclut le scratch de construction**
de son budget de payload retenu : les cumuler en change la sémantique. Candidat
retiré, sources et refus Java conservés, aucun plafond relevé. Le header public
est identique à la base ; aucune nouvelle surcharge ni API exposée.

Une première orchestration Windows échouait sur le PATH du compilateur ; le
build final avec le toolchain existant passe. Une copie finale de métadonnées
des benchmarks échouait après les mesures terminées : chemin corrigé, rapports
contrôlés et copie reprise sans refaire les chronos. Les deux incidents et
l’échec Java sont distincts du résultat final, et conservés dans l’archive.

La [guidance privée antérieure](../ground-guidance-composition-20261018/README.md)
termine trois captures à 64/64 ; elle reste hors produit. Son admission devra
distinguer préparation et rétention, puis porter autorité de déplacement,
régions originales, annulation/stamps et publication atomique avant les ports
C/Java/Studio. Aucun des grands refus Ground ou huit optimums exacts CBS ne
devient résolu dans ce lot. Aucune borne de mémoire totale, conformité globale
d’architecture ou qualification interactive de Studio n’est annoncée.

## Preuves et reproduction

`evidence.tar.xz` conserve producteurs, commandes, sources finales/de référence,
essai rejeté, sorties native/Java, strict/complexité, sanitaires, CSV, 31 replays,
comparatifs et piles/flammes portables. `archive.json` identifie le conteneur et
chaque membre par SHA-256. Aucun SDK binaire, objet compilé ni `perf.data` n’est
versionné ; leurs chemins Linux persistants et empreintes sont dans les
identités/profils. L’archive est relue intégralement après création.

SDK final immuable :
`/home/riege/rgn-constrained-admission-20261018/ledger-pinned-final/native.a`,
SHA-256 `07ee1e1ddf1ca9b35d1aa54aee6618bc77296d0209bb068d2f49482cec7cdcf8`.
Rapporteur Studio :
`abd112a51581a91e0958f0cfb86223ba9f7429146dca47f8341e3ea7c09b656b`.
Référence SDK :
`e3aa69e2ebcc341ee49846cbb3606ec9f3376f47f0c97b1d821f1e2436e246c5`.
Les quatre captures brutes restent sous
`/home/riege/rgn-constrained-admission-20261018/ledger-profiles/`.

```powershell
python tools/test/development.py --scope motion-plan-admission --build build/Windows/editor --configuration Release --publication
python tools/test/development.py --scope docs
python tools/lint/check_ide_vcs.py
```

JDK 25 et le compilateur MinGW du build configuré doivent être sur PATH. Le
scope réutilise Gradle `nativeTest` ; aucun runner Java autonome supplémentaire.
Les producteurs Linux de l’archive utilisent les SDK et commandes Release
gelés identifiés, sans reconstruire globalement l’ancien cache de sources WSL.
