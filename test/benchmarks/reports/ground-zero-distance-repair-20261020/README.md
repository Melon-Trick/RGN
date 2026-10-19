# Réparation à distance nulle : travail impossible évité

Qualification ciblée du **20 octobre 2026**, référence `d2aadb77`.
Seule modification native livrée : arrêt de l'énumération de réparation lorsque
la distance carrée initiale à la cible est nulle. Le certificat nominal reste
exécuté en premier : les maintiens et freinages valides restent acceptés.
Le prédicat de réparation impose une diminution stricte de cette distance ;
aucun candidat ne peut donc passer, y compris après sous-flux binary32.

Pour un rayon de grille L et M masques, le garde O(1), mémoire auxiliaire et
retenue O(1), évite O(M(2L+1)³) essais. Les bornes existantes L=4/M=8 sont fixes :
gain de constante dans ce moteur, aucune amélioration asymptotique avec la
longueur de route ou le nombre d'obstacles. Ces rejets précèdent les callbacks,
allocations, destructions et débits de travail ; aucun de ces coûts n'est éludé.
Le contrat de certification reste dans son propriétaire ; aucun nouveau mode,
réglage, branche de scène, mécanisme de dispatch ou transport n'est ajouté.

## Cinq catégories vérifiées

| Catégorie | Preuve exécutée et limite |
| --- | --- |
| Résultats et refus | Quatre sorties natives complètes, 50 suivis indépendants : octets strictement identiques à la référence, 50 routes admises, 43 fins et les mêmes sept refus. Les contrats de récupération/snapshot/mouvement passent avant/après. Aucun progrès collectif nouveau. |
| Consommateurs et ports | `tools/test/development.py` : 94/94 CTest Windows et 94/94 Linux ; corpus Recast original/édité, deux directions, inclus dans les consommateurs. Gradle `check nativeTest build verifyPublication` passe sur chaque plateforme : artefacts Maven locaux vérifiés, aucune publication distante revendiquée. Desktop Windows compilé, Linux headless ; aucune session GUI globale qualifiée. ABI 1.131 et baseline numérique 164 inchangés. |
| Historique et ownership | 149 rapports Linux rejoués : 108 historiques, 27 catalogues, huit catalogues bornés et six grands diagnostics. Tous les faits hors champs CPU explicitement listés sont conservés, ressources et issues individuelles comprises. Reconstruction sans perte des octets candidats depuis l'archive publique parent ; l'identité des archives natives montre que seul l'objet contrôleur change sur Windows/Linux. Ce lot ne revendique pas 298 nouveaux rejeux. |
| Performance et protections | Callgrind natif, même refus à deux sphères et mêmes sorties : **110 170 508 → 105 626 154 instructions, −4,1248 %**. Ce n'est ni un gain CPU global ni une arrivée corrigée. 21 anciens pilotes vérifiés : 19 exécutables identiques ; `navigation-engine` et `avoidance` remesurés avec le framework partagé, huit paires, un préchauffage et contrôle de référence. Contrats absolus et comparatifs originaux passent, seuils 10 % + 5 ms conservés. L'audit des symboles confirme que seuls ces deux pilotes lient l'objet modifié. Les 19 autres conservent leurs preuves datées et leurs anciennes limites, dont les refus/inconclusifs streaming. |
| Compilateurs et revue | Contrats GCC et Clang 22 passent ; ASan/UBSan sur les deux unités recompilées, dépendances non instrumentées. Aucun sanitaire global revendiqué. Revue stricte : les trois mêmes diagnostics hérités sur référence/candidat (`rotateTowards` et `followTrajectory` : paramètres Vec3 adjacents ; `makeIntent` : complexité 33 > 25). Aucun diagnostic nouveau ni suppression ; dette ARCH-001/KIN-001 conservée. |

## Pourquoi les sept suivis restent ouverts

Les captures des refus et leur intégrateur natif permettent un encadrement
binary32 extérieur des vitesses puis positions atteignables au pas suivant,
sous la borne de jerk utilisateur. La vérification rationnelle montre que les
sept boîtes de positions sont entièrement dans une sphère fixe physique,
même sans réserves numériques : pénétration minimale inévitable de 2,68 à
19,36 mm dans ces états terminaux. Cette preuve concerne les captures, les
corps fixes et l'intégrateur indiqués ; elle ne prouve aucune impossibilité
générale du trajet ou de la physique hôte. Il faut intervenir plus tôt.

Un préfixe de freinage expérimental réussissait 50/50 suivis isolés mais faisait
échouer une ancienne arrivée Recast : 93/94 consommateurs sur chaque plateforme.
La référence termine à 29,9333 s sous les 1 800 pas conservés ; la variante reste
incomplète à 30 s, avec une divergence dès 1,2 s. **Cette intégration a été
retirée**. Les autres variantes privées et leurs refus restent des diagnostics,
pas des modes livrés ni des preuves de correction. Ni horizon ni délai de test
n'a été relevé pour les faire passer.

![Essai de freinage rejeté, trois captures natives](rejected-preview.png)

Gris : corps fixes dilatés du rayon mobile, sans réserves numériques ; pointillé :
route ; orange : ancien suivi ; bleu : variante rejetée. Axes à la même échelle.
Autres mobiles exclus, aucune reprise du propriétaire Studio ni qualification
collective. Figure produite par `tools/visualization/render_braking_preview.py`
depuis les sorties natives archivées, inspectée après étiquetage « non intégré ».

Prochaine action : coupler l'anticipation cinématique au suivi réel et au support,
plutôt qu'imposer partout un arrêt hors route. La réparation des nouvelles
occupations exige ensuite ownership, invalidation et publication atomique,
permissions et quotas cumulatifs conservés. Les neuf grands refus locaux Ground
restent ouverts ; cette optimisation ne ferme aucun ticket ni case de remaining.

## Rejouer les preuves

Depuis la racine, dans WSL Ubuntu avec Python 3 et NumPy disponibles :

```sh
python3 test/benchmarks/reports/ground-zero-distance-repair-20261020/verify.py
```

Le vérificateur contrôle les digests, 149 reconstructions exactes, quatre sorties
natives identiques, sept témoins rationnels, XML/logs des consommateurs, identités
d'objets, profils et comparatifs depuis leurs métriques brutes avec les règles
partagées épinglées. Il ne relance pas les exécutables. `evidence.tar.gz` conserve
les commandes de compilation/exécution et recettes utilisées ; leurs chemins
absolus sont une provenance de la campagne, pas un SDK redistribuable.
Le parent nécessaire est
`../ground-endpoint-visibility-20261019/evidence-native-linux.tar.gz`, épinglé
par SHA-256 dans `qualification.json`. Seuls les tokens CPU listés par le
vérificateur sont remplacés ; positions, temps physiques et ressources restent
strictement identiques. Les limites de préparation/coordination des grands
catalogues, huit optimums exacts CBS et diagnostics statiques hérités sont conservés.
