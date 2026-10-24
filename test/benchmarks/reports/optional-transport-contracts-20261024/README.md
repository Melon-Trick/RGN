# Transport des valeurs optionnelles — 24 octobre 2026

Base `3109bb89`, LINT-002. Quatre passages déballaient un `optional` déjà
vérifié pour le réemballer dans le paramètre attendu : modèle physique de la
récupération C et trois captures de la fixture d'actions. Ils transmettent
maintenant l'`optional` directement. Les gardes de présence/validité, assertions,
callbacks, refus et l'ordre de publication sont conservés. Aucune suppression
de règle ni nouveau réglage.

Cinq catégories de qualification :

- **Analyse stricte.** Quatre diagnostics reproduits puis levés. Les 82 unités
  C++ configurées de FFI et la fixture finale sont qualifiées avec la configuration
  courante, les mêmes recettes et un manifeste de 906 sources/headers/configurations.
  Il s'agit d'une qualification réconciliée, pas d'un premier scan intégral vert.
- **Contrats et composition.** Le diff exact contient quatre substitutions de
  paramètres. Intent et observations restent dans les entrées C existantes ;
  le vecteur privé possède ses copies candidates. Certification et admission
  restent natives ; la politique de freinage du contrôleur n'est modifiée
  qu'après succès de la récupération. La capture d'action conserve sa source
  vivante et son acknowledgement ; aucun propriétaire ou algorithme ajouté.
- **Contrats historiques.** 65 exécutions retenues : 16 références par OS,
  16 contrôles finaux Windows, 16 contrôles Linux sur le transport corrigé puis
  un rejeu final de la fixture après sa correction. Layout/exports, récupération,
  exécution, trajectoire d'action, Engine et gardes de frontière restent vérifiés.
  Les deux archives natives sont identiques ; les objets de transport et les
  bibliothèques C changent et ne sont pas déclarés identiques.
- **Ports.** Un graphe Gradle `check`/`nativeTest`/`verifyPublication` final par OS
  passe. Il exerce notamment la récupération pilotée atomique et le refus de
  fermeture d'une table empruntée depuis un callback, avec le progrès du contrôleur
  conservé sur refus. ABI 1.139, défauts et baseline numérique 164 inchangés.
- **Mémoire.** La fixture d'actions conserve son interposition d'allocation sous
  Memcheck (`somalloc=nouserintercepts`) : 430 allocations/libérations,
  7 385 918 octets cumulativement alloués, zéro erreur/fuite. Ce total n'est pas
  un pic mémoire ni une mesure de gain CPU.

Le script initial a été arrêté après le premier fichier par un refus de format
global dans le callback ancien, lignes 86–101. La validation suivante avait été
lancée trop tôt. Son état partiel est conservé : 82 unités FFI passent, la fixture
encore inchangée émet trois erreurs ; le rapport global initial reste en échec.
Après correction des trois appels de la fixture, les deux unités modifiées sont
réanalysées et passent. Les manifests avant/après du groupe sont identiques ;
seule la fixture change ensuite. Le reçu composé réutilise 81 revues FFI et
rafraîchit les deux unités concernées, sans refaire les 82 revues inchangées.

Le refus de format global est identique sur la référence et le candidat, hors
des lignes modifiées. Le format des lignes changées passe ; le callback global
reste à remettre en forme sous LINT-002. Les résultats intermédiaires ne sont
pas relabellisés comme une campagne finale entièrement verte.

Le suivi courant regroupe désormais les acquis par responsabilité et conserve
les détails dans leurs rapports. Les deux rappels devenus faux du codec de
formations à complexité 31 sont réconciliés avec
[sa décomposition qualifiée](../formation-codec-stages-20261023/README.md) et
[la conservation de ses corps après migration des clés](../string-contract-audit-20261023/README.md).
Aucune nouvelle qualification globale Studio n'est déduite de cette correction documentaire.

LINT-002 reste ouvert : les diagnostics C11 de buffers/initialiseurs et le format
du callback, les autres sources et les configurations hors scan restent à traiter.
Le relevé global sur `8fea4def` reste daté ; le scan FFI ne couvre pas les headers
système, les branches de fonctionnalités désactivées, Java statique, Windows
statique ou Studio global. Le noyau natif inchangé conserve ses preuves de
navigation ; aucun nouveau corpus Recast, benchmark ou gain CPU n'est revendiqué.
120 cases cochées/102 ouvertes, 11 tickets actifs ; neuf grands refus Ground
et obligations ARCH-001/PLAN-001 toujours ouverts.

[Qualification](qualification.json) · [Preuves et commandes](evidence.zip) ·
[Vérificateur](verify.py).

```powershell
python test/benchmarks/reports/optional-transport-contracts-20261024/verify.py --check-source
```
