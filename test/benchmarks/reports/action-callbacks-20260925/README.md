# Courbes d’action hôtes — ABI 1.96

Les extensions C++ de `NavigationActionTrajectory` existaient ; C et Java peuvent
maintenant fournir un évaluateur continu immuable avec durée explicite. Le pont
utilise le contrat de rétention natif et le registre Java existants, sans copier
un algorithme ni ajouter un registre de callbacks concurrent.

La création ne lance aucun échantillonnage. Les temps invalides sont rejetés
avant l'appel hôte ; un état non fini ou un statut d'échec ne modifie pas la
sortie. Les hooks sont appariés et obligatoires pour des données non nulles.
Les tests vérifient la rétention/libération unique et les évaluations concurrentes.
Java vérifie aussi les exceptions, la fermeture réentrante refusée et le succès
de l'appel suivant. La courbe ne déclenche pas l'exécution réelle d'une action.

Validation Windows ARM64 Release :

- **9/9 CTest**, suite Java FFM complète, check/Spotless/Javadoc et publication :
  [rapport de la boucle ciblée](../development-loop-20260925/rebuild/regression.json),
  [Java](../development-loop-20260925/rebuild/java.log).
- Dernier ajout de test « données sans hooks » : **3/3 natifs/ABI**, `final-tests.xml`.
- **2/2 minimaux** avant cet ajout de test, `minimal-tests.log`.
- **5 unités clang-tidy** : quatre réussites dans `tidy/summary.json` et le test
  corrigé dans `native_tests_action_trajectory_tests.final.log`. Le premier échec
  d'initialisation redondante du compteur atomique est conservé.
- Parité : **481 fonctions C, 46 configurations**, `parity.json`.
- jscpd : les **3 clones préexistants d'imports Java**, 38 lignes / 0,03 %, restent
  refusés au seuil zéro ; aucune nouvelle duplication signalée. Le rapport réduit
  conserve les fragments et fichiers, sans l'inventaire de tous les fichiers.

La suite complète précédente et ses replays externes ne sont pas revendiqués
comme une nouvelle campagne : ce lot ajoute un pont FFI et ne modifie pas la
balistique, le suivi ni la recherche. Pas de campagne temporelle inchangée rejouée.

**Reste ouvert** : composer les prévisions/reprises d'actions dans les horaires
Engine/Studio, contrôler contacts/réception/capacités et traiter les transitions
discontinues explicitement. Cette extension seule ne réserve pas un saut.
