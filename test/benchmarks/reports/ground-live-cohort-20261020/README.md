# Prévisions individuelles et cohorte réelle — 20 octobre 2026

Le cas avant compte encore trois suivis non terminaux. La cause observée dépasse
le filtre géométrique : **les prévisions passent séparément, mais elles ne forment
pas un plan collectif**. Au repos juste avant le premier mouvement des quinze
contrôleurs publiés, leurs prévisions présentent quinze paires d'intersection.
Plus tard, des agents garés deviennent aussi des obstacles absents du snapshot
initial. Aucun code de navigation n'est modifié par ce diagnostic.

## Cinq catégories de preuves

1. **Capture du vrai SDK.** Une copie privée du rapporteur observe les contrôleurs
   après publication et après 3 600 pas. Les 64 préfixes de positions sont identiques
   au rapport qualifié sur `c891b7ae` ; le rapport final entier reste identique hors
   temps muraux. Une deuxième copie arrête seulement l'observation juste après la
   publication atomique, avant la première commande : 1 815 pas terminés, quinze
   états au repos exact, 49 corps déjà garés. La première capture à 1 816 pas inclut
   déjà un mouvement et ne doit pas être présentée comme l'état initial préparé.
2. **Prévisions et exécution.** Les quinze prévisions initiales terminent seules ;
   les quinze prévisions après le premier pas aussi. Les trois contrôleurs encore
   non terminaux à 60 s terminent également seuls depuis leur état réellement
   observé : 338, 168 et 390 pas, sous les 8 192 pas configurés. Chaque trace privée
   du noyau commun conserve statut, nombre de pas et primitives du résultat public
   `buildMotionSchedule`. Les appels supplémentaires ont lieu après sauvegarde du
   rapport : ils dépensent de la télémétrie et consultent le terrain, sans modifier
   l'exécution observée ni publier un contrôleur ou un préfixe.
3. **Occupation commune.** Le prédicat natif compare les segments affines depuis
   leurs centres/rayons primitifs, sans marge ajoutée pour ces témoins. Chaque signe
   négatif est revérifié par sa voie dyadique exacte ; ce ne sont pas des tangences.
   Au repos avant le premier pas : **15 paires mobiles en intersection**, aucune
   prévision ne coupe les 49 corps figés. Après le premier pas : 18 paires. À 60 s :
   les prévisions des acteurs 42 et 58 s'intersectent ; celle de l'acteur 55 coupe
   quatre nouvelles occupations, acteurs 7, 23, 27 et 39. Les douze nouveaux corps
   garés sont dérivés des snapshots, sans exception de scène dans la production.
   Les fins prévues restent occupées pour la comparaison ; les deux variantes,
   tronquée et avec maintien terminal, sont conservées. Les indices sont ceux du
   rapport natif, donc commencent à zéro. Ces intersections concernent les **prévisions
   contrefactuelles** : l'admission physique empêche leur exécution telle quelle.
4. **Contrat CBS existant.** Le client privé transmet les quinze prévisions au repos
   au CBS natif, avec les 49 corps garés dans la table. Famille bornée 1,25, durée
   générée 1 s, 64 Mio et horizon de départ de scène inchangé : 100 × 1/60 s.
   La marge de suivi demandée reste 0,05 m. Le résultat est `noPath`, conflit avec
   l'identité 53, temps 0, aucun planning exposé et table inchangée. Quatorze
   paires de tubes élargis s'intersectent déjà au départ ; pour les acteurs 4/52,
   les centres sont séparés d'environ 0,600169 m et les rayons de tube totalisent
   environ 0,700000 m. La garde d'extrémités refuse avant la recherche. Ce résultat
   ne démontre ni une impossibilité géométrique générale ni une panne du CBS.
   Aucune marge n'est réduite, aucun plafond augmenté pour le transformer en succès.
5. **Régressions et visualisation.** Production native, ABI, Java et configuration
   restent identiques à `c891b7ae`. Les 47 contrats par plateforme, 21 contrats de
   benchmark et profil du [lot précédent](../stationary-projected-bound-20261020/README.md)
   restent des preuves datées, pas de nouveaux passages. La nouvelle visualisation
   consomme les états natifs, les trajectoires exécutées et les observations fixes ;
   son image est inspectée. Les erreurs initiales de compilation des probes restent
   conservées, distinctes des reçus finaux. Aucun correctif, gain CPU ou passage GUI
   global n'est revendiqué.

![Prévisions indépendantes et exécution partagée](forecasts.png)

Bleu, rouge et rose : les trois suivis encore non terminaux ; gris : les autres
membres et corps figés initiaux ; anneaux orange : nouveaux corps garés. Losange :
fin prévue, cercle plein : position observée. Axes et échelles identiques. La
prévision ne produit aucun événement d'arrivée dans cette image.

## Décision et prochaine action

Ne pas ajouter un nouveau cas particulier au contrôleur ni brancher silencieusement
CBS sur ces plans. Le contrat actuel de préparation certifie un contrôleur isolé
contre les occupations capturées ; l'admission physique suivante certifie les pas
communs, sans garantir leur progression. La guidance garde une seule tentative
par propriétaire et ne déclenche pas implicitement une nouvelle tentative quand
un pair se gare.

La prochaine expérience doit composer le **plan spatial et l'occupation commune** :
rejouer une réparation depuis le premier nouvel état de blocage, avec les nouvelles
occupations et les autres corps en attente réelle, sans déplacer les corps déjà
garés. Examiner un ordre partiel de départ et les alternatives spatiales avant
de choisir le contrat de publication/exécution. Réutiliser les services natifs,
préserver les permissions et tous les crédits cumulés ; ne pas prétendre que la
composition est livrée sur la seule base de prévisions séparées.

Les travaux sur [MAPD et ses hypothèses de bonne formation](https://arxiv.org/abs/1705.10868)
conditionnent leurs garanties de progression à la structure des instances. Le
[cadre RHCR](https://ojs.aaai.org/index.php/AAAI/article/view/17344) sépare également
planification et exécution en fenêtres avec replanification. Ils motivent cette
revue de composition ; leurs résultats sur grilles/entrepôts ne prouvent rien sur
nos corps, jerk, supports ou scénarios. Aucun algorithme de ces travaux n'est
importé ni recopié par ce lot.

```text
python test/benchmarks/reports/ground-live-cohort-20261020/verify.py
python tools/visualization/render_cohort_forecasts.py <capture-repos> <rapport-final> <capture-finale> <image.png>
```

`evidence.zip` conserve entrées, sorties, sources privées, commandes et flags de
compilation. Les JSON de prévisions contiennent les états observés et leurs
scratchs privés ; ils ne sont pas des résultats partiels publiables. La campagne
est limitée au cas avant et à ses quinze remplacements. Les neuf grands refus
Ground restent ouverts ; `remaining` reste à 108/212 et onze tickets restent actifs.
