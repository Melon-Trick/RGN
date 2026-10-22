# Inventaire partagé des gardes natifs — 22 octobre 2026

PLAN-001 / ARCH-001. Les gardes CMake partageaient les règles de propriété,
mais reparcouraient récursivement les mêmes arbres pour chaque racine de module.
Un inventaire explicite, limité à la configuration, fournit maintenant leurs
sous-arbres. Les racines additionnelles extérieures, alias, liens et motifs
conservent le glob CMake d'origine. Aucun contrôle de contenu, nom, propriété,
source enregistrée, dépendance ou fuite privée n'est supprimé.

Sur chacun des arbres configurés Windows/editor et Linux/editor-headless,
`VerifyGlobs.cmake` passe de **237 à 15 expressions récursives surveillées**.
Les **114 sous-racines** du manifeste antérieur restituent exactement les mêmes
**1 291 fichiers** ; leur manifeste relatif normalisé a le même hash entre OS.
Les ajouts et suppressions déclenchent toujours la régénération au build.

## Mesure locale de vérification

Cinq couples alternant référence/candidat, sans autre build ou sonde de cette
campagne en cours. Les deux scripts générés sont conservés intégralement ; leurs
vérifications de différences restent exécutées, sans retouche des seuils ou
suppression de surveillance. Les dix exécutions par OS réussissent, sans écart
d'inventaire. Arbres chauds : aucune qualification de cache froid.
Médianes de temps mural en secondes, pour `cmake -P VerifyGlobs.cmake` seulement :

| Plateforme | Référence | Candidat | Réduction locale |
| --- | ---: | ---: | ---: |
| windows | 0.178 | 0.120 | 32.7 % |
| linux | 66.286 | 44.116 | 33.4 % |

Ces observations ne constituent pas une garantie statistique de vitesse globale.
La configuration complète garde ses lectures de contenu et résolutions de chemins ;
les métadonnées Git/WSL restent distinctes. Aucun gain de compilation C++/Java,
de navigation ou de temps Studio n'est déduit de cette table.

## Cinq catégories de vérification

1. **Équivalence réelle.** Les 114 résultats capturés avant modification sont
   comparés aux sélections de l'inventaire, sans modifier les sources natives.
   1 291 chemins uniques, même ordre par racine et même manifeste relatif par OS.
2. **Sémantique des chemins.** Les nouveaux contrats couvrent racines imbriquées,
   préfixes voisins, racines absentes/extérieures, extensions majuscules,
   répertoires suffixés, fichiers cachés, alias de casse, chemins non normalisés
   et motifs `*`, `?`, `[]`. Un témoin rouge/vert conserve le cas des crochets :
   le prototype sélectionnait un dossier littéral quand le glob en désignait un
   autre. Le candidat final garde la sémantique originale.
3. **Cycle de vie.** Ajouts/suppressions et création d'un arbre absent sont
   observés par le build suivant. Deux inventaires restent indépendants.
   Une mutation entre captures dans la même configuration garde le refus CMake
   de cohérence. La traversée explicite et le retargeting d'un lien passent sous
   Linux ; le poste Windows refuse la création de liens, donc ce test y est ignoré.
4. **Gardes historiques.** Les 48 configurations isolées de propriété passent
   par OS, y compris les refus attendus de noms, packages retirés, dépendances
   inversées et fuites privées. Les neuf contrats Python de résolution des includes
   restent dans la suite commune. Les ajouts du contrat restent surveillés.
5. **Retour officiel et mesures.** `development.py --scope tools --scope framework-core`
   régénère les deux arbres, passe deux contrats natifs et découvre 195 tests Python
   par OS : 191 exécutés/quatre ignorés sous Windows, 192/trois sous Linux.
   Les dix observations de temps par OS et les manifestes bruts sont conservés.
   Une première configuration Linux a été arrêtée volontairement après le témoin
   rouge des crochets ; son échec reste archivé et ne compte pas comme validation.

## Architecture et limites

Le contrat [source_inventory.cmake](../../../../native/cmake/source_inventory.cmake)
sépare capture et sélection. Le consommateur fournit explicitement l'inventaire ;
aucun cache de propriété ne survit entre configurations. Les arbres doivent rester
immuables après capture jusqu'à la fin de la configuration. Les coûts de filtrage,
copies de listes, mémoire retenue et appels de système de fichiers sont commentés
à l'implémentation. Les anciens parcours répétés sont remplacés dans les trois
consommateurs du garde, sans nouvelle API d'exécution.

C++/C/Java, ABI 1.138, modes, budgets, défauts et contrôles physiques inchangés.
FFM, publication Java, Recast et benchmarks de navigation ne sont pas rejoués pour
ce changement CMake : aucun comportement de navigation n'est qualifié par ce lot.
Le [guide SDK](../../../../docs/sdk_development.md) décrit le parcours et ses limites.
`remaining` garde **108/212 validations**, 104 ouvertes et neuf grands Ground
ouverts. La prochaine action reste la préparation du groupe complet puis
l'admission explicite des alternatives sous les quotas communs.

```sh
python -X utf8 test/benchmarks/reports/source-inventory-20261022/verify.py --current
```
