# Coûts de traversée

L'ABI 1.47 transmet `slopeWeight` et `actionWeight` de la même politique native
aux requêtes directes, compilées, asynchrones et aux providers hôtes C/Java.
En Java, `query.traversal(new TraversalPolicy(fixed, slope, action))` configure
les trois valeurs depuis `QuerySetup`. Les poids doivent être finis et positifs
ou nuls ; chaque provider conserve ses capacités et refuse les options absentes.

Le suffixe `costs` de `BtsNavigationObservedPathQuery` est indépendant de
l'observer facultatif. Le préfixe `BtsNavigationPathQuery` reste de 200 octets :
les descripteurs embarqués dans les plugins ne changent pas. L'asynchrone utilise
son propre suffixe, sans interpréter les champs de priorité comme une extension
du chemin. Les anciennes tailles conservent les poids nuls.

La capture d'une requête dans un provider Java conserve désormais ces deux poids
dans `query().policy().traversal()`, y compris lors du transfert à un autre
provider. Les getters de compatibilité lisent cette même politique.

La régression compare une montée volumique : coût 5 sans préférence, 20 avec
un poids vertical de 3. Requête directe, pipeline et file asynchrone partagent
le résultat ; le callback hôte reçoit aussi le poids d'action de 7. Les buffers
C anciens ignorent le suffixe ; les nouveaux refusent NaN et les poids négatifs.
Ce contrat ne change aucun algorithme ni la physique d'exécution.
