# CBS : identités du cache compactes et sans perte

PLAN-001 / ARCH-001 / REG-002, **5 octobre 2026**, référence `f699b76c`.
Le cache partagé conserve 2 048 slots, les mêmes clés logiques, collisions,
certificats et lectures payées. Son entrée passe de **64 à 56 octets** dans le
domaine relatif admis : **16 384 octets de scratch PMR économisés** sur chacune
des dix scènes Studio. Aucun renforcement de groupes refusé n'est sélectionné.

## Cinq catégories

1. **Identités et substitution** : 4 144 cas de conversion, dont 48 refus
   explicites ; acteurs aux frontières 31/32/63/64 bits, mots de masques,
   ticks et payloads IEEE complets. La suite historique partagée exécute
   491 520 identités / 2 457 600 lectures pour chaque stockage : les 64 bits
   de routes, tous les ticks singleton, certificats exacts/partiels, signed
   zero, noPath, collisions et copies après éviction. Les acteurs uint64
   historiques restent dans le test du stockage complet ; le stockage compact
   exerce la même suite jusqu'à UINT32_MAX. Deux politiques de priming partagent
   leurs 2 560 cas avec les deux stockages ; minima par masque indépendants.
2. **Budgets et ownership** : 32 seuils PMR, capacités 1/7/16/2 048, refus
   avant allocation si la capacité manque et aucune mémoire vivante au retour.
   48 préfixes budget/cancel sur lookup/probe, chaque côté non représentable,
   zéro quota et zéro scratch ; deux écritures refusées conservent l'ancienne
   entrée et n'ajoutent aucune lecture. Sept frontières de composition, dont
   2^32−1/2^32/2^32+1 et UINT64_MAX, vérifient le fallback complet sans construire
   de domaine immense. Les IDs hôtes opaques restent uint64 ; seuls les indices
   denses privés capturés dans la vue admise déterminent la disposition.
3. **Consommateurs et plateformes** : CBS **11/11**, élargi/Recast **18/18**
   (mondes édités, deux sens), coordination **35/35**, Gradle nativeTest,
   Javadoc et publication locale. Les nouveaux contrats et la suite historique
   passent Clang22/Linux et GCC13/Windows x86_64 O2 stricts. Après réparation
   SRP des tests et includes directs, CBS11 est rejoué ; bibliothèque native
   et Studio identiques par SHA, preuves Recast/coordination/Java conservées.
4. **Studio et performances contrôlées** : quatre originaux avant six variantes
   mixtes, ordre inverse et transformation. Tous les champs non temporels hors
   scratch sont exacts : routes, objectif, admissions, travail, états, physique
   et arrivées. Les deux12 arrivent ; les huit24 restent refusés au million.
   Vingt benchmarks reliés au même objet de driver : 19 binaires identiques,
   navigation-engine seul modifié, contrat absolu et huit rounds avec contrôles
   passants. Huit catalogues 2/16/64/128 dans les deux sens passent les mêmes
   gardes de ressources et timings contrôlés. L'adaptateur conserve toutes les
   colonnes fonctionnelles et les octets mesurés ; son hash normalise uniquement
   la colonne scratch déjà comparée par le garde commun. Aucun seuil modifié,
   aucun gain CPU revendiqué ; streaming refusé/inconclusif conservé par identité.
5. **Architecture et conventions** : concept explicite stateless/noexcept,
   une disposition par fichier, moteur de slots unique, stockage consommé par
   son contrat et composition centrale. Aucun branchement de format dans
   l'algorithme, aucune conversion ABI ou logique Java. Trois unités Clang-tidy
   strictes passent : disposition≤1, composition1, lecture4, scalar8, preview11.
   Nouvelle fixture≤18 ; préfixes20→6 après partage de l'audit de refus et
   séparation des côtés. Anciennes fixtures verifyPolicy174/verifyPrefixReuse40,
   storedValueBits25/verify93 et constrainedPairBounds22 restent sous ARCH-001
   et PLAN-001 ; aucune conformité SRP globale. Imports Java, identité RGN,
   IDE et diff passent. Aucun dossier/package devenu vide dans ce lot.

## Représentation et portée

Les deux indices d'acteurs uint32 occupent un mot uint64. Les quatre autres
mots logiques restent uint64, y compris le payload IEEE compacté du premier
scalaire. Les clés sont décodées avant les helpers existants d'identité : le
hash et la politique de remplacement demeurent inchangés. La conversion d'une
identité hors capacité retourne absent ; le propriétaire renvoie invalidRequest
après admission du travail et avant PMR. Les écritures invalides échouent avant
remplacement. Au-delà de 2^32 acteurs admis, la composition conserve six mots
uint64 ; le stockage historique par défaut reste complet.

La bibliothèque de référence est retenue sous Linux avec son SHA. Le ZIP
contient les sources qualifiées, producteurs, logs, scènes et mesures brutes ;
CRC et SHA de chaque entrée sont vérifiés. Pour reproduire, partir du commit
de référence, appliquer `source/` de l'archive puis utiliser les scopes de
`tools/test/DEVELOPMENT.md` et le protocole `tools/test/NATIVE_REGRESSION.md`.
L'archive exclut les binaires et bibliothèques locales et distingue les essais
préliminaires des sources finales ; elle ne certifie pas un build desktop entier.

## Limites et suite

Le gain porte sur le scratch du cache CBS relatif, sans allouer de stockage
supplémentaire. Il ne qualifie pas la mémoire totale du processus, une foule
universellement faisable, ARM64/macOS, les modes numériques extrêmes C/Java ou GPU.
Les grands catalogues, Ground/modèles mixtes et la fluidité restent ouverts.
Les groupes entiers précédemment refusés restent exclus ; ne pas utiliser cette
économie pour masquer leur régression de 576 octets ou relâcher un quota.
Prochain lot : séparer les responsabilités des campagnes de cache historiques
en conservant leurs compteurs et oracles, puis reprendre le renforcement CBS
sur sa nouvelle référence propre avec les quatre gardes originaux en premier.

![Scratch mesuré et travail inchangé](scratch.png)
Gris : référence ; vert : clés compactes ; bleu : contrôles. Axes communs,
configuration réelle et quotas inchangés ; un refus à 24 demeure un refus.
