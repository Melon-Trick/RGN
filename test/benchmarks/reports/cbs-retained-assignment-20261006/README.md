# Raffinement CBS entier sur paires retenues sous contrats

PLAN-001 / ARCH-001, 6 octobre 2026, référence `037789c1`
(bibliothèque de production identique à `9cbf48b0`).
La borne complète en mots reste primaire. Sur une opportunité readonly dérivée
des identités positives complètes actuelles et absentes de l'historique, le
raffinement collecte des observations de paires encore payées. Sur le même
objectif dyadique immuable, chaque demande entière vaut `max(pair−unary,0)`.
Le matcher rectangulaire du framework choisit une permutation ; le kernel
entier vérifie celle-ci sur les poids d'origine et additionne les ceilings des
cycles disjoints. Le résultat publié est le maximum des deux bornes complètes.
Ce n'est pas un solveur exact de couverture pondérée, ni une faisabilité physique.

## Cinq catégories bornées

1. **Admissibilité et référence complète** : kernel partagé déjà qualifié
   sur 5 120 graphes/toutes permutations/oracle entier indépendant ;288
   raffinements,24 permutations/six exposants−1074..900/deux layouts réels
   comparés à l'optimum indépendant et au fold complet historique. Aucune
   comparaison locale de groupe ne remplace cette garantie de maximum global.
   Permutation certifiée indépendamment des potentiels flottants/optimalité.
2. **Ports, quotas, mémoire et architecture** :12 modes,78 interruptions
   exactes,8 seuils PMR,4 refus numériques/capacité,6 refus structurels et10
   substitutions (solveur incomplet/mal formé, potentiel NaN, résultat valide
   sous-optimal). Scratch unary/matrice/six tableaux allocator détruit sur
   retour/exception, pic comparé à un contrôle PMR indépendant. Clang/GCC et
   ASan/UBSan ciblés passent ;anciens ports393 216 positives/393 216 identités/
   491 584 histories/24 576 matching rejoués. Trois consommateurs stricts,
   collecte7/assign4/orchestration7 ;kernel partagé8/fixtures≤11.
   Le domaine possède et utilise les politiques injectées, choisies par la
   composition centrale ;4 compositions/8 snapshots/2 politiques non copiables
   passent Clang/GCC/sanitizers. Les essais de famille cache inutilisés sont
   exclus. Les propriétaires/preuves incompatibles déclinent avant le scan.
3. **Anciens consommateurs et parité** :framework1/CBS11,Recast18 édité
   deux sens/coordination35,Gradle nativeTest/Javadoc/publication passent.
   Les campagnes avant injection sont conservées ; les consommateurs et
   comparatifs sont rejoués sur la version réellement injectée. Les1 111
   entrées natives suivies sont comparées à main par SHA, sans modifier l'index
   de la référence. Aucun mode public, ABI ou algorithme Java ajouté.
4. **Studio et ressources mesurées** :dix scènes finales,quatre originaux
   et six variations de corps/ordre/repère. Le code final injecté reproduit
   chaque champ non temporel de son screening admis. Douze aller :−4 382
   contrôles/−33 984 octets ;24 aller transformé :−8 504 octets ;aucune hausse
   de contrôles ou scratch sur les dix cas. Les deux12 arrivent ;les huit24
   restent au million,statut budgetExceeded. Objet réel GCC13 et Studio
   reconstruit via `run.ps1`,construction/import/absence3/3 ;captures inspectées.
5. **Comparatif contrôlé** :19 benchmarks byte-identiques à la référence
   gardent leurs preuves. Navigation-engine modifié passe son contrat absolu
   et8 rounds/contrôles de référence ;les8 catalogues historiques2/16/64/128,
   deux sens,passent ressources/process/natif. Gardes10%/5ms inchangés ;aucun
   gain CPU/global revendiqué.

Le premier getter de matrice chargeait un contrôle supplémentaire par simple
lecture entière d'une matrice déjà collectée :refus dès12 aller,+22 787,
conservé avec sources/binaires identifiés. Le contrat sépare lecture et check ;
le domaine final conserve les checks du kernel partagé (au plus64 lectures
entières entre checks), et toutes les sondes physiques/cache sont encore payées.
Les plafonds initiaux et le refus restent intacts. Refus de fixture `work`
inutilisé, premier port insuffisamment typé et construction concrète sont conservés.
Ce dernier est remplacé par la composition injectée, pas accepté comme architecture.

![Écarts natifs mesurés, mêmes quotas](resources.png)

Vert=baisse ou égalité ;rouge=hausse interdite. À24 le compteur atteint encore
le plafond :zéro écart ne signifie pas une arrivée ni un gain de temps.

![Studio GCC13 final avec import](studio-import.png)

La relaxation pondérée est motivée par
[Li et al., IJCAI 2019](https://www.ijcai.org/proceedings/2019/63).
La preuve RGN suppose son propre objectif exact et ses minima de paires payés ;
les résultats MAPF discrets ne certifient pas directement la navigation continue.

Prochaine action :déterminer la marge de la relaxation entière sur les états
natifs à24, puis comparer une couverture pondérée plus forte avec certificats,
budgets et mémoire explicites. Ne pas relever le quota ni cibler des fixtures.
Onze tickets/les huit24,Ground/GPU/streaming/architecture globale restent ouverts.
Aucun dossier propriétaire vidé ;sources,refus et CRC/SHA retenus.
