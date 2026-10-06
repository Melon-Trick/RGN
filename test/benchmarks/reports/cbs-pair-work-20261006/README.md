# Sélection du travail de matching séparée de la géométrie

PLAN-001 / ARCH-001, 6 octobre 2026, référence `3e6b59c5`.
Le parcours de groupes disjoints dépend maintenant du contrat synchrone
`CbsPairWorkEligibility`, appelé après admission de travail et membre libre,
avant coût/certificat. Le défaut est l’adaptateur de contact physique ; une
autre implémentation peut décliner une contribution sans affirmer clearance,
faisabilité ou noPath. Le nœud est const, aucun callback/resource retenu, pas
de nouveau pool. Parcours/validation/somme/kernels sont partagés ; la famille
clique reçoit le même contrat. Aucun sélecteur par cache encore activé.

## Cinq catégories bornées

1. **Contrats et substitutions** :10 368 comparaisons de traces historiques,
   six stratégies de sélection/groupes, tailles0/1/2/3/8/24, quatre ordres,
   limites0/1/3/7/128/10 000, budget/annulation, normalisation/noPath. Même coût,
   appels, admissions et PMR.24 déclins0..64 sans géométrie/coût/certificat,
   trois refus structurels ; bool et optional absent/temps0/temps1 explicites.
   Le build initial refuse la conversion implicite de l’optional ; correction
   explicite conserve sa présence y compris à zéro, refus retenu.
2. **Portabilité, anciens lots et architecture** :Clang22/GCC13 sorties égales,
   ASan/UBSan ciblés ; kernel1/CBS11, trois unités strictes, fixtures≤17,
   parcours16/firstGroup16/membership12 inchangés et moteur CBS22 antérieur.
   Contrat/implémentation/domaines distincts, aucune copie de boucle ni algorithme
   Java. Cet audit local ne clôt pas ARCH-001 transversal.
3. **Consommateurs et Studio** :Recast18 édité/deux directions,
   coordination35 et Gradle nativeTest/Javadoc/publication passent. Dix scènes
   Studio conservent chaque champ non temporel :deux12 arrivent, huit24 refusent
   au million. GCC13 desktop réel, `run.ps1` build/import/absence3/3, capture
   inspectée. Pas de mode public/ABI/configuration ni garde modifié.
4. **Contrôles de non-régression** :binaires Linux changés donc campagne
   contrôlée exécutée. Référence library/headless reproduite byte pour byte
   depuis les sources3e6 ;19 benchmarks identiques et navigation-engine changé
   passe contrat absolu/huit rounds comparés. Huit catalogues2/16/64/128 dans
   deux sens passent ressources/temps process et natif, seuils inchangés.
   Aucun gain CPU/mémoire totale ou qualification globale revendiqué.
5. **Diagnostic natif readonly** :traces complètes routes/bounds/options/cost/
   phase, aucun appel d’oracle ou charge supplémentaire. Chaque champ non
   temporel reste exactement égal aux runs sans instrumentation.12 aller :
   1 631 états communs,48 gains/1 583 égalités/aucune perte.24 aller transformé :
   639 états communs,trois pertes/dix gains/626 égalités. Comparaison des maxima
   observés, observations répétées et clés complètes conservées ; historiques
   de rétention différents possibles. Perte native de borne observée, causalité
   sur+2 000 scratch non prouvée. Timing/mémoire process des traces exclus.

![Studio GCC13 réellement lancé et importé](studio-import.png)

Prochaine action :refinement facultative retenue, conserver la borne entière
de référence par maximum de deux folds admissibles ; ne pas répéter géométrie
ni fabriquer un certificat depuis les métadonnées. Vérifier les quotas et
ressources avant toute activation. Onze tickets ouverts/huit refus24 restent ;
Ground/GPU/streaming et architecture globale non conclus. Aucun dossier
propriétaire vidé. Archive CRC/SHA par entrée vérifiée, sources/refus/scènes/
versions/commandes conservés ; développement et régressions via frameworks.
