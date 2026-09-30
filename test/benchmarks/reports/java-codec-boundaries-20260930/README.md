# Frontières des codecs Java — ARCH-001, 30 septembre 2026

`NativeMemory` mélangeait protocole mémoire, géométrie, requêtes, profils,
trajectoires, contrôle du mouvement, liens et configurations de terrain.
Ses **36 méthodes** ont désormais **12 propriétaires** : allocation/en-têtes dans
`internal/framework/memory/NativeStructures`, géométrie dans le codec existant,
autres conversions dans leurs souspackages métier. Les 37 alias de tailles sont
remplacés par les constantes `NativeAbi.Size` déjà autoritaires.

Tous les consommateurs sont migrés directement. L'ancienne façade est supprimée ;
les packages internes restent non exportés. Le contrat binaire, les validations,
les tailles/offsets, l'ordre des conversions et le contrôle de runtime 64 bits sont
conservés. Il n'y a ni algorithme natif recopié ni allocation ajoutée aux conversions.

## Preuves

`validation.zip` conserve le point de comparaison, le refus intermédiaire du garde
de génération, le checkpoint final, l'équivalence et le rapport de duplication.

- **36/36 corps équivalents** après normalisation explicite des propriétaires et
  constantes renommées ; aucun changement de calcul ou de branchement.
- **6/6 contrats CTest** : ABI/layouts C et Java, parité et ses mutations,
  configuration générée, nouveau garde des frontières et ses six cas.
- **Suite Java FFM complète, contractTest, Spotless, Javadoc et publication Maven
  locale passent**. Checkpoint final : 57,37 s, dont 35,67 s pour Gradle.
- **12 sources / 852 lignes / 11 476 tokens**, zéro clone trouvé par jscpd aux
  seuils existants de 12 lignes et 100 tokens. Ce résultat couvre uniquement les
  codecs extraits, pas tout le dépôt.

Le garde refuse une dépendance métier dans le framework mémoire, y compris sous
forme qualifiée, un codec géométrique dépendant de navigation, le retour de
`NativeMemory` et l'export JPMS des packages internes. Il ignore les exemples dans
les chaînes et commentaires. Il est inscrit dans CTest et la portée `bindings`.

La première compilation a révélé les imports de collections manquants dans le
codec géométrique et une ancienne constante locale ; ils sont corrigés. Le garde
de configuration a ensuite refusé des imports ajoutés au fichier généré : ce
fichier est restauré, sans changement du générateur ni de ses valeurs.
Les avertissements `libunwind` produits pendant certaines exceptions natives
existent aussi au point de comparaison ; les assertions FFM passent.

## Suite

Le regroupement des autres adaptateurs `internal`, le découpage de
`NativeFunctions`/`NativeAbi`, le kernel natif et Studio restent à revoir. Cette
extraction valide une frontière réelle ; elle ne clôture pas ARCH-001.
