# CBS : contrat privé de projection sur trois agents

PLAN-001 / ARCH-001, 8 octobre 2026, produit `1f51bed1`.
**Le solve de groupe reproduit 18 432 optima indépendants par build.** Un
contre-exemple de couplage vérifié à trois échelles apporte une borne plus
forte que l’optimum de couverture des contraintes de paires. Cela qualifie le
contrat fini ; aucun gain sur les catalogues Studio, ni activation produit.

## Cinq catégories de validation

1. **Optima indépendants et quatre builds.** Clang22/GCC13 Linux, GCC13
   Windows, ASan/UBSan NDEBUG :18 432 projections par build,18 234 faisables
   et198 impossibles.64 graphes,24 permutations des quatre indices hôtes,
   trois échelles,un/deux chemins et trois profils de masques de deux routes,
   deux horizons finis. Modèles abstraits de conflits route/tick ;pas de nouveau
   corpus de corps balayés. Une énumération complète distincte vérifie l’objectif
   exact et l’impossibilité ;elle ne consulte ni l’acceptation CBS,ni sa file,
   ni l’adaptateur de projection. Objectif dyadique exact du snapshot commun.
2. **Capacités, substitutions et ressources.**11 refus :preuve absente,
   ressource nulle,contraintes parentes temporelles non supportées,indice ou
   doublon,compte0/65,masque vide/hors étendue,services absents,objectif hors
   lattice. Les refus structurels n’allouent ni ne résolvent. Sept interruptions
   (quatre quotas de travail,PMR,hôte,nœuds) traversent le port sans résultat
   complet et sans fuite. Le compteur parent partagé n’est jamais réinitialisé.
   Substitution bool/optional de contact,refus d’un départ non restreignable,
   bit63 d’un catalogue64 et libération des allocations vérifiés séparément.
3. **Architecture et revue stricte.** Contrat payé distinct du raffinement
   retenu ;validation pure,adaptateur des indices/occupations,politique nommée
   d’admission sans publication et solveur dans cinq headers propriétaires.
   Le moteur fini CBS et ses services restent communs ;aucun moteur recopié.
   Services empruntés synchrones,preuves copiées,PMR et admissions du parent,
   aucun plan de groupe publié,aucun Node ou ABI agrandi. Revue explicite de
   tous les nouveaux headers au seuil cognitif17 :propre. Refus initial de
   namespace dans la fixture,inclusions/liaison interne et complexités33/18
   conservés ;helpers de génération des catalogues et d’optimum des paires
   séparés,aucune suppression ou seuil relevé. Quatre builds relancés sur les
   sources finales après extraction de l’admission. Le garde de dépendances a
   ensuite refusé un header d’identités de la référence Linux,dont seuls les
   commentaires précédaient main ;Linux et strict relancés avec tous les headers
   courants,aucun transfert implicite par constantes ou sources seules.
4. **Anciens contrats rejoués dans les quatre builds.**768 graphes généraux
   historiques (exact et facteurs1/1,25/2),288 optima de raffinement dans les
   deux layouts,393 216 identités retenues ;leurs quatre refus structurels et
   neuf entrées malformées restent distincts des nouveaux refus de projection.
   Ce scope ne rejoue ni le corpus Recast,ni Java,ni les grandes foules.
5. **Information de groupe réellement différente.** Trois agents avec une
   option par tick et collision lorsque leurs départs coïncident :chaque paire
   exige un quantum de retard. La couverture entière optimale des trois paires
   vaut deux quanta ;le groupe exige les ticks distincts0/1/2,trois quanta.
   Les deux optima sont énumérés indépendamment,le moteur reproduit celui du
   groupe à trois échelles. Ce cas synthétique établit une possibilité de borne
   plus forte,pas sa présence sur les132 matrices réelles déjà diagnostiquées.

![Couplage des trois agents](group-coupling.png)

Bleu :optimum de la couverture des paires ;or :optimum fini du groupe.
Même axe et unités aux trois échelles,coûts de base exclus. Figure inspectée.

## Capacité et limites exactes

Le port rapporte `routeMasks`. Les trois indices sont distincts et mappés
vers les services hôtes ;les paires sont remises dans leur ordre global et les
occupations fixes sont projetées. Les participants extérieurs au groupe et
les contraintes temporelles du nœud parent sont relaxés. Les obstacles tiers
déjà présents dans le service d’occupation restent conservés par son contrat.
`routeMasksAndDifferences` est **explicitement non supporté** ;aucune preuve
de cette capacité n’est revendiquée. Le port utilise la même fenêtre finie et
le même snapshot complet que le parent. `infeasible` ne certifie que cette
projection entièrement énumérée ;une interruption ne devient jamais NoPath.

La politique d’admission relaxe uniquement la limite de points d’une sortie
combinée,car aucun plan n’est publié. PMR,nœuds,travail et contrôle sont payés
par les services parents ;aucune enveloppe ou crédit parallèle. Le solve de
groupe crée de nouvelles informations :il ne satisfait pas le contrat existant
du raffinement de graphes retenus,qui interdit un nouveau solve.

## Suite concrète

Mesurer ce solve payé sur un petit périmètre physique des catalogues encore
refusés,avec sélection fondée sur les dépendances observées,contraintes
supportées annoncées et caps originaux. Comparer le gain de borne au coût réel
avant tout enregistrement produit. La projection route seule peut être trop
faible dans les nœuds temporels ;ne pas annoncer de support des différences
avant son oracle indépendant. Conserver les huit refus exacts historiques et
les arrivées du mode borné. Aucun test de navigation ou benchmark global
réannoncé ;aucun ticket fermé,`remaining` reste ouvert.

[MA-CBS, article original](https://ojs.aaai.org/index.php/SOCS/article/view/18244)
utilise un solve conjoint des groupes d’agents. Cela motive la séparation d’un
solve payé ;ce prototype est une relaxation pour une borne,il n’implémente
pas MA-CBS et ne transfère pas ses gains expérimentaux au modèle RGN.
[Diagnostic des publications](../cbs-paid-publications-20261008/README.md).

Sources finales,commandes,logs,refus et ledgers dans `evidence.zip` ;binaires
privés conservés sous build avec SHA. Dépendances compilées et objets Git
normalisés ont des ledgers distincts. Aucun fichier produit modifié.
