# Capsules réservées : parité des consommateurs publics

Qualification du **16 octobre 2026**, PLAN-001/ARCH-001. Le même corpus de
**48 configurations** passe par Engine C++, le véritable ABI C11 et Java FFM
sous Windows : **192 arrivées par interface**, avec empreintes des positions,
nombres de pas et séparations minimales identiques. C++ passe aussi **48/48 sous
Linux**, soit 192 arrivées supplémentaires. Le moteur de navigation reste inchangé.

## Périmètre et contrat

Un unique CSV, embarqué dans les ressources de test Java et emprunté par les
deux exécutables natifs, croise deux hauteurs (0,8/1,2 m), trois dynamiques,
deux transformations, deux ordres et deux fenêtres de départ (10/20 s).
Chaque cas comporte quatre capsules égales, de rayon 0,3 m, sur le même sol
plat. Le constructeur C++ sélectionne explicitement `GroundBuildSettings`,
comme les consommateurs C et Java ; le préréglage produit C++ est différent
et n’est pas utilisé pour cette comparaison.

Chaque hôte fournit la sphère englobante de rayon hauteur/2 et son décalage
vertical hauteur/2. Les contrôles vérifient que les corps restent verticaux.
`arrivalSubregions` conserve les destinations demandées et choisit les places
finales dans leurs régions de rayon 3 m. Aucun algorithme de placement n’est
recopié dans Java ou dans le harnais C.

Configuration explicite des fixtures : CBS borné facteur 1,25, recherche
automatique **1 s/64 Mio**, compteurs fixes ignorés à zéro, cadence de départ
0,05 s et 200/400 ticks. Prévision physique à 1/32 s, au plus 8192 pas et 65536
points ; observation à la même cadence pendant au plus **60 s**. Les défauts,
budgets existants, seuils de sécurité, délais des anciens tests et ABI1.126
ne changent pas. Toutes les nouvelles arrivées ont lieu au plus tard à
**10,28125 s simulées**.

## Quatre catégories de validation

| Catégorie | Résultat | Limite du périmètre |
| --- | --- | --- |
| Consommateurs publics | 48/48 pour chacun des trois ports Windows ; 192 arrivées/port ; 48 empreintes FNV-1a64 des positions identiques entre C++/C/Java | Quatre participants sur sol plat ; pas de physique hôte externe |
| Certification indépendante | Sphères englobantes séparées pendant chaque pas linéaire, régions originales et arrivée au repos ; séparation minimale **0,1042801295 m** | Certificat conservateur de sphères ; aucune nouvelle forme de collision native |
| Portabilité et oracle | C++ Linux 48/48 ; cinq témoins analytiques à trois échelles et neuf refus de parsing sous GCC/Clang ASan+UBSan | Sanitizers du lecteur/oracle isolés ; C/Java Linux non rejoués dans ce lot |
| Anciens consommateurs et revue | **13/13 CTests** du scope, dont les 19 scènes Studio de placement existantes ; Gradle check/nativeTest et publication vers le dépôt de vérification ; deux unités Clang strict passent | Sélection ciblée ; aucune qualification globale du dépôt ou de sa performance |

La séparation est calculée analytiquement sur toute la corde entre deux
observations, y compris les corps déjà arrivés. Les témoins couvrent collision
entre deux extrémités sûres, tangence, séparation verticale, coïncidence et
séparation franche. Le lecteur refuse notamment NaN/infini, débordement,
fraction d’entier et suffixe invalide. Aucun seuil de qualité n’est relâché.

## Écarts numériques entre plateformes

**44 empreintes C++ sur 48** sont identiques entre Windows et Linux. Les cas
12–15 diffèrent après le pas296, près de l’arrivée : les sondes privées sur les
mêmes sources et entrées mesurent au plus **1,474537477 × 10⁻⁶ m** d’écart de
position (jusqu’à trois valeurs float adjacentes). Les nombres de pas, les
arrivées et les séparations minimales sont identiques sur les48cas.

Ces différences ne sont pas effacées des preuves et aucun nouveau seuil de
réussite entre plateformes n’est introduit. Leur opération arithmétique native
précise n’est pas attribuée ; une identité bit à bit entre OS n’est pas
revendiquée. Les contrôles physiques de chaque rejeu restent ceux du contrat.
[Détail des premières divergences](numeric-comparison.json).

## Architecture et limites restantes

Préparation du monde/groupe, publication et observation sont séparées dans les
harnais. C++ possède le fichier par RAII ; les vues de rejeu sont empruntées.
Java ne fournit que les observations hôte et l’oracle indépendant. La complexité
cognitive mesurée des fonctions de test atteint au plus **23 en C,18 en C++** ;
les helpers partagés restent à3. Le contrôle strict conserve une justification
locale pour la copie de bits de taille prouvée : l’Annexe K optionnelle est
absente de MinGW/glibc ; aucun contrôle général n’est désactivé.

Les premiers essais non qualifiés sont archivés : différence de préréglage
Ground, formatage/compilation du harnais, choix C99 incompatible avec les
déclarations du header public, attribut de `fclose` sous GCC et CSV CRLF lu
depuis Linux. Les passages finaux utilisent C11, un propriétaire RAII nommé
et le corpus canonique LF. Aucun échec de ces essais n’est compté comme succès.

Ce lot clôt la parité des combinaisons **décrites ci-dessus**. Il ne rejoue pas
par C/Java les37scènes Studio à huit capsules sur îlot, ni les corps mixtes,
inclinés ou la physique d’une application hôte. La qualification Studio
[37/37 Windows/Linux](../ground-capsule-reservations-20261016/README.md) reste
distincte. Les blocages réactifs9/18 et refus à seize restent ouverts.

Aucun source de `native/src`, `native/internal`, `native/include`, du schéma,
de Java principal ou de Studio principal n’est modifié. Les corpus Recast,
21 benchmarks et flamegraphes du
[lot précédent](../assignment-zero-potentials-20261016/README.md) ne sont pas
relancés ni présentés comme de nouvelles mesures. Le prochain travail Ground
reste la progression réactive et l’ordre d’accès ; PLAN-001/ARCH-001 restent partiels.

## Rejeu et preuves

```powershell
python tools/test/development.py --scope arrival-subregions --build build/Windows/editor --configuration Release --jobs 2 --publication
```

[Observations et configurations](summary.json), [identités et sources](identity.json),
[validation brute](validation.tar.xz), [membres vérifiés de l’archive](archive-members.json),
[manifeste SHA-256](manifest.json). Les recettes retiennent les références et
commandes exactes ; les rapports Linux vivants sont écrits sous `/tmp`, puis copiés.
Les scripts archivés conservent leur emplacement d’exécution sous
`build/ground-capsule-parity-20261016` : les recopier à cet emplacement pour
reprendre leurs chemins, puis utiliser les identités épinglées. Le rejeu normal
des contrats utilise directement la commande `development.py` ci-dessus.

![Observations Windows des trois interfaces](binding-parity.png)

Bleu : C++ ; ambre : C11 ; turquoise : Java FFM. Les marqueurs sont légèrement
décalés horizontalement pour la lecture. Axe du haut : temps simulé, avec la
même fenêtre d’observation ; axe du bas : séparation minimale entre sphères
englobantes, zéro en pointillé rouge. Aucun temps CPU comparatif n’est représenté.
