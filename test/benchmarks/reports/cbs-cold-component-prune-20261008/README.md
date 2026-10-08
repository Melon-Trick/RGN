# CBS : refus local par projection vide de composantes

PLAN-001 / ARCH-001, 8 octobre 2026, parent `cefbffb8fc04af1a5ec929c12d6d223f310fa633`.
Prototype privé, aucun code activé dans main, aucun ticket clos.

## Cinq catégories de validation

1. Architecture et preuve : politiques refus désactivé/projection vide dans
   leurs fichiers, contrat noexcept et table immuable ; kernel de projection
   unique partagé avec le diagnostic corrigé. Observateur local emprunté, paire,
   cap et identité du nœud copiés ; correspondance stricte requise. Le rayon
   typé d'un calcul terminé exclut les déplacements intérieurs, même lorsque
   le scalaire est partiel. Une union de corners vide sous l'intervalle du
   nœud prouve l'absence de départs admis pour ses deux routes fixées. Cette
   preuve n'est ni un coût canonique entier ni un noPath sans contraintes.
   Elle est consommée après le minimum original ; scalaires et agrégats
   n'enregistrent que leurs résultats originaux. Node/cache/ABI inchangés ;
   cap privé copié8 octets, preuve locale sur stack, pas de mémoire retenue.
2. Oracles indépendants : 197676 optima entiers avec refus vide comparé à
   l'énumération,262144 entrées physiques aux plafonds finis/infinis et trois
   échelles,2096 vraies DBM/quatre layouts/deux orientations ; gardes numériques,
   11 identités/caps/preuves discordantes, scalaire partiel, interruptions.
   Huit scénarios de préparation du vrai domaine (quatre layouts/deux ordres)
   démontrent le refus froid et l'absence de contamination d'un autre nœud
   partageant les clés scalaires. Les hits chauds seuls restent inconnus.
   GCC13 Windows,Clang22/GCC13 Linux et ASan/UBSan :quatre builds NDEBUG/Werror.
3. Strict native/fixture≤17 sans nouveau suppressor. Trois mutants compilables
   rouges :entrée de composition désactivée,identité de snapshot ignorée,refus
   écrit illégalement dans le cache scalaire. Sources finales identiques aux
   builds et headers à la revue native. Échecs initiaux conservés :signature
   de fixture/départ incomplet et initialization void,cast bool,producteurs
   de paramètres de revue/replay et alias temporaire disparu. Ils ne qualifient
   rien ; corrections et commandes finales conservées.
4. Consommateurs :21 CTest historiques relinkés avec la bibliothèque privée,
   objets de consommateurs inchangés. Dix sorties CSV Recast Dungeon/Undulating,
   groupes2/4/8/16,mondes originaux/édités et aller/retour vérifiés. Cinq de ces
   consommateurs (optima fixes/catalogue/large,CBS catalogue/Engine) recompilés
   contre les headers candidats puis exécutés. Les deux scopes sont distincts ;
   les objets relinkés ne prouvent pas seuls l'intégration des nouveaux headers.
5. Studio et provenance :20 replays,dix témoins/dix essais,deux12 et huit24
   exacts. Tous les témoins identiques aux historiques hors temps ; caps
  1000000 contrôles/4096 nœuds/64MiB et facteur1 conservés, sécurité simulée
   sur les arrivées. Vingt sources candidates/68 gardes livrés,CRC/SHA,
   producteurs/captures/CSV/commandes et trois figures de sorties natives.
   Bleu :arrivée,rouge :quota ;échelles cohérentes,sans verdict temporel.

## Mesures et décision

| Cas | Arrivées livré→essai | Contrôles livré→essai | Nœuds livré→essai | Tous champs hors temps identiques |
| --- | ---: | ---: | ---: | --- |
| catalog-12-volume-False | 12→12 | 690750→690750 | 817→817 | oui |
| catalog-12-volume-True | 12→12 | 163975→163975 | 53→53 | oui |
| catalog-24-volume-False | 0→0 | 1000000→1000000 | 369→369 | oui |
| catalog-24-volume-True | 0→0 | 1000000→1000000 | 191→191 | non |
| catalog-24-volume-True-order | 0→0 | 1000000→1000000 | 202→203 | non |
| catalog-24-volume-True-transform | 0→0 | 1000000→1000000 | 224→225 | non |
| catalog-24-volume-False-mixed | 0→0 | 1000000→1000000 | 486→486 | oui |
| catalog-24-volume-False-order | 0→0 | 1000000→1000000 | 349→349 | oui |
| catalog-24-volume-False-transform | 0→0 | 1000000→1000000 | 339→339 | oui |
| catalog-24-volume-True-mixed | 0→0 | 1000000→1000000 | 275→275 | oui |

Les huit grands exacts restent au quota. Les différences de routes,états,
scratch et autres champs sont conservées dans les rapports natifs et summary,
sans exception de fixture ni seuil assoupli. Le nombre de nœuds explorés sous
quota ne prouve ni un gain CPU ni une arrivée future. Le prototype n'est pas
activé sur la seule base d'un faible changement de cette métrique.

Le buffer diagnostique25KiB est hors PMR ;aucun verdict mémoire totale ou
CPU. Les absences de rayon,calculs interrompus,hits de cache et paires non
appelées ne fournissent pas de preuve locale. Les échantillons sont limités
à160/requête,les comptes des calculs terminés sont complets dans ce scope.
Java,desktopGUI et autres domaines/corps extrêmes non rejoués ;aucune
qualification globale d'architecture ni garantie de progrès universel.

Suite :mesurer les composantes lors des lectures déjà payées du cache
scalaire avec clé/routes/floors/snapshot identiques et provenance explicite,
puis distinguer leur projection des ticks déjà imposés. Ne pas reconstruire
un rayon d'un scalaire/absence/noPath ni stocker un coût relatif au nœud sous
la clé actuelle. Tout renforcement de coût exige son certificat canonique entier.

Le choix reste cohérent avec [WDG §5–6](https://www.ijcai.org/proceedings/2019/0063.pdf),
[CBSH2-RTC](https://github.com/Jiaoyang-Li/CBSH2-RTC/blob/main/src/CBSHeuristic.cpp)
et [CCBS auteurs](https://github.com/PathPlanning/Continuous-CBS/blob/master/cbs.cpp) :
leurs garanties ne se transfèrent pas automatiquement aux catalogues finis,
départs quantifiés et corps continus RGN. Aucun code externe copié.
