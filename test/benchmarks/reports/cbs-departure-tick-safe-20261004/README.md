# CBS : premier départ et précision des horloges

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `6f9eff2c`.
L’ancien quotient temporel peut sauter le premier tick à arrivée égale quand
l’horloge absolue est grossière : à 1e20 s, quantum .125, il choisit 131071
au lieu de 65537, mêmes arrivées. La matrice indépendante est rouge sur le
kernel de référence, verte après. La graine rapide n’est utilisée que lorsque
les ticks sont exactement convertibles et le quantum dépasse une marge de
précision ; sinon le scan paresseux commence à zéro et reste entièrement payé.
Il peut épuiser le budget configuré : aucun travail caché ni crédit ajouté.

## Cinq catégories

1. **Contrats et numérique** : 18 432 domaines comparant graine canonique,
   graine zéro substituable et oracle indépendant ; 1 920 optima avec huit
   horloges signées, trois quantums, caps, exclusions, route imposée et trous
   d’acceptation, même matrice rouge/vert. 3 780 domaines de couverture sur
   sept exposants −1000…1000, signes, voisins flottants et ratios de granularité.
   15 frontières numériques ; six refus budget/annulation du fallback et
   douze préfixes ordinaires par kernel historique/courant. Les 36 864 optima
   CBS existants et capacités corporelles/repos sont conservés.
2. **Anciens lots/parité** : CBS 11/11 après les derniers oracles, scope
   élargi Recast/mondes édités/deux directions 18/18 ; coordination
   C++/C/Java 35/35, toute la suite Gradle nativeTest, Javadoc/publication.
   Pas de qualification globale, autre plateforme ou physique hôte.
3. **Studio** : quatre originaux et six variantes (ordre, repère, corps/vitesses,
   deux sens). Tous les champs non temporels exactement égaux à la référence :
   routes, coûts, arrivées, sécurité, travail, états et scratch. Deux 12 réussis ;
   huit 24 toujours refusés au million, zéro arrivée, originaux 371/198 états.
   Une sécurité d’agents immobiles ne prouve pas leur progression.
4. **Performance protégée** : 21 contrats et 21 comparatifs historiques,
   seuils/workloads inchangés ; huit catalogues natifs physiques sur le même
   objet de test, huit tours et contrôle stable. Travail, scratch, routes,
   coûts/statuts/admissions conservés. Médianes **385.48
   → 390.03 ms** (environ +1,18 %, garde
   existant respecté), contrôle **384.96 ms** ;
   aucune revendication de gain CPU. Le coût du fallback numérique est explicite.
5. **Architecture/intégrité** : contrats consommés `ReservationDepartureTickSeed`
   et `ReservationRouteDepartureSearch`, graine/recherche par route dans leurs
   fichiers `departure/`, composition canonique distincte. Parcours du catalogue
   **38 → 8**, recherche **12**, graine **6**, marge pure **1** ; objectif/repos
   et admission partagés, aucun moteur copié. Valeurs possédées, catalogues et
   callbacks empruntés synchrones, aucune allocation ou référence retenue.
   CBS consomme ce kernel ; la priorité partage le prédicat de repos et conserve
   sa politique collective. Deux unités au lint strict, sources/hashes égaux
   main/WSL, même bibliothèque dans Studio et les deux campagnes temporelles.
   Java/RGN/IDE/diff vérifiés, aucun type Java qualifié hors import ni mode/ABI
   ajouté. Aucun dossier source n’est devenu vide ; aucun source retiré.
   Audit transversal et PLAN-001 restent ouverts.

## Pourquoi la graine reste conservatrice

On prend scale=max(|base|,|seuil|,cap×quantum,quantum), epsilon du double.
Le fast path exige cap < 2^(digits−1), scale fini et quantum > 16×epsilon×scale.
Les conversions entières sont alors exactes ; les erreurs cumulées du calcul
d’arrivée et du quotient restent inférieures au tick de garde. C’est notre
borne conservatrice dérivée des erreurs d’arrondi, pas une constante de scène.
Quand elle n’est pas certifiée, zéro couvre tous les ticks finis et le port
d’expansion facture chaque option avant objectif/acceptation/ceiling.
Le raisonnement utilise les opérations binaires correctement arrondies du
build validé ; les autres environnements restent à qualifier. Voir la source
primaire sur [les erreurs relatives et ulps](https://docs.oracle.com/cd/E19422-01/819-3693/ncg_goldberg.html).
Les tests finis complètent ce raisonnement sans établir un progrès universel.

![Plateau mesuré en natif](tick-plateau.png)

Bleu : arrivée représentable moins horloge ; gris : seuil ; rouge : ancien
tick 8191 ; vert : premier admissible 8184. Route 1 suit route 0 en cas d’égalité.
Les 8185 inspections corrigées contre une inspection antérieure montrent le
coût de la complétude sur ce cas, sans comparaison de vitesse. Données natives,
axe commun, attente de premier tick calculée par énumération indépendante.

| Scène | Contrôles inchangés | États inchangés | Scratch inchangé (octets) |
| --- | ---: | ---: | ---: |
| catalog-12-volume-False | 704224 | 907 | 3588096 |
| catalog-12-volume-True | 163975 | 53 | 2824544 |
| catalog-24-volume-False | 1000000 | 371 | 5861752 |
| catalog-24-volume-True | 1000000 | 198 | 5548912 |
| catalog-24-volume-False-mixed | 1000000 | 558 | 6630896 |
| catalog-24-volume-False-order | 1000000 | 369 | 5832064 |
| catalog-24-volume-False-transform | 1000000 | 361 | 5741000 |
| catalog-24-volume-True-mixed | 1000000 | 435 | 6469024 |
| catalog-24-volume-True-order | 1000000 | 214 | 5590264 |
| catalog-24-volume-True-transform | 1000000 | 234 | 5617432 |

Les corrections initiales de producteurs/adaptateur de test sont décrites dans
archive-admission.json ; l’échec de scope initial est conservé. Aucun seuil,
quota public ou workload n’a été relâché, aucune identité de fixture en production.
Prochaine action : poursuivre contact/contraintes des 24 sous contrats et
budgets inchangés, conserver optima finis, variantes et refus historiques.

Linux x86_64, Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1, JDK25,
CPU ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF ; WSL
c738208ce6e18a2b83eb3d1b52e892d73479ad5f synchronisé, physique not_simulated.
Rejouer les producteurs sur 6f9eff2c, appliquer integrated/, réutiliser le build
et la référence native préservée ; les rapports vivants restent sous Linux /tmp.
[evidence.zip](evidence.zip) : **797 entrées**, **1574000
octets**, SHA-256 `c733c4265ba6de8acc8e1f73d922da25f74f4db28cc7ee1def5d28701daee56f` ; ZIP relu.
[Manifest](manifest.json), [résultats](summary.json), [gardes](guards.json).
