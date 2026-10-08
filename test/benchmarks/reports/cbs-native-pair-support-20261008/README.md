# Supports de coût CBS sur les ports natifs — 8 octobre 2026

PLAN-001 / ARCH-001. Cinq catégories qualifiées pour le service interne de
supports, sans activation dans la recherche et sans clôture de ticket.

Le banc précédent supposait des horloges linéaires et des départs tous admis.
Le nouveau service `CbsCompletePairCostSupport` emprunte l'énumérateur natif :
capacités de repos, départ différé, freinage, trous unaires, masques et minimum
propagé restent chez l'oracle existant. Le service de collisions est également
emprunté. La composition choisit l'énumération via un contrat ; contrat de
résultat, options unaires, jointure au coût exact et compatibilité disjointe ont
des responsabilités séparées. Aucun moteur CBS, algorithme Java ou test par
identité de scène n'est ajouté.

## Sens du résultat et ressources

La preuve dyadique porte sur le snapshot complet. Un coût scalaire « exact »
pour une relaxation n'est pas un optimum physiquement réalisable : le service
peut produire un support complet vide à ce coût. Ce résultat ne prouve pas
l'absence de solution à un coût supérieur. Une preuve absente, un coût hors
grille, des minima ambigus ou une paire invalide sont refusés explicitement.

Les choix sont possédés par un résultat PMR non copiable. Les callbacks et
les entrées restent empruntés pendant l'appel synchrone. Travail, interruption
et allocations passent par les ports existants ; les exceptions échappent
avant publication. Aucun nœud de recherche n'est admis par ces services.
Les contraintes de différences du parent et les autres participants sont
relaxés : un témoin de compatibilité ne certifie pas la faisabilité du nœud.
Un futur consommateur doit vérifier la provenance des minima payés et leur
identité complète ; ce service ne choisit ni ne renforce une borne.

## Cinq catégories

1. **Départs et objectifs** : 6 912 comparaisons exhaustives par toolchain,
   soit 27 648 au total. Oracle natif et oracle indépendant, masques, minima
   imposés, deux quanta, 64 variations de repos/freinage/vitesse/accélération
   et trous unaires. Les alternatives au même coût restent toutes présentes.
2. **Géométrie réelle** : snapshot 24 retour, 96 routes et 30 060 points,
   horloge/rayons/marges exacts du lot précédent. Quatre transformations et
   quatre toolchains : 192 supports de paire et 1 056 relations identiques à
   l'oracle retenu, toujours 53 unions possibles / 13 incompatibles. Cet
   adaptateur conserve explicitement le holding élargi du banc précédent ;
   obstacles externes, DBM et faisabilité du monde original restent relaxés.
   Les capacités réelles et trous sont couverts par la première catégorie,
   pas prétendus exportés par ce snapshot géométrique.
3. **Refus et ownership** : 314 interruptions et 16 refus d'allocation par
   build, sans résultat partiel ni octet PMR restant ; quatre refus de capacité,
   support vide à un coût irréalisable, budget mémoire zéro. ASan/UBSan passe.
4. **Régression rouge et architecture** : deux mutants compilés sont rouges
   (quatrième contact perdu, alternative égale perdue). Revue stricte et
   complexité cognitive ≤17 sans nouvelle suppression. Le refus initial
   d'includes directs/destructeur est conservé et corrigé. 118 dépendances
   compilées vérifiées, sources historiques inchangées ; huit fichiers natifs
   ajoutés/modifiés gardés par SHA normalisé. Les fixtures sont dans le target
   CBS existant ; aucune identité ABI/configuration publique n'est ajoutée.
5. **Anciens consommateurs** : `development.py --scope cbs-bounds`, 16/16
   Windows GCC13 Release, incluant exact/borné,
   domaines/catalogues physiques et deux contrats Studio Ground/Volume.
   Le rejeu historique Linux a été interrompu après 696,86 s de régénération
   sur le disque Windows, avant compilation : aucun test Linux de ce scope
   n’est compté vert. Le lancement de secours est arrêté, aucun build résiduel.
   Le rapport brut temporaire a disparu au redémarrage WSL ; seule la sortie
   finale du lancement interrompu est conservée, explicitement identifiée.
   Les contrats neufs ont bien passé Clang/GCC/ASan-UBSan Linux séparément.
   Aucun nouveau scan global, GUI, Java, Recast ou timing contrôlé.

## Mesures et limites

Le banc natif coûte 363 725 contrôles (363 729 pour l'ordre inversé), dont
120 096 de préparation et 240 984 de construction du support. Le pic de demandes
PMR est 4 576 032 octets ; il exclut les copies d'entrées, le stockage de sortie
du banc et les métadonnées de l'allocateur. Ce coût inclut les lectures payées
des ports natifs et est supérieur au banc spécialisé précédent. Il ne mesure
ni CPU, ni RSS, ni le crédit restant d'une requête complète.

![Travail payé sur les quatre transformations](work.png)

Bleu : préparation ; vert : supports ; orange : compatibilité. Même échelle,
ligne rouge : plafond du banc à un million. Aucun gain d'optimum de quartet
n'est attribué à la simple détection d'incompatibilité.

Les [heuristiques de dépendance](https://publications.ri.cmu.edu/improved-heuristics-for-multi-agent-path-finding-with-conflict-based-search)
et le [raisonnement par groupes](https://ojs.aaai.org/index.php/ICAPS/article/download/27217/26990/31286)
motivent l'étude de supports complets avant des résolutions conjointes coûteuses.
Notre adaptation conserve les corps et trajectoires continus de RGN ; elle ne
transfère pas les garanties du MAPF sur grille à ce domaine.

Prochaine action : brancher ce contrat dans le sélecteur privé de groupes sur
des minima de paire effectivement payés, puis mesurer une borne active aux
quotas originaux. Les huit grands refus exacts demeurent ouverts. La stratégie
bornée1,25 conserve ses preuves datées ; aucun progrès universel démontré.

Les commandes, binaires, refus initiaux, sorties, gardes et producteurs sont
dans `evidence.zip` ; `manifest.json` contient chaque taille/SHA et celui de
l'archive. CRC et SHA vérifiés après construction ; figure inspectée.
