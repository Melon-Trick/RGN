# Échéances désactivées — 12 octobre 2026

Référence livrée : `32ba137eb97b3ff9ba63ecb82c5dff4841f67059`.
Le framework d'exécution évite désormais la lecture de l'horloge lorsque
l'échéance vaut `steady_clock::time_point::max()`, conformément au contrat public
`QueryControl`. Les flags d'annulation sont toujours consultés à chaque appel,
avant l'échéance ; toute échéance finie garde sa lecture monotone.

## Cinq catégories vérifiées

1. **Profil CPU du code livré** : deux préparations natives Linux GCC 13.3
   Release `-O3 -g`, frame pointers, CPU-clock utilisateur à 997 Hz. FlameGraph
   figé sur `d9fcc272b6a08c3e3e5b7919040f0ab5f8952d65`, poids des périodes CPU,
   aucun échantillon perdu ni feuille inconnue ; certains parents restent inconnus.
   Horloge (`__vdso_clock_gettime`) : 9,27 % du CPU propre sur le mixte exact, 12,45 % sur le retour
   borné inversé ; `VolumeQueryPolicy::allow` en représente 7,96 et 10,81 points.
   Routage incrémental : 25,98/6,61 % inclusifs ; clearance : 17,57/21,47 % inclusifs.
   Ces profils servent à attribuer le travail, pas à comparer les durées Windows/Linux.
2. **Régression rouge/verte** : observation de la vraie horloge via le linker GNU,
   sans fausse horloge ni port de production ajouté. Référence : 32 lectures pour
   32 polls désactivés, échec attendu ; candidat : zéro lecture, succès.
   Finite proche de max/expirée : une lecture ; annulation primaire ou runtime
   prioritaire : zéro lecture. Nulls et remise à zéro des flags vérifiés.
   MinGW 13 Release, GCC 13 Release et Clang 22 ASan/UBSan stricts passent.
   Le wrapper utilise un symbole libstdc++ spécifique ; ce contrôle est conservé
   dans les preuves, les contrats portables restent dans `framework_tests.cpp`.
3. **Consommateurs et anciennes situations** : framework 29/29,
   mouvement/Recast/Studio 12/12, CBS/Recast/catalogues 24/24 sur le build Windows
   configuré réutilisé ; corpus édités et deux sens conservés. Gradle `check`
   et `nativeTest` FFM passent, sans runner Java autonome. Le premier build
   interrompu par l'utilisateur reste archivé et ne compte pas comme succès.
4. **Temps et ressources contrôlés** : cinq variantes, chacune à 1M polls,
   une chauffe et huit triplets alternés avec la politique inchangée du framework.
   Sans échéance : **28.775 → 2.077 ms**.
   Finite, expirée et deux annulations respectent aussi les seuils existants
   (10 % ou 5 ms) ; cela ne démontre pas un gain sur ces quatre variantes.
   Le benchmark historique `volume-query` et ses métriques de routes/allocations
   passent le même comparatif ; pas de modification du workload ni des gardes.
5. **Quatre grands catalogues originaux** : exact standard, exact mixte,
   exact transformé, retour borné avec ordre inversé. Tous les champs hors durée
   sont identiques avant/après sur la même plateforme, ressources comprises.
   Mixte exact, trois triplets contrôlés : **42.770 → 37.738 s
   (−11.8 %)**, contrôle stable, verdict `passed`.
   Trois triplets de ce scénario coûteux ne remplacent pas huit triplets de tous
   les benchmarks. Tous ces replays exécutent **zéro pas simulé**.

## Contrat, architecture et limites

`CancellationView` est empruntée, sans allocation ni changement d'ownership.
`execution_detail::interruption` centralise la priorité et le contrôle du temps ;
les adaptateurs de domaine gardent traduction du statut et observateurs.
La sentinelle max est un invariant du contrat, aucun réglage métier hardcodé.
Le changement enlève un travail inutile dans l'implémentation existante : aucun
nouveau cache, source algorithmique, interface artificielle, ABI ou configuration.

Le profil natif Linux du retour borné reproduit intégralement le résultat de
catalogue Windows. Sur le mixte exact, seule `search_bytes` diffère de quatre
octets : 5 951 824 Linux contre 5 951 820 Windows. La sonde de l'allocation PMR
de `vector<bool>` pour 24 flags montre 8 octets/capacité 64 contre
4 octets/capacité 32, selon `unsigned long`. Ce constat explique la différence
observée sans preuve par pile d'allocation que cette spécialisation en est
l'unique cause. Aucune comparaison entre plateformes n'est normalisée en cachette.

Le premier essai de profil s'est arrêté sur une égalité interplateforme stricte
avant la copie ; ses données perf temporaires n'ont pas été conservées. Commandes,
logs et refus restent archivés, sans compter ce run comme preuve. Le rejeu a
conservé les captures complètes avant la validation ; source/build Linux restent
persistants, seuls les rapports actifs sont sous `/tmp` puis copiés terminés.
Un wrapper initial avec linkage C a été refusé par Clang (retour de classe
`time_point`) ; ses premières sorties brutes n'ont pas été conservées.
La variante finale utilise le linkage C++ et les noms de symboles explicites ;
ses sources, commandes et six sorties rouge/verte sont retenues.

Les huit grands exacts dépassent toujours les caps initiaux (1M travail,
4 096 états, 64 Mio). Le borné garde sa référence datée de dix grands catalogues
et 216 arrivées ; ce lot ne démontre aucune nouvelle arrivée. Le noyau privé,
les diagnostics à quota augmenté et l'essai de borne par plan z restent hors main.
Pas de comparaison chiffrée Mercuna, nouvelle garantie universelle ou conformité
globale de l'architecture. D'autres lectures directes d'échéance restent à revoir
dans Ground, Surface, MotionPlan, provider géré, batch et sessions sous ARCH-001/PLAN-001.

Prochaine action : attribuer le coût du routage incrémental à son noyau/son mode
et à l'orchestration des routes ; traiter séparément la recherche CBS exacte
au quota initial. Toute extension doit garder routes, contrats, ressources,
progrès borné historique et configurations utilisateur.

![Contrôles sans échéance](poll-clock.png)

![Préparation du mixte exact](mixed-clock.png)

Orange : référence avant ; bleu : candidat ; violet : même référence de contrôle.
Axe commun en ms par figure ; limite admissible de médiane en pointillé.

![Profil CPU de la référence](cpu-reference.png)

Les parts inclusives peuvent se recouvrir : ne pas les additionner comme une
partition. Figures issues des sorties natives et périodes CPU, générées via
`tools/visualization`, inspectées. Les flamegraphs SVG et leurs piles sont archivés.

`evidence.zip` conserve producteurs, sources avant/après, entrées originales,
sorties/logs/JUnit, captures perf complètes et échecs ; manifest SHA-256 relu.
Binaires de référence/candidat locaux préservés sous `build/`. Pour rejouer :
extraire les producteurs sous `build/execution-unlimited-clock-20261012`, conserver
la référence Release avec `prepare.py` avant application du diff, exécuter les
scopes développement `framework`, `motion-tracking`, `cbs-scale`, puis
`clock_controls.py`, `poll_measure.py`, `measure.py`, `native_replays.py`,
`control_mixed.py` sans builds concurrents ; générer les figures avec `render_clock.py`.
Les producteurs de profil de référence sont archivés dans `reference-profiles`.
MinGW et GCC Linux sont deux builds distincts ; aucun nouveau verdict ARM64/macOS.
