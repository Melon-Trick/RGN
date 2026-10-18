# Représentation des prévisions — 18 octobre 2026

La suppression de points affines **avant** décalage temporel est exclue en l'état.
Un contre-exemple dans l'index CBS natif montre qu'elle peut perdre un contact
après addition d'un délai de 0,15 s. Le code livré conserve les points bruts ;
le [correctif de contacts précédent](../continuous-contacts-20261018/README.md)
n'est pas remis en cause par cet essai privé.

La prochaine intégration vise un stockage plat de 20 octets par point logique,
avec restitution exacte des bits. Le prototype par séries, plus compact mais
trop lent à lire, reste exclu. **Aucun de ces stockages n'est intégré ici.**
Ce lot conserve le diagnostic, ses contrôles et une régression permanente de
l'index, sans changement des algorithmes, ABI, valeurs par défaut ou budgets.

## Pourquoi l'équivalence affine locale ne suffit pas

Le prototype certifie l'équation affine depuis les primitives par entiers
dyadiques partagés : degré deux, huit monômes, capacité dérivée de 133 mots.
4 407 cas comparés aux fractions rationnelles Python passent. Son collecteur
conserve l'origine et les deux derniers points bruts ; 409 flux, dont 96 horaires
natifs, sont vérifiés sous quatre arrondis, FTZ/DAZ et sanitaires ciblés.
Dans ces horaires, 75 352 points deviennent 41 812 sans changer la trajectoire
réelle **aux temps originaux**, ni les ancres conservées.

Mais `ReservationTrajectoryIndex::point` ajoute le délai à chaque temps en
binary64. Cette construction arrondie ne préserve pas nécessairement les
rapports de durées. Un point supprimé peut donc devenir nécessaire après
décalage, même si les temps décalés restent strictement croissants. Le rejeu
natif avec l'archive native figée du lot précédent compare les mêmes segments
avec/sans ce point : contact brut présent, contact compact absent. Cas conservés
avec quantum 1,5 et quantum float 0,05, délai 0/0,15 ; un cas à grand décalage
complète la sonde. Le test permanent étend le délai ordinaire aux trois axes et
aux deux sens, soit 24 variantes, sans supprimer les régressions précédentes.

Les observations physiques, horodatages, stamps de support et consommateurs de
trafic ont leurs propres contrats. La seule égalité d'une courbe réelle avant
transformation ne suffit pas à autoriser une modification de leurs échantillons.
Le stockage proposé conserve donc **tous** les points logiques et leurs bits,
avant ces opérations ; il ne réinterprète pas les budgets de travail.

## Comparatif de trois stockages privés

| Représentation | Accès | Propriété retenue |
| --- | --- | --- |
| `vector<NavigationTimedPoint>` | O(1) | Référence x64 : 24 octets par élément, dont le padding |
| Plat de cinq mots uint32 | O(1) | Trois floats et les deux moitiés du double, 20 octets ; aucune interpolation ni conversion numérique |
| Records littéraux/séries de bits | O(log R) | Record de 48 octets : deux tuples littéraux ou progression modulaire des quatre champs ; R records, index de fin conservé |

Le format plat construit en O(N) amorti, avec O(N) stockage retenu et O(1)
travail local par ajout/lecture. Les allocations et copies dues à la croissance
du vecteur restent distinctes. La lecture de champs entiers évite les accès
double non alignés et les dépendances à l'arrondi. La représentation par séries
garde aussi les bits exacts, mais la recherche de record alourdit chaque lecture ;
ce coût ne doit pas être caché derrière une meilleure taille mémoire.

Sur les mêmes **96 horaires natifs / 75 352 points logiques** :

| Stockage | Données actives | Capacité des buffers |
| --- | ---: | ---: |
| Brut | 1 808 448 o | 2 359 296 o |
| Plat 20 o | 1 507 040 o | 1 966 080 o |
| Séries de bits | 1 135 248 o | 1 747 968 o |

Ces mesures concernent les buffers de points du prototype GCC13/libstdc++ Linux
x64, pas le RSS, un ledger complet ou la mémoire du solveur. Le format plat
économise 16,7 % dans ce poste ; les séries économisent 25,9 % de capacité.
Les nombres de points logiques et les limites configurées restent inchangés.

## Cinq catégories de vérification

| Catégorie | Preuve et résultat |
| --- | --- |
| Oracle affine indépendant | 4 407 triplets, motifs arbitraires, frontières voisines, sous-normaux, valeurs extrêmes et invalides ; zéro écart avec Fraction |
| Collecteur et ancres | 409 flux, 404 admis et cinq refus de capacité attendus ; égalité rationnelle à tous les anciens points, première/deux dernières ancres conservées ; cela ne qualifie pas les opérations ultérieures |
| Contre-exemple consommateur | Sonde liée à la vraie archive native ; régression index de 24 variantes, rejouée sous `development.py` sur Windows et Linux ; production inchangée |
| Restitution et sanitaires | 209 jeux / 102 574 tuples : les quatre champs du stockage plat et des séries sont restitués bit à bit, y compris motifs arbitraires et zéros signés, sous quatre arrondis et FTZ/DAZ ; ASan+UBSan et Memcheck passent |
| Mesures contrôlées | Huit tours référence/candidat/contrôle, warmup et affinité CPU unique, mêmes 102 574 tuples ×20 ; checksum et nombres logiques identiques. Plat passe les contrôles, séries refusent ; le rapport global reste **failed** pour conserver ce rejet |

Médianes internes du microbenchmark, en ms ; le brut est remesuré pour chaque
comparaison et ses contrôles symétriques sont conservés :

| Opération | Brut / plat | Plat | Brut / séries | Séries |
| --- | ---: | ---: | ---: | ---: |
| Construction | 5,744 | 4,960 | 5,983 | 15,401 |
| Lecture séquentielle par indice | 1,583 | 1,605 | 1,633 | 36,720 |
| Lecture aléatoire | 4,192 | 4,198 | 4,403 | 62,436 |

![Capacité et coût isolés](representation.png)

À gauche : capacités cumulées des horaires natifs. À droite : coût relatif au
brut dans le microbenchmark, axe logarithmique, plus bas = mieux. Ces mesures
isolées ne constituent pas une accélération native ou une qualification Studio.
La série est rejetée, sans assouplir les seuils du framework de régression.

## Suite et limites

Créer un contrat de lecture des points indépendant du `span` contigu, puis
raccorder le stockage plat dans les propriétaires de prévisions. Garder l'API de
sortie brute et la parité C++/C/Java/Studio ; qualifier les pics de croissance,
snapshots et buffers simultanés au ledger, les annulations et les observations
par pas, les stamps et les délais, puis les replays et profils historiques.
Ne pas matérialiser une copie brute non admise pour satisfaire un ancien port.

Les quotas de points logiques ne deviennent pas des quotas de records ou
d'octets par renommage. Les refus de catalogues à seize/64 restent ouverts et
conservés. Ce diagnostic ne livre ni compaction, ni nouvelle configuration,
ni nouveau succès de scène ; `remaining` reste à 108 cochées / 104 ouvertes.

Les sources primaires consultées distinguent les représentations exactes des
échantillons : [Gorilla](https://www.vldb.org/pvldb/vol8/p1816-teller.pdf) utilise
des deltas de temps et des XOR de flottants ; [Parquet](https://parquet.apache.org/docs/file-format/data-pages/encodings/)
documente les valeurs IEEE et les encodages par blocs. Le prototype est propre
au dépôt ; aucune bibliothèque ni implémentation externe n'est intégrée et les
résultats publiés de ces systèmes ne sont pas attribués à RGN.

`validation.tar.xz` contient recettes, sources, cas, résultats, contrôles de
timing refusés et rapports de développement ciblés ; les exécutables restent
locaux. `manifest.json` est vérifié après réouverture, `qualification.json`
résume les preuves et les limites. Les données WSL sont produites dans `/tmp`
puis copiées à terminaison.
