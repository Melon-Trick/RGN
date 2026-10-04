# CBS : matching séparé de la certification et des mutations

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `d2b85097`.
Le domaine dépend d’une politique de matching injectée sous contrat. Stratégie
premier positif disjoint dans son fichier, composition centrale ; certificats
physiques et normalisation des routes gardés chez un oracle emprunté, résultats
explicites de borne/reprise. Conflits candidats par le contexte partagé.
Le scratch PMR est local à l’appel et libéré avant retour/refus. Noyaux de
paire, cache, budgets, objectif et géométrie restent partagés. Le nœud est
normalisé avant admission et ses clés restent ensuite immuables. Aucun nouvel
algorithme physique, mode ABI/public, copie Java, allocation retenue ou quota.

## Cinq catégories

1. **Contrats/substitutions** : deux implémentations (concrète et forwarding)
   passent chacune144 cas finis et1 440 préfixes budget/annulation ; 6 tailles
   dont graphe vide, 4seeds, 6modes (positif/nonpositif/infeasible/sans conflit/
   normalisation/overflow). Oracle indépendant exhaustif de matching disjoint
   jusqu’à8 vérifie l’enveloppe admissible ; cela ne certifie pas la faisabilité
   physique. **1 728 traces exactes** contre le code capturé avant extraction
   (contrôles/conflicts/coûts/certificats/statuts/mutations/PMR) ; une seconde
   comparaison1 728 du forwarding reste dans main, le vieux kernel uniquement
   dans la preuve. **24 admissions PMR** aux seuils réels de stockage de bits,
   capacité dérivée de la plateforme ; zéro scratch vivant après retour/refus.
2. **Anciens lots/parité** : cinq consommateurs par API native recompilés,
   optima fixes/catalogues/larges et Engine/native physiques. CBS **11/11**,
   Recast édité aller/retour **18/18**, coordination **35/35**, Java FFM/
   Javadoc/publication locale. Main conserve les substitutions de domaine
   int16/int64 avec politique injectée et toutes les anciennes régressions.
   Dernier CBS11 après include direct de test, sans répéter les autres scopes.
3. **Studio/ressources** : dix scènes12/24, aller/retour, corps/ordre/repère,
   routes/coûts/statuts/arrivées/sécurité/contrôles/états/pics **strictement
   identiques**. Les réductions du lot précédent restent acquises, originaux24
   5 465 800/5 303 632 octets et371/198 états. Tous les huit24 au million,
   zéro arrivée ; aucune résolution ni garantie universelle.
4. **Comparatifs protégés** : huit catalogues, huit rondes avec contrôles
   référence conformes au garde10 %/5 ms inchangé, ressources/charges exactes.
   Médianes **388,536 → 387,835 ms**, contrôle388,455 ms ; aucun gain CPU
   revendiqué. Vingt binaires relinkés/hashés, seul navigation-engine modifié
   repasse son contrat absolu et ses huit rondes ; les19 inchangés portent
   leurs preuves par identité. **20/21** résultats absolus conservés, global
   false : streaming refusé/inconclusif dans son rapport précédent, pas relancé.
   Aucun seuil/workload modifié ni échec masqué.
5. **Architecture/conventions** : revue SRP/contrats/substitution/ownership,
   stratégie sans certification/mutation cachée, aucun moteur recopié.
   Traversée cohésive22 dans sa stratégie, domaine prepare9/initialize10/
   split11/minimumPairCost11, scheduler11. Adaptateur du domaine sans
   complexité positive signalée ; seuil0 est un inventaire, pas un garde.
   Lint strict **3/3**, Java/RGN/IDE/diff passent. Premiers refus d’includes
   et linkage interne du test capturé conservés, corrigés sans suppression ;
   include de test retiré donne un binaire identique. Main/root sources exacts,
   bibliothèque/runner finaux bit-identiques au candidat des dix replays.
   Aucun source retiré/dossier devenu vide. Audit transversal reste ouvert.

![Pics scratch conservés sur les dix scènes](resource-deltas.png)

Vert/+0 : différence nulle du pic scratch, axe commun, mesures natives.
Physique hôte `not_simulated`. Pas de qualification globale, CPU Studio,
Windows ARM64 ou GPU. PLAN-001/ARCH-001/REG-002 restent ouverts.
Prochaine piste : borne des contraintes relatives fermées sous contrat distinct,
sans sommer des contributions chevauchantes ni requêtes physiques superflues.

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1,
JDK25, CPU ; Studio/Ground/avoidance/Jolt ON, Vulkan/LAB/profiling OFF.
WSL c738208ce6e18a2b83eb3d1b52e892d73479ad5f synchronisé.
Bibliothèque SHA `a84f263635fb298305ff4d5a626cc272fcf42eef02404cbf18a38f98126a4339`, référence conservée avant édition.
Sources/scènes/logs/commandes/producteurs dans [evidence.zip](evidence.zip) :
**317 entrées**, **1387578 octets**, SHA-256
`a890a2160d3ba31350720bfaf0c4be20f3aca0cc71e5ee9e5cd212c7589df0e9` ; archive relue. [Manifest](manifest.json),
[résultats bornés](summary.json), [gardes](guards.json).
Artefacts lourds .a/.o/ELF sous Linux/tmp, hashes dans les reçus.
Rejouer surd2b85097, adapter les chemins, réutiliser le build ; corrections de
test/includes explicitement retenues, sources finales dans `final-source`.
Les rapports vivants sont produits sous Linux/tmp avant copie dans le dépôt.
