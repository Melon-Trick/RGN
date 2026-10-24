# Hooks Ground adaptés : contrats conservés

Qualification du **24 octobre 2026**, référence `b05f4c2c`, LINT-002/ARCH-001.
Quatre implémentations privées adaptées sont remises en ordre : états et fonctions
locales en namespace anonyme, imports directs `cstddef`/`cstdlib`, `std::size_t`,
`std::malloc/free` et pointeurs nuls typés. Les notices d'origine sont conservées.
Aucun header, macro d'assertion, hint, interface de callback ni défaut modifié.

Les ports existants restent des fonctions typées substituables, séparées pour
construction et requête. Le kernel lié emprunte les adresses enregistrées et les
invoque synchroniquement. La sélection reste externe, sans nouveau dispatcher,
bus, classe virtuelle ou propriétaire d'exécution. Le contrat de reconfiguration
et ses limites sont explicités dans les sources et `docs/frameworks.md`.

## Cinq catégories

1. **Propriété et échec.** Les arguments nuls restaurent indépendamment le membre
   correspondant de la paire par défaut. La libération nulle ignore le callback.
   Tailles/hints et refus nuls restent transmis tels quels. Le défaut conserve
   l'interopérabilité C `malloc/free` ; quatre annotations locales motivées gardent
   ce contrat. Le pointeur de callback est emprunté, sans acquisition de son code
   ou contexte : l'appelant assure durée de vie, synchronisation et compatibilité
   du free actif avec tous les blocs encore détenus. Les registres restent globaux
   à chaque instance liée du kernel ; aucun service par monde ni verrou ajouté.
2. **Revue stricte.** 21 diagnostics avant, zéro après :17 corrections de portée,
   imports et null ;quatre avis malloc/free qualifiés sous leur contrat. Format
   des quatre implémentations passant, aucune règle globale désactivée. Les
   headers adaptés gardent leurs exceptions/style historiques ; aucune propreté
   de tous les headers Ground ou des autres kernels déduite.
3. **Code et signatures.** Quatre objets SDK par OS, soit8 comparaisons. Toutes
   les sections code/données/unwind observées gardent leurs octets et tailles.
   Désassemblage et relocations sont identiques après retrait du seul préfixe
   `(anonymous namespace)::` des noms privés, avec le chemin objet neutralisé.
   Les dix fonctions globales gardent leurs signatures par OS. Les fichiers objets
   et bibliothèques diffèrent en métadonnées/noms privés :aucune identité brute
   d'archive/DLL n'est revendiquée. Les huit objets, sections et recettes sont retenus.
4. **Consommateurs et modes.** 20 exécutions historiques avant/après Windows/Linux :
   Ground, contours avec refus d'allocation, propriété de construction avec faute
   C++, partitions et port C LOD.16 exécutions autonomes des sondes croisent les
   deux versions, les deux OS et quatre modes :debug, `NDEBUG`, assertions
   désactivées, puis désactivées avec `NDEBUG`.696 vérifications passent, sorties
   identiques par mode/OS. Paires par défaut/personnalisées/partielles, reset,
   refus et taille nulle sont vérifiés. Le callback d'assertion conserve texte,
   fichier et ligne ; il peut rendre la main. `NDEBUG` garde le callback personnalisé
   actif ; le flag de désactivation empêche l'évaluation. L'absence des fonctions
   de registration Query sous ce dernier flag est conservée, comme leur présence
   côté Builder. Aucun abort par défaut Windows n'est déclenché par les sondes.
5. **Mémoire.** Huit processus Memcheck avant/après sous les quatre modes :120
   allocations/libérations cumulées,zéro erreur/fuite. Huit ASan/UBSan compilent
   directement la sonde et les quatre implémentations ; l'unité d'assertion Query
   est volontairement vide en mode désactivé. Aucun résultat mémoire global SDK déduit.

Les sources, notices, headers conservés, scripts, objets et journaux complets sont
archivés dans `evidence.zip` :

```sh
python test/benchmarks/reports/ground-hook-contracts-20261024/verify.py --check-source
```

ABI1.139, budgets et baseline164 conservés. Aucun nouvel algorithme, allocation
propriétaire, mode public, gain CPU ou qualification de navigation ajouté. Le code
machine conservé et les sondes permettent de garder les preuves précédentes datées ;
pas de campagne FFM/Recast/GUI/benchmark relancée pour ces hooks. Les autres constats
Ground, ses bornes arithmétiques et les registres privés globaux restent des limites
sous ARCH-001/LINT-002. Remaining120 cochées/102 ouvertes,11 tickets actifs.
