# Ground : bornes nulles Java et catalogue partagé

Qualification ciblée du **24 octobre 2026**, référence `dd2d2267ad06653bcf20439812fb6617d0e5975e`.
ARCH-001 reste ouvert. Le SDK C++,la bibliothèque C,193 headers publics,
l'ABI1.139,les défauts C/C++/Java et le baseline164 restent inchangés par OS.

Les trois constructeurs Java refusaient `maximumEdgeLength=0` et
`maximumEdgeError=0`,déjà acceptés par le propriétaire natif. Le catalogue
partagé annonçait aussi un minimum1e-6 pour ces champs. La validation Java
utilise maintenant le domaine fini non négatif de ces deux paramètres ;leurs
deux minima deviennent0 dans le catalogue et sa documentation générée.
Aucune valeur par défaut,clé,maximum,version de schéma ou capacité n'est modifiée.
Les valeurs négatives,NaN et infinies restent refusées ;−0 garde ses bits.

Les cinq rôles restent ceux des propriétaires existants :valeurs utilisateur
immuables et snapshot de callback,préparation native privée,contrôles/certificats
natifs,admission provider/Engine,autorité d'exécution inchangée. Aucune nouvelle
interface,algorithme Java,publication partielle ou reprise implicite.
La Javadoc précise la frontière :les conversions et capacités natives sont
encore vérifiées à l'utilisation. Les anciens refus typés des valeurs dérivées
restent exercés par la suite FFM existante.

## Cinq catégories

| Catégorie | Régression et résultat par OS |
| --- | --- |
| Domaine des valeurs |24 cas finis non négatifs :0,−0,plus petit sous-normal positif et1,pour deux champs et trois constructeurs ;valeurs et réglages sans rapport conservés |
| Refus scalaires |30 cas :négatif sous-normal,−1,−inf,+inf,NaN,pour deux champs et trois constructeurs ;IllegalArgumentException conservée |
| Transport |Quatre paires de valeurs écrites par le codec existant ;bits des deux champs C conservés,incluant−0 et sous-normal |
| Parcours natifs et propriétaires |SDK natif préexistant :48 constructions/96 directions passent. Après correction,FFM :48 constructions,48 publications Engine via callback,96 directions ;trois partitions,deux échelles,deux axes et quatre combinaisons de réglages |
| Catalogue et régressions historiques |Exactement deux minima changent ;défauts/identités/version et constantes générées conservés ;sept contrats CTest puis check/nativeTest/build/verifyPublication dans un seul graphe Gradle par OS |

Les58 cas distincts de construction/transport passent ;le contrat pur est
exécuté par `contractTest` et repris par `nativeTest`,sans les compter deux fois.
Avant correction,les deux OS produisent14 refus indus sur ces58 cas,alors que
les48 admissions natives réussissent déjà. Rapports rouges et sources avant/après
conservés. Les14 contrats CTest finaux passent ;les tests historiques de
configuration,érosion,détail et capacités passent aussi dans la suite Java complète.
Gradle compile ses classes une fois puis les réutilise pour FFM et publication locale.

Ce lot ne change aucune boucle native et ne revendique aucun gain CPU. Les hashes
des deux SDK complets et bibliothèques C avant/après sont identiques. Aucune
nouvelle grande campagne Recast,mesure de benchmark,session GUI,analyse mémoire
ou flamme n'est déduite de ces contrôles Java/catalogue.

Limites :ce lot qualifie les deux bornes de polygonisation,et non toute la
parité de configuration. Le catalogue indique encore12 sommets contre6 dans le
backend ;Java accepte90° et un budget de point1 avant refus natif. Ces frontières
restent à réconcilier sous ARCH-001. Rasterisation,conversions/identités régionales
et qualifications statiques globales restent ouvertes. Aucun ticket ni case globale clos.

Voir qualification.json,manifest.json,evidence.zip et `verify.py --check-source`.
L'archive contient les scripts,recettes,sources et sorties originales ;les SDK
figés complets restent sous build/java-ground-zero-bounds-20261024/reference.
