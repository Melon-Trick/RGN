# Provenance positive CBS sous contrat, sélection inchangée

PLAN-001 / ARCH-001, **6 octobre 2026**, référence `7083c359` (code natif accepté
`e628bcb1`). La présence d’une identité complète n’atteste pas qu’un caller
a déjà observé un surcoût positif. Le port interne
`CbsPairPositiveObservationStorage` sépare ces faits : deux bits route/minimum,
appel explicite après observation payée, getters const/noexcept et refus
absence/inexact/noPath/collision. Toute publication, même de la même clé,
efface les deux marques ; les mots du graphe/historique restent conservés.
Le byte occupe la place disponible des layouts qualifiés56/64, sans nouveau
pool ni stockage de callback. La positivité courante et tout coût restent à
vérifier par une probe payée. Le contrat est consommé par les substitutions
et assertions de stockage ; **la composition de production conserve la stratégie
en mots**, avec147 identités. Aucun mode public, ABI ou algorithme Java ajouté.

## Cinq catégories bornées

1. **Contrat/régression et anciens lots** : interface absente sur la référence
   rouge, implémentation verte ; cinq refus structurels,393 216 publications
   indépendantes sur deux dispositions/all64 bits/ticks0/2/high/max, acteurs
   max32/64, complet/incomplet/signed-zero/noPath. Marks séparés, aliases six
   mots, republications/évictions, canaries et copies payées, un seul pool
   libéré.393 216 présences antérieures et491 584 historiques/16 capacités/
   deux propriétaires conservent leurs résultats ; kernel1/CBS11 passent.
2. **Portabilité et mémoire** : Clang22/Linux et GCC13/Windows donnent les
   mêmes sorties ; ASan/UBSan ciblés passent. Pas d’admission ni de charge par
   les marks/getters,393 216 probes de contrôle payées en plus des admissions
   normales ; payload, WordView et budgets/OOM historiques conservés.
3. **Consommateurs** : Recast18, mondes édités et deux directions ;
   coordination35 et Java Gradle nativeTest/Javadoc/publication passent.
   Dix scènes gardent tous leurs champs non temporels, scratch compris.
   Les deux12 arrivent ; huit24 restent au million de contrôles. Le réel
   Studio GCC13 Release compile ; run.ps1/lanceur3/3 et capture inspectée.
4. **Ressources/temps** : bibliothèque/editor de référence retenus exactement,
   candidats modifiés donc comparatif exécuté.19/20 benchmarks identiques ;
   navigation-engine absolu et huit rounds de contrôle passent. Huit catalogues
   2/16/64/128 dans les deux sens passent ressources/temps process et natif.
   Aucun gain CPU/mémoire totale/global revendiqué. Figures main et refus
   inspectées. Les refus streaming historiques restent sous REG-002.
5. **Architecture et essai refusé** : contrat explicite, métadonnées chez leur
   propriétaire, validation d’identité et coûts payés partagés. Trois unités
   réelles strictes, nouveaux helpers≤3/fixtures≤12, moteur CBS22 inchangé.
   L’essai privé activant le sélecteur par provenance passe contrats,
   Clang/GCC/sanitizers et strict2. Quatre originaux puis deux variantes
   passent ; repère24 aller refuse exactement+2 000 scratch (5 221 616→
   5 223 616), nœuds355→356/conflits5 075→5 081. Arrêt au premier refus :
   trois variantes retour, scopes larges et temps non exécutés sur ce sélecteur.
   Il reste exclu de main ; ses gains12 (−43 922 contrôles/−30 720 octets)
   ne compensent pas le refus. Sources/refus initiaux conservés.

La provenance restaurée n’explique donc pas le dépassement observé : l’hypothèse
du lot précédent ne suffit pas à sa cause. Prochaine action : comparer
collisions/rétention des identités et choix des groupes sur le contre-exemple,
avec métriques natives exactes, avant une nouvelle activation. Aucune exception
de scène, budget ou ordre n’est ajoutée. Une clarification finale du commentaire
du contrat conserve exactement toutes ses lignes de code ; les campagnes
larges inchangées ne sont pas répétées, sources qualifiées et finales retenues.

Onze tickets restent ouverts. ARCH-001 transversal, autres domaines,
distributions/plateformes, Ground/GPU et streaming restent non conclus.
Les quotas ne prouvent pas l’infaisabilité géométrique. Archive CRC et SHA par
entrée vérifiés, commandes/versions/scènes/sources et résultats bruts conservés ;
objets/bibliothèques/exécutables exclus. Feedback via DEVELOPMENT.md,
comparatifs via NATIVE_REGRESSION.md. Aucun dossier propriétaire devenu vide.
