# Isolation des benchmarks CTest — 21 septembre 2026

Un `ctest -j4` pouvait mesurer les contrats temporels pendant d’autres tests.
Le framework de campagne les séparait déjà ; l’enregistrement CTest direct ne
garantissait pas cette séparation. Les 21 contrats utilisent maintenant un
enregistrement commun avec `RUN_SERIAL`, y compris `link-publication`.
Un verrou partagé par les seuls benchmarks n’aurait pas exclu les tests ordinaires.

Le nouveau garde du catalogue refuse les 21 contrats avant le changement et
passe ensuite. Les journaux CTest montrent **63 démarrages avec chevauchement
de benchmark avant, zéro après**. Suite Windows `-j4` : **173/173**, 21 contrats
historiques compris ; 45 tests Python du framework passent. Le benchmark streaming
mesure **203,375 ms** pour ses 32 requêtes, sous le plafond inchangé de 320 ms.
Linux : garde et contrat streaming **2/2**, 45 tests du framework réussis.

Le premier contrôle Linux refuse un catalogue vide : le build conservé avait
`BEYONDTHESTARS_NATIVE_VERIFY_BENCHMARKS=OFF`. Le refus est conservé avant
activation explicite de cette option ; aucun succès n’est déduit d’un catalogue vide.

Le binaire Windows streaming conserve exactement le SHA-256 du diagnostic précédent ;
Ninja n’a aucun objet à reconstruire. Algorithmes, workloads, résultats et seuils
ne changent pas. Une seule campagne isolée du même binaire par le framework
partagé conserve 8 paires, contrôles et warmups : 26 mesures, médianes internes
209,146 / 209,869 / 209,0185 ms, maximum 229,494 ms, contrôles stables et invariants
conservés. Il ne s’agit pas d’une accélération du moteur.

Le refus initial à 369,384 ms est conservé. La correction démontre l’exclusion
des concurrents CTest, pas la cause complète de ce dépassement particulier ni
des anomalies Windows/WSL historiques. `RUN_SERIAL` ne verrouille pas une autre
invocation CTest ou une compilation extérieure. Terminer ces tâches avant les
mesures ; REG-002 reste ouvert pour l’horloge et les autres refus conservés.

`remaining.md` reste nécessaire : **88 cases ouvertes** et **9 tickets actifs**
ne sont pas terminés par cette correction. Le fichier est actualisé, pas supprimé.

[evidence.zip](evidence.zip) conserve le garde rouge/vert, les suites, la campagne
bornée, l’analyse d’ordonnancement, les logs et les SHA-256. Aucun test historique
n’est supprimé ou assoupli. Le lot ne modifie aucun code C++ ou Java à relinter.
