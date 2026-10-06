# Résultat typé de la sonde CBS déjà payée

PLAN-001 / ARCH-001, 6 octobre 2026, référence `809414bd`.

Le calcul scalaire/masque possédait déjà un résultat avec sa complétude explicite,
mais l’interface rendait uniquement le coût. Le même service expose maintenant
`estimate(...) -> CbsPairEstimate` sous `CbsRoutePairPaidEstimateStrategy`.
La projection historique du coût consomme ce résultat une seule fois et exige
ce contrat. Calcul, premier scalaire primé, sélection d’adresse, publication
et charges restent partagés ; aucun algorithme dupliqué, copie de sélecteur,
nouveau stockage, callback conservé, mode public, ABI ou code Java ajouté.

`exact` est fourni par le calcul, jamais inféré d’un coût positif ou d’une
identité. Une coupure partielle du minimum de masque donne une borne SUPÉRIEURE
sur le minimum complet, réutilisable seulement pour une contribution non positive
quand current>=cost. Une absence complète représente noPath de la relaxation,
aucun optimum physique. Le transport n’accorde aucun crédit de replay gratuit.
Les consommateurs actuels conservent leur projection de coût ; aucune forêt
expérimentale ou nouvelle borne n’est activée par ce lot.

## Cinq catégories bornées

1. **Complétude et oracle indépendant.** CI active sous NDEBUG : 10 240 cas,
   deux adresses de slots et deux layouts 56/64, ordre inverse, bits hauts,
   quatre capacités et quatre modes de coût. Les coûts complets/noPath sont
   comparés au minimum exhaustif des routes ; les coupures et relectures
   conservent explicitement leur statut partiel et le plafond courant.
   Clang22, GCC13/Linux, GCC13/Windows et ASan/UBSan donnent la même sortie.
2. **Budget, mémoire et propriétés de la lecture primée.** Vingt préfixes
   d’annulation/budget sur les deux layouts, six refus d’admission/capacité/PMR.
   Contrôle avant allocation et callbacks, une seule première lecture primée,
   pas d’allocation retenue après refus ; les relectures de masques partiels ou
   complets coûtent exactement une lecture, sans oracle supplémentaire.
   Les anciennes fixtures des minima/slots/identités restent enregistrées.
3. **Architecture et consommateurs stricts.** Contrat synchrone readonly du
   même snapshot/objectif, résultat copié sans vue/callback. Le service demeure
   dans son fichier CBS propriétaire ; noyau unique, projection sous contrat,
   source ordinaire/primée et stockage indépendants. Deux unités réelles strictes
   passent ; estimate8, projection0, nouvelles fixtures au plus10. GCC13 compile
   aussi l’objet réel Studio. Un premier refus de build/lint dû au lien WSL `/tmp`
   disparu est conservé ; lien restauré, Git détaché intact, sources inchangées
   et qualification ensuite exécutée. Ce refus n’est pas annoncé comme un test vert.
4. **Développement et Studio.** Scopes du runner réutilisant l’arbre configuré :
   CBS11, CBS/Recast18 (mondes édités et deux sens), coordination35 et Gradle
   nativeTest/Javadoc/publication passent. Cinq replays natifs conservent tous
   les champs non temporels, travail et scratch : deux12 arrivent, trois24
   restent au million. Les quatre fichiers propriétaires intégrés correspondent
   exactement à l’overlay GCC ; 1 485 entrées natives préexistantes comparées.
   Le vrai Studio est ensuite reconstruit sur main par `tools/editor/run.ps1` :
   launcher3/3 et capture import inspectée, chemins relatifs/espaces/refus sans build.
5. **Régressions historiques contrôlées.** Les binaires changent : aucune
   qualification n’est déduite de la seule conservation du code de calcul.
   Dix-neuf benchmarks sont byte-identiques, navigation-engine satisfait son
   contrat absolu puis huit rounds avec contrôles de référence. Les huit
   catalogues physiques (2/16/64/128, deux sens) passent les gardes de ressources,
   timing processus et natif. Seuils10 %/5 ms inchangés, aucun résultat
   inconclusif accepté. Replays/builds terminés et daemon Gradle de validation
   arrêté avant la mesure. Aucun gain CPU, session longue, plateforme autre,
   audit global d’architecture ou totalité de la mémoire n’est annoncé.

![Compteurs natifs exacts](resources.png)

Vert : égalité/baisse ; rouge : hausse. Tous les écarts sont zéro, mêmes axes
par métrique et quotas. Le zéro ne signifie pas arrivée des24 ou gain CPU.

![Import dans le vrai Studio reconstruit](studio-import.png)

Prochaine action : observer les résultats typés complets déjà payés pendant
le pli courant, avec identité et propriétaire du snapshot, puis mesurer une
réutilisation avant tout nouveau déclenchement de borne. Valeurs partielles,
normalisation, identité périmée, objectif incompatible et budget doivent
décliner explicitement. Le refus forestier +88 559 contrôles reste conservé
et exclu ; aucun contournement par identité de fixture ou nombre d’agents.
Les onze tickets, huit refus24, Placement.validate35, Ground/GPU/streaming
et ARCH global restent ouverts. Aucun dossier propriétaire devenu vide.

Sources, scènes, commandes, traces, premier refus WSL, réparation, rapports
contrôlés et producteurs : `evidence.zip`, CRC et SHA-256 de chaque entrée
vérifiés ; références binaires Linux retenues dans le dossier de validation.
