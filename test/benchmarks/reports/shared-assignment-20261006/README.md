# Matcher rectangulaire partagé sous contrat

PLAN-001 / ARCH-001, 6 octobre2026, référence `074ffc74`.
Le kernel Hungarian auparavant dans Placement appartient maintenant au framework.
Contrat d'étendue admise avant index sentinel/allocation, stockage query-local
paramétré par allocator, contrat de domaine/check/coût et politique explicite.
La composition du service choisit et injecte la politique ; Placement conserve
géométrie, validation, coût physique, interruptions et publication atomique.
Aucun algorithme copié dans CBS/Java, mode/identité/configuration/ABI ajouté.

## Cinq catégories bornées

1. **Substitution et oracle indépendant** :3840 comparaisons directes de
   traces/checks/lectures/statuts/propriétaires/potentiels contre le kernel
   historique, six rectangles dont deux vides, quatre exposants−1074..900,
   huit ordres de coûts, quatre distributions dont arêtes interdites et
   égalités, cinq quotas. Oracle indépendant de permutations sur tout résultat
   complet ; overflow numérique, forme impossible/sentinel débordant et deux
   refus structurels supplémentaires. Le snapshot initial non découpé passe
   avant sa séparation en étapes ; il reste dans les preuves.
2. **Mémoire, portabilité et architecture** :six allocations dans l'ordre
   historique, cinq budgets PMR, pic inchangé pendant le solve, chaque byte
   libéré après refus/retour. Clang22/GCC13 sorties égales, ASan/UBSan ciblés,
   framework isolé1, trois unités strictes. NextColumn9/potentiels8/augment5,
   assign7/fixtures≤15. Placement.validate35 préexistant reste sous ARCH-001 ;
   aucun audit global revendiqué. Refus GCC de copie range-loop conservé puis
   corrigé. Le domaine/coût et la politique sont empruntés seulement pendant
   le service, pas de callback ou resource retenu.
3. **Anciens consommateurs** :formations9, CBS11, Recast18 édité dans les
   deux sens, coordination35 ; Gradle nativeTest/Javadoc/publication passent.
   L'injection finale change les binaires :ces scopes sont rejoués sur cette
   version, anciennes preuves conservées. Les tests natifs de formation
   conservent leurs refus d'allocation et l'oracle exhaustif public. Sources
   natives comparées à main par SHA, sans remise à zéro de l'index de validation.
4. **Studio réel** :dix scènes sur l'exécutable final conservent chaque champ
   non temporel, deux12 arrivent/huit24 restent au million. Objet formation
   GCC13 sous les flags Release réels et `run.ps1` construction/import/absence
   passent3/3 ; capture finale inspectée. Aucun compteur ou garde de quota changé.
5. **Non-régression contrôlée** :vingt benchmarks byte-identiques à leur
   référence conservée ; pas de campagne inchangée rejouée pour ces exécutables.
   Mesure supplémentaire sur le service public réellement modifié :huit
   affectations16/32/64/128, carrées/rectangulaires, quatre répétitions ; mêmes
   empreintes d'affectations/objectifs et évaluations. Process/natif passent
   huit rounds contrôlés,10%/5ms inchangés. Huit anciens catalogues CBS
   2/16/64/128/deux sens passent aussi leurs comparatifs de ressources/temps.
   Aucun gain CPU/mémoire process ou qualification universelle revendiqué.

![Studio final GCC13 avec import](studio-import.png)

Prochaine action :utiliser le kernel commun dans un essai privé de borne globale
CBS ; coûts encore payés, permutation vérifiée sur poids entiers d'origine,
maximum conservant la borne complète actuelle, PMR/quotas explicites. Une
étude finie hors natif ne suffit pas à activer ce comportement. Onze tickets,
huit refus24 et Ground/GPU/streaming/architecture globale restent ouverts.
Aucun dossier propriétaire vidé ; CRC/SHA de l'archive et de chaque entrée vérifiés.
