# Placement natif sur périmètre — 17 octobre 2026

Le mode explicite `minimum_cost_perimeter` résout les deux refus de la campagne
réactive de 109 scènes, sans succès perdu dans cette campagne. Il conserve les
régions demandées et prépare une affectation de groupe avant les requêtes fines.
Les places sont sur un périmètre régulier ; le kernel primal-dual partagé minimise
la somme des distances d’approche au carré. Le mode reste désactivé par défaut.

La grille historique et son API individuelle sans allocation restent publiques.
Le nouveau contrat de groupe admet O(n) de scratch ; contrôles, refus et
publication sont communs. L’opération C++/C/Java est ajoutée en ABI 1.128.
Aucun moteur de matching n’est copié dans Studio ou Java. Défauts, budgets,
seuils et baseline numérique de 164 entrées restent inchangés.

## Cinq catégories de validation

1. **Contrats et consommateurs.** Windows : campagne large 49/50 puis 9/9 gardes
   ciblées, soit 50 contrats distincts verts, Java FFM/Javadoc/publication locale.
   Le refus conservé concernait une assertion d’interleaving : une géométrie
   indisponible est maintenant refusée avant toute requête fine. L’assertion
   exige zéro requête ; le refus de quota après préparation d’un préfixe conserve
   son contrôle de non-publication. La fixture partagée exerce les deux modes.
   Linux : 50/50 contrats passants. Desktop Windows compilé ; pas de qualification
   GUI interactive. Les échecs de compilation intermédiaires restent archivés.
2. **Comportement et corps.** Nouveau mode natif : **109/109 scènes, 1 312 arrivées
   et 109 audits balayés par plateforme**. Douze variantes de capsules verticales
   de 0,8/1,2 m, huit/seize participants, passent aussi par plateforme avec
   l’oracle dédié : 144 arrivées supplémentaires, mêmes régions et observations.
   Les trois flux rapides perdus par d’autres propositions sont conservés.
   103/109 paires de traces Windows/Linux sont exactes ; les six autres diffèrent
   d’au plus 1,862645149230957e-9 m, avec les mêmes arrivées, nombres de pas et
   refus. Les douze paires de capsules sont exactes. Préparation Studio :
   277 040–570 064 octets sur 2 Mio, incluant les routes retenues.
3. **Mathématiques, ressources et interruptions.** Oracle indépendant par
   énumération exhaustive des affectations à quatre, transformations/échelles,
   trois axes et groupes distincts ; permutation d’entrée, C à stride étendu et
   canaris, budgets local/partagé, limites exactes et annulation pendant capture.
   Toute sortie reste intacte au refus. GCC 13 et Clang 22 passent ASan/UBSan
   sur dix unités de production et deux fixtures, soit 32 commandes enregistrées.
   Les autres bibliothèques restent Release : qualification partielle.
4. **Régression et coût.** Corpus Recast édités dans les deux directions et anciens
   consommateurs repris dans les contrats. **21 contrats historiques passants** ;
   leurs 21 exécutables référence/candidat sont identiques octet pour octet.
   Comparatifs temporels : 20/21 initialement passants, `registry-pipeline`
   inconclusif par instabilité du contrôle de référence. Contrôle isolé conservant
   politique, données et binaires : passant, médianes 646,549/652,827 ms. Les 21
   entrées sont donc individuellement qualifiées ; le premier verdict demeure
   inconclusif dans son rapport. Aucun gain CPU global n’est revendiqué.
5. **Architecture et revue.** Onze unités C++ strictes passantes ; fixture Studio
   finale requalifiée après extension des deux modes. Garde documentaire passant
   sur Windows/Linux : 186 headers et 17 contrats de stratégie ; retrait du nouveau
   contrat correctement refusé. Complexités cognitives : orchestration native 8,
   périmètre 7, matching 6, préparation Studio 9/capture 14 ; helper géométrique
   partagé 24, fixture native 21, fixture Studio finale au plus 10. Ports statiques
   explicites, dispatch dense immuable du framework, budgets PMR et kernels communs ;
   choix, codec, snapshots, rapports et rendu consomment le même catalogue.

## Deux refus résolus, régions conservées

![Ordre inverse : 15 puis 16 arrivées](reverse.png)

![Flux lent transformé : zéro puis 16 arrivées](slower.png)

Bleu : trajectoires natives ; sombre : position finale ; rouge : premier refus ;
pointillés : régions demandées ; vert : sous-régions exécutées. Les axes ont la
même échelle. GCC 13 Release, 16 sphères, lissage 3 et marge 0,05 m explicitement
choisis ; mêmes budgets et régions avant/après. La durée d’un refus et celle
d’une arrivée complète ne mesurent pas la même tâche.

## Cinq profils CPU

499 Hz, `cpu-clock:u`, DWARF 64 Kio, GCC 13 Release. Les faits natifs des quatre
replays et le checksum du témoin isolé restent identiques avec/sans instrumentation.
Aucun échantillon inconnu ni perte signalée. La première tentative visait un
ancien chemin `perf` absent ; ce refus d’outillage est conservé, puis la version
installée `6.8.0-147` est utilisée sans changer les sources natives.

| Profil | Arrivées | CPU échantillonné | Prévision d’arrêt, inclusif |
| --- | ---: | ---: | ---: |
| Grille, ordre inverse | 15/16 | 1,998 s | 50,65 % |
| Périmètre, ordre inverse | 16/16 | 1,906 s | 50,58 % |
| Grille, flux lent transformé | 0/16 | 1,709 s | 65,42 % |
| Périmètre, flux lent transformé | 16/16 | 2,617 s | 61,94 % |
| Préparation seule, 64 participants × 1 500 appels | sans exécution | 4,034 s | sans prévision |

![Profil du flux lent arrivé](perimeter-counterflow64-16-mode3-quarter-turn-forward-slower.png)

![Préparation native isolée](preparation64.png)

Largeur : CPU échantillonné ; hauteur : pile ; couleurs sans signification métier.
Les parts inclusives ne s’additionnent pas. Le matching est trop court pour être
isolé dans ces quatre replays complets ; zéro échantillon ne signifie pas coût nul.
Le témoin isolé utilise 9 784 octets de scratch admis pour 64 participants ; les
normalisations représentent 22,70 % de son profil, sans démontrer un goulot global.
Les chiffres ne constituent pas une comparaison de vitesse entre refus et arrivée.

[Mesures et commandes](profiles.json),
[SVG inverse avant](grid-counterflow64-16-mode3-identity-reverse-original.svg),
[après](perimeter-counterflow64-16-mode3-identity-reverse-original.svg),
[SVG lent avant](grid-counterflow64-16-mode3-quarter-turn-forward-slower.svg),
[après](perimeter-counterflow64-16-mode3-quarter-turn-forward-slower.svg),
[préparation](preparation64.svg).

## Diagnostics écartés

Sur les mêmes places de grille, le coût minimal seul passe 6/9 contre 7/9 pour
le contrôle : deux gains mais trois pertes. La composition avec des retards
sur routes fixes ne passe que 2/9 ; les refus restent visibles et leurs rapports
ne permettent pas d’attribuer précisément le statut natif de reprise.
L’affectation cyclique simplifiée sur périmètre passe 7/9 mais perd les deux portes.
Ces recettes ne sont pas livrées.

Le diagnostic de périmètre à coût minimal avec buts explicitement écrits dans
les fixtures passe 109/109 ; les 109 permutations sont identiques entre SciPy
diagnostique et notre kernel natif. Cette identité évite un second rejeu identique.
La livraison est le service natif et ses replays conservant les buts demandés,
pas cette réécriture diagnostique de fixtures.

L’extension des corps conserve deux refus de protocole : oracle sphérique hors
de son contrat, puis hauteur décimale différente de la valeur float transportée.
Les fixtures corrigées utilisent l’oracle de capsules existant et des valeurs
float exactes ; aucun seuil d’audit n’est affaibli.

## Limites et suite

Cette campagne finie ne prouve pas la progression universelle. Les départs
qualifiés sont distincts ; les capsules sont égales, verticales et sur sol plat,
avec axes globalement superposés. Une région peut être trop petite pour le
périmètre, une route indisponible, un obstacle ou un corps empêcher l’accès.
Le coût utilise des doubles : ce n’est pas un certificat rationnel d’optimalité.

Les rapports déclarent `physics=not_simulated` : les audits géométriques et
cinématiques balayés restent actifs, sans qualifier une intégration physique hôte.
Les capacités Studio restent Ground continu fixe, sans actions/modèles/formation,
trafic ou réservations combinés. Aucun repli silencieux ne change l’algorithme,
les buts, les dynamiques ou les budgets utilisateur. Les hôtes C/Java ne sont
pas qualifiés pour l’orchestration physique complète par le seul test du service.

Reprendre les autres campagnes Ground locales/réservées, puis la parité des
topologies à huit des hôtes C/Java. Les corps mixtes/inclinés, les grands refus
Ground et les autres chantiers restent suivis sous PLAN-001/ARCH-001. Le périmètre
CBS borné accepté reste conservé ; les huit grands optimums exacts ne sont pas
présentés comme résolus.

## Preuves et reproduction

[Synthèse](validation.json), [parité](cross-platform.json),
[couverture Windows](windows-coverage.json), [identités des sources](source-identity.json),
[identités Linux](linux-identity.json), [benchmarks](bench-runners.json),
[manifestes et SHA des archives](archives.json).

- [Contrats, recettes et profils](validation.zip) : commandes, logs, JUnit,
  contrôles négatifs, traces échantillonnées/folded et SVG.
- [Campagnes livrées](campaigns.zip) : entrées, sorties natives et audits des
  109 scènes et 12 capsules par plateforme.
- [Diagnostics rejetés](diagnostics.zip) : hypothèses, sorties et refus conservés.

Chaque archive contient son manifeste SHA-256 ; les CRC sont vérifiés. Binaires,
objets instrumentés et `perf.data` ne sont pas publiés. Les références figées
locales sont conservées. Les recettes décrivent les chemins de la campagne avant
commit, sur la base `0fc089e8` avec ce patch appliqué ; les reconstituer sous
`build/ground-arrival-assignment-20261017` et utiliser les identités enregistrées.
La copie Linux vérifiée contient 2 804 fichiers ; les rapports actifs sont écrits
sous `/tmp`, puis copiés terminés. Ce n’est pas une campagne globale `native-all`.

## Source consultée

[Aakash et Saha, CABS](https://arxiv.org/html/2402.13292v1) fait interagir
affectation et planification de trajectoires. Ses hypothèses de grille et de
mouvements discrets ne certifient pas notre mouvement continu. Le code livré
réutilise notre kernel ; aucune bibliothèque de cet article ni SciPy n’est
une dépendance de production.

[Contrat public](../../../../docs/arrival_placement.md),
[consommateur Studio](../../../../docs/reactive_arrival_placement.md).
