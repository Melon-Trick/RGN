# Développement C++/Java : catalogue et composition des validations

Lot PLAN-001 / ARCH-001, base `a29f4254`, Windows et Linux Ubuntu,
21 octobre 2026. [Manifestes et empreintes](qualification.json),
[preuves retenues](evidence.zip), [parcours SDK](../../../../docs/sdk_development.md).

## Résultat

Les 80 scopes existants deviennent consultables par nom, cible ou test avec
`--list-scopes [QUERY]`. Plusieurs `--scope` composent leur union : une demande
de compilation, une sélection CTest et au plus un graphe Gradle/suite Python.
Les plafonds de validation ne sont pas réduits ; `full` reste complet, `auto`
doit rester seul. Les sélections simples restent identiques. Le rapport conserve
demande, scopes résolus et union effective.

La sélection pure appartient à `development_scopes.py`, l'exécution reste dans
`development.py`. L'ancien sélecteur automatique est déplacé, sans copie laissée
derrière. Aucune seconde liste de cibles ni couche d'algorithmes n'est ajoutée.
Le guide relie contrats C++/Java, transports et consommateurs Studio.

## Trois catégories qualifiées

1. **Régression et sélection.** Sur le parent, `--list-scopes` est refusé ; pire,
   deux `--scope` réussissent en conservant seulement le dernier : le contrôle
   Studio disparaît au profit de `bindings`. Le nouveau contrat garde l'union,
   son ordre stable et les interrupteurs ; les 80 sélections simples sont égales
   au catalogue. Doublons, sélection complète, auto conservateur, auto mélangé,
   portée inconnue, filtre vide et inventaire sans base Git/build valide sont
   couverts. Les erreurs explicites ne lancent pas la validation.
2. **Vrai parcours C++/Studio + Java.** La commande combinée
   `stationary-cohort-publication`, `bindings`, `bindings` conserve cinq cibles
   uniques et 13 contrats CTest : **13/13 passent**, sans skip. Le build configuré
   n'a rien à reconstruire ; ses dépendances sont toutefois contrôlées. Une seule
   étape Gradle passe `check`, `nativeTest`, Javadoc/style et `verifyPublication`,
   avec la suite FFM complète. Les tests de transaction/exécution Studio existants
   sont réellement rejoués. Un test d'orchestration vérifie aussi qu'un échec
   natif empêche le démarrage de Java.
3. **Portabilité et anciens consommateurs.** Les 17 contrats de développement
   ciblés passent sous Windows et Linux. La suite complète d'outillage Windows
   recense 188 tests : **186 exécutés, deux ignorés** faute de permission de créer
   les liens symboliques de leurs fixtures ; leurs raisons sont retenues dans
   `symlink-contracts.log`. Le premier essai complet échoue : un nouveau test
   laisse une valeur CMAKE simulée dans l'environnement. Le test restaure désormais
   cet environnement ; la relance complète passe. Cet échec est conservé, sans
   suppression de garde. Les racines VCS restent limitées au dépôt principal.

```sh
python tools/test/development.py --list-scopes cohort
python tools/test/development.py --scope stationary-cohort-publication --scope bindings --build build/Windows/editor --plan
python tools/test/development.py --scope stationary-cohort-publication --scope bindings --build build/Windows/editor --publication
python test/benchmarks/reports/sdk-development-20261021/verify.py --current
```

## Limites

Source SDK native, transport/SDK Java, ABI1.137, schéma de navigation et Studio
inchangés. Ce lot ne change aucun budget ni comportement de navigation, ne
revendique pas de gain CPU et ne qualifie pas une campagne Studio globale.
La composition des scopes n'est pas une analyse d'impact automatique.

Le membre Java de cohorte conserve ses 16 paramètres ; les ressources empruntées
C++ et les étapes de publication ne sont pas encore simplifiées. La prochaine
tranche doit rendre cette entrée de domaine plus lisible dans les consommateurs
réels tout en poursuivant la récupération Ground. Les neuf grands refus restent
ouverts ; `remaining` garde **108/212 validés, 104 ouverts**. Aucune case de
comportement ni aucun ticket n'est clos par ce lot.
